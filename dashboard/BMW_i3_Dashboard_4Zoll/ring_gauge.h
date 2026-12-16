#pragma once
/*
 * ring_gauge.h - Strichskala ueber 270 Grad (Leistung oder Ladezustand)
 * ------------------------------------------------------------------------
 * Ein einziges LVGL-Objekt mit eigener Zeichenroutine. Neu gezeichnet werden
 * nur die Striche, die sich aendern - dadurch bleibt die Skala auch auf dem
 * RGB-Panel (Bildspeicher im PSRAM) fluessig.
 */
#include "lvgl.h"

#define RING_TICKS 57          // 8 Abschnitte zu je 7 Strichen
#define RING_LABELS 9

typedef uint32_t (*ring_color_cb_t)(int tick);   // Farbe eines leuchtenden Strichs

void ring_create(lv_obj_t *parent, int cx, int cy, int r_out);
// Beschriftung der 9 Hauptstriche, Nullpunkt (Strich) und Farben umstellen
void ring_set_scale(const char *const labels[RING_LABELS], int zero_tick, ring_color_cb_t color);
void ring_set_target(float tick_pos);            // laeuft weich dorthin
void ring_snap();                                // sofort (Start, Skalenwechsel)
void ring_set_pulse(bool on);                    // naechster Strich pulsiert (Laden)
float ring_power_to_tick(float kw_drive);        // + = Verbrauch, - = Rekuperation
#define RING_POWER_ZERO 21
