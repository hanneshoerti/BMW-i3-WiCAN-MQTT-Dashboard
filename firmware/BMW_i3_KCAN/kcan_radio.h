#pragma once
/*
 * kcan_radio.h - Funk zum Haupt-Adapter (ESP-NOW), Kopplung
 */
#include <Arduino.h>
#include "kcan_proto.h"

void radio_begin(bool power_on);     // power_on: frisch eingesteckt (nicht nur neu gestartet)
void radio_loop();                   // koppeln bzw. regelmaessig beim Haupt-Adapter melden

bool radio_paired();
bool radio_contact(uint32_t ms);     // Antwort vom Haupt-Adapter in den letzten ms
uint32_t radio_contact_age();        // UINT32_MAX = noch nie seit dem Start
bool radio_searching();              // Kopplung laeuft gerade (dann nicht schlafen)
uint8_t radio_channel();
void radio_poll_soon();              // Zustand hat sich geaendert: gleich melden

void radio_off();                    // vor dem Schlafen
uint32_t radio_sleep_due_ms();       // naechste Meldung faellig in ...
uint32_t radio_react_ms();           // Reaktionszeit im Stand (vom Haupt-Adapter eingestellt)

void radio_forget();                 // Schluessel loeschen
void radio_ota_run();                // Firmware ueber Funk holen (nach KC_OTA), startet bei Erfolg neu
bool radio_cap_send();               // Mitschnitt an den Haupt-Adapter schicken (blockiert, einige Sekunden)
void radio_maint_password(char out[11]);

// vom Hauptprogramm
bool modul_command(uint8_t cmd, uint32_t id);   // neuer Befehl
void modul_fill(KpPoll &p);                     // Zustand + Ergebnis eintragen
void modul_fill_clock(KpClock &c);              // Uhrzeit des Autos (0x2F8) eintragen
void modul_result_seen(uint32_t id);            // Haupt-Adapter hat das Ergebnis bekommen
void modul_idle();                              // beim Warten weiterarbeiten (CAN leeren)
bool modul_active();                            // Auto wach oder Befehl laeuft -> schnell melden
