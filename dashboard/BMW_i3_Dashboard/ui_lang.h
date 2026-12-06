#pragma once
/*
 * ui_lang.h - Deutsch / English fuer das Display
 * ------------------------------------------------------------------------
 * Die Sprache kommt vom WiCAN (Einstellung "Sprache / Language", Feld
 * "lang" in /api/data) und wird gespeichert, damit das Display schon beim
 * naechsten Start richtig beschriftet ist.
 *
 * Feste Beschriftungen werden einmal registriert und bei einem Wechsel
 * automatisch umgestellt. Veraenderliche Texte holen sich ui_t(de, en).
 */
#include "lvgl.h"

void ui_set_lang(int lang);                 // 0 = Deutsch, 1 = English
int ui_lang();
const char *ui_t(const char *de, const char *en);

// Label anlegen und fuer den Sprachwechsel registrieren
lv_obj_t *ui_tr_label(lv_obj_t *parent, const char *de, const char *en, const lv_font_t *font, uint32_t color);
// vorhandenes Label registrieren
void ui_tr_register(lv_obj_t *label, const char *de, const char *en);
