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

bool kcan_need_radio();                    // Funk darf gerade nicht schlafen (Bereitschaft)

const char *kcan_cmd_name(uint8_t cmd);    // in der eingestellten Sprache
const char *kcan_result_text(uint8_t result);
const char *kcan_err_text(KcanErr e);
