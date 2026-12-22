#pragma once
/*
 * Einstellungen (im Flash gespeichert, Namespace "i3cfg")
 */
#include <Arduino.h>

#define AP_PASS_DEFAULT "i3dashboard"

struct Config {
  char hostname[32];

  // Heim-WLAN (zwei Netze, z. B. Garage + Haus)
  char wifi_ssid[33];
  char wifi_pass[65];
  char wifi2_ssid[33];
  char wifi2_pass[65];

  // Eigener Hotspot (Display + Einrichtung)
  char ap_ssid[33];
  char ap_pass[65];

  // MQTT
  bool mqtt_en;
  char mqtt_host[65];
  uint16_t mqtt_port;
  char mqtt_user[33];
  char mqtt_pass[65];
  char mqtt_prefix[33];
  bool mqtt_old;          // Topics von 1.12.x oder aelter stehen noch im Broker (einmal leeren)
  bool ha_discovery;
  uint8_t lang;              // 0 = Deutsch, 1 = English (Namen in Home Assistant)

  // Abfrage
  uint16_t poll_fast_s;      // Batteriewerte
  uint16_t poll_slow_s;      // SOH, Kapazitaet, Reichweite, Aussentemperatur

  // Energie
  bool sleep_en;
  float awake_v;             // ab dieser Bordnetzspannung gilt das Auto als wach
  bool chg_keep;             // beim Laden Werte aktuell halten (Diagnosezugang wach halten)
  uint8_t batt_ah;           // Akku neu: 0 = automatisch, 60 / 94 / 120 Ah
  uint16_t sleep_delay_min;  // so lange unter awake_v, dann Schlafmodus

  // Fernfunktionen (K-CAN-Modul unter der Ruecksitzbank)
  bool rc_mqtt;              // Befehle ueber MQTT annehmen
  bool rc_standby;           // im Schlaf erreichbar bleiben (nur mit gekoppeltem Modul)
  float rc_min_v;            // darunter doch ganz schlafen (12-V-Batterie schonen)
  uint8_t rc_react_s;        // Modul meldet sich bei schlafendem Auto alle 2, 5 oder 10 s

  // Schutz
  char api_pin[11];          // fuer /api/data (Display), leer = aus
  char web_pass[33];         // Weboberflaeche (Benutzer "admin"), leer = aus
};

extern Config cfg;

void config_load();
void config_save();
void config_mqtt_old_done();
void config_factory_reset();
bool config_has_wifi();
