#pragma once
/*
 * settings_ui.h - Einstellungs- und Detailseite (BOOT-Taster)
 *   - Batterie-Details: SOH, Kapazitaet, Zellspannungen, Temperaturen, SOC-Fenster
 *   - WiCAN (WLAN): Status, Signal, Neu verbinden
 *   - API-PIN
 *   - Helligkeit
 *   - Display-Akku (AXP2101)
 *   - Nachlaufzeit (Abschalten nach USB-Verlust)
 */
#include "lvgl.h"
#include "wifi_link_wican.h"

typedef void (*settings_brightness_cb_t)(int value);
typedef void (*settings_shutdown_seconds_cb_t)(int seconds);
typedef void (*settings_api_pin_cb_t)(const char *pin);

void settings_ui_create(lv_obj_t *dashboard_screen, int initial_brightness, int initial_shutdown_sec,
                        const char *initial_api_pin);
void settings_ui_set_brightness_callback(settings_brightness_cb_t cb);
void settings_ui_set_shutdown_seconds_callback(settings_shutdown_seconds_cb_t cb);
void settings_ui_set_api_pin_callback(settings_api_pin_cb_t cb);

void settings_ui_toggle();
void settings_ui_refresh();                       // 1x pro Sekunde, nur wenn sichtbar
void settings_ui_refresh_lang();                  // nach ui_set_lang()
void settings_ui_set_data(const i3_data_t *d);    // letzte Werte vom WiCAN
void settings_ui_set_esp_battery(int percent, float volts, bool charging);
void settings_ui_set_vbus_state(bool vbus_in, int seconds_left);
