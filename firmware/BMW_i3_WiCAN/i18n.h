#pragma once
/*
 * i18n.h - Deutsch / English
 * ------------------------------------------------------------------------
 * Eine Einstellung (cfg.lang) fuer alles: Weboberflaeche, Ereignisprotokoll,
 * Namen in Home Assistant und das Display (bekommt die Sprache ueber /api/data).
 *
 *   TXT("Deutsch", "English")   im C++-Code
 *   {{schluessel}}              in den Seiten aus web_pages.h (Tabelle in i18n.cpp)
 */
#include <Arduino.h>
#include "config.h"

#define TXT(de, en) (cfg.lang == 1 ? (en) : (de))

// Ersetzt alle {{schluessel}} durch den Text in der eingestellten Sprache ({{fwver}} = Version) und
// reicht das Ergebnis in kleinen Stuecken weiter. Unbekannte Schluessel bleiben unveraendert stehen.
typedef void (*I18nSink)(const char *d, size_t n);
void i18n_stream(const char *in, I18nSink sink);
