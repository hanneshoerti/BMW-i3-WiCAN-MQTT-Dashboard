/*
 * ============================================================================
 *  BMW_i3_Dashboard - Zusatzanzeige fuer den BMW i3
 * ============================================================================
 *  Waveshare ESP32-S3-Touch-AMOLED-1.8 (368 x 448, Hochformat), Original-
 *  Revision mit SH8601-Display und FT3168-Touch (nicht die V2).
 *
 *  Holt die Werte per WLAN vom WiCAN (eigene Firmware aus diesem Repository):
 *  Das Display verbindet sich mit dessen Hotspot und fragt /api/data ab.
 *  Aufbau wie das Surron-Combi-Dashboard.
 *
 *  Sprache (Deutsch/English) kommt automatisch vom WiCAN.
 *
 *  BOOT-Taster (GPIO0) kurz druecken: Detailseite (SOH, Kapazitaet, Zellen,
 *  WLAN, API-PIN, Helligkeit, Display-Akku, Nachlaufzeit). Nochmal = zurueck.
 *
 *  ----------------------------------------------------------------------
 *  BIBLIOTHEKEN
 *  ----------------------------------------------------------------------
 *  ESP32-Boardpaket (Espressif Systems) 3.1.x oder neuer
 *    - lvgl                               8.4.0  (nicht 9.x!)
 *    - GFX Library for Arduino            *
 *    - Arduino_DriveBus                   *
 *    - Adafruit XCA9554 + Adafruit BusIO  *
 *    - ArduinoJson (Benoit Blanchon)      7.x
 *    - XPowersLib (lewisxhe)              0.2.x / 0.3.x
 *  * = aus dem Waveshare-Paket (github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8,
 *      Ordner examples/arduino/libraries). Von dort auch lv_conf.h nach
 *      Arduino/libraries/ kopieren.
 *
 *  BOARD-EINSTELLUNGEN
 *    Board:            ESP32S3 Dev Module
 *    USB CDC On Boot:  Disabled
 *    Flash Size:       16MB, Partition Scheme: "16M Flash (3MB APP/9.9MB FATFS)"
 *    PSRAM:            OPI PSRAM
 *    USB Mode:         Hardware CDC and JTAG
 *
 *  Zugangsdaten zum WiCAN-Hotspot: dashboard_config.h
 *  Nutzung auf eigene Gefahr. Siehe README.md.
 * ============================================================================
 */

#include <lvgl.h>
#include "Arduino_GFX_Library.h"
#include "Arduino_DriveBus_Library.h"
#include <Adafruit_XCA9554.h>
#include "pin_config.h"
#include "HWCDC.h"
#include <Wire.h>
#include <Preferences.h>
#include <XPowersLib.h>

#include "dashboard_config.h"
#include "dashboard_ui.h"
#include "settings_ui.h"
#include "wifi_link_wican.h"
#include "ui_lang.h"

#define DASH_BUILD 14
extern const char I3_FW_ID[] = "I3FW-ID:dashboard";   // Update ueber WLAN nimmt nur Dateien mit dieser Kennung

// Nachlaufzeit: AXP2101 meldet, ob USB (= Versorgung aus dem Auto) anliegt
#define SHUTDOWN_SEC_DEFAULT 120
#define VBUS_CHECK_INTERVAL_MS 1000

HWCDC USBSerial;
XPowersAXP2101 PMU;
static bool pmuFound = false;
static int shutdownSeconds = SHUTDOWN_SEC_DEFAULT;
static uint32_t vbusLostAtMs = 0, lastVbusCheckMs = 0, lastPmuRead = 0;

#define LVGL_TICK_PERIOD_MS 2
#define BOOT_BTN_PIN 0
static bool lastBootBtn = HIGH;
static uint32_t lastBootBtnMs = 0;

Adafruit_XCA9554 expander;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[LCD_WIDTH * LCD_HEIGHT / 10];

Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_SH8601 *gfx = new Arduino_SH8601(bus, GFX_NOT_DEFINED, 0 /* Hochformat */, LCD_WIDTH, LCD_HEIGHT);

std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus = std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);
void Arduino_IIC_Touch_Interrupt(void);
std::unique_ptr<Arduino_IIC> FT3168(new Arduino_FT3x68(IIC_Bus, FT3168_DEVICE_ADDRESS, DRIVEBUS_DEFAULT_VALUE, TP_INT,
                                                       Arduino_IIC_Touch_Interrupt));
void Arduino_IIC_Touch_Interrupt(void) { FT3168->IIC_Interrupt_Flag = true; }

static void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
#if (LV_COLOR_16_SWAP != 0)
  gfx->draw16bitBeRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#else
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#endif
  lv_disp_flush_ready(disp);
}

static void lvgl_tick(void *arg) { lv_tick_inc(LVGL_TICK_PERIOD_MS); }

static void my_touchpad_read(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  int32_t x = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_X);
  int32_t y = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_Y);
  if (FT3168->IIC_Interrupt_Flag) {
    FT3168->IIC_Interrupt_Flag = false;
    data->state = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

// ---------------------------------------------------------------------
// WiCAN-Callbacks (im loop()-Kontext, LVGL erlaubt)
// ---------------------------------------------------------------------
static void on_wican_state(bool connected) { dashboard_set_link_status(connected); }

static void on_wican_data(const i3_data_t *d) {
  // Sprache vom WiCAN uebernehmen (Einstellung "Sprache / Language") und merken
  if (d->lang >= 0 && d->lang != ui_lang()) {
    ui_set_lang(d->lang);
    dashboard_refresh_lang();
    settings_ui_refresh_lang();
    Preferences p;
    p.begin("i3dash", false);
    p.putInt("lang", d->lang);
    p.end();
  }
  dashboard_set_waiting(false);
  dashboard_set_data(d);
  settings_ui_set_data(d);
}

// ---------------------------------------------------------------------
// Einstellungen
// ---------------------------------------------------------------------
static void save_int(const char *key, int v) {
  Preferences p;
  p.begin("i3dash", false);
  p.putInt(key, v);
  p.end();
}

static void on_brightness(int v) {
  gfx->setBrightness(v);
  save_int("bright", v);
}

static void on_shutdown_seconds(int s) {
  shutdownSeconds = s;
  vbusLostAtMs = 0;
  save_int("shutdown", s);
}

static void on_api_pin(const char *pin) {
  Preferences p;
  p.begin("i3dash", false);
  p.putString("apipin", pin);
  p.end();
}

static void update_shutdown_watchdog() {
  if (millis() - lastVbusCheckMs < VBUS_CHECK_INTERVAL_MS) return;
  lastVbusCheckMs = millis();
  if (!pmuFound) {
    settings_ui_set_vbus_state(false, -1);
    return;
  }
  bool vbus = PMU.isVbusIn();
  if (vbus || shutdownSeconds <= 0) {
    vbusLostAtMs = 0;
    settings_ui_set_vbus_state(vbus, -1);
    return;
  }
  if (!vbusLostAtMs) vbusLostAtMs = millis();
  uint32_t elapsed = (millis() - vbusLostAtMs) / 1000;
  if (elapsed >= (uint32_t)shutdownSeconds) {
    USBSerial.println("[Nachlaufzeit] Keine USB-Spannung mehr - schalte ab.");
    USBSerial.flush();
    PMU.shutdown();
    return;
  }
  settings_ui_set_vbus_state(false, shutdownSeconds - (int)elapsed);
}

void setup() {
  USBSerial.begin(115200);
  USBSerial.setTxTimeoutMs(0);
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);

  Wire.begin(IIC_SDA, IIC_SCL);
  if (expander.begin(0x20)) {
    for (int pin : { 0, 1, 2, 6 }) {
      expander.pinMode(pin, OUTPUT);
      expander.digitalWrite(pin, LOW);
    }
    delay(20);
    for (int pin : { 0, 1, 2, 6 }) expander.digitalWrite(pin, HIGH);
  } else {
    USBSerial.println("XCA9554 nicht gefunden");
  }

  pmuFound = PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuFound) USBSerial.println("AXP2101 nicht gefunden - Akku-Anzeige und Nachlaufzeit inaktiv");

  for (int i = 0; i < 5 && !FT3168->begin(); i++) {
    USBSerial.println("FT3168 nicht bereit");
    delay(1000);
  }

  gfx->begin();
  gfx->setBrightness(200);
  lv_init();

  FT3168->IIC_Write_Device_State(FT3168->Arduino_IIC_Touch::Device::TOUCH_POWER_MODE,
                                 FT3168->Arduino_IIC_Touch::Device_Mode::TOUCH_POWER_MONITOR);

  lv_disp_draw_buf_init(&draw_buf, buf, NULL, LCD_WIDTH * LCD_HEIGHT / 10);
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = gfx->width();
  disp_drv.ver_res = gfx->height();
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.sw_rotate = 1;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  const esp_timer_create_args_t tick_args = { .callback = &lvgl_tick, .name = "lvgl_tick" };
  esp_timer_handle_t tick_timer = NULL;
  esp_timer_create(&tick_args, &tick_timer);
  esp_timer_start_periodic(tick_timer, LVGL_TICK_PERIOD_MS * 1000);

  Preferences p;
  p.begin("i3dash", true);
  int bright = p.getInt("bright", 200);
  shutdownSeconds = constrain((p.getInt("shutdown", SHUTDOWN_SEC_DEFAULT) / 30) * 30, 0, 300);
  String pin = p.getString("apipin", "");
  int lang = p.getInt("lang", 0);
  p.end();
  ui_set_lang(lang);   // vor dem Aufbau der Oberflaeche
  gfx->setBrightness(bright);

  lv_obj_t *scr = lv_scr_act();
  dashboard_ui_create(scr);
  settings_ui_create(scr, bright, shutdownSeconds, pin.c_str());
  settings_ui_set_brightness_callback(on_brightness);
  settings_ui_set_shutdown_seconds_callback(on_shutdown_seconds);
  settings_ui_set_api_pin_callback(on_api_pin);

  wican_set_api_pin(pin.c_str());
  wican_set_callbacks(on_wican_state, on_wican_data);
  wican_start(WICAN_AP_SSID, WICAN_AP_PASS);

  USBSerial.printf("[BMW_i3_Dashboard] Build %d - warte auf WiCAN \"%s\"\n", DASH_BUILD, WICAN_AP_SSID);
}

void loop() {
  lv_timer_handler();

  bool btn = digitalRead(BOOT_BTN_PIN);
  if (btn == LOW && lastBootBtn == HIGH && millis() - lastBootBtnMs > 250) {
    lastBootBtnMs = millis();
    settings_ui_toggle();
  }
  lastBootBtn = btn;

  wican_loop();

  static uint32_t lastSlow = 0;
  if (millis() - lastSlow >= 500) {
    lastSlow = millis();
    if (wican_data_age_ms() > WICAN_STALE_MS) dashboard_set_waiting(true);
  }
  static uint32_t lastSettings = 0;
  if (millis() - lastSettings >= 1000) {
    lastSettings = millis();
    settings_ui_refresh();
  }
  if (pmuFound && millis() - lastPmuRead >= 5000) {
    lastPmuRead = millis();
    settings_ui_set_esp_battery(PMU.getBatteryPercent(), PMU.getBattVoltage() / 1000.0f, PMU.isCharging());
  }
  update_shutdown_watchdog();
  delay(5);
}
