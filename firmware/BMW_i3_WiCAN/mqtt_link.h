#pragma once
/*
 * mqtt_link.h - MQTT mit Home-Assistant-Discovery
 * ------------------------------------------------------------------------
 * Topics (Praefix einstellbar, Standard "bmw_i3"):
 *   bmw_i3/status              online | sleep | offline (Last Will)
 *   bmw_i3/<wert>/state        Messwerte, z. B. bmw_i3/soc/state = 98.7
 *   bmw_i3/auto_wach/state     ON | OFF
 *   bmw_i3/laden/state         ON | OFF
 *   bmw_i3/bordnetz/state      12-V-Spannung
 * Alle Werte retained, damit Home Assistant / ioBroker nach einem Neustart
 * sofort den letzten Stand haben (auch wenn das Auto schlaeft).
 */
#include <Arduino.h>

void mqtt_begin();
void mqtt_loop();
bool mqtt_connected();
const char *mqtt_state_text();       // in der eingestellten Sprache
int mqtt_state_code();               // 0 aus, 1 verbunden, 2 sonst (Fehler, kein WLAN, ...)
String mqtt_device_id();

// vor dem Schlafmodus: Status "sleep" senden und sauber trennen
void mqtt_prepare_sleep();
