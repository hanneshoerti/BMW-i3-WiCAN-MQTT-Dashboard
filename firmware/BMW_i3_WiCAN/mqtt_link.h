#pragma once
/*
 * mqtt_link.h - MQTT mit Home-Assistant-Discovery
 * ------------------------------------------------------------------------
 * Topics (Praefix einstellbar, Standard "bmw_i3"):
 *   bmw_i3/<Ordner>/<Wert>, z. B. bmw_i3/Akku/SOC = 98.7, vollstaendige Liste in mqtt_topics.h
 *   bmw_i3/System/Adapter_Status   online | standby | sleep | offline (Last Will)
 *   Ja/Nein-Werte sind immer true | false.
 * Mit gekoppeltem K-CAN-Modul zusaetzlich Tueren, Verriegelt, Klima/Standklimatisierung und die Befehle:
 *   bmw_i3/Ansteuern/Entriegeln, Verriegeln, Klimatisieren, Lichthupe   true, 1, ON oder PRESS
 *   (springt danach auf false zurueck; false loest nie etwas aus)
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
