/*
 * ui4_settings.cpp - Einstellungsseite (Zahnrad): Helligkeit, Verbindung, API-PIN, Anzeige
 */
#include "ui4.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *s_main, *s_scr;
static ui4_settings_t *s_set;
static ui4_settings_cb_t s_cb;
static lv_obj_t *s_day_pct, *s_night_pct, *s_dot, *s_status, *s_detail, *s_links, *s_pin, *s_wican_fw, *s_kcan_fw;
static i3_data_t s_d;
static bool s_have = false;

static lv_obj_t *card(const char *de, const char *en) {
  lv_obj_t *c = lv_obj_create(s_scr);
  lv_obj_remove_style_all(c);
  lv_obj_set_width(c, LV_PCT(100));
  lv_obj_set_height(c, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(c, lv_color_hex(0x181818), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, 12, 0);
  lv_obj_set_style_pad_all(c, 14, 0);
  lv_obj_set_style_pad_row(c, 12, 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  if (de) ui_tr_label(c, de, en, &f4_text_24, C4_VALUE);
  return c;
}

static lv_obj_t *row(lv_obj_t *p, lv_flex_align_t a) {
  lv_obj_t *r = lv_obj_create(p);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, a, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 12, 0);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

static lv_obj_t *button(lv_obj_t *p, int w, uint32_t color, lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(p);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
  lv_obj_set_style_radius(b, 10, 0);
  lv_obj_set_size(b, w, 52);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
  return b;
}

static lv_obj_t *wrap_text(lv_obj_t *l) {
  lv_obj_set_width(l, LV_PCT(100));
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

// ---------------------------------------------------------------------
// Helligkeit
// ---------------------------------------------------------------------
static void bright_cb(lv_event_t *e) {
  lv_obj_t *s = (lv_obj_t *)lv_event_get_target(e);
  bool night = lv_event_get_user_data(e) != NULL;
  int v = lv_slider_get_value(s);
  (night ? s_set->bright_night : s_set->bright_day) = v;
  lv_label_set_text_fmt(night ? s_night_pct : s_day_pct, "%d %%", v);
  // Vorschau mit dem gerade bewegten Regler; gespeichert wird erst beim Loslassen (Flash)
  ui4_settings_t pre = *s_set;
  pre.night = night;
  bool done = lv_event_get_code(e) == LV_EVENT_RELEASED;
  s_cb(done ? s_set : &pre, done);
}

static lv_obj_t *slider(lv_obj_t *c, const char *de, const char *en, int value, bool night) {
  lv_obj_t *h = row(c, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(h, de, en, &f4_text_24, C4_MUTED);
  lv_obj_t *pct = ui4_label(h, "", &f4_text_24, C4_VALUE);
  lv_label_set_text_fmt(pct, "%d %%", value);
  lv_obj_t *s = lv_slider_create(c);
  lv_obj_set_width(s, LV_PCT(94));
  lv_obj_set_height(s, 14);
  lv_obj_set_style_align(s, LV_ALIGN_CENTER, 0);
  lv_obj_set_style_translate_x(s, 12, 0);
  lv_obj_set_style_pad_all(s, 8, LV_PART_KNOB);
  lv_obj_set_ext_click_area(s, 14);
  lv_slider_set_range(s, s_set->soft_dim ? 15 : 5, 100);
  lv_slider_set_value(s, value, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s, lv_color_hex(C4_TRACK), 0);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s, lv_color_hex(C4_ACCENT), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB);
  void *ud = night ? (void *)1 : NULL;
  lv_obj_add_event_cb(s, bright_cb, LV_EVENT_VALUE_CHANGED, ud);
  lv_obj_add_event_cb(s, bright_cb, LV_EVENT_RELEASED, ud);
  lv_obj_t *gap = row(c, LV_FLEX_ALIGN_START);
  lv_obj_set_height(gap, 2);
  return pct;
}

// ---------------------------------------------------------------------
// API-PIN (modaler Zahlenblock)
// ---------------------------------------------------------------------
static lv_obj_t *s_modal, *s_ta;

static void pin_text() {
  ui4_set_text(s_pin, s_set->api_pin[0] ? s_set->api_pin : ui_t("keine", "none"));
}

static void pin_close() {
  if (s_modal) lv_obj_del_async(s_modal);        // wird aus einem eigenen Ereignis aufgerufen
  s_modal = s_ta = NULL;
}

static void pin_ok_cb(lv_event_t *e) {
  (void)e;
  if (!s_ta) return;
  snprintf(s_set->api_pin, sizeof(s_set->api_pin), "%s", lv_textarea_get_text(s_ta));
  pin_text();
  s_cb(s_set, true);
  pin_close();
}

static void pin_cancel_cb(lv_event_t *e) { (void)e; pin_close(); }

static void pin_edit_cb(lv_event_t *e) {
  (void)e;
  if (s_modal) return;
  s_modal = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_modal);
  lv_obj_set_size(s_modal, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(s_modal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(s_modal, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_modal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_align(ui4_label(s_modal, ui_t("API-PIN (leer = aus)", "API PIN (empty = off)"), &f4_text_24, C4_VALUE),
               LV_ALIGN_TOP_MID, 0, 16);
  s_ta = lv_textarea_create(s_modal);
  lv_obj_set_width(s_ta, 300);
  lv_obj_set_style_text_font(s_ta, &f4_text_24, 0);
  lv_textarea_set_one_line(s_ta, true);
  lv_textarea_set_accepted_chars(s_ta, "0123456789");
  lv_textarea_set_max_length(s_ta, 10);
  lv_textarea_set_text(s_ta, s_set->api_pin);
  lv_obj_align(s_ta, LV_ALIGN_TOP_MID, 0, 54);
  lv_obj_t *cancel = button(s_modal, 180, C4_TRACK, pin_cancel_cb);
  lv_obj_align(cancel, LV_ALIGN_TOP_MID, -98, 122);
  lv_obj_center(ui4_label(cancel, ui_t("Abbrechen", "Cancel"), &f4_text_24, C4_VALUE));
  lv_obj_t *ok = button(s_modal, 180, 0x1D5C9E, pin_ok_cb);
  lv_obj_align(ok, LV_ALIGN_TOP_MID, 98, 122);
  lv_obj_center(ui4_label(ok, ui_t("Speichern", "Save"), &f4_text_24, C4_VALUE));
  lv_obj_t *kb = lv_keyboard_create(s_modal);
  lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
  lv_keyboard_set_textarea(kb, s_ta);
  lv_obj_set_size(kb, 480, 280);
  lv_obj_set_style_text_font(kb, &lv_font_montserrat_24, LV_PART_ITEMS);   // enthaelt die Tastensymbole
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
}

// ---------------------------------------------------------------------
static void back_cb(lv_event_t *e) { (void)e; ui4_toggle_settings(); }

static void reconnect_cb(lv_event_t *e) {
  (void)e;
  wican_reconnect();
  ui4_set_text(s_status, ui_t("Verbinde neu...", "Reconnecting..."));
}

static void flip_cb(lv_event_t *e) {
  s_set->flipped = lv_obj_has_state((lv_obj_t *)lv_event_get_target(e), LV_STATE_CHECKED);
  s_cb(s_set, true);
}

static void auto_night_cb(lv_event_t *e) {
  s_set->auto_night = lv_obj_has_state((lv_obj_t *)lv_event_get_target(e), LV_STATE_CHECKED);
  s_cb(s_set, true);
}

static lv_obj_t *toggle(lv_obj_t *r, bool on, lv_event_cb_t cb) {
  lv_obj_t *sw = lv_switch_create(r);
  lv_obj_set_size(sw, 72, 38);
  lv_obj_set_style_bg_color(sw, lv_color_hex(C4_TRACK), 0);
  lv_obj_set_style_bg_color(sw, lv_color_hex(C4_ACCENT), LV_PART_INDICATOR | LV_STATE_CHECKED);
  if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);
  return sw;
}

static lv_obj_t *info_row(lv_obj_t *c, const char *de, const char *en, const char *value) {
  lv_obj_t *r = row(c, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(r, de, en, &f4_text_18, C4_MUTED);
  return ui4_label(r, value, &f4_text_24, C4_VALUE);
}

void ui4_settings_create(lv_obj_t *main_screen, ui4_settings_t *set, ui4_settings_cb_t cb) {
  s_main = main_screen;
  s_set = set;
  s_cb = cb;
  s_scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(s_scr, lv_color_hex(C4_BG), 0);
  lv_obj_set_style_bg_opa(s_scr, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(s_scr, 14, 0);
  lv_obj_set_style_pad_row(s_scr, 12, 0);
  lv_obj_set_flex_flow(s_scr, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scroll_dir(s_scr, LV_DIR_VER);

  lv_obj_t *h = row(s_scr, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(h, "Einstellungen", "Settings", &f4_text_24, C4_VALUE);
  lv_obj_t *x = button(h, 64, C4_TRACK, back_cb);
  lv_obj_center(ui4_label(x, ICO_CLOSE, &f4_text_24, C4_VALUE));

  lv_obj_t *c = card("Helligkeit", "Brightness");
  s_day_pct = slider(c, "Tag", "Day", s_set->bright_day, false);
  s_night_pct = slider(c, "Nacht", "Night", s_set->bright_night, true);
  lv_obj_t *ar = row(c, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(ar, "Nacht bei Fahrlicht", "Night with headlights", &f4_text_24, C4_VALUE);
  toggle(ar, s_set->auto_night, auto_night_cb);
  wrap_text(ui_tr_label(c, "Schaltet auf Nacht, sobald Stand- oder Abblendlicht leuchtet. Braucht das K-CAN-Modul. "
                           "Sonne/Mond gilt bis zur nächsten Änderung am Licht.",
                        "Switches to night as soon as parking lights or low beams are on. Needs the K-CAN module. "
                        "Sun/moon applies until the lights change.", &f4_text_18, C4_MUTED));
  if (s_set->soft_dim)
    wrap_text(ui_tr_label(c, "Dieses Board kann das Backlight nicht dimmen. Dunkler wird nur der Bildinhalt.",
                          "This board cannot dim the backlight. Only the picture gets darker.", &f4_text_18, C4_MUTED));

  c = card("Verbindung", "Connection");
  lv_obj_t *r = row(c, LV_FLEX_ALIGN_START);
  s_dot = lv_obj_create(r);
  lv_obj_remove_style_all(s_dot);
  lv_obj_set_size(s_dot, 14, 14);
  lv_obj_set_style_radius(s_dot, 7, 0);
  lv_obj_set_style_bg_opa(s_dot, LV_OPA_COVER, 0);
  s_status = ui4_label(r, "", &f4_text_24, C4_VALUE);
  s_detail = wrap_text(ui4_label(c, "", &f4_text_18, C4_MUTED));
  s_links = wrap_text(ui4_label(c, "", &f4_text_18, C4_MUTED));
  lv_obj_t *b = button(c, LV_PCT(100), 0x1D5C9E, reconnect_cb);
  lv_obj_center(ui_tr_label(b, "Neu verbinden", "Reconnect", &f4_text_24, C4_VALUE));

  c = card(NULL, NULL);
  r = row(c, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(r, "API-PIN", "API PIN", &f4_text_24, C4_VALUE);
  lv_obj_t *rr = row(r, LV_FLEX_ALIGN_END);
  lv_obj_set_width(rr, LV_SIZE_CONTENT);
  s_pin = ui4_label(rr, "", &f4_text_24, C4_MUTED);
  b = button(rr, 120, C4_TRACK, pin_edit_cb);
  lv_obj_center(ui_tr_label(b, "Ändern", "Change", &f4_text_24, C4_VALUE));
  wrap_text(ui_tr_label(c, "Nur nötig, wenn in der WiCAN-Weboberfläche eine PIN eingetragen ist.",
                        "Only needed if a PIN is set in the WiCAN web interface.", &f4_text_18, C4_MUTED));

  c = card(NULL, NULL);
  r = row(c, LV_FLEX_ALIGN_SPACE_BETWEEN);
  ui_tr_label(r, "Anzeige um 180° drehen", "Rotate display by 180°", &f4_text_24, C4_VALUE);
  toggle(r, s_set->flipped, flip_cb);

  // Versionen: Board (V4 dimmt das Backlight, V3 nur den Bildinhalt), Firmware von Display und WiCAN
  c = card("Info", "Info");
  info_row(c, "Board", "Board", s_set->board);
  info_row(c, "Display-Firmware", "Display firmware", DISP_FW_VERSION);
  s_wican_fw = info_row(c, "WiCAN-Firmware", "WiCAN firmware", "--");
  s_kcan_fw = info_row(c, "K-CAN-Modul", "K-CAN module", "--");

  ui4_settings_refresh_lang();
}

void ui4_settings_set_data(const i3_data_t *d) {
  s_d = *d;
  s_have = true;
}

void ui4_settings_refresh_lang() {
  if (!s_scr) return;
  pin_text();
  ui4_refresh_settings();
}

void ui4_toggle_settings() {
  if (lv_scr_act() == s_scr) {
    pin_close();
    lv_scr_load(s_main);
  } else {
    lv_obj_scroll_to_y(s_scr, 0, LV_ANIM_OFF);
    lv_scr_load(s_scr);
    ui4_refresh_settings();
  }
}

void ui4_refresh_settings() {
  if (!s_scr || lv_scr_act() != s_scr) return;
  char b[192];
  bool ok = wican_is_connected();
  uint32_t col = ok ? C4_GREEN : C4_RED;
  if (ok && wican_pin_rejected()) {
    ui4_set_text(s_status, ui_t("API-PIN falsch", "Wrong API PIN"));
    col = C4_AMBER;
  } else if (ok) {
    snprintf(b, sizeof(b), ui_t("Verbunden, %d dBm", "Connected, %d dBm"), wican_rssi());
    ui4_set_text(s_status, b);
  } else ui4_set_text(s_status, ui_t("Nicht verbunden", "Not connected"));
  lv_obj_set_style_bg_color(s_dot, lv_color_hex(col), 0);

  if (ok && wican_via_home())
    snprintf(b, sizeof(b), ui_t("Heim-WLAN %s, WiCAN %s", "Home Wi-Fi %s, WiCAN %s"), wican_home_ssid(),
             wican_target().c_str());
  else if (ok) snprintf(b, sizeof(b), "Hotspot " WICAN_AP_SSID ", IP %s", wican_ip().c_str());
  else {
    int n = wican_scan_count(), r = wican_fail_reason();
    if (n < 0) snprintf(b, sizeof(b), "%s", ui_t("Suche Hotspot " WICAN_AP_SSID "...", "Looking for hotspot " WICAN_AP_SSID "..."));
    else if (wican_scan_channel() > 0 && (r == 15 || r == 202 || r == 204 || r == 23))
      snprintf(b, sizeof(b), ui_t("Hotspot " WICAN_AP_SSID " gefunden, aber das Passwort stimmt nicht (Code %d).",
                                  "Hotspot " WICAN_AP_SSID " found, but the password is wrong (code %d)."), r);
    else if (wican_scan_channel() > 0)
      snprintf(b, sizeof(b), ui_t("Hotspot " WICAN_AP_SSID " gefunden (%d dBm), Anmeldung läuft. Letzter Code %d.",
                                  "Hotspot " WICAN_AP_SSID " found (%d dBm), connecting. Last code %d."), wican_scan_rssi(), r);
    else
      snprintf(b, sizeof(b), ui_t("Hotspot " WICAN_AP_SSID " nicht gefunden (%d andere Netze). Ist der WiCAN wach?",
                                  "Hotspot " WICAN_AP_SSID " not found (%d other networks). Is the WiCAN awake?"), n);
  }
  ui4_set_text(s_detail, b);

  if (s_have)
    snprintf(b, sizeof(b), ui_t("WiCAN: Auto %s, MQTT %s, Heim-WLAN %s", "WiCAN: car %s, MQTT %s, home Wi-Fi %s"),
             s_d.responding ? ui_t("antwortet", "responding") : ui_t("antwortet nicht", "not responding"),
             s_d.mqtt ? "ok" : ui_t("aus", "off"), s_d.sta ? "ok" : ui_t("aus", "off"));
  else snprintf(b, sizeof(b), "%s", ui_t("Noch keine Daten vom WiCAN", "No data from the WiCAN yet"));
  ui4_set_text(s_links, b);

  ui4_set_text(s_wican_fw, s_have && s_d.fw[0] ? s_d.fw : "--");
  ui4_set_text(s_kcan_fw, !s_have ? "--" : s_d.kfw[0] ? s_d.kfw : s_d.kcan < 0 ? ui_t("keins", "none") : "--");
}
