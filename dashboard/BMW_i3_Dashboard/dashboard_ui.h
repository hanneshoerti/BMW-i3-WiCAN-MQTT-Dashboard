#pragma once
/*
 * dashboard_ui.h - Hauptbildschirm (LVGL 8, 368 x 448 Hochformat)
 * Kennt weder WLAN noch WiCAN, bekommt nur fertige Werte.
 */
#include "lvgl.h"
#include "wifi_link_wican.h"

void dashboard_ui_create(lv_obj_t *parent);

void dashboard_set_data(const i3_data_t *d);
void dashboard_set_waiting(bool waiting);       // keine (frischen) Daten vom WiCAN
void dashboard_set_link_status(bool connected); // Display <-> WiCAN-Hotspot
void dashboard_refresh_lang();                  // nach ui_set_lang()
