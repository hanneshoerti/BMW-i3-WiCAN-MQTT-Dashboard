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

// Schnelle Abfrage fuers Display nur, wenn das Auto gebraucht wird. Sonst haelt die Abfrage alle 250 ms
// das Auto wach: Display an Klemme 30B -> Display verbunden -> schnelle Abfrage -> Auto bleibt wach -> 30B
// bleibt an (1.12.15, Auto schlief nicht mehr, 0,2 kW aus dem Akku). Gebraucht = fahrbereit, laedt,
// entriegelt oder Tuer offen (K-CAN-Modul). Ohne Schlossstatus: die ersten 5 min nach dem Aufwachen.
#define DISP_GRACE_MS 300000
static bool car_in_use() {
  float v;
  uint32_t age;
  if (i3_get(V_READY, v, &age) && age < 60000 && v > 0.5f) return true;
  if (i3_charging()) return true;
  KcanInfo k;
  kcan_info(k);
  if (k.online && k.st_valid && k.st.lock != KL_UNKNOWN) return k.st.lock != KL_LOCKED || k.st.doors;
  return power_awake_ms() && power_awake_ms() < DISP_GRACE_MS;
}

// Haltezeit: Einzelne Werte wackeln (z. B. Ladeerkennung, fahrbereit gerade nicht frisch). Ohne Haltezeit
// sprang die Abfrage im Sekundentakt hin und her und fuellte das Protokoll (1.12.16-1.12.19).
#define DISP_HOLD_MS 120000
static void display_rate() {
  static int8_t last = -1, last_disp = -1;
  static uint32_t used_at = 0;
  uint32_t now = millis();
  bool disp = net_display_active();
  // Wann ist das Display an? (haengt es an einem Schaltsignal, sieht man hier, ob es auch im Stand Strom hat)
  if ((int8_t)disp != last_disp) {
    if (last_disp >= 0)
      log_event(disp ? TXT("Display verbunden (Bordnetz %.1f V, %s)", "Display connected (12 V %.1f V, %s)")
                     : TXT("Display getrennt (Bordnetz %.1f V, %s)", "Display gone (12 V %.1f V, %s)"),
                power_vbat(), power_car_awake() ? TXT("Auto wach", "car awake") : TXT("Auto schläft", "car asleep"));
    last_disp = disp;
  }
  if (disp && car_in_use()) used_at = now ? now : 1;
  bool use = disp && used_at && now - used_at < DISP_HOLD_MS;
  i3_set_display_active(use);
  if (disp && (int8_t)use != last) {
    if (last >= 0)
      log_event(use ? TXT("Display: schnelle Abfrage", "Display: fast polling")
                    : TXT("Display: langsame Abfrage (Auto abgestellt)", "Display: slow polling (car parked)"));
    last = use;
  }
}

void loop() {
  power_loop();
  net_loop();
  kcan_loop();
  web_loop();
  mqtt_loop();
  history_loop();
  display_rate();
  delay(power_standby() ? 10 : 2);
}
