/*
 * ============================================================================
 *  BMW i3 WiCAN - eigene Firmware fuer den MeatPi WiCAN-OBD (ESP32-C3)
 * ============================================================================
 *  Liest Batterie- und Fahrzeugwerte des BMW i3 (I01) ueber die OBD-Buchse
 *  und stellt sie bereit:
 *    - MQTT mit Home-Assistant-Discovery (ioBroker: Topics praefix/<wert>/state)
 *    - Weboberflaeche mit Live-Dashboard, Einstellungen, Update, Diagnose
 *    - Hotspot mit /api/data fuer das optionale AMOLED-Display im Auto
 *    - Fernfunktionen ueber das optionale K-CAN-Modul (firmware/BMW_i3_KCAN)
 *
 *  Nutzung auf eigene Gefahr. Siehe README.md.
 *
 *  ----------------------------------------------------------------------
 *  BAUEN
 *  ----------------------------------------------------------------------
 *  PlatformIO:  im Repository-Ordner "pio run -e wican"
 *  Arduino-IDE: Boardpaket "esp32" von Espressif 3.1.x oder neuer
 *    Board:            ESP32C3 Dev Module
 *    USB CDC On Boot:  Enabled
 *    Flash Size:       4MB
 *    Partition Scheme: "Custom" (partitions.csv aus diesem Ordner wird
 *                      automatisch verwendet)
 *    Bibliothek:       PubSubClient (Nick O'Leary) 2.8
 * ============================================================================
 */

#include "version.h"
#include "config.h"
#include "power.h"
#include "net.h"
#include "mqtt_link.h"
#include "web_ui.h"
#include "i3_can.h"
#include "i18n.h"
#include "history.h"
#include "kcan_link.h"

static void before_sleep() { mqtt_prepare_sleep(); }

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // ohne angeschlossenen PC nie blockieren (im Auto der Normalfall)
#endif
  delay(200);
  Serial.println();
  Serial.println(FW_NAME " " FW_VERSION);

  config_load();
  power_begin();
  i3_begin();
  net_begin();
  kcan_begin();
  web_begin();
  mqtt_begin();
  power_set_sleep_hook(before_sleep);

  log_event(TXT("Start: " FW_NAME " " FW_VERSION ", Bordnetz %.1f V", "Start: " FW_NAME " " FW_VERSION ", 12 V: %.1f V"), power_vbat());
}

void loop() {
  power_loop();
  net_loop();
  kcan_loop();
  web_loop();
  mqtt_loop();
  history_loop();
  i3_set_display_active(net_display_active());
  delay(power_standby() ? 10 : 2);
}
