/*
 * ui4.cpp - Hauptansicht fuer das 4-Zoll-Display (480 x 480)
 * ------------------------------------------------------------------------
 *   Kopfzeile (fest):  Zahnrad  Tag/Nacht  WLAN  K-CAN-Modul   Status / Seitentitel  Uhrzeit (rechts)
 *   Seite 1  Fahren    Leistungsskala, Ladezustand, Reichweite; oben links Akku- und Motortemperatur,
 *                      oben rechts Aussen- und Innentemperatur; unten links 12-V-Bordnetz,
 *                      unten rechts Durchschnittsverbrauch seit Reset
 *                      (beim Laden: Ladezustand in der Skala, Restzeit, Ladeleistung)
 *   Seite 2  Fahrt     Leistung der letzten 3 Minuten, Verbrauch, Nebenverbraucher
 *   Seite 3  Akku      SOH, Kapazitaet, Temperatur, Zellen
 *   Seite 4  Reifen    Druck, Solldruck, Temperatur
 *   Wischen nach links/rechts wechselt die Seite.
 * ------------------------------------------------------------------------
 */
#include "ui4.h"
#include "ring_gauge.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define W 480
#define H 480
#define HEAD_H 46
#define TILE_H 408           // Seitenbereich unter der Kopfzeile, darunter die Seitenpunkte
#define MID_VAL_Y 66         // Seite 1: Motor / Innenraum unter Akku / Aussen
#define MID_LBL_Y 99
#define LOW_LBL_Y 232        // Seite 1: 12-V-Bordnetz / Verbrauch seit Reset
#define LOW_VAL_Y 254

static lv_obj_t *s_screen, *s_tiles, *s_tile[PAGE_COUNT], *s_dot[PAGE_COUNT];
static lv_obj_t *s_title, *s_clock, *s_wifi, *s_kcan, *s_night_ico;
static int s_page = PAGE_DRIVE;

static ui4_settings_t s_set;
static ui4_settings_cb_t s_on_set;

static i3_data_t s_d;
static bool s_have = false, s_waiting = true, s_link = false;
// Uhr: laeuft auf dem Display weiter, mit jedem Abruf vom WiCAN neu gestellt
static long s_sod = -1;
static uint32_t s_sod_at = 0;
#define CLOCK_MAX_AGE_MS (12UL * 3600UL * 1000UL)
static bool s_chg_view = false, s_tire_warn = false;
static void auto_night(int lgt);

// ---------------------------------------------------------------------
// Bausteine
// ---------------------------------------------------------------------
lv_obj_t *ui4_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  return l;
}

void ui4_set_text(lv_obj_t *l, const char *t) {
  if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

static void set_color(lv_obj_t *l, uint32_t c) {
  lv_color_t n = lv_color_hex(c);
  if (lv_obj_get_style_text_color(l, 0).full != n.full) lv_obj_set_style_text_color(l, n, 0);
}

static void set_bg(lv_obj_t *o, uint32_t c, lv_part_t part = LV_PART_MAIN) {
  lv_color_t n = lv_color_hex(c);
  if (lv_obj_get_style_bg_color(o, part).full != n.full) lv_obj_set_style_bg_color(o, n, part);
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static lv_obj_t *rect(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius) {
  lv_obj_t *o = box(parent, x, y, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, radius, 0);
  return o;
}

static lv_obj_t *bar(lv_obj_t *parent, int x, int y, int w, int h, int max) {
  lv_obj_t *b = lv_bar_create(parent);
  lv_obj_remove_style_all(b);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_bar_set_range(b, 0, max);
  lv_obj_set_style_bg_color(b, lv_color_hex(C4_TRACK), 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(b, h / 2, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(C4_GREEN), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(b, h / 2, LV_PART_INDICATOR);
  lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE);
  return b;
}

// ZAHL Einheit auf gemeinsamer Grundlinie. align: wie die Gruppe in ihrem Bereich sitzt
struct Val {
  lv_obj_t *num, *unit;
};

static Val value(lv_obj_t *parent, int x, int y, int w, lv_flex_align_t align, const lv_font_t *nf, const char *unit,
                 const lv_font_t *uf) {
  lv_obj_t *r = box(parent, x, y, w, lv_font_get_line_height(nf) + 4);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, align, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  lv_obj_set_style_pad_column(r, 5, 0);
  Val v;
  v.num = ui4_label(r, "--", nf, C4_VALUE);
  v.unit = ui4_label(r, unit, uf, C4_MUTED);
  lv_obj_set_style_translate_y(v.unit, uf->base_line - nf->base_line, 0);
  return v;
}

static void fmt(lv_obj_t *l, const i3_value_t &v, const char *f) {
  char b[16];
  if (v.valid) {
    snprintf(b, sizeof(b), f, v.v);
    if (!strcmp(b, "-0")) strcpy(b, "0");
    if (!strcmp(b, "-0.0")) strcpy(b, "0.0");
  } else strcpy(b, "--");
  ui4_set_text(l, b);
}

// Rasterfeld auf Seite 2 und 3: 3 Spalten, Beschriftung oben, Wert darunter
static Val cell(lv_obj_t *parent, int col, int row, const char *de, const char *en, const char *unit) {
  int x = 16 + col * 154, y = 232 + row * 88;
  lv_obj_t *l = ui_tr_label(parent, de, en, &f4_text_18, C4_MUTED);
  lv_obj_set_pos(l, x, y);
  return value(parent, x, y + 25, 146, LV_FLEX_ALIGN_START, &f4_num_36, unit, &f4_text_18);
}

static uint32_t temp_color(const i3_data_t &d) {
  if (!d.t_avg.valid) return C4_MUTED;
  float hi = d.t_max.valid ? d.t_max.v : d.t_avg.v, lo = d.t_min.valid ? d.t_min.v : d.t_avg.v;
  return hi >= BATT_TEMP_RED_C ? C4_RED : (hi >= BATT_TEMP_AMBER_C || lo < BATT_TEMP_COLD_C) ? C4_AMBER : C4_GREEN;
}

static uint32_t soc_color(float p) { return p <= 15 ? C4_RED : p <= 30 ? C4_AMBER : C4_GREEN; }

// ---------------------------------------------------------------------
// Seite 1: Fahren / Laden
// ---------------------------------------------------------------------
static lv_obj_t *d_mode, *d_big, *d_unit, *d_elec, *d_rest;
static lv_obj_t *d_batt_ico, *d_batt, *d_out_ico, *d_out, *d_motor, *d_cabin, *d_vbat, *d_cons;
static Val d_left, d_right;
static lv_obj_t *d_left_lbl, *d_bar;

static uint32_t color_power(int tick) {
  if (tick < RING_POWER_ZERO) return C4_GREEN;
  if (tick <= RING_POWER_ZERO + 21) return C4_BLUE;      // bis 50 kW
  if (tick <= RING_POWER_ZERO + 28) return C4_AMBER;     // bis 75 kW
  return C4_RED;
}
static uint32_t color_soc(int) { return s_d.soc.valid ? soc_color(s_d.soc.v) : C4_GREEN; }

static const char *const SCALE_POWER[RING_LABELS] = { "50", "25", "10", "0", "10", "25", "50", "75", "125" };
static const char *const SCALE_SOC[RING_LABELS] = { "0", "", "25", "", "50", "", "75", "", "100" };

static void set_charge_view(bool chg) {
  s_chg_view = chg;
  if (chg) ring_set_scale(SCALE_SOC, 0, color_soc);
  else ring_set_scale(SCALE_POWER, RING_POWER_ZERO, color_power);
  ring_set_pulse(chg);
  ui4_set_text(d_unit, chg ? "%" : "kW");
  ui4_set_text(d_left.unit, chg ? "kW" : "%");
  if (chg) {
    lv_obj_add_flag(d_bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(d_rest, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_clear_flag(d_bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(d_rest, LV_OBJ_FLAG_HIDDEN);
  }
}

static void build_drive(lv_obj_t *p) {
  ring_create(p, 240, 180, 178);                         // Mitte der Skala

  d_mode = ui4_label(p, "", &f4_text_24, C4_MUTED);
  lv_obj_align(d_mode, LV_ALIGN_TOP_MID, 0, 96);
  d_big = ui4_label(p, "--", &f4_num_104, C4_VALUE);
  lv_obj_align(d_big, LV_ALIGN_TOP_MID, 0, 138);
  d_unit = ui4_label(p, "kW", &f4_text_24, C4_MUTED);
  lv_obj_align(d_unit, LV_ALIGN_TOP_MID, 0, 222);
  d_elec = ui4_label(p, "", &f4_text_24, C4_VALUE);
  lv_obj_align(d_elec, LV_ALIGN_TOP_MID, 0, 272);

  // Ecken neben der Skala: Akkutemperatur links, Aussentemperatur rechts
  d_batt_ico = ui4_label(p, ICO_THERMO, &f4_text_24, C4_MUTED);
  lv_obj_set_pos(d_batt_ico, 16, 10);
  d_batt = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_set_pos(d_batt, 36, 9);
  lv_obj_set_pos(ui_tr_label(p, "Akku", "Battery", &f4_text_18, C4_MUTED), 16, 42);

  d_out = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_align(d_out, LV_ALIGN_TOP_RIGHT, -16, 9);
  lv_obj_align(ui_tr_label(p, "Außen", "Outside", &f4_text_18, C4_MUTED), LV_ALIGN_TOP_RIGHT, -16, 42);
  d_out_ico = ui4_label(p, ICO_SNOW, &f4_text_24, C4_BLUE);
  lv_obj_add_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);

  // Darunter wie oben (Wert, Beschriftung darunter): Motor links, Innenraum rechts
  d_motor = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_set_pos(d_motor, 16, MID_VAL_Y);
  lv_obj_set_pos(ui_tr_label(p, "Motor", "Motor", &f4_text_18, C4_MUTED), 16, MID_LBL_Y);
  d_cabin = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_align(d_cabin, LV_ALIGN_TOP_RIGHT, -16, MID_VAL_Y);
  lv_obj_align(ui_tr_label(p, "Innen", "Cabin", &f4_text_18, C4_MUTED), LV_ALIGN_TOP_RIGHT, -16, MID_LBL_Y);

  // Untere Ecken neben den Enden der Skala (Beschriftung oben, Wert darunter):
  // 12-V-Bordnetz links, Durchschnittsverbrauch seit Reset (Bordcomputer) rechts
  lv_obj_set_pos(ui_tr_label(p, "12 V", "12 V", &f4_text_18, C4_MUTED), 16, LOW_LBL_Y);
  d_vbat = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_set_pos(d_vbat, 16, LOW_VAL_Y);
  lv_obj_align(ui_tr_label(p, "Ø kWh", "Avg kWh", &f4_text_18, C4_MUTED), LV_ALIGN_TOP_RIGHT, -16, LOW_LBL_Y);
  d_cons = ui4_label(p, "--", &f4_num_36, C4_VALUE);
  lv_obj_align(d_cons, LV_ALIGN_TOP_RIGHT, -16, LOW_VAL_Y);

  // Unten: Ladezustand (beim Laden: Ladeleistung) und Reichweite
  d_left_lbl = ui4_label(p, "", &f4_text_18, C4_MUTED);
  lv_obj_set_pos(d_left_lbl, 16, 306);
  d_left = value(p, 16, 328, 220, LV_FLEX_ALIGN_START, &f4_num_60, "%", &f4_text_24);
  lv_obj_align(ui_tr_label(p, "Reichweite", "Range", &f4_text_18, C4_MUTED), LV_ALIGN_TOP_RIGHT, -16, 306);
  d_right = value(p, 244, 328, 220, LV_FLEX_ALIGN_END, &f4_num_60, "km", &f4_text_24);
  d_bar = bar(p, 16, 386, 448, 12, 1000);
  d_rest = ui4_label(p, "", &f4_text_24, C4_VALUE);
  lv_obj_align(d_rest, LV_ALIGN_TOP_MID, 0, 380);
  set_charge_view(false);
}

static void update_drive() {
  const i3_data_t &d = s_d;
  if (d.charging != s_chg_view) {
    set_charge_view(d.charging);
  }
  char b[48];
  fmt(d_batt, d.t_avg, "%.0f°");
  set_color(d_batt_ico, temp_color(d));
  fmt(d_out, d.out_t, "%.1f°");                          // Kombi liefert 0,5-Grad-Schritte
  bool frost = d.out_t.valid && d.out_t.v <= 3.0f;       // wie der Glaettehinweis im Tacho
  if (frost) {
    lv_obj_clear_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align_to(d_out_ico, d_out, LV_ALIGN_OUT_LEFT_MID, -6, 0);
  } else lv_obj_add_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);
  fmt(d_right.num, d.range, "%.0f");
  i3_value_t mt = { roundf(d.motor_t.v), d.motor_t.valid }, ct = { roundf(d.cabin_t.v), d.cabin_t.valid };
  fmt(d_motor, mt, "%.0f°");
  fmt(d_cabin, ct, "%.0f°");
  i3_value_t vb = { d.vbat, d.vbat > 1.0f };            // 0 = noch kein Wert vom WiCAN
  fmt(d_vbat, vb, "%.1f");
  set_color(d_vbat, vb.valid && vb.v < 11.8f ? C4_AMBER : C4_VALUE);
  fmt(d_cons, d.cons_reset, "%.1f");

  if (d.charging) {
    ui4_set_text(d_mode, ui_t(ICO_BOLT " Lädt", ICO_BOLT " Charging"));
    fmt(d_big, d.soc, "%.1f");
    ui4_set_text(d_unit, d.soc_est ? ui_t("% geschätzt", "% estimated") : "%");
    ring_set_target(d.soc.valid ? d.soc.v * (RING_TICKS - 1) / 100.0f : 0);
    if (d.ac_volt.valid && d.ac_curr.valid && d.ac_curr.v > 0.5f)
      snprintf(b, sizeof(b), "%.0f V · %.1f A", d.ac_volt.v, d.ac_curr.v);
    else if (d.volt.valid && d.curr.valid) snprintf(b, sizeof(b), "%.0f V · %.1f A", d.volt.v, d.curr.v);
    else b[0] = 0;
    ui4_set_text(d_elec, b);
    ui4_set_text(d_left_lbl, ui_t("Ladeleistung", "Charging power"));
    i3_value_t p = d.power;
    if (p.valid && p.v < 0) p.v = 0;
    fmt(d_left.num, p, "%.1f");
    if (d.chg_remain.valid && d.chg_remain.v > 0) {
      int m = (int)d.chg_remain.v;
      snprintf(b, sizeof(b), ui_t("noch %d:%02d h", "%d:%02d h left"), m / 60, m % 60);
    } else b[0] = 0;
    ui4_set_text(d_rest, b);
    return;
  }

  // Leistung: im Datensatz negativ = Entnahme. Richtung zeigen Skala und Wort, die Zahl ist der Betrag.
  if (d.power.valid) {
    float kw = d.power.v, m = fabsf(kw);
    snprintf(b, sizeof(b), m >= 9.95f ? "%.0f" : "%.1f", m);
    ui4_set_text(d_big, b);
    ring_set_target(ring_power_to_tick(-kw));
    ui4_set_text(d_mode, !d.awake ? "" : m < 0.05f ? ui_t("Bereit", "Ready")
                         : kw > 0 ? ui_t("Rekuperation", "Regen") : ui_t("Verbrauch", "Power"));
  } else {
    ui4_set_text(d_big, "--");
    ui4_set_text(d_mode, "");
    ring_set_target(RING_POWER_ZERO);
  }
  if (d.volt.valid && d.curr.valid) snprintf(b, sizeof(b), "%.0f V · %.0f A", d.volt.v, fabsf(d.curr.v));
  else b[0] = 0;
  ui4_set_text(d_elec, b);

  ui4_set_text(d_left_lbl, d.soc_est ? ui_t("Ladezustand (geschätzt)", "Charge (estimated)") : ui_t("Ladezustand", "Charge"));
  fmt(d_left.num, d.soc, "%.1f");
  if (d.soc.valid) {
    lv_bar_set_value(d_bar, (int)(d.soc.v * 10), LV_ANIM_OFF);
    set_bg(d_bar, soc_color(d.soc.v), LV_PART_INDICATOR);
  }
}

// ---------------------------------------------------------------------
// Seite 2: Fahrt
// ---------------------------------------------------------------------
#define GRAPH_N  149
#define GRAPH_MS 1208        // 149 Balken = 3 Minuten
#define GRAPH_W  447
#define GRAPH_H  160
static lv_obj_t *t_graph, *t_up;
static float s_hist[GRAPH_N];            // + = Verbrauch, - = Rekuperation/Laden
static int s_hist_pos = 0;
static float s_acc = 0;
static int s_acc_n = 0;
static Val t_trip, t_reset, t_aux, t_motor, t_cabin, t_vbat;

static void graph_scale(float *up, float *down) {
  float mu = 0, md = 0;
  for (float v : s_hist) {
    if (v > mu) mu = v;
    if (-v > md) md = -v;
  }
  *up = mu <= 10 ? 10 : mu <= 25 ? 25 : mu <= 50 ? 50 : mu <= 75 ? 75 : 125;
  *down = md <= 5 ? *up / 4 : md <= 10 ? 10 : md <= 25 ? 25 : 50;
}

static void graph_draw(lv_event_t *e) {
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
  lv_area_t o;
  lv_obj_get_coords(t_graph, &o);
  float up, down;
  graph_scale(&up, &down);
  const int zero = (int)(GRAPH_H * up / (up + down));
  lv_draw_rect_dsc_t r;
  lv_draw_rect_dsc_init(&r);
  for (int i = 0; i < GRAPH_N; i++) {
    float v = s_hist[(s_hist_pos + i) % GRAPH_N];        // aeltester Wert links
    int h = (int)lroundf(fabsf(v) * GRAPH_H / (up + down));
    if (h < 1) continue;
    lv_area_t a;
    a.x1 = o.x1 + i * 3;
    a.x2 = a.x1 + 1;
    if (v > 0) { a.y2 = o.y1 + zero - 1; a.y1 = a.y2 - h + 1; }
    else { a.y1 = o.y1 + zero + 1; a.y2 = a.y1 + h - 1; }
    r.bg_color = lv_color_hex(v > 0 ? C4_BLUE : C4_GREEN);
    lv_draw_rect(ctx, &r, &a);
  }
  lv_area_t z = { o.x1, (lv_coord_t)(o.y1 + zero), o.x2, (lv_coord_t)(o.y1 + zero) };
  r.bg_color = lv_color_hex(C4_MUTED);
  lv_draw_rect(ctx, &r, &z);
}

static void graph_labels() {
  float up, down;
  graph_scale(&up, &down);
  char b[24];
  snprintf(b, sizeof(b), "%.0f kW", up);
  ui4_set_text(t_up, b);
}

static void graph_timer(lv_timer_t *t) {
  (void)t;
  float last = s_hist[(s_hist_pos + GRAPH_N - 1) % GRAPH_N];
  s_hist[s_hist_pos] = s_acc_n ? s_acc / s_acc_n : s_waiting ? 0 : last;   // kurze Funkluecke: Wert halten
  s_hist_pos = (s_hist_pos + 1) % GRAPH_N;
  s_acc = 0;
  s_acc_n = 0;
  if (s_page == PAGE_TRIP) {
    graph_labels();
    lv_obj_invalidate(t_graph);
  }
}

static void build_trip(lv_obj_t *p) {
  lv_obj_set_pos(ui_tr_label(p, "Leistung, letzte 3 Minuten", "Power, last 3 minutes", &f4_text_18, C4_MUTED), 16, 10);
  t_up = ui4_label(p, "10 kW", &f4_text_18, C4_MUTED);
  lv_obj_align(t_up, LV_ALIGN_TOP_RIGHT, -16, 10);
  t_graph = box(p, 16, 40, GRAPH_W, GRAPH_H);
  lv_obj_add_event_cb(t_graph, graph_draw, LV_EVENT_DRAW_MAIN, NULL);
  lv_timer_create(graph_timer, GRAPH_MS, NULL);

  t_trip = cell(p, 0, 0, "Ø diese Fahrt", "Avg. this trip", "kWh/100");
  t_reset = cell(p, 1, 0, "Ø seit Reset", "Avg. since reset", "kWh/100");
  t_aux = cell(p, 2, 0, "Nebenverbrauch", "Auxiliaries", "kW");
  t_motor = cell(p, 0, 1, "Motor", "Motor", "°C");
  t_cabin = cell(p, 1, 1, "Innenraum", "Cabin", "°C");
  t_vbat = cell(p, 2, 1, "12-V-Bordnetz", "12 V system", "V");
}

static void update_trip() {
  const i3_data_t &d = s_d;
  if (d.power.valid) {
    s_acc += -d.power.v;
    s_acc_n++;
  }
  fmt(t_trip.num, d.cons_trip, "%.1f");
  fmt(t_reset.num, d.cons_reset, "%.1f");
  fmt(t_aux.num, d.aux, "%.1f");
  fmt(t_motor.num, d.motor_t, "%.0f");
  fmt(t_cabin.num, d.cabin_t, "%.0f");
  i3_value_t vb = { d.vbat, d.vbat > 1 };
  fmt(t_vbat.num, vb, "%.1f");
}

// ---------------------------------------------------------------------
// Seite 3: Akku
// ---------------------------------------------------------------------
#define TEMP_LO (-20)
#define TEMP_HI 50
static Val b_soh, b_cap, b_cmin, b_cmax, b_diff, b_schv, b_volt, b_amp;
static lv_obj_t *b_soh_bar, *b_cap_bar, *b_cap_pct, *b_temp, *b_band;

static int temp_x(float t) {
  t = t < TEMP_LO ? TEMP_LO : t > TEMP_HI ? TEMP_HI : t;
  return (int)lroundf((t - TEMP_LO) * 448 / (TEMP_HI - TEMP_LO));
}

static void build_battery(lv_obj_t *p) {
  lv_obj_set_pos(ui_tr_label(p, "Gesundheit (SOH)", "Health (SOH)", &f4_text_18, C4_MUTED), 16, 10);
  b_soh = value(p, 16, 34, 208, LV_FLEX_ALIGN_START, &f4_num_60, "%", &f4_text_24);
  b_soh_bar = bar(p, 16, 92, 208, 10, 100);
  lv_obj_set_pos(ui_tr_label(p, "Kapazität", "Capacity", &f4_text_18, C4_MUTED), 256, 10);
  b_cap = value(p, 256, 34, 208, LV_FLEX_ALIGN_START, &f4_num_60, "Ah", &f4_text_24);
  b_cap_bar = bar(p, 256, 92, 208, 10, 1000);
  b_cap_pct = ui4_label(p, "", &f4_text_18, C4_MUTED);
  lv_obj_align(b_cap_pct, LV_ALIGN_TOP_RIGHT, -16, 10);

  // Temperaturband: kaelteste bis waermste Stelle im Akku
  lv_obj_set_pos(ui_tr_label(p, "Temperatur", "Temperature", &f4_text_18, C4_MUTED), 16, 128);
  b_temp = ui4_label(p, "--", &f4_text_24, C4_VALUE);
  lv_obj_align(b_temp, LV_ALIGN_TOP_RIGHT, -16, 122);
  rect(p, 16, 160, 448, 10, C4_TRACK, 5);
  b_band = rect(p, 16, 157, 16, 16, C4_MUTED, 8);
  lv_obj_add_flag(b_band, LV_OBJ_FLAG_HIDDEN);
  for (int t : { -20, 0, 35, 50 }) {
    char b[8];
    snprintf(b, sizeof(b), "%d°", t);
    lv_obj_t *l = ui4_label(p, b, &f4_text_18, C4_MUTED);
    if (t == -20) lv_obj_set_pos(l, 16, 178);
    else if (t == 50) lv_obj_align(l, LV_ALIGN_TOP_RIGHT, -16, 178);
    else lv_obj_align(l, LV_ALIGN_TOP_MID, 16 + temp_x(t) - 240, 178);
  }

  b_cmin = cell(p, 0, 0, "Zelle min", "Cell min", "V");
  b_cmax = cell(p, 1, 0, "Zelle max", "Cell max", "V");
  b_diff = cell(p, 2, 0, "Differenz", "Difference", "mV");
  b_schv = cell(p, 0, 1, "SOC brutto", "SOC gross", "%");
  b_volt = cell(p, 1, 1, "Spannung", "Voltage", "V");
  b_amp = cell(p, 2, 1, "Strom", "Current", "A");
}

static void update_battery() {
  const i3_data_t &d = s_d;
  char b[40];
  fmt(b_soh.num, d.soh, "%.0f");
  if (d.soh.valid) {
    lv_bar_set_value(b_soh_bar, (int)d.soh.v, LV_ANIM_OFF);
    set_bg(b_soh_bar, d.soh.v < 70 ? C4_RED : d.soh.v < 80 ? C4_AMBER : C4_GREEN, LV_PART_INDICATOR);
  }
  fmt(b_cap.num, d.cap, "%.1f");
  if (d.cap.valid) {
    int nom = d.nom_ah > 0 ? d.nom_ah : (d.cap.v > 100 ? 120 : d.cap.v > 65 ? 94 : 60);
    float q = d.cap.v / nom;
    lv_bar_set_value(b_cap_bar, (int)(q * 1000), LV_ANIM_OFF);
    set_bg(b_cap_bar, q < 0.7f ? C4_RED : q < 0.8f ? C4_AMBER : C4_GREEN, LV_PART_INDICATOR);
    snprintf(b, sizeof(b), ui_t("neu %d", "new %d"), nom);
    ui4_set_text(b_cap_pct, b);
  }
  if (d.t_min.valid && d.t_max.valid) {
    if (fabsf(d.t_max.v - d.t_min.v) < 0.05f) snprintf(b, sizeof(b), "%.1f °C", d.t_min.v);
    else snprintf(b, sizeof(b), ui_t("%.1f bis %.1f °C", "%.1f to %.1f °C"), d.t_min.v, d.t_max.v);
    ui4_set_text(b_temp, b);
    int x1 = temp_x(d.t_min.v), x2 = temp_x(d.t_max.v), w = LV_MAX(x2 - x1, 16);
    lv_obj_set_pos(b_band, 16 + LV_MIN(LV_MAX((x1 + x2 - w) / 2, 0), 448 - w), 157);
    lv_obj_set_width(b_band, w);
    set_bg(b_band, temp_color(d));
    lv_obj_clear_flag(b_band, LV_OBJ_FLAG_HIDDEN);
  }
  fmt(b_cmin.num, d.c_min, "%.3f");
  fmt(b_cmax.num, d.c_max, "%.3f");
  i3_value_t df = { (d.c_max.v - d.c_min.v) * 1000.0f, d.c_min.valid && d.c_max.valid };
  fmt(b_diff.num, df, "%.0f");
  fmt(b_schv.num, d.soc_hv, "%.1f");
  fmt(b_volt.num, d.volt, "%.1f");
  fmt(b_amp.num, d.curr, "%.1f");
}

// ---------------------------------------------------------------------
// Seite 4: Reifen
// ---------------------------------------------------------------------
static Val r_val[4];
static lv_obj_t *r_sub[4], *r_wheel[4], *r_sum;

static lv_obj_t *outline(lv_obj_t *p, int x, int y, int w, int h, int r) {
  lv_obj_t *o = box(p, x, y, w, h);
  lv_obj_set_style_border_color(o, lv_color_hex(0x5a595a), 0);
  lv_obj_set_style_border_width(o, 2, 0);
  lv_obj_set_style_radius(o, r, 0);
  return o;
}

static void build_tires(lv_obj_t *p) {
  // Auto von oben, Front oben
  outline(p, 184, 22, 112, 282, 34);
  outline(p, 196, 84, 88, 40, 12);       // Frontscheibe
  outline(p, 196, 248, 88, 26, 10);      // Heckscheibe
  outline(p, 196, 136, 88, 100, 10);     // Dach
  lv_obj_align(ui_tr_label(p, "vorn", "front", &f4_text_18, C4_MUTED), LV_ALIGN_TOP_MID, 0, 46);
  for (int i = 0; i < 4; i++) {
    bool right = i & 1, rear = i > 1;
    int y = rear ? 196 : 40;
    r_wheel[i] = rect(p, right ? 300 : 166, y + 4, 14, 54, C4_TRACK, 5);
    r_val[i] = value(p, right ? 332 : 16, y - 4, 132, right ? LV_FLEX_ALIGN_END : LV_FLEX_ALIGN_START, &f4_num_60, "bar",
                     &f4_text_18);
    r_sub[i] = ui4_label(p, "", &f4_text_18, C4_MUTED);
    lv_obj_set_width(r_sub[i], 140);
    lv_obj_set_style_text_align(r_sub[i], right ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_pos(r_sub[i], right ? 324 : 16, y + 48);
  }
  r_sum = ui4_label(p, "", &f4_text_24, C4_VALUE);
  lv_obj_set_width(r_sum, 448);
  lv_obj_set_style_text_align(r_sum, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(r_sum, LV_LABEL_LONG_WRAP);
  lv_obj_align(r_sum, LV_ALIGN_TOP_MID, 0, 334);
}

static void update_tires() {
  const i3_data_t &d = s_d;
  static const char *const DE[4] = { "vorne links", "vorne rechts", "hinten links", "hinten rechts" };
  static const char *const EN[4] = { "front left", "front right", "rear left", "rear right" };
  int bad = -1, n_ok = 0, n_bad = 0;
  char b[64];
  for (int i = 0; i < 4; i++) {
    fmt(r_val[i].num, d.tire[i], "%.1f");
    uint32_t c = C4_TRACK;
    if (d.tire[i].valid) {
      float low = d.tire_soll[i].valid ? d.tire_soll[i].v - d.tire[i].v : 0;
      c = low >= TIRE_LOW_RED ? C4_RED : low >= TIRE_LOW_AMBER ? C4_AMBER : C4_GREEN;
      if (!d.tire_soll[i].valid) c = C4_MUTED;           // ohne Sollwert keine Bewertung
      else if (c == C4_GREEN) n_ok++;
      else {
        n_bad++;
        bad = i;
      }
    }
    set_bg(r_wheel[i], c);
    int n = 0;
    b[0] = 0;
    if (d.tire_soll[i].valid) n += snprintf(b, sizeof(b), ui_t("Soll %.1f", "Target %.1f"), d.tire_soll[i].v);
    if (d.tire_t[i].valid) snprintf(b + n, sizeof(b) - n, "%s%.0f °C", n ? " · " : "", d.tire_t[i].v);
    ui4_set_text(r_sub[i], b);
  }
  s_tire_warn = n_bad > 0;
  uint32_t col = C4_VALUE;
  if (n_bad == 1) {
    snprintf(b, sizeof(b), ui_t(ICO_WARN " Druck %s zu niedrig", ICO_WARN " Low pressure %s"), ui_t(DE[bad], EN[bad]));
    col = C4_AMBER;
  } else if (n_bad > 1) {
    snprintf(b, sizeof(b), ui_t(ICO_WARN " Druck an %d Reifen zu niedrig", ICO_WARN " Low pressure in %d tires"), n_bad);
    col = C4_AMBER;
  } else if (n_ok == 4) strcpy(b, ui_t("Druck passt", "Pressure OK"));
  else if (!d.tire[0].valid && !d.tire[1].valid && !d.tire[2].valid && !d.tire[3].valid) {
    strcpy(b, ui_t("Werte kommen während der Fahrt", "Values appear while driving"));
    col = C4_MUTED;
  } else b[0] = 0;
  ui4_set_text(r_sum, b);
  set_color(r_sum, col);
}

// ---------------------------------------------------------------------
// Kopfzeile, Seitenwechsel
// ---------------------------------------------------------------------
static void refresh_head();

// Grosse Uhr rechts oben, jede Sekunde. Ohne Uhrzeit vom WiCAN (oder nach 12 h ohne neue) ausgeblendet.
static void clock_timer(lv_timer_t *) {
  bool show = s_sod >= 0 && lv_tick_elaps(s_sod_at) < CLOCK_MAX_AGE_MS;
  bool was = !lv_obj_has_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  if (show) {
    long t = (s_sod + (long)(lv_tick_elaps(s_sod_at) / 1000)) % 86400;
    char b[8];
    snprintf(b, sizeof(b), "%ld:%02ld", t / 3600, (t / 60) % 60);
    ui4_set_text(s_clock, b);
    lv_obj_clear_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(s_clock);
  } else {
    lv_obj_add_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  }
  if (show != was || show) refresh_head();
}

static void refresh_head() {
  static const char *const DE[PAGE_COUNT] = { "", "Fahrt", "Akku", "Reifen" };
  static const char *const EN[PAGE_COUNT] = { "", "Trip", "Battery", "Tires" };
  const char *t;
  uint32_t c = C4_VALUE;
  if (s_waiting || !s_have) {
    t = ui_t("Warte auf WiCAN", "Waiting for WiCAN");
    c = C4_AMBER;
  } else if (!s_d.awake) {
    t = ui_t("Auto schläft", "Car asleep");
    c = C4_MUTED;
  } else if (!s_d.responding) {
    t = ui_t("Auto antwortet nicht", "Car not responding");
    c = C4_AMBER;
  } else if (s_page != PAGE_DRIVE) t = ui_t(DE[s_page], EN[s_page]);
  else t = s_sod >= 0 ? "" : s_d.hm[0] ? s_d.hm : "BMW i3";   // Seite 1: die grosse Uhr, sonst Uhrzeit oder Name
  set_color(s_wifi, s_link ? C4_GREEN : C4_RED);
  // K-CAN-Modul: nur mit gekoppeltem Modul. Gruen = meldet sich, rot = nicht, grau = keine frischen Daten
  if (!s_have || s_d.kcan < 0) lv_obj_add_flag(s_kcan, LV_OBJ_FLAG_HIDDEN);
  else {
    lv_obj_clear_flag(s_kcan, LV_OBJ_FLAG_HIDDEN);
    set_color(s_kcan, s_waiting ? C4_MUTED : s_d.kcan > 0 ? C4_GREEN : C4_RED);
  }
  // Titel rechtsbuendig zwischen den Symbolen links und der Uhr rechts. Mit Uhr klein und grau
  // (Statusmeldungen zweizeilig), ohne Uhr gross bis an den rechten Rand.
  bool clk = !lv_obj_has_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  lv_obj_t *last = lv_obj_has_flag(s_kcan, LV_OBJ_FLAG_HIDDEN) ? s_wifi : s_kcan;
  lv_obj_update_layout(last);
  int left = lv_obj_get_x(last) + lv_obj_get_width(last) + 12;
  lv_obj_set_style_text_font(s_title, clk && c != C4_VALUE ? &f4_text_18 : &f4_text_24, 0);
  ui4_set_text(s_title, t);
  set_color(s_title, c == C4_VALUE && clk ? C4_MUTED : c);
  if (clk) {
    lv_obj_update_layout(s_clock);
    lv_obj_set_width(s_title, lv_obj_get_x(s_clock) - 12 - left);
    lv_obj_align_to(s_title, s_clock, LV_ALIGN_OUT_LEFT_MID, -12, 0);
  } else {
    lv_obj_set_width(s_title, W - 16 - left);
    lv_obj_set_pos(s_title, left, 10);
  }
  ui4_set_text(s_night_ico, s_set.night ? ICO_MOON : ICO_SUN);
  for (int i = 0; i < PAGE_COUNT; i++) set_bg(s_dot[i], i == PAGE_TIRES && s_tire_warn ? C4_AMBER : i == s_page ? C4_VALUE : 0x4a4a4a);
}

static void tile_cb(lv_event_t *e) {
  (void)e;
  lv_obj_t *a = lv_tileview_get_tile_act(s_tiles);
  for (int i = 0; i < PAGE_COUNT; i++)
    if (s_tile[i] == a) s_page = i;
  if (s_page == PAGE_TRIP) graph_labels();
  refresh_head();
}

void ui4_show_page(int page, bool anim) {
  if (page < 0 || page >= PAGE_COUNT) return;
  lv_obj_set_tile_id(s_tiles, page, 0, anim ? LV_ANIM_ON : LV_ANIM_OFF);
  s_page = page;
  if (page == PAGE_TRIP) graph_labels();
  refresh_head();
}

void ui4_next_page() {
  if (lv_scr_act() != s_screen) ui4_toggle_settings();
  else ui4_show_page((s_page + 1) % PAGE_COUNT, true);
}

void ui4_toggle_night() {
  s_set.night = !s_set.night;
  refresh_head();
  if (s_on_set) s_on_set(&s_set, true);
}

// Tag/Nacht nach dem Fahrlicht (Feld lgt vom K-CAN-Modul). Umgeschaltet wird nur, wenn sich das Licht
// aendert und 3 s so bleibt (Lichthupe). Von Hand umgeschaltet gilt bis zur naechsten Aenderung am Licht.
// Kennt das Modul das Licht 1 min lang nicht (Auto schlaeft), gilt beim naechsten Wecken wieder das Licht.
#define AUTO_NIGHT_MS  3000
#define AUTO_FORGET_MS 60000
static void auto_night(int lgt) {
  static int applied = -1, cand = -1;
  static uint32_t since = 0, unknown_at = 0;
  uint32_t now = lv_tick_get();
  if (!s_set.auto_night) {
    applied = cand = -1;
    return;
  }
  if (lgt < 0) {
    cand = -1;
    if (!unknown_at) unknown_at = now | 1;
    else if (now - unknown_at > AUTO_FORGET_MS) applied = -1;
    return;
  }
  unknown_at = 0;
  if (lgt != cand) {
    cand = lgt;
    since = now;
  }
  if (cand != applied && now - since >= AUTO_NIGHT_MS) {
    applied = cand;
    if (s_set.night != (cand == 1)) ui4_toggle_night();
  }
}

static void night_cb(lv_event_t *e) { (void)e; ui4_toggle_night(); }
static void gear_cb(lv_event_t *e) { (void)e; ui4_toggle_settings(); }

// Symbolknopf: kleine Grafik, aber 56 x 46 Pixel Tippflaeche
static lv_obj_t *icon_button(lv_obj_t *parent, int x, const char *ico, lv_event_cb_t cb) {
  lv_obj_t *b = box(parent, x, 0, 56, HEAD_H);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_set_ext_click_area(b, 6);
  lv_obj_t *l = ui4_label(b, ico, &f4_text_24, C4_MUTED);
  lv_obj_center(l);
  return l;
}

void ui4_create(const ui4_settings_t *initial, ui4_settings_cb_t on_change) {
  s_set = *initial;
  s_on_set = on_change;
  // dunkles Thema fuer Zahlenblock, Regler und Schalter (nachts kein weisses Feld)
  lv_disp_set_theme(NULL, lv_theme_default_init(NULL, lv_color_hex(C4_BLUE), lv_color_hex(C4_MUTED), true, &f4_text_18));
  s_screen = lv_scr_act();
  lv_obj_set_style_bg_color(s_screen, lv_color_hex(C4_BG), 0);
  lv_obj_set_style_bg_opa(s_screen, LV_OPA_COVER, 0);
  lv_obj_clear_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);

  s_tiles = lv_tileview_create(s_screen);
  lv_obj_set_pos(s_tiles, 0, HEAD_H);
  lv_obj_set_size(s_tiles, W, TILE_H);
  lv_obj_set_style_bg_opa(s_tiles, LV_OPA_TRANSP, 0);
  lv_obj_set_scrollbar_mode(s_tiles, LV_SCROLLBAR_MODE_OFF);
  for (int i = 0; i < PAGE_COUNT; i++) {
    s_tile[i] = lv_tileview_add_tile(s_tiles, i, 0, LV_DIR_HOR);
    lv_obj_clear_flag(s_tile[i], LV_OBJ_FLAG_SCROLL_ELASTIC);
  }
  lv_obj_add_event_cb(s_tiles, tile_cb, LV_EVENT_VALUE_CHANGED, NULL);

  build_drive(s_tile[PAGE_DRIVE]);
  build_trip(s_tile[PAGE_TRIP]);
  build_battery(s_tile[PAGE_BATTERY]);
  build_tires(s_tile[PAGE_TIRES]);

  s_clock = ui4_label(s_screen, "", &f4_num_60, C4_VALUE);
  lv_obj_align(s_clock, LV_ALIGN_TOP_RIGHT, -14, 2);
  lv_obj_add_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  s_title = ui4_label(s_screen, "", &f4_text_24, C4_AMBER);
  lv_label_set_long_mode(s_title, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(s_title, LV_TEXT_ALIGN_RIGHT, 0);
  lv_timer_create(clock_timer, 1000, NULL);
  // Links, gespiegelt zur frueheren Anordnung: Zahnrad, Tag/Nacht, WLAN, K-CAN-Modul
  icon_button(s_screen, 4, ICO_GEAR, gear_cb);
  s_night_ico = icon_button(s_screen, 58, ICO_SUN, night_cb);
  s_wifi = ui4_label(s_screen, ICO_WIFI, &f4_text_24, C4_RED);
  lv_obj_set_pos(s_wifi, 124, 10);
  s_kcan = ui4_label(s_screen, ICO_CAR, &f4_icon_24, C4_MUTED);
  lv_obj_align_to(s_kcan, s_wifi, LV_ALIGN_OUT_RIGHT_MID, 14, 0);
  lv_obj_add_flag(s_kcan, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < PAGE_COUNT; i++)
    s_dot[i] = rect(s_screen, 240 - PAGE_COUNT * 10 + 6 + i * 20, 464, 8, 8, 0x4a4a4a, 4);

  ui4_settings_create(s_screen, &s_set, on_change);
  refresh_head();
}

static void update_all() {
  update_drive();
  update_trip();
  update_battery();
  update_tires();
  refresh_head();
}

void ui4_set_data(const i3_data_t *d) {
  s_d = *d;
  s_have = true;
  if (d->sod >= 0 && d->sod < 86400) {
    s_sod = d->sod;
    s_sod_at = lv_tick_get();
    clock_timer(nullptr);
  }
  update_all();
  ui4_settings_set_data(d);
  auto_night(d->lights);
}

void ui4_set_waiting(bool w) {
  if (s_waiting == w) return;
  s_waiting = w;
  if (w && !s_chg_view) {                // alte Leistung nicht stehen lassen
    ui4_set_text(d_big, "--");
    ui4_set_text(d_mode, "");
    ui4_set_text(d_elec, "");
    ring_set_target(RING_POWER_ZERO);
  }
  refresh_head();
}

void ui4_set_link(bool c) {
  s_link = c;
  refresh_head();
}

// Update ueber WLAN: Fenster ueber allem, bis das Display neu startet
void ui4_show_update(int pct) {
  static lv_obj_t *box = nullptr, *num = nullptr, *bar = nullptr;
  if (pct < 0) {
    if (box) lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  if (!box) {
    box = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, W, 480);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_t *t = ui_tr_label(box, "Display-Update", "Display update", &f4_text_24, C4_MUTED);
    lv_obj_align(t, LV_ALIGN_CENTER, 0, -70);
    num = ui4_label(box, "", &f4_text_24, C4_VALUE);
    lv_obj_align(num, LV_ALIGN_CENTER, 0, -20);
    bar = lv_bar_create(box);
    lv_obj_set_size(bar, 320, 12);
    lv_obj_align(bar, LV_ALIGN_CENTER, 0, 30);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x2a2a2a), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(C4_BLUE), LV_PART_INDICATOR);
    lv_obj_t *h = ui_tr_label(box, "Nicht ausschalten", "Do not switch off", &f4_text_18, C4_MUTED);
    lv_obj_align(h, LV_ALIGN_CENTER, 0, 80);
  }
  lv_obj_clear_flag(box, LV_OBJ_FLAG_HIDDEN);
  char b[32];
  if (pct > 100) snprintf(b, sizeof(b), "%s", ui_t("Fertig, Neustart ...", "Done, restarting ..."));
  else snprintf(b, sizeof(b), "%d %%", pct);
  ui4_set_text(num, b);
  lv_obj_align(num, LV_ALIGN_CENTER, 0, -20);
  lv_bar_set_value(bar, pct > 100 ? 100 : pct, LV_ANIM_OFF);
}

void ui4_refresh_lang() {
  if (s_have) update_all();
  refresh_head();
  ui4_settings_refresh_lang();
}
