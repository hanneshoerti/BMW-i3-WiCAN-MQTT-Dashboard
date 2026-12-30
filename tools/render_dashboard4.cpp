/*
 * Rendert die Ansichten des 4-Zoll-Displays am PC mit echtem LVGL 8.4 (480 x 480).
 * Aufruf ueber tools/render_dashboard4.sh, Ergebnis: docs/display4_*.png
 */
#include "lvgl.h"
#include "../dashboard/BMW_i3_Dashboard_4Zoll/ui4.h"
#include "../dashboard/BMW_i3_Dashboard_4Zoll/ring_gauge.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

// --- Platzhalter fuer die WLAN-Schicht ---
static bool g_conn = true;
bool wican_is_connected() { return g_conn; }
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
int wican_scan_channel() { return 0; }
bool wican_via_home() { return false; }
const char *wican_home_ssid() { return "Heimnetz"; }
String wican_target() { return String("192.168.4.1"); }

#define W 480
#define H 480
static uint16_t fb[W * H];
static lv_color_t buf[W * 60];
static long g_px = 0;

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = (c++)->full;
  g_px += lv_area_get_size(a);
  lv_disp_flush_ready(d);
}

static std::string g_out;
static void run(int ms) {
  for (int i = 0; i < ms / 10; i++) {
    lv_tick_inc(10);
    lv_timer_handler();
  }
}
static void shot(const char *name) {
  run(1600);
  FILE *f = fopen((g_out + "/" + name + ".raw").c_str(), "wb");   // ohne Neuzeichnen: zeigt auch Fehler bei Teil-Updates
  fwrite(fb, 2, W * H, f);
  fclose(f);
}

static i3_value_t V(float v) { return { v, true }; }
static const i3_value_t NA = { 0, false };
static void on_set(const ui4_settings_t *, bool) {}

int main(int argc, char **argv) {
  g_out = argc > 1 ? argv[1] : ".";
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

  ui4_settings_t st = {};
  st.bright_day = 100;
  st.bright_night = 35;
  st.auto_night = true;
  strcpy(st.board, "V3");
  st.soft_dim = true;
  ui4_create(&st, on_set);
  shot("waiting");
  ui4_set_link(true);

  // Standheizung, Auto steht (Werte aus dem Mitschnitt vom 06.12.2026)
  i3_data_t d = {};
  d.soc = V(98.7f); d.soc_hv = V(81.2f); d.soc_max = V(84.7f); d.soc_min = V(11.0f);
  d.volt = V(389.9f); d.curr = V(-3.77f); d.power = V(-1.47f);
  d.t_min = V(-5.0f); d.t_max = V(-3.0f); d.t_avg = V(-3.7f);
  d.c_min = V(4.059f); d.c_max = V(4.063f); d.c_avg = V(4.061f);
  d.cap = V(86.67f); d.cap_min = V(86.02f); d.cap_max = V(87.76f);
  d.soh = V(86); d.range = V(161); d.out_t = V(-6.0f);
  d.vbat = 14.1f; d.awake = true; d.responding = true; d.sta = true; d.mqtt = true; d.nom_ah = 94;
  strcpy(d.fw, "1.11.0");
  d.aux = V(1.4f); d.cons_trip = NA; d.cons_reset = V(15.8f); d.motor_t = V(4); d.cabin_t = V(17);
  d.doors = 0;                             // alles zu
  d.kcan = 1;                              // K-CAN-Modul gekoppelt und erreichbar
  strcpy(d.hm, "14:32");                  // Uhrzeit vom WiCAN, Reserve ohne sod
  d.sod = 14 * 3600 + 32 * 60;             // laufende Uhr rechts oben
  strcpy(d.kfw, "1.12.5");
  ui4_set_waiting(false);
  {                                        // laengste Statusmeldungen neben der Uhr
    i3_data_t q = d;
    q.responding = false;
    q.sod = 23 * 3600 + 58 * 60;
    ui4_set_data(&q);
    shot("not_responding");
    ui4_show_page(PAGE_TRIP, false);
    shot("not_responding_trip");
    ui4_show_page(PAGE_DRIVE, false);
    q.awake = false;
    ui4_set_data(&q);
    shot("asleep");
  }
  ui4_set_data(&d);
  shot("parked");

  // Fahrt (Beispielwerte)
  i3_data_t f = d;
  f.soc = V(63.4f); f.soc_hv = V(56.0f); f.volt = V(352.6f); f.curr = V(-107.8f); f.power = V(-38.0f);
  f.t_min = V(22.0f); f.t_max = V(26.0f); f.t_avg = V(24.3f); f.range = V(118); f.out_t = V(18.5f);
  f.c_min = V(3.672f); f.c_max = V(3.681f); f.vbat = 14.3f;
  f.aux = V(0.6f); f.cons_trip = V(14.2f); f.motor_t = V(48); f.cabin_t = V(21);
  float p[4] = { 2.4f, 2.4f, 2.8f, 2.8f };
  for (int i = 0; i < 4; i++) { f.tire[i] = V(p[i]); f.tire_soll[i] = V(i < 2 ? 2.3f : 2.8f); f.tire_t[i] = V(27 + i); }
  for (int s = 0; s < 800; s++) {          // 3 Minuten Verlauf
    float x = s * 0.25f, kw = 14 + 13 * sinf(x / 9) + 9 * sinf(x / 3.7f + 1) + (fmodf(x, 47) < 6 ? 30 : 0);
    if (fmodf(x, 31) > 25) kw = -18 - 8 * sinf(x);
    f.power = V(-kw); f.curr = V(-kw * 2.84f);
    ui4_set_data(&f);
    run(250);
  }
  g_px = 0;
  f.power = V(31); ui4_set_data(&f); run(250);          // Rekuperation: gruener Punkt
  for (int s = 0; s < 40; s++) { f.power = V(-20 - 10 * sinf(s / 4.0f)); ui4_set_data(&f); run(250); }
  printf("Seite 1, Fahrt: %ld Pixel/s neu gezeichnet (%.1f volle Bilder/s)\n", g_px / 10, g_px / 10.0 / (W * H));
  f.power = V(-38.0f); f.curr = V(-107.8f);
  ui4_set_data(&f);
  shot("drive");
  i3_data_t k = f; k.power = V(-96.0f); k.curr = V(-280); k.volt = V(343);
  ui4_set_data(&k);
  shot("power");
  k.power = V(21.6f); k.curr = V(60.3f); k.volt = V(358);
  ui4_set_data(&k);
  shot("regen");
  {                                        // Hoechstwerte bis zum Anschlag, 3 Ziffern, Kofferraum offen
    i3_data_t q = k;
    q.power = V(50); ui4_set_data(&q); run(500);
    q.power = V(-125); q.soc = V(100); q.range = V(288); q.doors = 0x20;
    ui4_set_data(&q);
    shot("full_scale");
    q = f; q.power = V(0); q.curr = V(0); q.doors = 0x01;
    ui4_set_data(&q);
    shot("door");
    q.doors = 0x3F;
    ui4_set_data(&q);
    shot("door_all");
    q.doors = 0;
    ui4_set_data(&q);
    shot("door_closed");
  }
  ui4_set_data(&f);
  ui4_show_page(PAGE_TRIP, false);
  shot("trip");
  ui4_show_page(PAGE_BATTERY, false);
  shot("battery");
  ui4_show_page(PAGE_TIRES, false);
  shot("tires");
  f.tire[1] = V(1.8f);
  ui4_set_data(&f);
  shot("tires_red");
  f.tire[1] = V(2.4f);
  f.tire[2] = V(2.5f);
  ui4_set_data(&f);
  shot("tires_low");
  ui4_set_data(&d);
  shot("tires_none");
  ui4_show_page(PAGE_BATTERY, false);
  shot("battery_cold");

  i3_data_t c = d;
  c.soc = V(54.2f); c.soc_hv = V(49.1f); c.volt = V(371.4f); c.curr = V(19.4f); c.power = V(7.2f);
  c.t_min = V(14.0f); c.t_max = V(16.0f); c.t_avg = V(15.1f); c.range = V(98); c.out_t = V(9.5f);
  c.charging = true; c.ac_volt = V(230); c.ac_curr = V(31.8f); c.ac_power = V(7.31f); c.chg_remain = V(226);
  ui4_show_page(PAGE_DRIVE, false);
  ui4_set_data(&c);
  shot("charging");
  i3_data_t g = c;                                     // DC an der Saeule
  g.dc = true; g.soc = V(86.0f); g.soc_hv = V(73.9f); g.volt = V(393.3f); g.curr = V(53.2f); g.power = V(20.9f); g.ac_power = V(20.9f);
  g.ac_volt = V(0); g.ac_curr = V(0); g.t_avg = V(2.0f); g.range = V(192); g.out_t = V(-1.0f); g.chg_remain = V(60);
  ui4_set_data(&g);
  shot("charging_dc");
  ui_set_lang(1);
  ui4_refresh_lang();
  ui4_set_data(&g);
  shot("charging_dc_en");
  ui4_set_data(&c);
  ui4_refresh_lang();
  ui4_set_data(&c);
  shot("charging_en");
  c.soc_est = true;
  ui4_set_data(&c);
  shot("charging_est_en");
  f.tire[2] = V(2.8f);
  ui4_set_data(&f);
  shot("drive_en");
  { i3_data_t q = f; q.power = V(0); q.curr = V(0); q.doors = 0x01; ui4_set_data(&q); shot("door_en");
    q.doors = 0x3F; ui4_set_data(&q); shot("door_all_en"); ui4_set_data(&k); shot("regen_en"); ui4_set_data(&f); }
  i3_data_t w = f; w.out_t = V(-18.5f); w.soc = V(100); w.range = V(204);   // breiteste Werte
  w.t_avg = V(-12); w.motor_t = V(-15); w.cabin_t = V(-14); w.vbat = 11.6f; w.cons_reset = V(28.4f);
  ui4_set_data(&w);
  shot("drive_wide_en");
  w.motor_t = V(104); ui4_set_data(&w); shot("drive_hot_en"); w.motor_t = V(-15);
  w.kcan = 0;
  w.motor_t = NA;
  ui4_set_data(&w);
  shot("drive_kcan_off_en");
  ui4_set_waiting(true);
  shot("waiting_en");
  ui4_set_waiting(false);
  ui4_show_update(42);
  shot("update_en");
  ui4_show_update(-1);
  ui4_set_data(&f);
  ui4_show_page(PAGE_TRIP, false);
  shot("trip_en");
  ui4_show_page(PAGE_BATTERY, false);
  shot("battery_en");
  ui4_show_page(PAGE_TIRES, false);
  shot("tires_en");
  { i3_data_t q = f; q.tire[1] = V(1.8f); ui4_set_data(&q); shot("tires_red_en"); ui4_set_data(&f); }
  ui4_toggle_settings();
  shot("settings_en");
  ui4_toggle_settings();
  ui_set_lang(0);
  ui4_refresh_lang();
  ui4_toggle_settings();
  shot("settings");
  lv_obj_scroll_to_y(lv_scr_act(), 2000, LV_ANIM_OFF);
  shot("settings2");
  lv_mem_monitor_t m;
  lv_mem_monitor(&m);
  printf("LVGL-Speicher (64 Bit): %d Byte belegt, max %d\n", (int)(m.total_size - m.free_size), (int)m.max_used);
  return 0;
}
