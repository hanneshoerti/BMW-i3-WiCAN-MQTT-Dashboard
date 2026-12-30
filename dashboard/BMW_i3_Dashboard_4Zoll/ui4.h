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
#define C4_BG       0x000000
#define C4_TRACK    0x343C42   // Striche, die nicht leuchten
#define C4_MARK     0x6B767F   // Hauptstriche, Nulllinie, Seitenpunkte
#define C4_MUTED    0xA9B3BA
#define C4_ICON     0xD5DBDF
#define C4_BAR      0x262C31   // Balken, leerer Teil
#define C4_VALUE    0xFFFFFF
#define C4_GREEN    0xB4EE6A   // Verlaeufe laufen von der _LO-Farbe hierher
#define C4_GREEN_LO 0x3F7A1C
#define C4_BLUE     0x7CCBFF
#define C4_BLUE_LO  0x1D5C9E
#define C4_OPEN_CAR 0xE6EBEE   // kleines Auto bei offenen Tueren
#define C4_AMBER    0xFFB02E
#define C4_AMBER_LO 0x8A5A0C
#define C4_RED      0xF0605E
#define C4_RED_LO   0x8A2624
#define C4_NEEDLE_USE 0xFF2D20 // Zeiger der Skala: Verbrauch (und Stillstand), auch Linie zum Hoechstwert
#define C4_NEEDLE_CHG 0x00E03C // Rekuperation (beim Laden ist der Zeiger weiss)
#define C4_ACCENT   0x3E9BEE   // Regler und Schalter

// Reifen: Abweichung vom Solldruck in bar
#define TIRE_LOW_AMBER 0.20f
#define TIRE_LOW_RED   0.40f

// Schriften, Symbole und Autobild erzeugt tools/make_fonts4.py
extern "C" {
extern const lv_font_t f4_num_144, f4_num_122, f4_num_100, f4_num_84, f4_num_70, f4_num_56, f4_num_48;   // 0-9 . -
extern const lv_font_t f4_num_76;                          // 0-9 :      (Uhr)
extern const lv_font_t f4_num_42, f4_num_40, f4_num_36;    // 0-9 . - Grad
extern const lv_font_t f4_num_38;                          // dazu "bis", "to", C
extern const lv_font_t f4_text_18, f4_text_20, f4_text_24, f4_text_26;   // Text + FontAwesome-Symbole
extern const lv_font_t f4_text_22, f4_text_28;             // nur Text
extern const lv_font_t f4_bold_26, f4_bold_28;             // Meldungen, in 26 auch der Blitz
extern const lv_font_t f4_icon_40;                         // Linien-Symbole der Kopfzeile
extern const lv_font_t f4_icon_30;                         // Haken und Warndreieck (Reifenseite)
// Bilder, nur Deckkraft: Auto von oben, kleines Auto mit offenen Teilen (Reihenfolge wie die Bits KD_*), Thermometer
extern const lv_img_dsc_t f4_car, f4_open_car, f4_open_0, f4_open_1, f4_open_2, f4_open_3, f4_open_4, f4_open_5, f4_thermo;
}

// FontAwesome 5 (in f4_text_18 / 20 / 24 / 26)
#define ICO_CLOSE  "\xEF\x80\x8D"
#define ICO_WARN   "\xEF\x81\xB1"
#define ICO_BOLT   "\xEF\x83\xA7"
#define ICO_SNOW   "\xEF\x8B\x9C"
// Linien-Symbole (in f4_icon_40)
#define ICO_GEAR   "\xEE\x80\x81"
#define ICO_SUN    "\xEE\x80\x82"
#define ICO_MOON   "\xEE\x80\x83"
#define ICO_WIFI   "\xEE\x80\x84"
#define ICO_CAR    "\xEE\x80\x85"
// in f4_icon_30
#define ICO_OK     "\xEE\x80\x86"
#define ICO_ALERT  "\xEE\x80\x87"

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
int ui4_cap_top(const lv_font_t *font);    // Abstand von der Oberkante der Zeile zur Oberkante der Ziffern
void ui4_settings_create(lv_obj_t *main_screen, ui4_settings_t *s, ui4_settings_cb_t cb);
void ui4_settings_set_data(const i3_data_t *d);
void ui4_settings_refresh_lang();
