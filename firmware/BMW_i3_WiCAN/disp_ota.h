/*
 * disp_ota.h - Display-Update ueber die Weboberflaeche des Haupt-Adapters
 *
 * Der Adapter speichert die Datei nicht (dafuer ist kein Platz), er reicht sie beim Hochladen
 * Stueck fuer Stueck an das Display weiter:
 *   1. Weboberflaeche: POST /api/dispupd?do=arm  -> Adapter erzeugt ein Einmal-Kennwort
 *   2. Das Display sieht es in /api/data ("dupd"), oeffnet Port 8267 und bestaetigt beim
 *      naechsten Abruf mit /api/data?dupd=<Kennwort>
 *   3. Weboberflaeche laedt die Datei hoch, der Adapter verbindet sich mit dem Display und
 *      schickt "I3UPD <Kennwort> <Groesse>\n", das Display antwortet "GO", dann folgen die Daten
 *   4. Das Display prueft Groesse, Kennung (I3FW-ID im Image) und Pruefsumme, antwortet
 *      "OK" oder "ERR <Grund>" und startet bei Erfolg neu.
 * Geht im Hotspot und im Heim-WLAN: der Adapter nimmt die Adresse, von der das Display abfragt.
 */
#pragma once
#include <Arduino.h>
#include <IPAddress.h>

#define DISP_OTA_PORT 8267

void disp_ota_seen(const IPAddress &ip, const String &ack, const String &ver);   // aus /api/data
const char *disp_ota_version();                              // Firmware des Displays, "" = vor 1.12.4 (kein Update ueber WLAN)
const char *disp_ota_token();                                 // "" = kein Update angefordert
bool disp_ota_arm();                                          // false = kein Display verbunden
const char *disp_ota_state();                                 // "idle", "wait", "ready"
bool disp_ota_busy();                                         // angefordert oder laeuft: WLAN nicht schlafen lassen

bool disp_ota_begin(uint32_t size, String &err);
bool disp_ota_write(const uint8_t *buf, size_t len, String &err);
bool disp_ota_end(String &err);
void disp_ota_abort();
