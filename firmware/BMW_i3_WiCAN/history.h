#pragma once
/*
 * history.h - Verlauf von Ladezustand, Leistung und CAN-Aktivitaet (letzte 2 Stunden, alle 30 s)
 * Nur im RAM: nach einem Neustart oder dem Schlafmodus beginnt er neu.
 */
#include <Arduino.h>

void history_loop();
String history_json();   // {"step":30,"p":[[sekunden_her, soc|null, kw|null, can 0/1], ...]} aelteste zuerst

// Langzeit-Verlauf von SOH und Kapazitaet: ein Punkt pro Tag, im Flash (Preferences "i3soh").
// Braucht die Uhrzeit (NTP ueber das Heim-WLAN). Bei vollem Speicher wird die aeltere Haelfte ausgeduennt.
String soh_history_json();   // {"p":[[tag_seit_1970, soh, kapazitaet_ah], ...]} aelteste zuerst
void soh_history_store();    // sofort sichern (vor dem Schlafmodus)
