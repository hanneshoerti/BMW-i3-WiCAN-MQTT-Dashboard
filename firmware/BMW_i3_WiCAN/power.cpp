/*
 * power.cpp - siehe power.h
 */
#include "power.h"
#include "history.h"
#include "hw_wican.h"
#include "config.h"
#include "i3_can.h"
#include "i18n.h"
#include "net.h"
#include "kcan_link.h"
#include <WiFi.h>
#include "esp_sleep.h"
#include "esp_ota_ops.h"

#define USB_MAX_V            8.0f      // darunter: keine Versorgung ueber OBD
#define AWAKE_HYST_V         0.3f      // erst so weit unter der Schwelle gilt "schlaeft" (Abklingen nach dem Abstellen)
#define BOOT_GRACE_MS        300000    // nach dem Start mindestens 5 min wach (Einrichtung)
#define KEEP_AWAKE_MS        300000    // nach Webzugriff 5 min wach
#define SLEEP_POLL_US        2000000   // im Schlafmodus alle 2 s messen
#define STANDBY_LOW_MS       600000    // Bereitschaft: so lange unter der Mindestspannung, dann ganz schlafen
#define STANDBY_NO_WIFI_MS   1800000   // ... oder so lange ohne Heim-WLAN (unterwegs geparkt)
#define ROLLBACK_CONFIRM_MS  60000     // so lange stabil, dann gilt die Firmware als gut

static float s_vbat = 0.0f;
static PowerMode s_mode = PM_USB;
static uint32_t s_low_since = 0;
static uint32_t s_awake_since = 0;
static uint32_t s_keep_until = 0;
static uint32_t s_last_read = 0;
static bool s_rollback_done = false;
static void (*s_sleep_hook)() = nullptr;
static bool s_standby = false;
static uint32_t s_vlow_since = 0;

// Die Original-WiCAN-Firmware nutzt einen Bootloader mit Rollback: Eine per
// Weboberflaeche eingespielte Firmware muss sich selbst als "gut" melden,
// sonst startet beim naechsten Reset wieder die vorherige. Das Arduino-Core
// wuerde das sofort beim Start erledigen - wir machen es erst nach 60 s
// stabilem Betrieb (siehe power_loop). Stuerzt diese Firmware vorher ab,
// kommt automatisch die Original-Firmware zurueck.
extern "C" bool verifyRollbackLater() { return true; }

static float read_vbat_once() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_VBAT_ADC);
  float mv = sum / 16.0f;
  if (mv < 30.0f) return 0.0f;
  return mv * VBAT_DIVIDER / 1000.0f + VBAT_OFFSET_V;
}

static void confirm_firmware() {
  const esp_partition_t *running = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  if (esp_ota_get_state_partition(running, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    log_event(TXT("Firmware bestätigt (kein Rollback mehr)", "Firmware confirmed (no more rollback)"));
  }
}

void power_begin() {
  pinMode(PIN_LED_PWR, OUTPUT);
  digitalWrite(PIN_LED_PWR, HIGH);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VBAT_ADC, ADC_11db);
  s_vbat = read_vbat_once();
}

void power_set_sleep_hook(void (*hook)()) { s_sleep_hook = hook; }

void power_keep_awake() { s_keep_until = millis() + KEEP_AWAKE_MS; }

float power_vbat() { return s_vbat; }
PowerMode power_mode() { return s_mode; }
uint32_t power_awake_ms() { return s_mode == PM_AWAKE && s_awake_since ? millis() - s_awake_since : 0; }

const char *power_mode_text() {
  switch (s_mode) {
    case PM_AWAKE: return TXT("wach", "awake");
    case PM_LOW:   return TXT("schläft", "asleep");
    default:       return "USB";
  }
}

bool power_car_awake() { return s_mode == PM_AWAKE; }
bool power_standby() { return s_standby; }

static bool sleep_blocked(uint32_t now) {
  if (!cfg.sleep_en) return true;
  if (now < BOOT_GRACE_MS) return true;
  if ((int32_t)(s_keep_until - now) > 0) return true;
  return false;
}

uint32_t power_sleep_in_s() {
  if (s_mode != PM_LOW || !s_low_since || s_standby) return 0;
  uint32_t now = millis();
  uint32_t due = s_low_since + (uint32_t)cfg.sleep_delay_min * 60000UL;
  if (now < BOOT_GRACE_MS && due < BOOT_GRACE_MS) due = BOOT_GRACE_MS;
  if ((int32_t)(s_keep_until - due) > 0) due = s_keep_until;
  if (!cfg.sleep_en) return 0;
  return (int32_t)(due - now) > 0 ? (due - now) / 1000 : 0;
}

// Schlafmodus: CAN und WLAN aus, alle 2 s die Bordnetzspannung messen.
// Steigt sie ueber die Schwelle, startet der Adapter neu.
static void enter_sleep() {
  log_event(TXT("Schlafmodus (Bordnetz %.1f V)", "Sleep mode (12 V: %.1f V)"), s_vbat);
  if (s_sleep_hook) s_sleep_hook();
  i3_shutdown();
  i3_store_values();
  soh_history_store();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  digitalWrite(PIN_LED_PWR, LOW);
  digitalWrite(PIN_LED_CONNECTED, HIGH);
  digitalWrite(PIN_LED_ACTIVE, HIGH);
  Serial.flush();

  int above = 0;
  for (;;) {
    esp_sleep_enable_timer_wakeup(SLEEP_POLL_US);
    esp_light_sleep_start();
    float v = read_vbat_once();
    above = (v >= cfg.awake_v) ? above + 1 : 0;
    if (above >= 2) {
      Serial.printf("Aufwachen: %.1f V\n", v);
      Serial.flush();
      ESP.restart();
    }
  }
}

// ---------------------------------------------------------------------
// Bereitschaft (nur mit gekoppeltem K-CAN-Modul): statt ganz zu schlafen, bleibt der Adapter mit
// sparsamem WLAN am MQTT-Server. Sonst kaeme "Klimatisieren" beim geparkten Auto nie an.
// ---------------------------------------------------------------------
static bool standby_possible(uint32_t now) {
  if (!cfg.rc_standby || !kcan_paired() || !config_has_wifi()) return false;
  if (kcan_busy()) return true;
  if (s_vbat < cfg.rc_min_v) {
    if (!s_vlow_since) s_vlow_since = now | 1;
    if (!s_standby || now - s_vlow_since >= STANDBY_LOW_MS) return false;
  } else {
    s_vlow_since = 0;
  }
  return net_sta_lost_ms() < STANDBY_NO_WIFI_MS;
}

static void standby_enter() {
  s_standby = true;
  log_event(TXT("Bereitschaft für Fernbefehle (Bordnetz %.1f V)", "Standby for remote commands (12 V: %.1f V)"), s_vbat);
  i3_store_values();
  soh_history_store();
  net_set_standby(true);
  digitalWrite(PIN_LED_PWR, LOW);
  setCpuFrequencyMhz(80);
}

static void standby_leave() {
  s_standby = false;
  s_vlow_since = 0;
  setCpuFrequencyMhz(160);
  digitalWrite(PIN_LED_PWR, HIGH);
  net_set_standby(false);
  log_event(TXT("Bereitschaft beendet", "Standby ended"));
}

void power_loop() {
  uint32_t now = millis();

  if (!s_rollback_done && now > ROLLBACK_CONFIRM_MS) {
    s_rollback_done = true;
    confirm_firmware();
  }

  if (now - s_last_read < 1000) return;
  s_last_read = now;

  float v = read_vbat_once();
  s_vbat = (s_vbat < 1.0f || v < 1.0f) ? v : s_vbat * 0.7f + v * 0.3f;

  PowerMode m;
  if (cfg.awake_v <= 0.1f) m = PM_AWAKE;          // Spannungspruefung abgeschaltet (nur zum Testen)
  else if (s_vbat < USB_MAX_V) m = PM_USB;
  else if (s_vbat >= cfg.awake_v) m = PM_AWAKE;
  else if (s_mode == PM_AWAKE && s_vbat >= cfg.awake_v - AWAKE_HYST_V) m = PM_AWAKE;   // Hysterese
  else m = PM_LOW;

  if (m != s_mode) {
    log_event(TXT("Bordnetz %.1f V: %s", "12 V system %.1f V: %s"), s_vbat,
              m == PM_AWAKE ? TXT("Auto wach", "car awake")
                            : m == PM_LOW ? TXT("Auto schläft", "car asleep") : TXT("USB-Versorgung", "USB power"));
    s_mode = m;
    s_low_since = (m == PM_LOW) ? now : 0;
    s_awake_since = (m == PM_AWAKE) ? now | 1 : 0;
  }

  // Senden nur, wenn das Auto wach ist. Ohne messbare Bordnetzspannung
  // (USB-Versorgung oder Messfehler) wird sicherheitshalber nicht gesendet.
  i3_set_allowed(m == PM_AWAKE);

  if (s_standby && m != PM_LOW) standby_leave();

  if (m == PM_LOW && s_low_since && !sleep_blocked(now) &&
      now - s_low_since >= (uint32_t)cfg.sleep_delay_min * 60000UL) {
    if (standby_possible(now)) {
      if (!s_standby) standby_enter();
    } else {
      enter_sleep();
    }
  }
}
