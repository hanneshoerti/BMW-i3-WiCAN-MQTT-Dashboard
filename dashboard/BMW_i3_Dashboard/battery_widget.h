#pragma once
/*
 * battery_widget.h
 * ------------------------------------------------------------------------
 * Akku-Symbol: Rahmen mit Pol-Nase rechts und N Balken innen, die sich von
 * links nach rechts fuellen. Der Balken an der Fuellgrenze wird stufenlos
 * ueberblendet (z. B. 47 % bei 10 Balken -> 4 volle + 1 zu 70 % gefuellt),
 * dadurch sieht man auch kleine SOC-Aenderungen.
 * ------------------------------------------------------------------------
 */

#include "lvgl.h"
#include <stdint.h>

#define BATTERY_WIDGET_MAX_SEGMENTS 16

typedef struct {
  lv_obj_t *root;
  lv_obj_t *body;
  lv_obj_t *nub;
  lv_obj_t *seg[BATTERY_WIDGET_MAX_SEGMENTS];
  int count;
  float level;          // Fuellstand in Balken (fuer die Ladeanimation)
  uint32_t fill;        // aktuelle Fuellfarbe
  bool charging;
  int pulse_idx;        // Balken, der beim Laden pulsiert (-1 = keiner)
} battery_widget_t;

// Erzeugt das Symbol mit der Gesamtgroesse width x height (inkl. Pol-Nase).
// segments: 1..BATTERY_WIDGET_MAX_SEGMENTS
void battery_widget_create(battery_widget_t *w, lv_obj_t *parent, int width, int height, int segments);

// percent: 0..100, fill_color: Farbe der gefuellten Balken (0xRRGGBB)
void battery_widget_set(battery_widget_t *w, float percent, uint32_t fill_color);

// Ladeanimation: der naechste noch nicht volle Balken pulsiert in pulse_color
void battery_widget_set_charging(battery_widget_t *w, bool charging, uint32_t pulse_color);

// Standard-Farblogik: <=15 % rot, <=30 % amber, sonst gruen
uint32_t battery_widget_color_for_percent(float percent);
