#pragma once
/*
 * i3_can.h - CAN-Treiber, Abfrage-Zeitplan und Messwertspeicher
 * ------------------------------------------------------------------------
 * Laeuft in einem eigenen FreeRTOS-Task. Alle Zugriffe von aussen gehen
 * ueber die Funktionen unten (thread-sicher).
 */
#include <Arduino.h>
#include "i3_protocol.h"

void i3_begin();

// Darf ueberhaupt gesendet werden? (Energieverwaltung: nur wenn das Auto wach ist)
void i3_set_allowed(bool allowed);
bool i3_is_allowed();

// Display holt Daten -> Spannung/Strom jede Sekunde, uebrige Werte schneller
void i3_set_display_active(bool active);
// Weboberflaeche im Live-Modus (Knopf auf der Statusseite) -> alles deutlich oefter abfragen
void i3_set_web_live(bool active);
void i3_set_live_wake(bool on);       // Live-Modus beim schlafenden Auto: abfragen und es damit wecken

// letzte Werte sofort im Flash sichern (vor dem Schlafmodus)
void i3_store_values();

// CAN komplett aus (Schlafmodus)
void i3_shutdown();

// Messwerte
bool i3_get(int id, float &value, uint32_t *age_ms = nullptr);
void i3_take_dirty(ValMask &out);    // geaenderte Werte seit dem letzten Aufruf zu out hinzufuegen
bool i3_charging();                  // laedt (AC oder DC, siehe derived_values in i3_can.cpp)
bool i3_charging_dc();               // laedt mit Gleichstrom
bool i3_soc_estimated();              // SOC ist gerade hochgerechnet (Auto schlaeft beim Laden)
long i3_charge_end_s();
void i3_refresh_now();                // einmal alles abfragen (Knopf in der Weboberflaeche), auch bei schlafendem Auto
bool i3_refreshing();               // Sekunden bis Ladeende (-1 = unbekannt), auch zwischen den Antworten
int i3_nominal_ah();                  // Akku neu in Ah (60/94/120), 0 = noch unbekannt
bool i3_responding();                // Batteriesteuergeraet hat in den letzten 2 min geantwortet
uint32_t i3_last_response_age_ms();  // UINT32_MAX = noch nie
const char *i3_bus_state();          // Text in der eingestellten Sprache
int i3_bus_code();                   // 0 aus, 1 ok, 2 Fehler, 3 Bus-Off

// Diagnose je Anfrage
struct ReqInfo {
  char raw[120];      // letzte Antwort als Hex
  uint32_t age_ms;    // UINT32_MAX = noch nie
  uint32_t ok;
  uint32_t fail;
  char last_err[24];
};
void i3_req_info(int index, ReqInfo &out);

// Ereignisprotokoll (Ringpuffer) fuer die Diagnose-Seite
void log_event(const char *fmt, ...);
int log_count();
String log_line(int i);  // 0 = neuester Eintrag
