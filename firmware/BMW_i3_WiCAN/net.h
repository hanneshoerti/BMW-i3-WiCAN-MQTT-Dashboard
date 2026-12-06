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
bool net_time_valid();       // Uhrzeit per NTP bekannt

// Display hat /api/data abgefragt
void net_display_seen();
bool net_display_active();   // in den letzten 5 s

// Asynchroner Netzwerk-Scan fuer die Einrichtung
void net_scan_start();
String net_scan_json();      // [] solange der Scan laeuft
