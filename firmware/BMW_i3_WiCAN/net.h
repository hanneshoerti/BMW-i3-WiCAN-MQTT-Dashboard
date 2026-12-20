#pragma once
/*
 * net.h - WLAN: eigener Hotspot (Display + Einrichtung) und Heim-WLAN
 * ------------------------------------------------------------------------
 * Der Hotspot laeuft immer. Ohne eingerichtetes Heim-WLAN leitet er als
 * "Captive Portal" jede Seite auf die Einrichtung um.
 */
#include <Arduino.h>

void net_begin();
void net_loop();

bool net_sta_connected();
String net_sta_ssid();
String net_ip();
int net_rssi();
int net_ap_clients();
String net_ap_ip();
bool net_setup_mode();       // kein Heim-WLAN eingerichtet
bool net_time_valid();       // Uhrzeit bekannt (vom Auto oder per NTP)
// Uhrzeit vom Auto (0x2F8 ueber das K-CAN-Modul, Ortszeit). Hat Vorrang: NTP wird dann abgeschaltet.
// age_ms = so alt ist die Angabe schon. Liefert true, wenn die Uhr gestellt wurde.
bool net_car_time(int year, int mon, int day, int hour, int min, int sec, uint32_t age_ms);
const char *net_time_source();   // "car", "ntp" oder "" (unbekannt)

// Bereitschaft: Auto schlaeft, nur das Heim-WLAN bleibt an (Hotspot aus, Funk schlaeft zwischen den Beacons).
// So kommen Fernbefehle ueber MQTT auch beim geparkten Auto an.
void net_reconnect(const char *why);   // WLAN trennen und neu verbinden (haengende Verbindung)
void net_set_standby(bool on);
bool net_in_standby();
bool net_standby_recent();        // in Bereitschaft oder vor weniger als 1 min beendet
uint32_t net_sta_lost_ms();       // so lange schon ohne Heim-WLAN, 0 = verbunden

// Display hat /api/data abgefragt
void net_display_seen();
bool net_display_active();   // in den letzten 5 s

// Asynchroner Netzwerk-Scan fuer die Einrichtung
void net_scan_start();
String net_scan_json();      // [] solange der Scan laeuft
