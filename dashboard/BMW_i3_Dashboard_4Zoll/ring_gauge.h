#pragma once
/*
 * ring_gauge.h - Strichskala ueber 270 Grad (Leistung oder Ladezustand)
 * ------------------------------------------------------------------------
 * 97 feine Striche mit Farbverlauf, schwebende Nadel (rot = Verbrauch, gruen = Rekuperation, weiss = Laden),
 * aussen Linien vom Nullpunkt zu den Hoechstwerten.
 * Ein einziges LVGL-Objekt mit eigener, geglaetteter Zeichenroutine (LVGL 8 kennt
 * nur ganze Pixel, duenne Striche staenden sonst sichtbar schief). Neu gezeichnet
 * werden nur die Striche, die sich aendern - dadurch bleibt die Skala auch auf dem
 * RGB-Panel (Bildspeicher im PSRAM) fluessig.
 */
#include "lvgl.h"

#define RING_SECTION 12        // Striche je Abschnitt
#define RING_TICKS 97          // 8 Abschnitte
#define RING_LABELS 9
#define RING_POWER_ZERO 36     // Nullpunkt der Leistungsskala

// Farbverlauf der leuchtenden Striche: am Nullpunkt -> am Zeiger
typedef void (*ring_color_cb_t)(bool up, uint32_t *from, uint32_t *to);

void ring_create(lv_obj_t *parent, int cx, int cy, int r_out);
// Beschriftung der 9 Hauptstriche, Nullpunkt (Strich) und Farben umstellen
void ring_set_scale(const char *const labels[RING_LABELS], int zero_tick, ring_color_cb_t color);
void ring_set_target(float tick_pos);            // laeuft weich dorthin
void ring_set_peak(bool recup, float tick_pos);  // Linie aussen vom Nullpunkt bis hierher (rot Verbrauch, gruen Rekuperation), < 0 = keiner
void ring_set_pulse(bool on);                    // naechster Strich pulsiert (Laden)
float ring_power_to_tick(float kw_drive);        // + = Verbrauch, - = Rekuperation
