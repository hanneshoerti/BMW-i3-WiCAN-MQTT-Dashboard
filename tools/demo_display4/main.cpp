/*
 * 4-Zoll-Display fuer die Online-Demo: dieselbe Oberflaeche wie in der Firmware (ui4*.cpp, ring_gauge.cpp, LVGL 8.4),
 * mit Emscripten fuer den Browser uebersetzt. Bild, Touch, BOOT-Taste und Messwerte kommen von page.js.
 * Bauen: tools/build_display4_web.sh
 */
#include <emscripten.h>
#include <cmath>
#include <cstring>
#include <string>
#include "lvgl.h"
#include "../../dashboard/BMW_i3_Dashboard_4Zoll/ui4.h"

#define API extern "C" EMSCRIPTEN_KEEPALIVE
#define W 480
#define H 480

// --- Platzhalter fuer die WLAN-Schicht: am Hotspot des WiCAN, guter Empfang ---
bool wican_is_connected() { return true; }
int wican_rssi() { return -48; }
String wican_ip() { return String("192.168.4.2"); }
void wican_reconnect() {}
void wican_set_api_pin(const char *) {}
bool wican_pin_rejected() { return false; }
int wican_wifi_status() { return 3; }
int wican_scan_count() { return 9; }
int wican_fail_reason() { return 0; }
bool wican_associated() { return true; }
int wican_scan_auth() { return 3; }
int wican_scan_rssi() { return -48; }
int wican_scan_channel() { return 1; }
bool wican_via_home() { return false; }
const char *wican_home_ssid() { return ""; }
String wican_target() { return String("192.168.4.1"); }

// --- Bild: RGBA fuer das Canvas ---
static uint8_t s_fb[W * H * 4];
static lv_color_t s_buf[W * 60];
static bool s_dirty = false;

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  for (int y = a->y1; y <= a->y2; y++) {
    uint8_t *p = s_fb + (y * W + a->x1) * 4;
    for (int x = a->x1; x <= a->x2; x++, c++) {
      const uint32_t v = lv_color_to32(*c);
      *p++ = v >> 16;
      *p++ = v >> 8;
      *p++ = v;
      *p++ = 255;
    }
  }
  s_dirty = true;
  lv_disp_flush_ready(d);
}

// --- Touch ---
static int s_tx = 0, s_ty = 0;
static bool s_down = false;
static void touch_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
  data->point.x = s_tx;
  data->point.y = s_ty;
  data->state = s_down ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

// --- Einstellungen: Helligkeit und Drehung uebernimmt die Seite ---
static int s_bright = 100;
static bool s_flipped = false;
static void on_settings(const ui4_settings_t *s, bool) {
  s_bright = s->night ? s->bright_night : s->bright_day;
  s_flipped = s->flipped;
}

static lv_disp_t *s_disp;
static lv_obj_t *s_main;                     // Hauptbild (nicht die Einstellungen)
static i3_data_t s_d;

API void d4_init(int lang) {
  lv_init();
  static lv_disp_draw_buf_t db;
  lv_disp_draw_buf_init(&db, s_buf, NULL, W * 60);
  static lv_disp_drv_t dd;
  lv_disp_drv_init(&dd);
  dd.hor_res = W;
  dd.ver_res = H;
  dd.flush_cb = flush;
  dd.draw_buf = &db;
  s_disp = lv_disp_drv_register(&dd);
  static lv_indev_drv_t id;
  lv_indev_drv_init(&id);
  id.type = LV_INDEV_TYPE_POINTER;
  id.read_cb = touch_cb;
  lv_indev_drv_register(&id);

  ui4_settings_t st = {};                    // Grundeinstellung wie in der .ino, Board V4 (Backlight dimmbar)
  st.bright_day = 100;
  st.bright_night = 35;
  st.auto_night = true;
  strcpy(st.board, "V4 (Demo)");
  ui_set_lang(lang);
  ui4_create(&st, on_settings);
  ui4_set_link(true);
  s_main = lv_scr_act();
}

// Feste Angaben: Firmware von WiCAN und Modul, Akkugroesse
API void d4_info(const char *fw, int nom_ah) {
  snprintf(s_d.fw, sizeof(s_d.fw), "%s", fw);
  snprintf(s_d.kfw, sizeof(s_d.kfw), "%s", fw);
  s_d.nom_ah = nom_ah;
}

// Einen Messwert setzen, Namen wie in i3_data_t (Reifen: tire0..3, soll0..3, tt0..3). NaN = kein Wert.
// Rueckgabe 0 = Name unbekannt
API int d4_val(const char *name, float v) {
  static const struct { const char *n; i3_value_t *p; } T[] = {
    { "soc", &s_d.soc }, { "soc_hv", &s_d.soc_hv }, { "soc_max", &s_d.soc_max }, { "soc_min", &s_d.soc_min },
    { "volt", &s_d.volt }, { "curr", &s_d.curr }, { "power", &s_d.power },
    { "t_min", &s_d.t_min }, { "t_max", &s_d.t_max }, { "t_avg", &s_d.t_avg },
    { "c_min", &s_d.c_min }, { "c_max", &s_d.c_max }, { "c_avg", &s_d.c_avg },
    { "cap", &s_d.cap }, { "cap_min", &s_d.cap_min }, { "cap_max", &s_d.cap_max },
    { "soh", &s_d.soh }, { "range", &s_d.range }, { "out_t", &s_d.out_t },
    { "ac_volt", &s_d.ac_volt }, { "ac_curr", &s_d.ac_curr }, { "ac_power", &s_d.ac_power }, { "chg_remain", &s_d.chg_remain },
    { "aux", &s_d.aux }, { "cons_trip", &s_d.cons_trip }, { "cons_reset", &s_d.cons_reset },
    { "motor_t", &s_d.motor_t }, { "cabin_t", &s_d.cabin_t },
    { "tire0", &s_d.tire[0] }, { "tire1", &s_d.tire[1] }, { "tire2", &s_d.tire[2] }, { "tire3", &s_d.tire[3] },
    { "soll0", &s_d.tire_soll[0] }, { "soll1", &s_d.tire_soll[1] }, { "soll2", &s_d.tire_soll[2] }, { "soll3", &s_d.tire_soll[3] },
    { "tt0", &s_d.tire_t[0] }, { "tt1", &s_d.tire_t[1] }, { "tt2", &s_d.tire_t[2] }, { "tt3", &s_d.tire_t[3] },
  };
  for (const auto &t : T)
    if (!strcmp(t.n, name)) {
      *t.p = { std::isnan(v) ? 0 : v, !std::isnan(v) };
      return 1;
    }
  return 0;
}

// Zustand setzen und alles an die Oberflaeche geben (wie ein Abruf von /api/data)
API void d4_push(int awake, int charging, int dc, float vbat, int doors, int lights, int sod) {
  s_d.awake = awake;
  s_d.responding = true;
  s_d.charging = charging;
  s_d.dc = dc;
  s_d.sta = s_d.mqtt = true;
  s_d.vbat = vbat;
  s_d.lang = ui_lang();
  s_d.kcan = 1;
  s_d.doors = doors;
  s_d.lights = lights;
  s_d.sod = sod;
  ui4_set_waiting(false);
  ui4_set_data(&s_d);
}

// Zeit weiterlaufen lassen. Rueckgabe 1 = Bild hat sich geaendert
API int d4_tick(int ms) {
  static int slow = 0;
  s_dirty = false;
  lv_tick_inc(ms);
  lv_timer_handler();
  if ((slow += ms) >= 1000) {
    slow = 0;
    ui4_refresh_settings();
  }
  return s_dirty;
}

// Zeichnen anhalten, waehrend der Verlauf der letzten 3 Minuten vorausberechnet wird
API void d4_draw(int on) {
  lv_timer_t *t = _lv_disp_get_refr_timer(s_disp);
  if (on) lv_timer_resume(t);
  else lv_timer_pause(t);
}

API uint8_t *d4_fb() { return s_fb; }
API void d4_touch(int x, int y, int down) {
  s_tx = LV_CLAMP(0, x, W - 1);
  s_ty = LV_CLAMP(0, y, H - 1);
  s_down = down;
}
API int d4_bright() { return s_bright; }
API int d4_flipped() { return s_flipped; }
API void d4_boot(int is_long) {              // BOOT-Taste wie in handleButton()
  if (is_long) ui4_toggle_night();
  else ui4_next_page();
}

API void d4_page(int page) {                 // Seite zeigen, vorher die Einstellungen schliessen
  if (lv_scr_act() != s_main) ui4_toggle_settings();
  ui4_show_page(page, true);
}
