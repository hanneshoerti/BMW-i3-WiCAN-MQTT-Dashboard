/*
 * board4.cpp - siehe board4.h
 * Pinbelegung und Panel-Timing aus den Waveshare-Beispielen (Zweige V3.0 und main).
 */
#include "board4.h"
#include "Arduino_GFX_Library.h"
#include <Wire.h>
#include <HWCDC.h>
#include <esp_heap_caps.h>

extern HWCDC USBSerial;

#define LCD_W 480
#define LCD_H 480
#define BUF_LINES 40

#define PIN_SDA 15
#define PIN_SCL 7
#define PIN_TP_INT_V3 16

// V3: TCA9554. Ausgaenge EXIO0 Touch-Reset, 1 Backlight, 2 LCD-Reset, 3 SD-CS, 5 Summer
#define TCA_ADDR      0x20
#define TCA_REG_OUT   0x01
#define TCA_REG_CFG   0x03
#define TCA_TP_RST    0x01
#define TCA_BL        0x02
#define TCA_LCD_RST   0x04
#define TCA_SD_CS     0x08
#define TCA_INPUTS    0xD0      // EXIO4, 6, 7 bleiben Eingaenge

// V4: CH32V003
#define CH32_ADDR     0x24
#define CH32_REG_DIR  0x02
#define CH32_REG_OUT  0x03
#define CH32_REG_PWM  0x05
#define CH32_TP_RST   0x02
#define CH32_LCD_RST  0x08
#define CH32_SYS_EN   0x20
// Die PWM wirkt laut Schaltplan V4.0 auf den Rueckkopplungseingang des LED-Treibers (AP3032):
// mehr PWM = weniger Strom. Ab etwa 233/255 ist das Backlight aus.
#define CH32_PWM_DARK 232

// V1-V3: Akku-Lader SW6106 schaltet bei kleiner Last ab, Schwelle auf das Minimum setzen (Waveshare-FAQ)
#define SW6106_ADDR   0x3C

static board_t s_board = BOARD_UNKNOWN;
static uint8_t s_gt_addr = 0;
static bool s_flipped = false;
static int s_percent = 100;
static bool s_bl_on = true;
static uint32_t s_last_touch = 0;

static Arduino_DataBus *s_bus = new Arduino_SWSPI(GFX_NOT_DEFINED /* DC */, 42 /* CS */, 2 /* SCK */, 1 /* MOSI */,
                                                  GFX_NOT_DEFINED /* MISO */);
static Arduino_ESP32RGBPanel *s_panel = new Arduino_ESP32RGBPanel(
  40 /* DE */, 39 /* VSYNC */, 38 /* HSYNC */, 41 /* PCLK */,
  46, 3, 8, 18, 17 /* R0-R4 */, 14, 13, 12, 11, 10, 9 /* G0-G5 */, 5, 45, 48, 47, 21 /* B0-B4 */,
  1, 10, 8, 50 /* HSYNC: Polaritaet, vorn, Puls, hinten */, 1, 10, 8, 20 /* VSYNC */);
static Arduino_RGB_Display *s_gfx = new Arduino_RGB_Display(
  LCD_W, LCD_H, s_panel, 2 /* Drehung */, true /* auto_flush */, s_bus, GFX_NOT_DEFINED /* RST */,
  st7701_type1_init_operations, sizeof(st7701_type1_init_operations));

static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;

// ---------------------------------------------------------------------
// I2C
// ---------------------------------------------------------------------
static bool i2c_probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static bool i2c_write(uint8_t addr, uint8_t reg, uint8_t v) {
  for (int i = 0; i < 4; i++) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    Wire.write(v);
    if (Wire.endTransmission() == 0) return true;
    delay(5);
  }
  return false;
}

static bool gt_read(uint16_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(s_gt_addr);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(s_gt_addr, len) != len) return false;
  for (int i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static void gt_ack() {
  Wire.beginTransmission(s_gt_addr);
  Wire.write((uint8_t)0x81);
  Wire.write((uint8_t)0x4E);
  Wire.write((uint8_t)0);
  Wire.endTransmission();
}

// ---------------------------------------------------------------------
// Helligkeit
// ---------------------------------------------------------------------
// Software-Dimmung: Farbwerte ueber Tabellen abdunkeln, kurz bevor das Bild ausgegeben wird
static uint16_t s_lut_r[32], s_lut_g[64], s_lut_b[32];
static bool s_lut_on = false;

static void lut_build(int percent) {
  for (int i = 0; i < 32; i++) {
    int v = (i * percent + 50) / 100;
    s_lut_r[i] = v << 11;
    s_lut_b[i] = v;
  }
  for (int i = 0; i < 64; i++) s_lut_g[i] = ((i * percent + 50) / 100) << 5;
  s_lut_on = percent < 100;
}

bool board_soft_dim() { return s_board != BOARD_V4; }

static void apply_light() {
  if (s_board == BOARD_V4) {
    float lum = s_percent / 100.0f;
    lum = lum * lum;                                     // gleichmaessig fuers Auge
    if (lum < 0.04f) lum = 0.04f;
    i2c_write(CH32_ADDR, CH32_REG_PWM, s_bl_on ? (uint8_t)(CH32_PWM_DARK * (1.0f - lum)) : 255);
  } else if (s_board == BOARD_V3) {
    i2c_write(TCA_ADDR, TCA_REG_OUT, TCA_TP_RST | TCA_LCD_RST | TCA_SD_CS | (s_bl_on ? TCA_BL : 0));
  }
}

void board_set_brightness(int percent) {
  s_percent = constrain(percent, 5, 100);
  if (board_soft_dim()) {
    lut_build(LV_MAX(s_percent, 15));
    if (lv_scr_act()) lv_obj_invalidate(lv_scr_act());
  } else apply_light();
}

void board_set_backlight(bool on) {
  if (s_bl_on == on) return;
  s_bl_on = on;
  apply_light();
}

// ---------------------------------------------------------------------
// LVGL-Treiber
// ---------------------------------------------------------------------
static void flush_cb(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *px) {
  uint32_t w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
  uint16_t *p = (uint16_t *)px;
  if (s_lut_on)
    for (uint32_t i = 0; i < w * h; i++) p[i] = s_lut_r[p[i] >> 11] | s_lut_g[(p[i] >> 5) & 63] | s_lut_b[p[i] & 31];
  s_gfx->draw16bitRGBBitmap(area->x1, area->y1, p, w, h);
  lv_disp_flush_ready(disp);
}

static void touch_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  (void)drv;
  static bool down = false;
  static lv_point_t pt = { 0, 0 };
  static uint32_t seen = 0;
  uint8_t st;
  if (s_gt_addr && gt_read(0x814E, &st, 1)) {
    if (st & 0x80) {                                     // neue Daten
      down = false;
      uint8_t b[4];
      if ((st & 0x0F) > 0 && gt_read(0x8150, b, 4)) {    // erster Finger
        int x = b[0] | (b[1] << 8), y = b[2] | (b[3] << 8);
        if (!s_flipped) {                                // Panel ist im Normalfall um 180 Grad gedreht eingebaut
          x = LCD_W - 1 - x;
          y = LCD_H - 1 - y;
        }
        pt.x = constrain(x, 0, LCD_W - 1);
        pt.y = constrain(y, 0, LCD_H - 1);
        down = true;
        s_last_touch = millis();
      }
      seen = millis();
      gt_ack();
    } else if (down && millis() - seen > 120) down = false;   // Loslassen verpasst
  } else down = false;
  data->point = pt;
  data->state = down ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

static void tick_cb(void *arg) {
  (void)arg;
  lv_tick_inc(2);
}

// ---------------------------------------------------------------------
// Start
// ---------------------------------------------------------------------
static void detect_board() {
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(20);                                   // haengender Bus soll die Anzeige nicht bremsen
  for (int i = 0; i < 12 && s_board == BOARD_UNKNOWN; i++) {   // der CH32 braucht nach dem Einschalten einen Moment
    if (i2c_probe(CH32_ADDR)) s_board = BOARD_V4;
    else if (i2c_probe(TCA_ADDR)) s_board = BOARD_V3;
    else delay(50);
  }
}

static void reset_panel_and_touch() {
  if (s_board == BOARD_V3) {
    pinMode(PIN_TP_INT_V3, OUTPUT);                      // INT low beim Reset = Touch-Adresse 0x5D
    digitalWrite(PIN_TP_INT_V3, LOW);
    i2c_write(TCA_ADDR, TCA_REG_OUT, TCA_SD_CS);         // erst Pegel, dann Richtung: kein Summerton
    i2c_write(TCA_ADDR, TCA_REG_CFG, TCA_INPUTS);
    delay(20);
    i2c_write(TCA_ADDR, TCA_REG_OUT, TCA_SD_CS | TCA_TP_RST | TCA_LCD_RST);
    delay(60);
    pinMode(PIN_TP_INT_V3, INPUT);
    delay(80);
    if (i2c_probe(SW6106_ADDR)) i2c_write(SW6106_ADDR, 0x38, 0x0A);
  } else if (s_board == BOARD_V4) {
    i2c_write(CH32_ADDR, CH32_REG_DIR, 0xFF);
    i2c_write(CH32_ADDR, CH32_REG_OUT, CH32_SYS_EN);     // Versorgung halten, LCD und Touch im Reset
    delay(50);
    i2c_write(CH32_ADDR, CH32_REG_OUT, CH32_SYS_EN | CH32_LCD_RST | CH32_TP_RST);
    delay(200);
  }
}

board_t board_begin(bool flipped) {
  detect_board();
  reset_panel_and_touch();
  for (uint8_t a : { 0x5D, 0x14 })
    if (!s_gt_addr && i2c_probe(a)) s_gt_addr = a;
  USBSerial.printf("[Board] %s, Touch %s\n", board_name(), s_gt_addr ? "ok" : "nicht gefunden");

  if (!s_gfx->begin()) USBSerial.println("[Board] Panel-Start fehlgeschlagen (PSRAM auf OPI gestellt?)");
  s_gfx->fillScreen(0);

  lv_init();
  const uint32_t n = LCD_W * BUF_LINES;
  lv_color_t *buf = (lv_color_t *)heap_caps_malloc(n * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf) buf = (lv_color_t *)heap_caps_malloc(n * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
  lv_disp_draw_buf_init(&s_draw_buf, buf, NULL, n);
  lv_disp_drv_init(&s_disp_drv);
  s_disp_drv.hor_res = LCD_W;
  s_disp_drv.ver_res = LCD_H;
  s_disp_drv.flush_cb = flush_cb;
  s_disp_drv.draw_buf = &s_draw_buf;
  lv_disp_drv_register(&s_disp_drv);

  lv_indev_drv_init(&s_indev_drv);
  s_indev_drv.type = LV_INDEV_TYPE_POINTER;
  s_indev_drv.read_cb = touch_cb;
  lv_indev_drv_register(&s_indev_drv);

  esp_timer_create_args_t args = {};
  args.callback = tick_cb;
  args.name = "lvgl_tick";
  esp_timer_handle_t t = NULL;
  esp_timer_create(&args, &t);
  esp_timer_start_periodic(t, 2000);

  board_set_flipped(flipped);
  apply_light();
  return s_board;
}

const char *board_name() {
  return s_board == BOARD_V4 ? "V4" : s_board == BOARD_V3 ? "V3" : "? (I2C antwortet nicht)";
}

bool board_has_touch() { return s_gt_addr != 0; }
uint32_t board_last_touch_ms() { return s_last_touch; }

void board_set_flipped(bool flipped) {
  s_flipped = flipped;
  s_gfx->setRotation(flipped ? 0 : 2);
  if (lv_scr_act()) lv_obj_invalidate(lv_scr_act());
}
