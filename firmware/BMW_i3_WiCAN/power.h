#pragma once
/*
 * power.h - 12-V-Messung, Auto wach/schlaeft, Schlafmodus, Rollback-Schutz
 * ------------------------------------------------------------------------
 * Grundregel: Es wird nur auf den CAN-Bus gesendet, wenn das Bordnetz ueber
 * der "Wach"-Schwelle liegt (DC/DC-Wandler aktiv = Auto faehrt, laedt oder
 * ist entriegelt). So weckt der Adapter das Auto nie auf und belastet die
 * 12-V-Batterie nicht.
 */
#include <Arduino.h>

enum PowerMode {
  PM_USB = 0,   // keine Bordnetzspannung (USB-Versorgung am Schreibtisch)
  PM_AWAKE,     // Bordnetz ueber der Schwelle
  PM_LOW,       // Bordnetz darunter, Schlafmodus folgt nach Ablauf der Verzoegerung
};

void power_begin();
void power_loop();

float power_vbat();               // geglaettete Bordnetzspannung in V
PowerMode power_mode();
uint32_t power_awake_ms();
const char *power_sleep_reason();
const char *power_last_sleep();     // letzter Tiefschlaf vor diesem Start (Text), "" = keiner seit dem Einschalten  // warum der Adapter gerade ganz schlafen geht (fuer MQTT, vor dem Schlaf)         // so lange ist das Auto schon wach (0 = schlaeft / USB)
const char *power_mode_text();    // "USB", "wach", "schläft"
bool power_car_awake();
bool power_leds_on();              // LEDs nur 10 min nach dem Start, bei wachem Auto oder an USB
bool power_standby();             // Bereitschaft: Auto schlaeft, Adapter bleibt fuer Fernbefehle erreichbar
uint32_t power_sleep_in_s();      // Sekunden bis zum Schlafmodus, 0 = keiner geplant

// Haelt den Adapter wach (z. B. bei Zugriffen auf die Weboberflaeche)
void power_keep_awake();

// Wird direkt vor dem Schlafmodus aufgerufen (MQTT-Status senden usw.)
void power_set_sleep_hook(void (*hook)());
