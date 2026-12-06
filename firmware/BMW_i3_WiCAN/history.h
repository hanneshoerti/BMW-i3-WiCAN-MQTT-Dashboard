#pragma once
/*
 * history.h - Verlauf von Ladezustand und Leistung (letzte 2 Stunden, alle 30 s)
 * Nur im RAM: nach einem Neustart oder dem Schlafmodus beginnt er neu.
 */
#include <Arduino.h>

void history_loop();
String history_json();   // {"step":30,"p":[[sekunden_her, soc, kw], ...]} aelteste zuerst
