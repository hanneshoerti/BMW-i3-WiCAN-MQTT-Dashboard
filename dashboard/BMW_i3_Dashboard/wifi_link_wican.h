#pragma once
/*
 * wifi_link_wican.h - WLAN-Verbindung zum WiCAN-Hotspot
 * ------------------------------------------------------------------------
 * Aufbau wie im Surron-Combi-Dashboard: Das Display verbindet sich als
 * WLAN-Client mit dem Hotspot des WiCAN und fragt /api/data per HTTP ab.
 * Der Abruf laeuft in einem eigenen Task (Core 0), loop() uebernimmt nur
 * fertige Ergebnisse - die Oberflaeche bleibt immer fluessig.
 *
 * Braucht "ArduinoJson" (Benoit Blanchon) 7.x.
 */
#include <Arduino.h>

#define DISP_FW_VERSION "1.16.0"   // Firmware beider Displays (gleiche Nummer wie das Release)

// Kennung im Image, in der .ino jedes Displays definiert ("I3FW-ID:dashboard4" bzw. "I3FW-ID:dashboard").
// Ein Update ueber WLAN wird nur angenommen, wenn die neue Datei dieselbe Kennung enthaelt.
extern const char I3_FW_ID[];

// Ein Messwert: valid = false, wenn der WiCAN null meldet (noch nie gelesen)
struct i3_value_t {
  float v;
  bool valid;
};

struct i3_data_t {
  i3_value_t soc, soc_hv, soc_max, soc_min;
  i3_value_t volt, curr, power;
  i3_value_t t_min, t_max, t_avg;
  i3_value_t c_min, c_max, c_avg;
  i3_value_t cap, cap_min, cap_max;
  i3_value_t soh, range, out_t;
  i3_value_t ac_volt, ac_curr, ac_power, chg_remain;   // AC-Laden (Restzeit in min)
  float vbat;          // 12-V-Bordnetz
  bool awake;          // Auto wach (Bordnetz ueber der Schwelle)
  bool responding;     // Batteriesteuergeraet antwortet
  bool charging;
  bool dc;             // laedt mit Gleichstrom
  bool sta;            // WiCAN im Heim-WLAN
  bool mqtt;           // WiCAN mit MQTT verbunden
  char fw[12];         // Firmware-Version des WiCAN
  int lang;            // 0 = Deutsch, 1 = English (Einstellung im WiCAN)
  bool soc_est;        // SOC hochgerechnet (Auto schlaeft beim Laden)
  int nom_ah;          // Akku neu in Ah (60/94/120), 0 = unbekannt
  // Zusatzwerte fuer das 4-Zoll-Display (Reihenfolge Reifen: VL, VR, HL, HR)
  i3_value_t tire[4], tire_soll[4], tire_t[4];
  i3_value_t aux;                      // Nebenverbraucher (kW)
  i3_value_t cons_trip, cons_reset;    // kWh/100 km, Bordcomputer
  i3_value_t motor_t, cabin_t;        // Motor: hoeherer der beiden Messpunkte
  int kcan;            // K-CAN-Modul: -1 = keins gekoppelt, 0 = meldet sich nicht, 1 = verbunden
  char hm[6];          // Uhrzeit vom WiCAN "HH:MM", leer = unbekannt
  long sod;            // Uhrzeit vom WiCAN in Sekunden seit Mitternacht, -1 = unbekannt (ab 1.12.6)
  char kfw[12];        // Firmware des K-CAN-Moduls, leer = keins / unbekannt
  int lights;          // Fahrlicht vom K-CAN-Modul: -1 = unbekannt, 0 = aus, 1 = Stand- oder Abblendlicht (ab 1.12.13)
  int doors;           // offene Tueren und Klappen vom K-CAN-Modul, Bits KD_* (1 VL, 2 VR, 4 HL, 8 HR, 16 Haube,
                       // 32 Kofferraum), 0 = alles zu, -1 = unbekannt (ab 1.16.0)
};

typedef void (*wican_state_cb_t)(bool connected);
typedef void (*wican_data_cb_t)(const i3_data_t *data);

void wican_set_callbacks(wican_state_cb_t on_state, wican_data_cb_t on_data);
void wican_start(const char *ssid, const char *pass);
void wican_loop();                     // aus loop(), ruft die Callbacks im loop()-Kontext auf
void wican_set_api_pin(const char *pin);
int wican_update_progress();           // Update ueber WLAN: -1 = keins, 0-100 %, 101 = fertig, Neustart folgt
uint32_t wican_data_age_ms();          // UINT32_MAX = noch nie
bool wican_is_connected();
int wican_rssi();
String wican_ip();
void wican_reconnect();
bool wican_pin_rejected();             // letzter Abruf: HTTP 401
int wican_wifi_status();
// Letzte WLAN-Suche: Anzahl Netze (-1 = noch keine), Signal und Kanal des Hotspots (Kanal 0 = nicht gefunden)
int wican_scan_count();
int wican_fail_reason();               // letzter Abbruchgrund der Anmeldung (0 = keiner)
bool wican_associated();               // angemeldet, wartet auf IP
int wican_scan_auth();                 // Verschluesselung laut Suche (wifi_auth_mode_t)
bool wican_via_home();
const char *wican_home_ssid();         // Heim-WLAN (leer = keins bekannt)                 // ueber das Heim-WLAN statt den Hotspot verbunden
String wican_target();                 // Adresse des WiCAN, die gerade abgefragt wird
int wican_scan_rssi();
int wican_scan_channel();
// (wican_wifi_status:               // WiFi.status() fuer die Statusanzeige (1 = Hotspot nicht gefunden, 4 = abgelehnt)
