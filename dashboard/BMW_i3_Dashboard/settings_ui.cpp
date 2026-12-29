/*
 * settings_ui.cpp - siehe settings_ui.h
 * Optik wie im Surron-Combi-Dashboard (Karten, Buttons, modaler Zahlenblock).
 */
#include "settings_ui.h"
#include "battery_widget.h"
#include "dashboard_config.h"
#include "ui_lang.h"
#include <stdio.h>
#include <string.h>

extern "C" const lv_font_t font_ui_14;
extern "C" const lv_font_t font_ui_20;
extern "C" const lv_font_t font_ui_24;

#define COL_BG      0x050505
#define COL_CARD_BG 0x111110
#define COL_TRACK   0x2c2c28
#define COL_MUTED   0x8a8a86
#define COL_SUBTEXT 0xd3d1c7
#define COL_GREEN   0x639922
#define COL_AMBER   0xEF9F27
#define COL_TEAL    0x1D9E75
#define COL_RED     0xE24B4A

static lv_obj_t *s_settings = nullptr;
static lv_obj_t *s_dashboard = nullptr;

// Batterie-Details: Name links, Wert rechts
enum { D_SOH, D_CAP, D_CAPMM, D_CELLS, D_CELLAVG, D_TEMP, D_WINDOW, D_SOCHV,
       D_CHG, D_ACU, D_ACI, D_ACP, D_REST, D_COUNT };
static lv_obj_t *s_detail[D_COUNT];
static lv_obj_t *s_soh_bar, *s_cap_bar;

static lv_obj_t *s_wifi_dot, *s_wifi_status, *s_wifi_details;
static lv_obj_t *s_api_pin_label;
static char s_api_pin[12] = "";
static lv_obj_t *s_bright_pct;
static lv_obj_t *s_esp_batt_label;
static battery_widget_t s_esp_batt;
static lv_obj_t *s_vbus_dot, *s_vbus_status;
static lv_obj_t *s_shutdown_label;
static int s_shutdown_sec = 0;

static i3_data_t s_last;
static bool s_have_data = false;

static settings_brightness_cb_t s_on_brightness = nullptr;
static settings_shutdown_seconds_cb_t s_on_shutdown = nullptr;
static settings_api_pin_cb_t s_on_api_pin = nullptr;

void settings_ui_set_brightness_callback(settings_brightness_cb_t cb) { s_on_brightness = cb; }
void settings_ui_set_shutdown_seconds_callback(settings_shutdown_seconds_cb_t cb) { s_on_shutdown = cb; }
void settings_ui_set_api_pin_callback(settings_api_pin_cb_t cb) { s_on_api_pin = cb; }

// ---------------------------------------------------------------------
// Bausteine
// ---------------------------------------------------------------------
static lv_obj_t *card(lv_obj_t *parent) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_style_bg_color(c, lv_color_hex(COL_CARD_BG), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, 10, 0);
  lv_obj_set_style_pad_all(c, 10, 0);
  lv_obj_set_style_pad_row(c, 8, 0);
  lv_obj_set_width(c, LV_PCT(100));
  lv_obj_set_height(c, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  return l;
}

static lv_obj_t *section_title(lv_obj_t *parent, const char *de, const char *en) {
  return ui_tr_label(parent, de, en, &font_ui_20, COL_MUTED);
}

static lv_obj_t *row(lv_obj_t *parent, lv_flex_align_t main_align) {
  lv_obj_t *r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, main_align, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 10, 0);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

static lv_obj_t *detail_row(lv_obj_t *parent, const char *de, const char *en) {
  lv_obj_t *r = row(parent, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(r, de, en, &font_ui_20, COL_SUBTEXT);
  return label(r, "--", &font_ui_20, 0xFFFFFF);
}

static lv_obj_t *status_row(lv_obj_t *parent, lv_obj_t **dot_out, const char *text) {
  lv_obj_t *r = row(parent, LV_FLEX_ALIGN_START);
  lv_obj_t *dot = lv_obj_create(r);
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, 12, 12);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(COL_RED), 0);
  *dot_out = dot;
  return label(r, text, &font_ui_20, COL_SUBTEXT);
}

static lv_obj_t *wide_button(lv_obj_t *parent, const char *de, const char *en, uint32_t color, lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(parent);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
  lv_obj_set_style_radius(b, 10, 0);
  lv_obj_set_width(b, LV_PCT(100));
  lv_obj_set_height(b, 46);
  lv_obj_center(ui_tr_label(b, de, en, &font_ui_20, 0xFFFFFF));
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
  return b;
}

static lv_obj_t *slider(lv_obj_t *parent, int min, int max, int value, lv_event_cb_t cb) {
  lv_obj_t *s = lv_slider_create(parent);
  lv_obj_set_width(s, LV_PCT(90));
  lv_obj_set_style_pad_ver(s, 6, 0);
  lv_slider_set_range(s, min, max);
  lv_slider_set_value(s, value, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_style_bg_color(s, lv_color_hex(COL_TEAL), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB);
  lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, NULL);
  return s;
}

// ---------------------------------------------------------------------
// Callbacks
// ---------------------------------------------------------------------
static void back_cb(lv_event_t *e) {
  (void)e;
  if (s_dashboard) lv_scr_load(s_dashboard);
}

static void reconnect_cb(lv_event_t *e) {
  (void)e;
  wican_reconnect();
  lv_label_set_text(s_wifi_status, ui_t("Verbinde neu...", "Reconnecting..."));
}

static void brightness_cb(lv_event_t *e) {
  int v = lv_slider_get_value((lv_obj_t *)lv_event_get_target(e));
  lv_label_set_text_fmt(s_bright_pct, "%d%%", v * 100 / 255);
  if (s_on_brightness) s_on_brightness(v);
}

static void shutdown_label_update(int seconds) {
  s_shutdown_sec = seconds;
  if (seconds <= 0) lv_label_set_text(s_shutdown_label, ui_t("Aus", "Off"));
  else if (seconds % 60) lv_label_set_text_fmt(s_shutdown_label, ui_t("%d,5 min", "%d.5 min"), seconds / 60);
  else lv_label_set_text_fmt(s_shutdown_label, "%d min", seconds / 60);
}

static void shutdown_cb(lv_event_t *e) {
  int seconds = lv_slider_get_value((lv_obj_t *)lv_event_get_target(e)) * 30;
  shutdown_label_update(seconds);
  if (s_on_shutdown) s_on_shutdown(seconds);
}

// PIN: modaler Zahlenblock
static lv_obj_t *s_pin_modal = nullptr, *s_pin_ta = nullptr;

static void pin_close() {
  if (s_pin_modal) {
    lv_obj_del(s_pin_modal);
    s_pin_modal = s_pin_ta = nullptr;
  }
}

static void pin_ok_cb(lv_event_t *e) {
  (void)e;
  if (!s_pin_ta) return;
  strlcpy(s_api_pin, lv_textarea_get_text(s_pin_ta), sizeof(s_api_pin));   // als Text: fuehrende Nullen bleiben
  lv_label_set_text(s_api_pin_label, s_api_pin[0] ? s_api_pin : ui_t("(keiner)", "(none)"));
  wican_set_api_pin(s_api_pin);
  if (s_on_api_pin) s_on_api_pin(s_api_pin);
  pin_close();
}

static void pin_cancel_cb(lv_event_t *e) {
  (void)e;
  pin_close();
}

static void pin_edit_cb(lv_event_t *e) {
  (void)e;
  if (s_pin_modal) return;
  s_pin_modal = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_pin_modal);
  lv_obj_set_size(s_pin_modal, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(s_pin_modal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(s_pin_modal, LV_OPA_80, 0);
  lv_obj_clear_flag(s_pin_modal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(s_pin_modal, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_align(label(s_pin_modal, ui_t("API-PIN (leer = aus)", "API PIN (empty = off)"), &font_ui_20, 0xFFFFFF), LV_ALIGN_TOP_MID, 0, 14);
  s_pin_ta = lv_textarea_create(s_pin_modal);
  lv_obj_set_width(s_pin_ta, LV_PCT(70));
  lv_textarea_set_one_line(s_pin_ta, true);
  lv_textarea_set_accepted_chars(s_pin_ta, "0123456789");
  lv_textarea_set_max_length(s_pin_ta, 10);
  lv_textarea_set_text(s_pin_ta, s_api_pin);
  lv_obj_align(s_pin_ta, LV_ALIGN_TOP_MID, 0, 44);

  lv_obj_t *br = lv_obj_create(s_pin_modal);
  lv_obj_remove_style_all(br);
  lv_obj_set_size(br, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(br, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(br, 12, 0);
  lv_obj_align_to(br, s_pin_ta, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
  lv_obj_t *ok = lv_btn_create(br);
  lv_obj_set_style_bg_color(ok, lv_color_hex(COL_GREEN), 0);
  lv_obj_center(label(ok, "OK", &font_ui_20, 0xFFFFFF));
  lv_obj_add_event_cb(ok, pin_ok_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *cancel = lv_btn_create(br);
  lv_obj_set_style_bg_color(cancel, lv_color_hex(COL_TRACK), 0);
  lv_obj_center(label(cancel, ui_t("Abbrechen", "Cancel"), &font_ui_20, 0xFFFFFF));
  lv_obj_add_event_cb(cancel, pin_cancel_cb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *kb = lv_keyboard_create(s_pin_modal);
  lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
  lv_keyboard_set_textarea(kb, s_pin_ta);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
}

// ---------------------------------------------------------------------
// Aufbau
// ---------------------------------------------------------------------
void settings_ui_create(lv_obj_t *dashboard_screen, int initial_brightness, int initial_shutdown_sec,
                        const char *initial_api_pin) {
  s_dashboard = dashboard_screen;
  strlcpy(s_api_pin, initial_api_pin ? initial_api_pin : "", sizeof(s_api_pin));

  s_settings = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(s_settings, lv_color_hex(COL_BG), 0);
  lv_obj_set_style_bg_opa(s_settings, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(s_settings, 12, 0);
  lv_obj_set_flex_flow(s_settings, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s_settings, 10, 0);

  lv_obj_t *header = row(s_settings, LV_FLEX_ALIGN_SPACE_BETWEEN);
  label(header, "Details", &font_ui_24, 0xFFFFFF);
  lv_obj_t *back = lv_btn_create(header);
  lv_obj_set_style_shadow_width(back, 0, 0);
  lv_obj_set_style_bg_color(back, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_size(back, 44, 40);
  lv_obj_center(label(back, LV_SYMBOL_CLOSE, &font_ui_20, 0xFFFFFF));
  lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, NULL);

  // ---------------- Batterie ----------------
  lv_obj_t *bc = card(s_settings);
  section_title(bc, "Hochvoltbatterie", "HV battery");
  s_detail[D_SOH] = detail_row(bc, "SOH", "SOH");
  s_soh_bar = lv_bar_create(bc);
  lv_obj_set_size(s_soh_bar, LV_PCT(100), 6);
  lv_bar_set_range(s_soh_bar, 0, 100);
  lv_obj_set_style_bg_color(s_soh_bar, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_style_bg_opa(s_soh_bar, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_soh_bar, lv_color_hex(COL_GREEN), LV_PART_INDICATOR);
  s_detail[D_CAP] = detail_row(bc, "Kapazität", "Capacity");
  s_cap_bar = lv_bar_create(bc);
  lv_obj_set_size(s_cap_bar, LV_PCT(100), 6);
  lv_bar_set_range(s_cap_bar, 0, 1000);
  lv_obj_set_style_bg_color(s_cap_bar, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_style_bg_opa(s_cap_bar, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_cap_bar, lv_color_hex(COL_GREEN), LV_PART_INDICATOR);
  s_detail[D_CAPMM] = detail_row(bc, "Zellen min-max", "Cells min-max");
  s_detail[D_CELLS] = detail_row(bc, "Zellspannung", "Cell voltage");
  s_detail[D_CELLAVG] = detail_row(bc, "Mittel / Diff", "Avg / diff");
  s_detail[D_TEMP] = detail_row(bc, "Temperatur", "Temperature");
  s_detail[D_SOCHV] = detail_row(bc, "SOC HV (brutto)", "SOC HV (gross)");
  s_detail[D_WINDOW] = detail_row(bc, "SOC-Fenster", "SOC window");

  // ---------------- Laden ----------------
  lv_obj_t *cc = card(s_settings);
  section_title(cc, "Laden", "Charging");
  s_detail[D_CHG] = detail_row(cc, "Status", "Status");
  s_detail[D_ACU] = detail_row(cc, "Spannung (AC: L1)", "Voltage (AC: L1)");
  s_detail[D_ACI] = detail_row(cc, "Strom (AC: L1)", "Current (AC: L1)");
  s_detail[D_ACP] = detail_row(cc, "Leistung", "Power");
  s_detail[D_REST] = detail_row(cc, "Restladezeit", "Time left");

  // ---------------- WiCAN ----------------
  lv_obj_t *wc = card(s_settings);
  section_title(wc, "WiCAN (WLAN)", "WiCAN (Wi-Fi)");
  s_wifi_status = status_row(wc, &s_wifi_dot, ui_t("Nicht verbunden", "Not connected"));
  s_wifi_details = label(wc, "Hotspot: " WICAN_AP_SSID, &font_ui_14, COL_MUTED);
  lv_obj_set_width(s_wifi_details, lv_pct(100));
  lv_label_set_long_mode(s_wifi_details, LV_LABEL_LONG_WRAP);
  wide_button(wc, "Neu verbinden", "Reconnect", COL_TEAL, reconnect_cb);

  // ---------------- API-PIN ----------------
  lv_obj_t *pc = card(s_settings);
  section_title(pc, "API-PIN (WiCAN)", "API PIN (WiCAN)");
  lv_obj_t *hint = ui_tr_label(pc, "Optional. Muss in der WiCAN-Weboberfläche identisch eingetragen sein.",
                               "Optional. Must match the PIN in the WiCAN web interface.", &font_ui_14, COL_MUTED);
  lv_obj_set_width(hint, LV_PCT(100));
  lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
  lv_obj_t *pr = row(pc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  label(pr, "PIN", &font_ui_20, COL_SUBTEXT);
  lv_obj_t *prr = row(pr, LV_FLEX_ALIGN_END);
  lv_obj_set_width(prr, LV_SIZE_CONTENT);
  lv_obj_set_style_pad_column(prr, 14, 0);
  s_api_pin_label = label(prr, s_api_pin[0] ? s_api_pin : ui_t("(keiner)", "(none)"), &font_ui_20, 0xFFFFFF);
  lv_obj_t *eb = lv_btn_create(prr);
  lv_obj_set_style_shadow_width(eb, 0, 0);
  lv_obj_set_style_bg_color(eb, lv_color_hex(COL_TRACK), 0);
  lv_obj_set_size(eb, 96, 40);
  lv_obj_center(ui_tr_label(eb, "Ändern", "Change", &font_ui_20, 0xFFFFFF));
  lv_obj_add_event_cb(eb, pin_edit_cb, LV_EVENT_CLICKED, NULL);

  // ---------------- Helligkeit ----------------
  lv_obj_t *hc = card(s_settings);
  lv_obj_set_flex_align(hc, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
  lv_obj_t *hh = row(hc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  section_title(hh, "Helligkeit", "Brightness");
  s_bright_pct = label(hh, "", &font_ui_20, 0xFFFFFF);
  lv_label_set_text_fmt(s_bright_pct, "%d%%", initial_brightness * 100 / 255);
  slider(hc, 20, 255, initial_brightness, brightness_cb);

  // ---------------- Display-Akku ----------------
  lv_obj_t *ac = card(s_settings);
  section_title(ac, "Display-Akku", "Display battery");
  lv_obj_t *ar = row(ac, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_column(ar, 14, 0);
  battery_widget_create(&s_esp_batt, ar, 64, 30, 5);
  s_esp_batt_label = label(ar, "--  --.-- V", &font_ui_20, COL_SUBTEXT);
  battery_widget_set(&s_esp_batt, 0, COL_GREEN);

  // ---------------- Nachlaufzeit ----------------
  lv_obj_t *sc = card(s_settings);
  lv_obj_set_flex_align(sc, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
  section_title(sc, "Nachlaufzeit", "Auto power-off");
  s_vbus_status = status_row(sc, &s_vbus_dot, ui_t("USB: unbekannt", "USB: unknown"));
  lv_obj_t *sh = row(sc, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(sh, "Abschalten nach USB-Verlust", "Switch off after USB loss", &font_ui_14, COL_MUTED);
  s_shutdown_label = label(sh, "", &font_ui_20, 0xFFFFFF);
  shutdown_label_update(initial_shutdown_sec);
  slider(sc, 0, 10, initial_shutdown_sec / 30, shutdown_cb);
  ui_tr_label(sc, "0 min = nie automatisch abschalten", "0 min = never switch off automatically", &font_ui_14, COL_MUTED);
}

// ---------------------------------------------------------------------
// Aktualisierung
// ---------------------------------------------------------------------
static void set_detail(int id, const char *text) { lv_label_set_text(s_detail[id], text); }

static void apply_data() {
  if (!s_have_data || !s_detail[0]) return;
  const i3_data_t &d = s_last;
  char b[48];

  if (d.soh.valid) {
    snprintf(b, sizeof(b), "%.0f %%", d.soh.v);
    set_detail(D_SOH, b);
    lv_bar_set_value(s_soh_bar, (int)d.soh.v, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_soh_bar, lv_color_hex(d.soh.v < 70 ? COL_RED : d.soh.v < 80 ? COL_AMBER : COL_GREEN),
                              LV_PART_INDICATOR);
  }
  if (d.cap.valid) {
    // Bezug: Brutto-Kapazitaet neu (60 / 94 / 120 Ah je nach Batterie)
    int nom = d.nom_ah > 0 ? d.nom_ah : (d.cap.v > 100 ? 120 : d.cap.v > 65 ? 94 : 60);   // vom WiCAN (Einstellung/Automatik)
    float q = d.cap.v / nom;
    snprintf(b, sizeof(b), ui_t("%.1f Ah (%d %% von %d)", "%.1f Ah (%d %% of %d)"), d.cap.v, (int)(q * 100 + 0.5f), nom);
    set_detail(D_CAP, b);
    lv_bar_set_value(s_cap_bar, (int)(q * 1000), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_cap_bar, lv_color_hex(q < 0.7f ? COL_RED : q < 0.8f ? COL_AMBER : COL_GREEN), LV_PART_INDICATOR);
  }
  if (d.cap_min.valid && d.cap_max.valid) {
    snprintf(b, sizeof(b), "%.1f - %.1f Ah", d.cap_min.v, d.cap_max.v);
    set_detail(D_CAPMM, b);
  }
  if (d.c_min.valid && d.c_max.valid) {
    snprintf(b, sizeof(b), "%.3f - %.3f V", d.c_min.v, d.c_max.v);
    set_detail(D_CELLS, b);
    if (d.c_avg.valid) {
      snprintf(b, sizeof(b), "%.3f V / %d mV", d.c_avg.v, (int)((d.c_max.v - d.c_min.v) * 1000.0f + 0.5f));
      set_detail(D_CELLAVG, b);
    }
  }
  if (d.t_min.valid && d.t_max.valid) {
    snprintf(b, sizeof(b), "%.1f / %.1f °C", d.t_min.v, d.t_max.v);
    set_detail(D_TEMP, b);
  }
  if (d.soc_hv.valid) { snprintf(b, sizeof(b), "%.1f %%", d.soc_hv.v); set_detail(D_SOCHV, b); }
  if (d.soc_min.valid && d.soc_max.valid) {
    snprintf(b, sizeof(b), "%.1f - %.1f %%", d.soc_min.v, d.soc_max.v);
    set_detail(D_WINDOW, b);
  }
  set_detail(D_CHG, !d.charging ? ui_t("lädt nicht", "not charging") : d.dc ? ui_t("lädt (DC)", "charging (DC)") : ui_t("lädt (AC)", "charging (AC)"));
  i3_value_t cu = d.dc ? d.volt : d.ac_volt, ci = d.dc ? d.curr : d.ac_curr;
  if (cu.valid) { snprintf(b, sizeof(b), "%.0f V", cu.v); set_detail(D_ACU, b); }
  if (ci.valid) { snprintf(b, sizeof(b), "%.1f A", ci.v); set_detail(D_ACI, b); }
  if (d.ac_power.valid) { snprintf(b, sizeof(b), "%.2f kW", d.ac_power.v); set_detail(D_ACP, b); }
  if (d.chg_remain.valid && d.chg_remain.v > 0) {
    int m = (int)d.chg_remain.v;
    snprintf(b, sizeof(b), "%d:%02d h", m / 60, m % 60);
    set_detail(D_REST, b);
  } else {
    set_detail(D_REST, "--");
  }
}

void settings_ui_set_data(const i3_data_t *d) {
  s_last = *d;
  s_have_data = true;
  if (s_settings && lv_scr_act() == s_settings) apply_data();
}

// nach ui_set_lang(): veraenderliche Texte neu setzen
void settings_ui_refresh_lang() {
  if (!s_settings) return;
  lv_label_set_text(s_api_pin_label, s_api_pin[0] ? s_api_pin : ui_t("(keiner)", "(none)"));
  shutdown_label_update(s_shutdown_sec);
  settings_ui_refresh();
}

void settings_ui_toggle() {
  if (!s_settings || !s_dashboard) return;
  if (lv_scr_act() == s_settings) {
    pin_close();
    lv_scr_load(s_dashboard);
  } else {
    lv_scr_load(s_settings);
    apply_data();
    settings_ui_refresh();
  }
}

void settings_ui_refresh() {
  if (!s_settings || lv_scr_act() != s_settings) return;
  bool wifi = wican_is_connected();
  lv_obj_set_style_bg_color(s_wifi_dot, lv_color_hex(wifi ? COL_GREEN : COL_RED), 0);
  char b[160];
  if (wifi && wican_pin_rejected()) {
    lv_label_set_text(s_wifi_status, ui_t("API-PIN falsch", "Wrong API PIN"));
    lv_obj_set_style_bg_color(s_wifi_dot, lv_color_hex(COL_AMBER), 0);
  } else if (wifi) {
    snprintf(b, sizeof(b), ui_t("Verbunden  %d dBm", "Connected  %d dBm"), wican_rssi());
    lv_label_set_text(s_wifi_status, b);
  } else {
    int st = wican_wifi_status();
    if (st == 1)        // WL_NO_SSID_AVAIL
      lv_label_set_text(s_wifi_status, ui_t("Hotspot nicht gefunden", "Hotspot not found"));
    else if (st == 4)   // WL_CONNECT_FAILED
      lv_label_set_text(s_wifi_status, ui_t("Anmeldung abgelehnt", "Login rejected"));
    else
      lv_label_set_text(s_wifi_status, ui_t("Nicht verbunden", "Not connected"));
  }
  if (wifi && wican_via_home()) {
    snprintf(b, sizeof(b), ui_t("Heim-WLAN %s   WiCAN %s", "Home Wi-Fi %s   WiCAN %s"), wican_home_ssid(),
             wican_target().c_str());
  } else if (wifi && s_have_data) {
    snprintf(b, sizeof(b), "Hotspot: " WICAN_AP_SSID "   IP: %s   WiCAN %s", wican_ip().c_str(), s_last.fw);
  } else {
    // Ergebnis der letzten Suche: sieht das Display den Hotspot ueberhaupt?
    int n = wican_scan_count(), ch = wican_scan_channel();
    if (n < 0) snprintf(b, sizeof(b), "Hotspot: " WICAN_AP_SSID " - %s", ui_t("suche...", "scanning..."));
    else if (ch > 0) {
      // Warum klappt die Anmeldung nicht? Grund vom WLAN-Treiber
      int r = wican_fail_reason();
      const char *why;
      if (wican_associated()) why = ui_t("Passwort ok, warte auf IP-Adresse", "password ok, waiting for IP address");
      else if (r == 15 || r == 202 || r == 204 || r == 23)
        why = ui_t("Passwort falsch? (Hotspot-Passwort im WiCAN prüfen)", "wrong password? (check hotspot password in WiCAN)");
      else if (r == 210 || r == 211)
        why = ui_t("Verschlüsselung passt nicht", "security mode mismatch");
      else if (r == 200 || r == 205 || r == 2 || r == 4 || r == 203)
        why = ui_t("keine Antwort, Signal zu schwach?", "no response, signal too weak?");
      else if (r == 201) why = ui_t("Hotspot verschwunden (WiCAN schläft?)", "hotspot gone (WiCAN asleep?)");
      else if (r == 0) why = ui_t("Anmeldung läuft...", "connecting...");
      else why = ui_t("Anmeldung fehlgeschlagen", "login failed");
      snprintf(b, sizeof(b), ui_t(WICAN_AP_SSID " gefunden: %d dBm, Kanal %d, Sicherheit %d\n%s (Code %d)",
                                  WICAN_AP_SSID " found: %d dBm, channel %d, security %d\n%s (code %d)"),
               wican_scan_rssi(), ch, wican_scan_auth(), why, r);
    }
    else if (wican_home_ssid()[0])
      snprintf(b, sizeof(b), ui_t(WICAN_AP_SSID " nicht sichtbar, verbinde mit Heim-WLAN %s",
                                  WICAN_AP_SSID " not visible, connecting to home Wi-Fi %s"), wican_home_ssid());
    else
      snprintf(b, sizeof(b), ui_t(WICAN_AP_SSID " nicht sichtbar (%d WLANs) - einmal beim Auto verbinden, dann klappt's auch im Haus",
                                  WICAN_AP_SSID " not visible (%d networks) - connect once near the car, then it works indoors too"), n);
  }
  lv_label_set_text(s_wifi_details, b);
}

void settings_ui_set_esp_battery(int percent, float volts, bool charging) {
  if (!s_esp_batt_label) return;
  char b[48];
  const char *chg = charging ? ui_t("  (lädt)", "  (charging)") : "";
  if (percent >= 0) snprintf(b, sizeof(b), "%d%%  %.2f V%s", percent, volts, chg);
  else snprintf(b, sizeof(b), "--  %.2f V%s", volts, chg);
  lv_label_set_text(s_esp_batt_label, b);
  float p = percent >= 0 ? (float)percent : 0.0f;
  battery_widget_set(&s_esp_batt, p, battery_widget_color_for_percent(p));
}

void settings_ui_set_vbus_state(bool vbus_in, int seconds_left) {
  if (!s_vbus_status) return;
  lv_obj_set_style_bg_color(s_vbus_dot, lv_color_hex(vbus_in ? COL_GREEN : COL_RED), 0);
  if (vbus_in) lv_label_set_text(s_vbus_status, ui_t("USB: erkannt", "USB: present"));
  else if (seconds_left >= 0)
    lv_label_set_text_fmt(s_vbus_status, ui_t("USB: weg - schaltet in %u:%02u ab", "USB: lost - off in %u:%02u"),
                          (unsigned)seconds_left / 60, (unsigned)seconds_left % 60);
  else lv_label_set_text(s_vbus_status, ui_t("USB: nicht erkannt", "USB: not detected"));
}
