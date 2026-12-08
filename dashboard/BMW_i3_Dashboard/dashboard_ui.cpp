/*
 * dashboard_ui.cpp - Hauptbildschirm
 * ------------------------------------------------------------------------
 * Optik wie Surron-Combi-, Gekoo- und Yozma-Dashboard:
 *   - alle Messwerte knallweiss in eigenen, ziffernreduzierten Schriften
 *   - Einheiten und Beschriftungen gedaempft grau, kleiner
 *   - Farbe nur in Balken und Symbolen (Ampel), nie im Zahlentext
 *
 *   [Status]                              [CAN/MQTT] [Haus] [WLAN]
 *   Leistung                                          -1.47 kW
 *   [============ Balken: rot = Entnahme, gruen = Laden ===========]
 *   [ Akku-Symbol ]                                 [ 98.7 % ]
 *   [ 390.0 V ]                                      [ -3.8 A ]
 *   SOC HV 81.2 %      Zelle 4.061 V      Diff 4 mV
 *   [ Reichweite 102 km  ECO PRO+ ]   [ Akku -4 °C  ^-3 v-5 + Balken ]
 *   Außen -6.0 °C                         [12-V-Batteriesymbol] 14.1 V
 * ------------------------------------------------------------------------
 */
#include "dashboard_ui.h"
#include "battery_widget.h"
#include "dashboard_config.h"
#include "ui_lang.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define COL_GREEN   0x639922
#define COL_AMBER   0xEF9F27
#define COL_RED     0xE24B4A
#define COL_TEAL    0x1D9E75
#define COL_BLUE    0x3E8EDE
#define COL_BG      0x050505
#define COL_CARD_BG 0x111110
#define COL_TRACK   0x2c2c28
#define COL_MUTED   0x8a8a86
#define COL_TEXT    0xEDEBE3
#define COL_VALUE   0xFFFFFF

#define BATT_SEGMENTS 10

extern "C" const lv_font_t font_ui_14;
extern "C" const lv_font_t font_ui_20;
extern "C" const lv_font_t font_ui_24;
extern "C" const lv_font_t font_hero_64;   // Ziffern, %, C, -
extern "C" const lv_font_t font_val_40;    // Ziffern . - :
extern "C" const lv_font_t font_val_28;

static lv_obj_t *status_label;
static lv_obj_t *can_icon, *mqtt_icon, *home_icon, *wifi_icon;
static lv_obj_t *power_val, *power_bar;
static battery_widget_t batt;
static lv_obj_t *soc_int, *soc_frac, *soc_pct, *soc_dot;
static lv_obj_t *volt_val, *amp_val, *sub_label, *cell_val, *diff_val;
static lv_obj_t *range_val;
static lv_obj_t *temp_val, *temp_bar, *temp_hi;   // temp_hi: max und min, zweizeilig
static lv_obj_t *out_val, *vbat_val;
static lv_obj_t *out_prefix, *out_unit;   // Fusszeile links: Aussentemperatur oder Restladezeit

static bool g_waiting = true;
static const char *g_status_de = "BMW i3", *g_status_en = "BMW i3";
static uint32_t g_status_col = COL_MUTED;

// ---------------------------------------------------------------------
// Bausteine (wie im Surron-Combi-Dashboard)
// ---------------------------------------------------------------------
static lv_obj_t *card(lv_obj_t *parent) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_style_bg_color(c, lv_color_hex(COL_CARD_BG), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, 10, 0);
  lv_obj_set_style_pad_all(c, 8, 0);
  lv_obj_set_style_pad_row(c, 4, 0);
  lv_obj_set_width(c, LV_PCT(100));
  lv_obj_set_height(c, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

static lv_obj_t *row(lv_obj_t *parent, lv_flex_align_t main_align) {
  lv_obj_t *r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, main_align, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color,
                       const lv_font_t *baseline_ref = nullptr) {
  lv_obj_t *l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  if (baseline_ref) lv_obj_set_style_translate_y(l, font->base_line - baseline_ref->base_line, 0);
  return l;
}

static lv_obj_t *value_row(lv_obj_t *parent) {
  lv_obj_t *r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

// [Praefix] ZAHL [Einheit] auf gemeinsamer Grundlinie, gibt das Zahlen-Label zurueck
static lv_obj_t *add_value(lv_obj_t *row_obj, const char *prefix, const lv_font_t *num_font, const char *unit,
                           const lv_font_t *unit_font, const char *prefix_en = nullptr) {
  if (prefix) {
    lv_obj_t *p = label(row_obj, prefix, unit_font, COL_MUTED, num_font);
    lv_obj_set_style_pad_right(p, 6, 0);
    if (prefix_en) ui_tr_register(p, prefix, prefix_en);
  }
  lv_obj_t *num = label(row_obj, "--", num_font, COL_VALUE);
  if (unit) {
    lv_obj_t *u = label(row_obj, unit, unit_font, COL_MUTED, num_font);
    lv_obj_set_style_pad_left(u, 4, 0);
  }
  return num;
}

static lv_obj_t *style_bar(lv_obj_t *bar, int height, int radius) {
  lv_obj_set_size(bar, LV_PCT(100), height);
  lv_obj_set_style_bg_color(bar, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(bar, radius, 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(bar, radius, LV_PART_INDICATOR);
  return bar;
}

static void set_status_color(lv_obj_t *obj, bool ok) {
  lv_obj_set_style_text_color(obj, lv_color_hex(ok ? COL_GREEN : COL_RED), 0);
}

static void refresh_status() {
  if (g_waiting) {
    lv_label_set_text(status_label, ui_t("Warte auf WiCAN", "Waiting for WiCAN"));
    lv_obj_set_style_text_font(status_label, &font_ui_20, 0);
    lv_obj_set_style_text_color(status_label, lv_color_hex(COL_AMBER), 0);
  } else {
    lv_label_set_text(status_label, ui_t(g_status_de, g_status_en));
    lv_obj_set_style_text_font(status_label, &font_ui_24, 0);
    lv_obj_set_style_text_color(status_label, lv_color_hex(g_status_col), 0);
  }
}

// Nur neu zeichnen, wenn sich der Text aendert (Daten kommen alle 250 ms)
static void set_txt(lv_obj_t *l, const char *t) {
  if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

static void fmt(lv_obj_t *l, const i3_value_t &v, const char *f) {
  if (!v.valid) { set_txt(l, "--"); return; }
  char b[16];
  snprintf(b, sizeof(b), f, v.v);
  set_txt(l, b);
}

// ---------------------------------------------------------------------
// Aufbau
// ---------------------------------------------------------------------
void dashboard_ui_create(lv_obj_t *parent) {
  lv_obj_set_style_bg_color(parent, lv_color_hex(COL_BG), 0);
  lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(parent, 10, 0);
  lv_obj_set_style_pad_bottom(parent, 8, 0);
  lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_row(parent, 4, 0);

  // ---------------- Kopfzeile ----------------
  lv_obj_t *top = row(parent, LV_FLEX_ALIGN_SPACE_BETWEEN);
  lv_obj_set_style_min_height(top, 30, 0);
  lv_obj_set_style_pad_hor(top, 16, 0);   // Abstand zu den runden Displayecken
  status_label = label(top, "Warte auf WiCAN", &font_ui_20, COL_AMBER);

  lv_obj_t *icons = lv_obj_create(top);
  lv_obj_remove_style_all(icons);
  lv_obj_set_size(icons, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(icons, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(icons, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(icons, 9, 0);
  lv_obj_clear_flag(icons, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *cm = lv_obj_create(icons);
  lv_obj_remove_style_all(cm);
  lv_obj_set_size(cm, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(cm, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(cm, 0, 0);
  lv_obj_clear_flag(cm, LV_OBJ_FLAG_SCROLLABLE);
  can_icon = label(cm, "CAN", &font_ui_14, COL_RED);
  mqtt_icon = label(cm, "MQTT", &font_ui_14, COL_RED);
  home_icon = label(icons, LV_SYMBOL_HOME, &font_ui_20, COL_RED);
  wifi_icon = label(icons, LV_SYMBOL_WIFI, &font_ui_20, COL_RED);

  // ---------------- Leistung ----------------
  lv_obj_t *pbox = lv_obj_create(parent);
  lv_obj_remove_style_all(pbox);
  lv_obj_set_size(pbox, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(pbox, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(pbox, 8, 0);
  lv_obj_set_style_pad_hor(pbox, 4, 0);
  lv_obj_clear_flag(pbox, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *phead = row(pbox, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(phead, "Leistung", "Power", &font_ui_24, COL_MUTED);
  power_val = add_value(value_row(phead), NULL, &font_val_40, "kW", &font_ui_24);
  power_bar = lv_bar_create(pbox);
  style_bar(power_bar, 16, 8);
  lv_bar_set_range(power_bar, 0, POWER_SCALE_DRIVE_KW * 100);
  lv_bar_set_value(power_bar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(power_bar, lv_color_hex(COL_RED), LV_PART_INDICATOR);

  // ---------------- Akku ----------------
  lv_obj_t *bc = card(parent);
  lv_obj_set_style_pad_row(bc, 6, 0);
  lv_obj_t *socrow = row(bc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  battery_widget_create(&batt, socrow, 108, 52, BATT_SEGMENTS);

  lv_obj_t *sn = lv_obj_create(socrow);
  lv_obj_remove_style_all(sn);
  lv_obj_set_size(sn, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(sn, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(sn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  lv_obj_set_style_pad_column(sn, 4, 0);
  lv_obj_clear_flag(sn, LV_OBJ_FLAG_SCROLLABLE);
  soc_int = label(sn, "--", &font_hero_64, COL_TEXT);
  lv_obj_t *dot = lv_obj_create(sn);   // font_hero_64 hat keinen Punkt
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, 7, 7);
  lv_obj_set_style_radius(dot, 1, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_bottom(dot, 10, 0);
  soc_dot = dot;
  soc_frac = label(sn, "-", &font_hero_64, COL_TEXT);
  lv_obj_t *pct = label(sn, "%", &font_ui_20, COL_VALUE);
  lv_obj_set_style_pad_bottom(pct, 10, 0);
  lv_obj_set_style_pad_left(pct, 2, 0);
  soc_pct = pct;

  lv_obj_t *va = row(bc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  volt_val = add_value(value_row(va), NULL, &font_val_40, "V", &font_ui_24);
  amp_val = add_value(value_row(va), NULL, &font_val_40, "A", &font_ui_24);
  // SOC HV | mittlere Zellspannung | Spannungsdifferenz der Zellen
  lv_obj_t *subrow = row(bc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  sub_label = add_value(value_row(subrow), "SOC HV", &font_ui_20, "%", &font_ui_14);
  cell_val = add_value(value_row(subrow), "Zelle", &font_ui_20, "V", &font_ui_14, "Cell");
  diff_val = add_value(value_row(subrow), "Diff", &font_ui_20, "mV", &font_ui_14);

  // ---------------- Reichweite | Akku-Temperatur ----------------
  lv_obj_t *cards = lv_obj_create(parent);
  lv_obj_remove_style_all(cards);
  lv_obj_set_size(cards, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(cards, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(cards, 8, 0);
  lv_obj_clear_flag(cards, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *rc = card(cards);
  lv_obj_set_flex_grow(rc, 1);
  lv_obj_set_width(rc, 0);
  ui_tr_label(rc, "Reichweite", "Range", &font_ui_20, COL_MUTED);
  range_val = add_value(value_row(rc), NULL, &font_val_40, "km", &font_ui_20);
  // Hoechste Reichweite = ECO PRO+ (wie im Tacho, wenn ECO PRO+ aktiv ist)
  lv_obj_t *mode = label(rc, "ECO PRO+", &font_ui_14, COL_TEAL);
  lv_obj_set_style_pad_top(mode, 2, 0);

  lv_obj_t *tc = card(cards);
  lv_obj_set_flex_grow(tc, 1);
  lv_obj_set_width(tc, 0);
  ui_tr_label(tc, "Akku", "Battery", &font_ui_20, COL_MUTED);
  lv_obj_t *trow = row(tc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  lv_obj_set_flex_align(trow, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  temp_val = add_value(value_row(trow), NULL, &font_val_40, "°C", &font_ui_20);
  // Waermste und kaelteste Stelle im Akku (zweizeilig, rechts neben dem Mittelwert)
  temp_hi = label(trow, LV_SYMBOL_UP " --\n" LV_SYMBOL_DOWN " --", &font_ui_14, COL_MUTED);
  lv_obj_set_style_text_align(temp_hi, LV_TEXT_ALIGN_LEFT, 0);   // Pfeile untereinander, Zahlen dahinter
  lv_obj_set_style_text_line_space(temp_hi, -1, 0);
  lv_obj_set_style_pad_bottom(temp_hi, 5, 0);
  lv_obj_t *tsp = lv_obj_create(tc);   // Abstand, damit der Balken unten mit "ECO PRO+" abschliesst
  lv_obj_remove_style_all(tsp);
  lv_obj_set_size(tsp, 10, 8);
  temp_bar = lv_bar_create(tc);
  style_bar(temp_bar, 6, 3);
  lv_bar_set_range(temp_bar, -10, 50);
  lv_bar_set_value(temp_bar, -10, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(temp_bar, lv_color_hex(COL_MUTED), LV_PART_INDICATOR);

  // ---------------- Fusszeile ----------------
  lv_obj_t *bottom = row(parent, LV_FLEX_ALIGN_SPACE_BETWEEN);
  lv_obj_set_style_pad_hor(bottom, 8, 0);      // unten sind die Ecken weniger im Weg als oben
  lv_obj_set_style_pad_column(bottom, 12, 0);  // Mindestabstand, auch bei "Outside -18.5 °C"
  lv_obj_t *ovr = value_row(bottom);
  out_prefix = label(ovr, "", &font_ui_20, COL_MUTED, &font_val_28);
  lv_obj_set_style_pad_right(out_prefix, 6, 0);
  out_val = label(ovr, "--", &font_val_28, COL_VALUE);
  out_unit = label(ovr, "°C", &font_ui_20, COL_MUTED, &font_val_28);
  lv_obj_set_style_pad_left(out_unit, 4, 0);
  lv_label_set_text(out_prefix, ui_t("Außen", "Outside"));
  vbat_val = add_value(value_row(bottom), LV_SYMBOL_BATTERY_FULL, &font_val_28, "V", &font_ui_20);   // 12-V-Bordnetz

  battery_widget_set(&batt, 0, COL_GREEN);
  refresh_status();
}

// ---------------------------------------------------------------------
// Werte
// ---------------------------------------------------------------------
void dashboard_set_data(const i3_data_t *d) {
  // Status links oben
  if (!d->awake) {
    g_status_de = "Auto schläft"; g_status_en = "Car asleep";
    g_status_col = COL_MUTED;
  } else if (!d->responding) {
    g_status_de = "Keine Antwort"; g_status_en = "No response";
    g_status_col = COL_AMBER;
  } else if (d->charging) {
    g_status_de = "LADEN"; g_status_en = "CHARGING";
    g_status_col = COL_GREEN;
  } else {
    g_status_de = g_status_en = "BMW i3";
    g_status_col = COL_BLUE;
  }
  refresh_status();

  set_status_color(can_icon, d->responding);
  set_status_color(mqtt_icon, d->mqtt);
  set_status_color(home_icon, d->sta);

  // SOC
  if (d->soc.valid) {
    float p = d->soc.v < 0 ? 0 : (d->soc.v > 100 ? 100 : d->soc.v);
    int ip = (int)p, fp = (int)((p - ip) * 10.0f + 0.5f);
    if (fp >= 10) { fp = 0; ip++; }
    lv_label_set_text_fmt(soc_int, "%d", ip);
    lv_label_set_text_fmt(soc_frac, "%d", fp);
    // Hochgerechnet (Auto schlaeft beim Laden): "~" vor dem Prozentzeichen, Zahl etwas gedaempft
    uint32_t sc = d->soc_est ? 0xBDBBB3 : COL_TEXT;
    lv_obj_set_style_text_color(soc_int, lv_color_hex(sc), 0);
    lv_obj_set_style_text_color(soc_frac, lv_color_hex(sc), 0);
    lv_obj_set_style_bg_color(soc_dot, lv_color_hex(sc), 0);
    set_txt(soc_pct, d->soc_est ? "~%" : "%");
    battery_widget_set(&batt, p, battery_widget_color_for_percent(p));
    battery_widget_set_charging(&batt, d->charging, 0xB6F05A);   // Ladeanimation: naechster Balken pulsiert
  } else {
    lv_label_set_text(soc_int, "--");
    lv_label_set_text(soc_frac, "-");
  }

  fmt(volt_val, d->volt, "%.1f");
  fmt(amp_val, d->curr, fabsf(d->curr.v) >= 100 ? "%.0f" : "%.1f");

  fmt(sub_label, d->soc_hv, "%.1f");
  fmt(cell_val, d->c_avg, "%.2f");
  if (d->c_min.valid && d->c_max.valid)
    lv_label_set_text_fmt(diff_val, "%d", (int)lroundf((d->c_max.v - d->c_min.v) * 1000.0f));
  else
    lv_label_set_text(diff_val, "--");

  // Leistung: positiv = in den Akku (Laden/Rekuperation), negativ = Entnahme
  if (d->power.valid) {
    float kw = d->power.v;
    char b[16];
    snprintf(b, sizeof(b), fabsf(kw) >= 100 ? "%.0f" : fabsf(kw) >= 10 ? "%.1f" : "%.2f", kw);
    set_txt(power_val, b);
    bool in = kw > 0.05f;
    float mag = fabsf(kw);
    int scale = in ? (mag > POWER_SCALE_CHARGE_KW ? 50 : POWER_SCALE_CHARGE_KW)
                   : (mag > POWER_SCALE_DRIVE_KW ? 125 : POWER_SCALE_DRIVE_KW);
    lv_bar_set_range(power_bar, 0, scale * 100);
    lv_bar_set_value(power_bar, (int)(fminf(mag, (float)scale) * 100), LV_ANIM_ON);
    lv_obj_set_style_bg_color(power_bar, lv_color_hex(in ? COL_GREEN : COL_RED), LV_PART_INDICATOR);
  } else {
    lv_label_set_text(power_val, "--");
    lv_bar_set_value(power_bar, 0, LV_ANIM_OFF);
  }

  fmt(range_val, d->range, "%.0f");

  if (d->t_avg.valid) {
    char b[12];
    snprintf(b, sizeof(b), "%.0f", d->t_avg.v);
    if (!strcmp(b, "-0")) strcpy(b, "0");
    lv_label_set_text(temp_val, b);
    if (d->t_max.valid && d->t_min.valid)
      lv_label_set_text_fmt(temp_hi, LV_SYMBOL_UP " %d\n" LV_SYMBOL_DOWN " %d", (int)lroundf(d->t_max.v), (int)lroundf(d->t_min.v));
    float hi = d->t_max.valid ? d->t_max.v : d->t_avg.v;
    float lo = d->t_min.valid ? d->t_min.v : d->t_avg.v;
    uint32_t col = hi >= BATT_TEMP_RED_C ? COL_RED : (hi >= BATT_TEMP_AMBER_C || lo < BATT_TEMP_COLD_C) ? COL_AMBER : COL_GREEN;
    lv_bar_set_value(temp_bar, (int)lroundf(d->t_avg.v), LV_ANIM_ON);
    lv_obj_set_style_bg_color(temp_bar, lv_color_hex(col), LV_PART_INDICATOR);
  } else {
    lv_label_set_text(temp_val, "--");
  }

  // Fusszeile links: beim Laden die Restladezeit, sonst die Aussentemperatur
  if (d->charging && d->chg_remain.valid && d->chg_remain.v > 0) {
    int m = (int)d->chg_remain.v;
    lv_label_set_text(out_prefix, ui_t("Rest", "Left"));
    lv_label_set_text_fmt(out_val, "%d:%02d", m / 60, m % 60);
    lv_label_set_text(out_unit, "h");
  } else {
    lv_label_set_text(out_prefix, ui_t("Außen", "Outside"));
    fmt(out_val, d->out_t, "%.1f");
    lv_label_set_text(out_unit, "°C");
  }
  char vb[12];
  snprintf(vb, sizeof(vb), "%.1f", d->vbat);
  lv_label_set_text(vbat_val, vb);
}

void dashboard_refresh_lang() { refresh_status(); }

void dashboard_set_waiting(bool waiting) {
  if (g_waiting == waiting) return;
  g_waiting = waiting;
  refresh_status();
}

void dashboard_set_link_status(bool connected) {
  set_status_color(wifi_icon, connected);
  if (!connected) {
    set_status_color(can_icon, false);
    set_status_color(mqtt_icon, false);
    set_status_color(home_icon, false);
  }
}
