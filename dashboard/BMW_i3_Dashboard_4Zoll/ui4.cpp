/*
 * ui4.cpp - Hauptansicht fuer das 4-Zoll-Display (480 x 480)
 * ------------------------------------------------------------------------
 *   Kopfzeile (fest):  Zahnrad  Tag/Nacht  WLAN  K-CAN-Modul   Status / Seitentitel  Uhrzeit (rechts)
 *   Seite 1  Fahren    Leistungsskala, Ladezustand, Reichweite; oben links Akku- und Motortemperatur,
 *                      oben rechts Aussen- und Innentemperatur; unten links 12-V-Bordnetz,
 *                      unten rechts Durchschnittsverbrauch seit Reset
 *                      unten mittig ein Auto, solange eine Tuer oder Klappe offen ist (K-CAN-Modul)
 *                      (beim Laden: Ladezustand in der Skala, Ladeleistung, fertig um / Restzeit)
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
#define TILE_H 420           // Seitenbereich unter der Kopfzeile, darunter die Seitenpunkte
// Alle Hoehen der Seiten zaehlen vom oberen Bildrand und meinen die Oberkante der Ziffern (siehe place)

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

// Sekunden seit Mitternacht, -1 = keine (oder zu alte) Uhrzeit vom WiCAN
static long clock_sod() {
  if (s_sod < 0 || lv_tick_elaps(s_sod_at) >= CLOCK_MAX_AGE_MS) return -1;
  return (s_sod + (long)(lv_tick_elaps(s_sod_at) / 1000)) % 86400;
}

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

int ui4_cap_top(const lv_font_t *f) {
  lv_font_glyph_dsc_t g;
  if (!lv_font_get_glyph_dsc(f, &g, '0', 0)) return 0;
  return f->line_height - f->base_line - g.box_h - g.ofs_y;
}

// Schrift so setzen, dass die Oberkante der Ziffern auf der Bildhoehe y liegt (parent = Seite)
static void place(lv_obj_t *l, lv_align_t al, int x, int y) {
  lv_obj_align(l, al, x, y - HEAD_H - ui4_cap_top(lv_obj_get_style_text_font(l, 0)));
}

static void show(lv_obj_t *o, bool on) {
  if (on) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void set_color(lv_obj_t *l, uint32_t c) {
  lv_color_t n = lv_color_hex(c);
  if (lv_obj_get_style_text_color(l, 0).full != n.full) lv_obj_set_style_text_color(l, n, 0);
}

static void set_bg(lv_obj_t *o, uint32_t c) {
  lv_color_t n = lv_color_hex(c);
  if (lv_obj_get_style_bg_color(o, 0).full != n.full) lv_obj_set_style_bg_color(o, n, 0);
}

static uint32_t dark(uint32_t c) {          // Anfang des Farbverlaufs
  return c == C4_GREEN ? C4_GREEN_LO : c == C4_AMBER ? C4_AMBER_LO : c == C4_RED ? C4_RED_LO : C4_BLUE_LO;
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

// Durchgehender Balken mit Verlauf von dunkel nach hell
#define BAR_H 14
struct Bar4 {
  lv_obj_t *fill;
  int w;
};

static void bar_create(Bar4 *b, lv_obj_t *parent, int x, int y, int w) {
  lv_obj_t *t = rect(parent, x, y - HEAD_H, w, BAR_H, C4_BAR, BAR_H / 2);
  b->w = w;
  b->fill = rect(t, 0, 0, BAR_H, BAR_H, C4_GREEN_LO, BAR_H / 2);
  lv_obj_set_style_bg_grad_dir(b->fill, LV_GRAD_DIR_HOR, 0);
  lv_obj_add_flag(b->fill, LV_OBJ_FLAG_HIDDEN);
}

static void bar_set(Bar4 *b, float v, uint32_t hi) {      // v = 0..1
  show(b->fill, v > 0);
  int w = LV_CLAMP(BAR_H, (int)lroundf(v * b->w), b->w);
  if (lv_obj_get_style_width(b->fill, 0) != w) lv_obj_set_width(b->fill, w);
  set_bg(b->fill, dark(hi));
  if (lv_obj_get_style_bg_grad_color(b->fill, 0).full != lv_color_hex(hi).full)
    lv_obj_set_style_bg_grad_color(b->fill, lv_color_hex(hi), 0);
}

static lv_obj_t *image(lv_obj_t *parent, const lv_img_dsc_t *src, int x, int y, uint32_t color) {
  lv_obj_t *i = lv_img_create(parent);
  lv_img_set_src(i, src);
  lv_obj_set_style_img_recolor(i, lv_color_hex(color), 0);
  lv_obj_set_style_img_recolor_opa(i, LV_OPA_COVER, 0);
  lv_obj_set_pos(i, x, y);
  return i;
}

// ZAHL Einheit auf gemeinsamer Grundlinie. align: wie die Gruppe in ihrem Bereich sitzt
struct Val {
  lv_obj_t *num, *unit;
};

static Val value(lv_obj_t *parent, int x, int y, int w, lv_flex_align_t align, const lv_font_t *nf, const char *unit,
                 const lv_font_t *uf) {
  lv_obj_t *r = box(parent, x, y - HEAD_H - ui4_cap_top(nf) - 4, w, lv_font_get_line_height(nf) + 4);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, align, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  lv_obj_set_style_pad_column(r, 6, 0);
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

// Rasterfeld auf Seite 3: 3 Spalten, Beschriftung oben, Wert darunter
static Val cell(lv_obj_t *parent, int col, int y, const char *de, const char *en, const char *unit) {
  int x = 14 + col * 157;
  place(ui_tr_label(parent, de, en, &f4_text_22, C4_MUTED), LV_ALIGN_TOP_LEFT, x, y);
  return value(parent, x, y + 23, 150, LV_FLEX_ALIGN_START, &f4_num_48, unit, &f4_text_22);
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
static lv_obj_t *d_batt, *d_out_ico, *d_out, *d_motor, *d_cabin, *d_vbat, *d_cons;
static Val d_left, d_right;
static Bar4 d_bar;
static lv_obj_t *d_open, *d_part[6];     // Auto mit offenen Teilen, Reihenfolge wie die Bits KD_* des K-CAN-Moduls
static bool s_open = false;
static const char *s_mode = "";           // Wort ueber der Zahl, eine Statusmeldung hat Vorrang (refresh_head)
static lv_obj_t *d_out_lbl;
#define PEAK_MIN_KW 3.0f                  // darunter waere die Linie nur ein Stummel
static float s_peak = 0, s_peak_rec = 0; // hoechster Verbrauch und hoechste Rekuperation dieser Fahrt (kW)

static void color_power(bool up, uint32_t *from, uint32_t *to) {
  *to = up ? C4_BLUE : C4_GREEN;
  *from = dark(*to);
}
static void color_soc(bool, uint32_t *from, uint32_t *to) {
  *to = s_d.soc.valid ? soc_color(s_d.soc.v) : C4_GREEN;
  *from = dark(*to);
}

static const char *const SCALE_POWER[RING_LABELS] = { "50", "25", "10", "0", "10", "25", "50", "75", "125" };
static const char *const SCALE_SOC[RING_LABELS] = { "0", "", "25", "", "50", "", "75", "", "100" };

static void set_charge_view(bool chg) {
  s_chg_view = chg;
  if (chg) ring_set_scale(SCALE_SOC, 0, color_soc);
  else ring_set_scale(SCALE_POWER, RING_POWER_ZERO, color_power);
  ring_set_pulse(chg);
  ui4_set_text(d_unit, chg ? "%" : "kW");
  ui4_set_text(d_left.unit, chg ? "kW" : "%");
  show(lv_obj_get_parent(d_bar.fill), !chg);
  show(d_rest, chg);
}

// Grosse Zahl: 3 Ziffern (und der Ladezustand mit Nachkommastelle) passen nur kleiner in die Skala
static void set_big(const char *t, bool small) {
  const lv_font_t *f = small ? &f4_num_122 : &f4_num_144;
  if (lv_obj_get_style_text_font(d_big, 0) != f) lv_obj_set_style_text_font(d_big, f, 0);
  place(d_big, LV_ALIGN_TOP_MID, 0, small ? 189 : 184);
  ui4_set_text(d_big, t);
}

static void build_drive(lv_obj_t *p) {
  ring_create(p, 240, 240 - HEAD_H, 171);                // Mitte der Skala

  d_mode = ui4_label(p, "", &f4_text_26, C4_MUTED);
  place(d_mode, LV_ALIGN_TOP_MID, 0, 154);
  d_big = ui4_label(p, "", &f4_num_144, C4_VALUE);
  set_big("--", false);
  d_unit = ui4_label(p, "kW", &f4_text_28, C4_MUTED);
  place(d_unit, LV_ALIGN_TOP_MID, 0, 294);
  d_elec = ui4_label(p, "", &f4_text_22, C4_MUTED);
  place(d_elec, LV_ALIGN_TOP_MID, 0, 328);

  // Obere Ecken: Akku und Motor links, Aussen und Innen rechts (Wert oben, Beschriftung darunter)
  const lv_align_t L = LV_ALIGN_TOP_LEFT, R = LV_ALIGN_TOP_RIGHT;
  auto corner = [&](lv_obj_t **v, lv_align_t al, int y, const lv_font_t *f) {
    *v = ui4_label(p, "--", f, C4_VALUE);
    place(*v, al, al == L ? 14 : -14, y);
  };
  auto caption = [&](lv_align_t al, int y, const char *de, const char *en) {
    lv_obj_t *l = ui_tr_label(p, de, en, &f4_text_20, C4_MUTED);
    place(l, al, al == L ? 14 : -14, y);
    return l;
  };
  corner(&d_batt, L, 70, &f4_num_40);
  caption(L, 103, "Akku", "Battery");
  corner(&d_out, R, 70, &f4_num_40);
  d_out_lbl = caption(R, 103, "Außen", "Outside");
  d_out_ico = ui4_label(p, ICO_SNOW, &f4_text_20, C4_BLUE);   // neben der Beschriftung, oben waere der Ring im Weg
  lv_obj_add_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);
  corner(&d_motor, L, 128, &f4_num_40);
  caption(L, 161, "Motor", "Motor");
  corner(&d_cabin, R, 128, &f4_num_40);
  caption(R, 161, "Innen", "Cabin");

  // Untere Ecken neben den Enden der Skala (Beschriftung oben, Wert darunter):
  // 12-V-Bordnetz links, Durchschnittsverbrauch seit Reset (Bordcomputer) rechts
  caption(L, 317, "12 V", "12 V");
  corner(&d_vbat, L, 337, &f4_num_36);
  caption(R, 317, "Ø kWh", "Ø kWh");
  corner(&d_cons, R, 337, &f4_num_36);

  // Unten: Ladezustand (beim Laden: Ladeleistung) und Reichweite
  d_left = value(p, 12, 379, 270, LV_FLEX_ALIGN_START, &f4_num_70, "%", &f4_text_28);
  d_right = value(p, 266, 379, 200, LV_FLEX_ALIGN_END, &f4_num_70, "km", &f4_text_28);
  bar_create(&d_bar, p, 14, 442, 452);
  d_rest = ui4_label(p, "", &f4_bold_26, C4_VALUE);
  place(d_rest, LV_ALIGN_TOP_MID, 0, 441);

  // Unten mittig: Auto von oben, offene Tueren und Klappen gelb. Nur sichtbar, wenn etwas offen ist
  d_open = box(p, 192, 320 - HEAD_H, 96, 120);
  image(d_open, &f4_open_car, 24, 10, C4_OPEN_CAR);
  static const struct { const lv_img_dsc_t *img; int x, y; } PART[6] = {
    { &f4_open_0, 4, 43 }, { &f4_open_1, 66, 43 }, { &f4_open_2, 4, 69 }, { &f4_open_3, 66, 69 },
    { &f4_open_4, 31, 2 }, { &f4_open_5, 32, 95 } };
  for (int i = 0; i < 6; i++) d_part[i] = image(d_open, PART[i].img, PART[i].x, PART[i].y, C4_AMBER);
  show(d_open, false);
  set_charge_view(false);
}

static void update_open() {
  const int o = s_d.doors > 0 && !s_waiting ? s_d.doors & 0x3F : 0;
  for (int i = 0; i < 6; i++)
    if (lv_obj_has_flag(d_part[i], LV_OBJ_FLAG_HIDDEN) == (bool)(o >> i & 1)) show(d_part[i], o >> i & 1);
  if (s_open == (o != 0)) return;
  s_open = o != 0;
  show(d_open, s_open);
  show(d_elec, !s_open);                                 // Volt und Ampere machen solange Platz
}

static void update_drive() {
  const i3_data_t &d = s_d;
  if (d.charging != s_chg_view) {
    set_charge_view(d.charging);
  }
  update_open();
  char b[48];
  fmt(d_batt, d.t_avg, "%.0f°");
  uint32_t tc = temp_color(d);                           // zu kalt / zu warm: gelb oder rot
  set_color(d_batt, tc == C4_AMBER || tc == C4_RED ? tc : C4_VALUE);
  fmt(d_out, d.out_t, "%.1f°");                          // Kombi liefert 0,5-Grad-Schritte
  bool frost = d.out_t.valid && d.out_t.v <= 3.0f;       // wie der Glaettehinweis im Tacho
  if (frost) {
    lv_obj_clear_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align_to(d_out_ico, d_out_lbl, LV_ALIGN_OUT_LEFT_MID, -5, 0);
  } else lv_obj_add_flag(d_out_ico, LV_OBJ_FLAG_HIDDEN);
  fmt(d_right.num, d.range, "%.0f");
  i3_value_t mt = { roundf(d.motor_t.v), d.motor_t.valid }, ct = { roundf(d.cabin_t.v), d.cabin_t.valid };
  fmt(d_motor, mt, "%.0f°");
  const lv_font_t *mf = mt.valid && (mt.v > 99 || mt.v < -9) ? &f4_num_36 : &f4_num_40;   // sonst stoesst es an den Ring
  if (lv_obj_get_style_text_font(d_motor, 0) != mf) {
    lv_obj_set_style_text_font(d_motor, mf, 0);
    place(d_motor, LV_ALIGN_TOP_LEFT, 14, mf == &f4_num_36 ? 130 : 128);
  }
  fmt(d_cabin, ct, "%.0f°");
  i3_value_t vb = { d.vbat, d.vbat > 1.0f };            // 0 = noch kein Wert vom WiCAN
  fmt(d_vbat, vb, "%.1f");
  set_color(d_vbat, vb.valid && vb.v < 11.8f ? C4_AMBER : C4_VALUE);
  fmt(d_cons, d.cons_reset, "%.1f");

  // Linien am Ring: Hoechstwerte, seit das Auto wach ist. Schlaeft oder laedt es, beginnt eine neue Fahrt
  if (d.charging || !d.awake) s_peak = s_peak_rec = 0;
  else if (d.power.valid) {
    s_peak = LV_MAX(s_peak, -d.power.v);
    s_peak_rec = LV_MAX(s_peak_rec, d.power.v);
  }
  ring_set_peak(false, s_peak >= PEAK_MIN_KW ? ring_power_to_tick(s_peak) : -1);
  ring_set_peak(true, s_peak_rec >= PEAK_MIN_KW ? ring_power_to_tick(-s_peak_rec) : -1);

  if (d.charging) {
    s_mode = d.dc ? ui_t(ICO_BOLT " Lädt DC", ICO_BOLT " DC charging") : ui_t(ICO_BOLT " Lädt", ICO_BOLT " Charging");
    if (d.soc.valid) snprintf(b, sizeof(b), d.soc.v >= 99.95f ? "%.0f" : "%.1f", d.soc.v);
    else strcpy(b, "--");
    set_big(b, true);
    ui4_set_text(d_unit, d.soc_est ? ui_t("% geschätzt", "% estimated") : "%");
    ring_set_target(d.soc.valid ? d.soc.v * (RING_TICKS - 1) / 100.0f : 0);
    if (!d.dc && d.ac_volt.valid && d.ac_curr.valid && d.ac_curr.v > 0.5f)
      snprintf(b, sizeof(b), "%.0f V   %.1f A", d.ac_volt.v, d.ac_curr.v);
    else if (d.volt.valid && d.curr.valid) snprintf(b, sizeof(b), "%.0f V   %.1f A", d.volt.v, d.curr.v);
    else b[0] = 0;
    ui4_set_text(d_elec, b);
    i3_value_t p = d.power;
    if (p.valid && p.v < 0) p.v = 0;
    fmt(d_left.num, p, "%.1f");
    if (d.chg_remain.valid && d.chg_remain.v > 0) {
      int m = (int)d.chg_remain.v;
      long now = clock_sod();
      if (now >= 0) {
        int end = (int)((now / 60 + m) % 1440);
        snprintf(b, sizeof(b), ui_t("Fertig um %d:%02d, noch %d:%02d h", "Done at %d:%02d, %d:%02d h left"), end / 60, end % 60,
                 m / 60, m % 60);
      } else snprintf(b, sizeof(b), ui_t("Noch %d:%02d h", "%d:%02d h left"), m / 60, m % 60);
    } else b[0] = 0;
    ui4_set_text(d_rest, b);
    return;
  }

  // Leistung: im Datensatz negativ = Entnahme. Richtung zeigen Skala und Wort, die Zahl ist der Betrag.
  if (d.power.valid) {
    float kw = d.power.v, m = fabsf(kw);
    snprintf(b, sizeof(b), m >= 9.95f ? "%.0f" : "%.1f", m);
    set_big(b, m >= 99.5f);
    ring_set_target(ring_power_to_tick(-kw));
    s_mode = !d.awake ? "" : m < 0.05f ? ui_t("Bereit", "Ready")
             : kw > 0 ? ui_t("Rekuperation", "Regen") : ui_t("Verbrauch", "Power");
  } else {
    set_big("--", false);
    s_mode = "";
    ring_set_target(RING_POWER_ZERO);
  }
  if (d.volt.valid && d.curr.valid) snprintf(b, sizeof(b), "%.0f V   %.0f A", d.volt.v, fabsf(d.curr.v));
  else b[0] = 0;
  ui4_set_text(d_elec, b);

  ui4_set_text(d_left.unit, d.soc_est ? ui_t("% geschätzt", "% estimated") : "%");
  fmt(d_left.num, d.soc, "%.1f");
  if (d.soc.valid) bar_set(&d_bar, d.soc.v / 100.0f, soc_color(d.soc.v));
}

// ---------------------------------------------------------------------
// Seite 2: Fahrt
// ---------------------------------------------------------------------
#define GRAPH_N  90
#define GRAPH_MS 2000        // 90 Balken = 3 Minuten
#define GRAPH_W  449
#define GRAPH_H  160
static lv_obj_t *t_graph, *t_up;
static float s_hist[GRAPH_N];            // + = Verbrauch, - = Rekuperation/Laden
static int s_hist_pos = 0;
static float s_acc = 0;
static int s_acc_n = 0;
static Val t_trip, t_reset, t_aux;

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
  const int zero = (int)((GRAPH_H - 2) * up / (up + down));
  lv_draw_rect_dsc_t r;
  lv_draw_rect_dsc_init(&r);
  for (int i = 0; i < GRAPH_N; i++) {
    float v = s_hist[(s_hist_pos + i) % GRAPH_N];        // aeltester Wert links
    int h = (int)lroundf(fabsf(v) * (GRAPH_H - 2) / (up + down));
    if (h < 1) continue;
    lv_area_t a;
    a.x1 = o.x1 + i * 5;
    a.x2 = a.x1 + 3;
    if (v > 0) { a.y2 = o.y1 + zero - 1; a.y1 = a.y2 - h + 1; }
    else { a.y1 = o.y1 + zero + 2; a.y2 = a.y1 + h - 1; }
    uint32_t c = v > 0 ? C4_BLUE : C4_GREEN;             // je mehr Leistung, desto heller
    float q = fabsf(v) / (v > 0 ? up : down);
    r.bg_color = lv_color_mix(lv_color_hex(c), lv_color_hex(dark(c)), (uint8_t)(LV_MIN(q, 1.0f) * 255));
    lv_draw_rect(ctx, &r, &a);
  }
  lv_area_t z = { o.x1, (lv_coord_t)(o.y1 + zero), o.x2, (lv_coord_t)(o.y1 + zero + 1) };
  r.bg_color = lv_color_hex(C4_MARK);
  lv_draw_rect(ctx, &r, &z);
}

static void graph_labels() {
  float m = 0;
  for (float v : s_hist) m = LV_MAX(m, v);
  char b[24];
  snprintf(b, sizeof(b), "max %.0f kW", m);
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
  place(ui_tr_label(p, "Leistung, 3 Minuten", "Power, 3 minutes", &f4_text_24, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 76);
  t_up = ui4_label(p, "", &f4_text_24, C4_VALUE);
  place(t_up, LV_ALIGN_TOP_RIGHT, -14, 76);
  t_graph = box(p, 15, 100 - HEAD_H, GRAPH_W, GRAPH_H);
  lv_obj_add_event_cb(t_graph, graph_draw, LV_EVENT_DRAW_MAIN, NULL);
  lv_timer_create(graph_timer, GRAPH_MS, NULL);

  place(ui_tr_label(p, "Ø diese Fahrt", "Ø this trip", &f4_text_24, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 278);
  t_trip = value(p, 12, 304, 236, LV_FLEX_ALIGN_START, &f4_num_84, "kWh", &f4_text_26);
  place(ui_tr_label(p, "je 100 km", "per 100 km", &f4_text_20, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 372);
  place(ui_tr_label(p, "Ø seit Reset", "Ø since reset", &f4_text_24, C4_MUTED), LV_ALIGN_TOP_LEFT, 256, 278);
  t_reset = value(p, 254, 304, 224, LV_FLEX_ALIGN_START, &f4_num_84, "kWh", &f4_text_26);
  place(ui_tr_label(p, "je 100 km", "per 100 km", &f4_text_20, C4_MUTED), LV_ALIGN_TOP_LEFT, 256, 372);
  rect(p, 14, 400 - HEAD_H, 452, 2, C4_TRACK, 0);
  place(ui_tr_label(p, "Nebenverbraucher", "Auxiliaries", &f4_text_26, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 427);
  t_aux = value(p, 266, 416, 200, LV_FLEX_ALIGN_END, &f4_num_56, "kW", &f4_text_26);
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
}

// ---------------------------------------------------------------------
// Seite 3: Akku
// ---------------------------------------------------------------------
#define TEMP_LO (-20)
#define TEMP_HI 50
static Val b_soh, b_cap, b_cmin, b_cmax, b_diff, b_schv, b_volt, b_amp;
static lv_obj_t *b_cap_lbl, *b_temp, *b_temp_now;
static Bar4 b_soh_bar, b_cap_bar;
#define TB_X 14
#define TB_LEN 452             // Temperaturband

static float temp_pos(float t) {           // 0..1 auf dem Temperaturband
  return (LV_CLAMP((float)TEMP_LO, t, (float)TEMP_HI) - TEMP_LO) / (TEMP_HI - TEMP_LO);
}

static void build_battery(lv_obj_t *p) {
  place(ui_tr_label(p, "Gesundheit", "Health (SOH)", &f4_text_24, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 76);
  b_soh = value(p, 12, 102, 214, LV_FLEX_ALIGN_START, &f4_num_84, "%", &f4_text_28);
  bar_create(&b_soh_bar, p, 14, 170, 212);
  b_cap_lbl = ui4_label(p, "", &f4_text_24, C4_MUTED);
  place(b_cap_lbl, LV_ALIGN_TOP_LEFT, 250, 76);
  b_cap = value(p, 248, 102, 226, LV_FLEX_ALIGN_START, &f4_num_84, "Ah", &f4_text_28);
  bar_create(&b_cap_bar, p, 250, 170, 216);

  // Temperaturband: kaelteste bis waermste Stelle im Akku, guter Bereich dunkelgruen
  place(ui_tr_label(p, "Temperatur", "Temperature", &f4_text_24, C4_MUTED), LV_ALIGN_TOP_LEFT, 14, 216);
  b_temp = ui4_label(p, "--", &f4_num_38, C4_VALUE);
  place(b_temp, LV_ALIGN_TOP_RIGHT, -14, 207);
  lv_obj_t *band = box(p, TB_X, 244 - HEAD_H, TB_LEN, 26);
  rect(band, 0, 6, TB_LEN, BAR_H, C4_BAR, BAR_H / 2);
  const int good = (int)(temp_pos(BATT_TEMP_COLD_C) * TB_LEN);
  rect(band, good, 6, (int)(temp_pos(BATT_TEMP_AMBER_C) * TB_LEN) - good, BAR_H, C4_GREEN_LO, BAR_H / 2);
  b_temp_now = rect(band, 0, 0, 14, 26, C4_GREEN, 5);
  show(b_temp_now, false);
  for (int t : { -20, 0, 35, 50 }) {
    char b[8];
    snprintf(b, sizeof(b), "%d°", t);
    lv_obj_t *l = ui4_label(p, b, &f4_text_20, C4_MUTED);
    if (t == -20) place(l, LV_ALIGN_TOP_LEFT, 14, 279);
    else if (t == 50) place(l, LV_ALIGN_TOP_RIGHT, -14, 279);
    else place(l, LV_ALIGN_TOP_MID, TB_X + (int)lroundf(temp_pos(t) * TB_LEN) - 240, 279);
  }

  b_cmin = cell(p, 0, 316, "Zelle min", "Cell min", "V");
  b_cmax = cell(p, 1, 316, "Zelle max", "Cell max", "V");
  b_diff = cell(p, 2, 316, "Differenz", "Difference", "mV");
  b_schv = cell(p, 0, 394, "SOC brutto", "SOC gross", "%");
  b_volt = cell(p, 1, 394, "Spannung", "Voltage", "V");
  b_amp = cell(p, 2, 394, "Strom", "Current", "A");
}

static void update_battery() {
  const i3_data_t &d = s_d;
  char b[40];
  fmt(b_soh.num, d.soh, "%.0f");
  if (d.soh.valid) bar_set(&b_soh_bar, d.soh.v / 100.0f, d.soh.v < 70 ? C4_RED : d.soh.v < 80 ? C4_AMBER : C4_GREEN);
  fmt(b_cap.num, d.cap, "%.1f");
  if (d.cap.valid) {
    int nom = d.nom_ah > 0 ? d.nom_ah : (d.cap.v > 100 ? 120 : d.cap.v > 65 ? 94 : 60);
    float q = d.cap.v / nom;
    bar_set(&b_cap_bar, q, q < 0.7f ? C4_RED : q < 0.8f ? C4_AMBER : C4_GREEN);
    snprintf(b, sizeof(b), ui_t("Kapazität, neu %d Ah", "Capacity, new %d Ah"), nom);
    ui4_set_text(b_cap_lbl, b);
  } else ui4_set_text(b_cap_lbl, ui_t("Kapazität", "Capacity"));
  if (d.t_min.valid && d.t_max.valid) {
    int lo = (int)lroundf(d.t_min.v), hi = (int)lroundf(d.t_max.v);
    if (lo == hi) snprintf(b, sizeof(b), "%d °C", lo);
    else snprintf(b, sizeof(b), ui_t("%d bis %d °C", "%d to %d °C"), lo, hi);
    ui4_set_text(b_temp, b);
    int x0 = (int)(temp_pos(d.t_min.v) * TB_LEN), w = LV_MAX((int)(temp_pos(d.t_max.v) * TB_LEN) - x0, 14);
    lv_obj_set_pos(b_temp_now, LV_MIN(x0, TB_LEN - w), 0);
    lv_obj_set_width(b_temp_now, w);
    set_bg(b_temp_now, temp_color(d));
    show(b_temp_now, true);
  }
  fmt(b_cmin.num, d.c_min, "%.3f");
  fmt(b_cmax.num, d.c_max, "%.3f");
  i3_value_t df = { (d.c_max.v - d.c_min.v) * 1000.0f, d.c_min.valid && d.c_max.valid };
  fmt(b_diff.num, df, "%.0f");
  fmt(b_schv.num, d.soc_hv, "%.1f");
  fmt(b_volt.num, d.volt, "%.0f");
  fmt(b_amp.num, d.curr, fabsf(d.curr.v) < 9.95f ? "%.1f" : "%.0f");
}

// ---------------------------------------------------------------------
// Seite 4: Reifen
// ---------------------------------------------------------------------
static lv_obj_t *r_val[4], *r_temp[4], *r_ico[4], *r_lvl[4], *r_soll[4], *r_wheel[4], *r_msg, *r_msg_ico, *r_sum;

// Farben wie in der Weboberflaeche: unter 10 Grad blau, bis 40 gruen, bis 80 orange, darueber rot
static uint32_t tire_temp_color(float t) { return t < 10 ? C4_BLUE : t <= 40 ? C4_GREEN : t <= 80 ? C4_AMBER : C4_RED; }

static void build_tires(lv_obj_t *p) {
  image(p, &f4_car, 185, 86 - HEAD_H, C4_ICON);         // Auto von oben, Front oben
  for (int i = 0; i < 4; i++) {
    const bool right = i & 1, rear = i > 1;
    const int y = rear ? 250 : 78;
    const lv_align_t al = right ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_LEFT;
    r_wheel[i] = rect(p, right ? 296 : 162, (rear ? 306 : 126) - HEAD_H, 22, 66, C4_TRACK, 8);
    r_val[i] = ui4_label(p, "--", &f4_num_100, C4_VALUE);
    place(r_val[i], al, right ? -13 : 12, y);
    r_temp[i] = ui4_label(p, "", &f4_num_42, C4_VALUE);
    place(r_temp[i], al, right ? -14 : 38, y + 84);
    r_ico[i] = image(p, &f4_thermo, 14, y + 82 - HEAD_H, C4_GREEN);
    r_lvl[i] = rect(r_ico[i], 7, 10, 4, 14, C4_GREEN, 2);
    show(r_ico[i], false);
    r_soll[i] = ui4_label(p, "", &f4_text_26, C4_MUTED);
    place(r_soll[i], al, right ? -14 : 14, y + 126);
  }
  r_msg = rect(p, 12, 408 - HEAD_H, 456, 52, C4_BAR, 14);
  lv_obj_set_flex_flow(r_msg, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r_msg, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r_msg, 12, 0);
  r_msg_ico = ui4_label(r_msg, ICO_OK, &f4_icon_30, C4_GREEN);
  r_sum = ui4_label(r_msg, "", &f4_bold_28, C4_VALUE);
}

static void update_tires() {
  const i3_data_t &d = s_d;
  static const char *const DE[4] = { "vorne links", "vorne rechts", "hinten links", "hinten rechts" };
  static const char *const EN[4] = { "front left", "front right", "rear left", "rear right" };
  int bad = -1, n_ok = 0, n_bad = 0;
  uint32_t worst = C4_AMBER;
  char b[64];
  for (int i = 0; i < 4; i++) {
    fmt(r_val[i], d.tire[i], "%.1f");
    uint32_t c = C4_TRACK, vc = C4_VALUE;
    if (d.tire[i].valid) {
      float low = d.tire_soll[i].valid ? d.tire_soll[i].v - d.tire[i].v : 0;
      c = low >= TIRE_LOW_RED ? C4_RED : low >= TIRE_LOW_AMBER ? C4_AMBER : C4_GREEN;
      if (!d.tire_soll[i].valid) c = C4_MUTED;           // ohne Sollwert keine Bewertung
      else if (c == C4_GREEN) n_ok++;
      else {
        n_bad++;
        bad = i;
        vc = c;
        if (c == C4_RED) worst = c;
      }
    }
    set_bg(r_wheel[i], c);
    set_color(r_val[i], vc);
    show(r_ico[i], d.tire_t[i].valid);
    if (d.tire_t[i].valid) {
      const float t = d.tire_t[i].v;
      fmt(r_temp[i], { roundf(t), true }, "%.0f°");
      const uint32_t tc = tire_temp_color(t);
      if (lv_obj_get_style_img_recolor(r_ico[i], 0).full != lv_color_hex(tc).full)
        lv_obj_set_style_img_recolor(r_ico[i], lv_color_hex(tc), 0);
      set_bg(r_lvl[i], tc);
      const int h = 8 + (int)(LV_CLAMP(0.0f, t, 60.0f) / 6);
      lv_obj_set_pos(r_lvl[i], 7, 25 - h);
      lv_obj_set_height(r_lvl[i], h);
      if (i & 1) {                                       // rechts: Thermometer direkt vor die Zahl
        lv_obj_update_layout(r_temp[i]);
        lv_obj_set_x(r_ico[i], lv_obj_get_x(r_temp[i]) - 24);
      }
    } else ui4_set_text(r_temp[i], "");
    if (d.tire_soll[i].valid) snprintf(b, sizeof(b), ui_t("Soll %.1f", "Target %.1f"), d.tire_soll[i].v);
    else b[0] = 0;
    ui4_set_text(r_soll[i], b);
  }
  s_tire_warn = n_bad > 0;
  uint32_t col = C4_VALUE;
  if (n_bad == 1) {
    snprintf(b, sizeof(b), ui_t("Druck %s zu niedrig", "Low pressure %s"), ui_t(DE[bad], EN[bad]));
    col = worst;
  } else if (n_bad > 1) {
    snprintf(b, sizeof(b), ui_t("Druck an %d Reifen zu niedrig", "Low pressure in %d tires"), n_bad);
    col = worst;
  } else if (n_ok == 4) {
    strcpy(b, ui_t("Druck passt überall", "All pressures OK"));
    col = C4_GREEN;
  }
  else if (!d.tire[0].valid && !d.tire[1].valid && !d.tire[2].valid && !d.tire[3].valid) {
    strcpy(b, ui_t("Werte kommen während der Fahrt", "Values appear while driving"));
    col = C4_MUTED;
  } else b[0] = 0;
  ui4_set_text(r_sum, b);
  set_color(r_sum, col);
  show(r_msg, b[0] != 0);
  show(r_msg_ico, n_bad > 0 || n_ok == 4);
  ui4_set_text(r_msg_ico, n_bad ? ICO_ALERT : ICO_OK);
  set_color(r_msg_ico, col);
  set_bg(r_msg, col == C4_GREEN ? 0x16240D : col == C4_RED ? 0x3A1716 : col == C4_AMBER ? 0x3A2A0C : C4_BAR);
}

// ---------------------------------------------------------------------
// Kopfzeile, Seitenwechsel
// ---------------------------------------------------------------------
static void refresh_head();

// Grosse Uhr rechts oben, jede Sekunde. Ohne Uhrzeit vom WiCAN (oder nach 12 h ohne neue) ausgeblendet.
static void clock_timer(lv_timer_t *) {
  long t = clock_sod();
  bool show = t >= 0;
  bool was = !lv_obj_has_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  if (show) {
    char b[24];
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
  int left = lv_obj_get_x(last) + lv_obj_get_width(last) + 8;
  // Seite 1 hat neben der Uhr keinen Platz: Statusmeldungen stehen dort im Ring
  bool in_ring = clk && c != C4_VALUE;
  ui4_set_text(d_mode, in_ring ? t : s_mode);
  set_color(d_mode, in_ring ? c : s_chg_view ? C4_GREEN : C4_MUTED);
  if (in_ring && s_page == PAGE_DRIVE) t = "";
  int gap = 14;
  const lv_font_t *tf = clk && c != C4_VALUE ? &f4_text_18 : &f4_text_26;
  if (clk && c == C4_VALUE) {                            // langer Titel ("Battery"): etwas kleiner statt zweizeilig
    lv_obj_update_layout(s_clock);
    if (lv_txt_get_width(t, strlen(t), tf, 0, LV_TEXT_FLAG_NONE) > lv_obj_get_x(s_clock) - gap - left) {
      tf = &f4_text_24;
      gap = 8;
    }
  }
  lv_obj_set_style_text_font(s_title, tf, 0);
  ui4_set_text(s_title, t);
  set_color(s_title, c == C4_VALUE && clk ? C4_MUTED : c);
  if (clk) {
    lv_obj_update_layout(s_clock);
    lv_obj_set_width(s_title, lv_obj_get_x(s_clock) - gap - left);
    lv_obj_align_to(s_title, s_clock, LV_ALIGN_OUT_LEFT_MID, -gap, 0);
  } else {
    lv_obj_set_width(s_title, W - 16 - left);
    lv_obj_set_pos(s_title, left, 10);
  }
  ui4_set_text(s_night_ico, s_set.night ? ICO_MOON : ICO_SUN);
  for (int i = 0; i < PAGE_COUNT; i++) {                 // aktive Seite: laengerer Strich
    set_bg(s_dot[i], i == PAGE_TIRES && s_tire_warn ? C4_AMBER : i == s_page ? C4_VALUE : C4_MARK);
    lv_obj_set_pos(s_dot[i], 196 + i * 21 + (i > s_page ? 15 : 0), 470);
    lv_obj_set_width(s_dot[i], i == s_page ? 24 : 9);
  }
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

// Symbolknopf mit 50 x 50 Pixel Tippflaeche, dazu 6 Pixel Rand
static lv_obj_t *icon_button(lv_obj_t *parent, int x, const char *ico, lv_event_cb_t cb) {
  lv_obj_t *b = box(parent, x, 0, 50, 50);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
  lv_obj_set_ext_click_area(b, 6);
  lv_obj_t *l = ui4_label(b, ico, &f4_icon_40, C4_ICON);
  lv_obj_center(l);
  return l;
}

void ui4_create(const ui4_settings_t *initial, ui4_settings_cb_t on_change) {
  s_set = *initial;
  s_on_set = on_change;
  // dunkles Thema fuer Zahlenblock, Regler und Schalter (nachts kein weisses Feld)
  lv_disp_set_theme(NULL, lv_theme_default_init(NULL, lv_color_hex(C4_ACCENT), lv_color_hex(C4_MUTED), true, &f4_text_18));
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
    lv_obj_set_scrollbar_mode(s_tile[i], LV_SCROLLBAR_MODE_OFF);
  }
  lv_obj_add_event_cb(s_tiles, tile_cb, LV_EVENT_VALUE_CHANGED, NULL);

  build_drive(s_tile[PAGE_DRIVE]);
  build_trip(s_tile[PAGE_TRIP]);
  build_battery(s_tile[PAGE_BATTERY]);
  build_tires(s_tile[PAGE_TIRES]);

  s_clock = ui4_label(s_screen, "", &f4_num_76, C4_VALUE);
  lv_obj_align(s_clock, LV_ALIGN_TOP_RIGHT, -14, 8);
  lv_obj_add_flag(s_clock, LV_OBJ_FLAG_HIDDEN);
  s_title = ui4_label(s_screen, "", &f4_text_24, C4_AMBER);
  lv_label_set_long_mode(s_title, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(s_title, LV_TEXT_ALIGN_RIGHT, 0);
  lv_timer_create(clock_timer, 1000, NULL);
  // Links, gespiegelt zur frueheren Anordnung: Zahnrad, Tag/Nacht, WLAN, K-CAN-Modul
  icon_button(s_screen, 7, ICO_GEAR, gear_cb);
  s_night_ico = icon_button(s_screen, 57, ICO_SUN, night_cb);
  s_wifi = ui4_label(s_screen, ICO_WIFI, &f4_icon_40, C4_RED);
  lv_obj_align(s_wifi, LV_ALIGN_TOP_MID, 132 - W / 2, 25 - lv_font_get_line_height(&f4_icon_40) / 2);
  s_kcan = ui4_label(s_screen, ICO_CAR, &f4_icon_40, C4_MUTED);
  lv_obj_align(s_kcan, LV_ALIGN_TOP_MID, 182 - W / 2, 25 - lv_font_get_line_height(&f4_icon_40) / 2);
  lv_obj_add_flag(s_kcan, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < PAGE_COUNT; i++)
    s_dot[i] = rect(s_screen, 196 + i * 21, 470, 9, 5, C4_MARK, 2);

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
    set_big("--", false);
    s_mode = "";
    ui4_set_text(d_elec, "");
    ring_set_target(RING_POWER_ZERO);
  }
  update_open();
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
    lv_obj_set_style_bg_color(bar, lv_color_hex(C4_TRACK), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(C4_ACCENT), LV_PART_INDICATOR);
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
