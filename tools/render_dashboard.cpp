/*
 * Rendert die Display-Ansichten am PC mit echtem LVGL 8.4 (368 x 448) und
 * schreibt sie als Rohbilder (RGB565). tools/render_dashboard.sh baut das
 * Programm und wandelt die Bilder in PNG um (docs/display_*.png).
 */
#include "lvgl.h"
#include "../dashboard/BMW_i3_Dashboard/dashboard_ui.h"
#include "../dashboard/BMW_i3_Dashboard/settings_ui.h"
#include "../dashboard/BMW_i3_Dashboard/ui_lang.h"
#include <cstdio>
#include <cstring>
#include <string>

// --- Platzhalter fuer die WLAN-Schicht (die UI ruft nur diese Funktionen) ---
static bool g_connected = true;
bool wican_is_connected() { return g_connected; }
int wican_rssi() { return -48; }
String wican_ip() { return String("192.168.4.2"); }
void wican_reconnect() {}
void wican_set_api_pin(const char *) {}
bool wican_pin_rejected() { return false; }
int wican_wifi_status() { return 3; }
int wican_scan_count() { return 9; }
int wican_fail_reason() { return 0; }
bool wican_associated() { return false; }
int wican_scan_auth() { return 3; }
int wican_scan_rssi() { return -61; }
int wican_scan_channel() { return 1; }
bool wican_via_home() { return false; }
const char *wican_home_ssid() { return "Heimnetz"; }
String wican_target() { return String("192.168.4.1"); }

#define W 368
#define H 448
static uint16_t fb[W * H];
static lv_color_t buf[W * 60];

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = (c++)->full;
  lv_disp_flush_ready(d);
}

static void render(const char *file) {
  for (int i = 0; i < 60; i++) {
    lv_tick_inc(20);
    lv_timer_handler();
  }
  lv_obj_invalidate(lv_scr_act());
  lv_refr_now(NULL);
  FILE *f = fopen(file, "wb");
  fwrite(fb, 2, W * H, f);
  fclose(f);
  printf("%s\n", file);
}

static i3_value_t V(float v) { return { v, true }; }

int main(int argc, char **argv) {
  std::string out = argc > 1 ? argv[1] : ".";
  lv_init();
  static lv_disp_draw_buf_t db;
  lv_disp_draw_buf_init(&db, buf, NULL, W * 60);
  static lv_disp_drv_t dd;
  lv_disp_drv_init(&dd);
  dd.hor_res = W;
  dd.ver_res = H;
  dd.flush_cb = flush;
  dd.draw_buf = &db;
  lv_disp_drv_register(&dd);

  lv_obj_t *scr = lv_scr_act();
  dashboard_ui_create(scr);
  settings_ui_create(scr, 200, 120, "");
  dashboard_set_link_status(true);

  // 1) Standheizung, Auto steht (Werte aus dem Mitschnitt, 06.12.2026 15:06)
  i3_data_t d = {};
  d.soc = V(98.7f); d.soc_hv = V(81.2f); d.soc_max = V(84.7f); d.soc_min = V(11.0f);
  d.volt = V(389.9f); d.curr = V(-3.77f); d.power = V(-1.47f);
  d.t_min = V(-5.0f); d.t_max = V(-3.0f); d.t_avg = V(-3.7f);
  d.c_min = V(4.059f); d.c_max = V(4.063f); d.c_avg = V(4.061f);
  d.cap = V(86.67f); d.cap_min = V(86.02f); d.cap_max = V(87.76f);
  d.soh = V(86); d.range = V(102); d.out_t = V(-6.0f);
  d.vbat = 14.1f; d.awake = true; d.responding = true; d.sta = true; d.mqtt = true;
  strcpy(d.fw, "1.0.0");
  dashboard_set_waiting(false);
  dashboard_set_data(&d);
  settings_ui_set_data(&d);
  render((out + "/display_parked.raw").c_str());

  // 2) Fahrt: 38 kW Entnahme
  i3_data_t f = d;
  f.soc = V(63.4f); f.soc_hv = V(56.0f); f.volt = V(352.6f); f.curr = V(-107.8f); f.power = V(-38.0f);
  f.t_min = V(22.0f); f.t_max = V(26.0f); f.t_avg = V(24.3f); f.range = V(87); f.out_t = V(18.5f);
  f.c_min = V(3.672f); f.c_max = V(3.681f); f.vbat = 14.3f; f.sta = false; f.mqtt = false;
  dashboard_set_data(&f);
  render((out + "/display_drive.raw").c_str());

  // 3) AC-Laden mit 7,2 kW
  i3_data_t c = d;
  c.soc = V(54.2f); c.soc_hv = V(49.1f); c.volt = V(371.4f); c.curr = V(19.4f); c.power = V(7.2f);
  c.t_min = V(14.0f); c.t_max = V(16.0f); c.t_avg = V(15.1f); c.range = V(118); c.out_t = V(9.5f);
  c.c_min = V(3.861f); c.c_max = V(3.866f); c.charging = true;
  c.ac_volt = V(230); c.ac_curr = V(31.8f); c.ac_power = V(7.31f); c.chg_remain = V(226);
  dashboard_set_data(&c);
  render((out + "/display_charging.raw").c_str());

  // 4) Detailseite
  dashboard_set_data(&d);
  settings_ui_set_data(&d);
  settings_ui_set_esp_battery(92, 4.11f, false);
  settings_ui_set_vbus_state(true, -1);
  settings_ui_toggle();
  render((out + "/display_details.raw").c_str());

  // 5) dasselbe auf Englisch (Einstellung "Sprache / Language" im WiCAN)
  ui_set_lang(1);
  dashboard_refresh_lang();
  settings_ui_refresh_lang();
  settings_ui_set_data(&d);
  render((out + "/display_details_en.raw").c_str());
  settings_ui_toggle();
  dashboard_set_data(&f);
  render((out + "/display_drive_en.raw").c_str());
  dashboard_set_data(&c);
  render((out + "/display_charging_en.raw").c_str());
  dashboard_set_data(&d);
  render((out + "/display_parked_en.raw").c_str());
  return 0;
}
