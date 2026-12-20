#pragma once
/*
 * ui4.h - Oberflaeche fuer das 4-Zoll-Display (LVGL 8, 480 x 480)
 * ------------------------------------------------------------------------
 * Kennt weder WLAN noch Hardware, bekommt nur fertige Werte.
 * Laesst sich deshalb am PC rendern: tools/render_dashboard4.sh
 */
#include "lvgl.h"
#include "../BMW_i3_Dashboard/wifi_link_wican.h"
#include "../BMW_i3_Dashboard/dashboard_config.h"
#include "../BMW_i3_Dashboard/ui_lang.h"

// Farben: Messwerte weiss, Beschriftung grau, Farbe nur in Skalen und Symbolen
#define C4_BG     0x000000
#define C4_TRACK  0x292829   // in RGB565 neutral, ohne Farbstich
#define C4_MUTED  0xADAEAD
#define C4_VALUE  0xFFFFFF
#define C4_GREEN  0x7DBB2E
#define C4_AMBER  0xEF9F27
#define C4_RED    0xE24B4A
#define C4_BLUE   0x3E9BEE

// Reifen: Abweichung vom Solldruck in bar
#define TIRE_LOW_AMBER 0.20f
#define TIRE_LOW_RED   0.40f

extern "C" {
extern const lv_font_t f4_num_104;   // 0-9 . -
extern const lv_font_t f4_num_60;    // 0-9 . - :
extern const lv_font_t f4_num_36;    // 0-9 . - : % Grad
extern const lv_font_t f4_text_24;   // Text + Symbole
extern const lv_font_t f4_text_18;
extern const lv_font_t f4_icon_24;   // nur ICO_CAR
}

// Symbole aus FontAwesome 5 (in f4_text_24 / f4_text_18 enthalten)
#define ICO_CLOSE  "\xEF\x80\x8D"
#define ICO_GEAR   "\xEF\x80\x93"
#define ICO_WARN   "\xEF\x81\xB1"
#define ICO_BOLT   "\xEF\x83\xA7"
#define ICO_SUN    "\xEF\x86\x85"
#define ICO_MOON   "\xEF\x86\x86"
#define ICO_WIFI   "\xEF\x87\xAB"
#define ICO_THERMO "\xEF\x8B\x89"
#define ICO_SNOW   "\xEF\x8B\x9C"
#define ICO_CAR    "\xEF\x86\xB9"   // in f4_icon_24

enum { PAGE_DRIVE, PAGE_TRIP, PAGE_BATTERY, PAGE_TIRES, PAGE_COUNT };

struct ui4_settings_t {
  int bright_day;      // 5..100 %
  int bright_night;
  bool night;
  bool auto_night;     // Tag/Nacht nach dem Fahrlicht (braucht das K-CAN-Modul)
  bool flipped;        // Anzeige um 180 Grad gedreht
  char api_pin[12];
  char board[24];      // "V3", "V4 ..." fuer die Infozeile
  bool soft_dim;       // Backlight nicht dimmbar (V3): Helligkeit per Software
};

typedef void (*ui4_settings_cb_t)(const ui4_settings_t *s, bool save);

void ui4_create(const ui4_settings_t *initial, ui4_settings_cb_t on_change);
void ui4_set_data(const i3_data_t *d);
void ui4_set_waiting(bool waiting);        // keine frischen Daten vom WiCAN
void ui4_set_link(bool connected);         // Display <-> WiCAN
void ui4_refresh_lang();                   // nach ui_set_lang()
void ui4_refresh_settings();               // 1x pro Sekunde, nur wenn sichtbar
void ui4_show_page(int page, bool anim);
void ui4_next_page();                      // BOOT-Taster
void ui4_toggle_settings();
void ui4_toggle_night();
void ui4_show_update(int pct);              // Update ueber WLAN: -1 = aus, 0-100 %, 101 = fertig

// intern: Einstellungsseite (ui4_settings.cpp)
lv_obj_t *ui4_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color);
void ui4_set_text(lv_obj_t *label, const char *text);
void ui4_settings_create(lv_obj_t *main_screen, ui4_settings_t *s, ui4_settings_cb_t cb);
void ui4_settings_set_data(const i3_data_t *d);
void ui4_settings_refresh_lang();
