#pragma once
/*
 * Hardware des MeatPi WiCAN-OBD (ESP32-C3, Hardware-Revision 3.x)
 * ------------------------------------------------------------------------
 * Werte aus der Original-Firmware (meatpiHQ/wican-fw, main/hw_config.h und
 * main/sleep_mode.c). Nur die Pinbelegung wurde uebernommen, kein Code.
 */

#define PIN_CAN_TX        0    // TWAI TX
#define PIN_CAN_RX        3    // TWAI RX
#define PIN_CAN_STBY      6    // Transceiver-Standby: LOW = aktiv, HIGH = Standby

#define PIN_LED_PWR       7
#define PIN_LED_CONNECTED 8    // aktiv-LOW
#define PIN_LED_ACTIVE    9    // aktiv-LOW (blinkt bei CAN-Antworten)

#define PIN_VBAT_ADC      4    // ADC1 Kanal 4: 12-V-Bordnetz ueber Spannungsteiler

// Spannungsteiler der OBD-Version: U = U_adc * 116 / 16, plus 0,2 V
// (Diode im Eingang, so korrigiert es auch die Original-Firmware)
#define VBAT_DIVIDER      (116.0f / 16.0f)
#define VBAT_OFFSET_V     0.2f
