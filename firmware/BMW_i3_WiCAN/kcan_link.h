#pragma once
/*
 * kcan_link.h - Verbindung zum K-CAN-Modul unter der Ruecksitzbank (optional)
 * ------------------------------------------------------------------------
 * Das Modul (MeatPi WiCAN-USB mit firmware/BMW_i3_KCAN) haengt am Innenraum-Bus und fuehrt
 * Fernbefehle aus. Es redet nur mit diesem Adapter, per ESP-NOW (siehe kcan_proto.h).
 * Ohne gekoppeltes Modul ist hier alles inaktiv.
 */
#include <Arduino.h>
#include "kcan_proto.h"

struct KcanInfo {
  bool paired;
  bool online;              // meldet sich regelmaessig
  uint32_t age_ms;          // letzte Meldung, UINT32_MAX = noch nie seit dem Start
  KpState st;
  bool st_valid;
  char fw[KP_FW_LEN];
  uint8_t mac[6];
  uint16_t pair_left_s;     // Kopplung laeuft noch so lange, 0 = nein
  // letzter Befehl seit dem Start
  uint8_t cmd;              // KC_NONE = noch keiner
  uint8_t result;           // KR_RUNNING = laeuft
  uint32_t cmd_age_ms;
  // Uhrzeit des Autos (0x2F8) vom Modul, ab Modul 1.12.11. clk_at = millis() beim Empfang des Frames im Modul
  bool clk_have;            // Modul hat schon eine Meldung mit Uhrzeit geschickt
  KpClock clk;
  uint32_t clk_age_ms;      // so alt ist der Frame jetzt, UINT32_MAX = Modul hat 0x2F8 noch nie gesehen
};

enum KcanErr { KE_OK = 0, KE_NOT_PAIRED, KE_BUSY, KE_UNKNOWN };

void kcan_begin();          // nach net_begin
void kcan_loop();

void kcan_info(KcanInfo &out);
bool kcan_paired();
bool kcan_busy();                          // ein Befehl laeuft
uint32_t kcan_changes();                   // zaehlt bei jeder Aenderung hoch (fuer MQTT)

KcanErr kcan_command(uint8_t cmd, const char *source);

void kcan_pair_start();                    // 2 min lang koppeln
void kcan_pair_stop();
void kcan_unpair();                        // Modul bekommt den Befehl, sonst wird nur hier geloescht
void kcan_maint_password(char out[11]);

// Firmware-Update des Moduls ueber Funk (ab 1.12.5). Ablauf: arm -> Modul meldet sich (READY) ->
// begin/write/end aus dem Upload der Weboberflaeche. write bremst, bis das Modul abgeholt hat.
enum KcanOta { KOS_IDLE = 0, KOS_ARMED, KOS_READY, KOS_RUN, KOS_DONE, KOS_FAIL };
bool kcan_ota_arm();                       // false = kein Modul gekoppelt / anderer Befehl laeuft
KcanOta kcan_ota_state(uint8_t *pct);
bool kcan_ota_begin(uint32_t size, String &err);
bool kcan_ota_write(const uint8_t *d, size_t n, String &err);
bool kcan_ota_end(String &err);            // wartet auf das Ergebnis des Moduls
void kcan_ota_abort();
String kcan_ota_error();                   // Grund nach KOS_FAIL, in der eingestellten Sprache

bool kcan_need_radio();                    // Funk darf gerade nicht schlafen (Bereitschaft)

// Mitschnitt des K-CAN (ab Modul 1.12.15): starten -> Modul nimmt auf (REC) -> schickt von selbst (RECV) -> DONE.
// Liegt im Flash und bleibt auch nach einem Neustart, bis der naechste kommt.
enum KcanCap { KCS_IDLE = 0, KCS_ARMED, KCS_REC, KCS_RECV, KCS_DONE, KCS_FAIL };
struct KcanCapInfo { KcanCap st; uint32_t secs; uint8_t pct; uint32_t have; uint8_t err; };
KcanErr kcan_cap_command(bool start);      // start = neu aufnehmen, sonst beenden und schicken (bzw. noch einmal)
void kcan_cap_info(KcanCapInfo &out);       // secs = so lange schon im Zustand, have = Groesse der gespeicherten Datei
bool kcan_cap_text(kcap_line_t line, void *ctx, bool de);   // gespeicherte Datei als Text

const char *kcan_cmd_name(uint8_t cmd);    // in der eingestellten Sprache
const char *kcan_result_text(uint8_t result);
const char *kcan_err_text(KcanErr e);
