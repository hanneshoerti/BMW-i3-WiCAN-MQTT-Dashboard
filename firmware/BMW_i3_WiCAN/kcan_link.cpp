/*
 * kcan_link.cpp - siehe kcan_link.h
 */
#include "kcan_link.h"
#include "config.h"
#include "i18n.h"
#include "i3_can.h"
#include "net.h"
#include <WiFi.h>
#include <Preferences.h>
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_random.h"
#include "esp_partition.h"

#define PAIR_MS         120000
// So lange auf das (schlafende) Modul warten. Muss laenger sein als dessen laengste Abfragepause (POLL_DROWSY_MS,
// 30 s): Mit 25 s kam nach 1 h Schlaf oft "Modul nicht erreichbar" (1.13.3 bis 1.15.1). Reicht fuer zwei Abfragen.
#define DELIVER_MS      70000
#define RESULT_MS       45000     // ... und dann auf das Ergebnis
#define ONLINE_MS       40000     // Modul meldet sich im Schlaf alle 2-10 s
#define ONLINE_STBY_MS  (13UL * 60000UL)   // in Bereitschaft hoert der Adapter nur alle 5 min zu
#define EAR_EVERY_MS    (5UL * 60000UL)
#define EAR_OPEN_MS     31500     // laenger als die laengste Abfragepause des Moduls (30 s ab 1.13.3); schliesst, sobald es sich meldet

struct Rx { uint8_t mac[6]; uint8_t len; uint8_t d[250]; };

static QueueHandle_t s_q = nullptr;
static SemaphoreHandle_t s_lock = nullptr;
struct Guard { Guard() { xSemaphoreTake(s_lock, portMAX_DELAY); } ~Guard() { xSemaphoreGive(s_lock); } };

// alles ab hier unter s_lock
static bool s_paired = false;
static uint8_t s_key[KP_KEY_LEN], s_mac[6];
static KpOrder s_order;
static KpState s_st;
static bool s_st_valid = false;
static char s_fw[KP_FW_LEN] = "";
static uint32_t s_seen = 0;
static uint32_t s_changes = 1;

static uint32_t s_pair_until = 0;
static bool s_pend = false;                // Schluessel ausgetauscht, erste unterschriebene Meldung steht aus
static uint8_t s_priv[32], s_pub[32], s_pend_key[KP_KEY_LEN], s_pend_mac[6], s_pend_pub[32];
static KpPairRsp s_pend_rsp;

struct Cmd {
  uint8_t cmd = KC_NONE;
  uint8_t result = KR_NONE;
  uint32_t id = 0, t0 = 0, t_taken = 0, t_end = 0;
  bool taken = false;
};
static Cmd s_c;
static uint32_t s_ear_next = 0, s_ear_until = 0;

// Firmware-Update ueber Funk: Der Upload aus der Weboberflaeche landet hier im Puffer, das Modul holt ihn
// Stueck fuer Stueck ab (siehe KpOtaReq). Puffer = Bytes [o_base, o_base + o_fill) der Datei.
#define OTA_BUF        8192
#define OTA_ARM_MS     75000     // so lange auf das schlafende Modul warten (fragt spaetestens alle 30 s, reicht fuer zwei Abfragen)
#define OTA_IDLE_MS    30000     // Modul fragt so lange nicht mehr nach: abgebrochen
#define KO_OLD         100       // nur hier: Modul kennt KC_OTA nicht
static KcanOta s_ota = KOS_IDLE;
static uint8_t *o_buf = nullptr;
static uint32_t o_base = 0, o_fill = 0, o_total = 0, o_asked = 0, o_t_arm = 0, o_t_req = 0, o_t_ready = 0;
static bool o_eof = false;
static uint8_t o_status = KO_NEED;

// Mitschnitt vom Modul (ab 1.12.15): landet in der sonst ungenutzten Partition "storage" (300 KB).
// Die Kennung am Dateianfang wird erst geschrieben, wenn alles angekommen ist: Eine halbe Datei gilt nie als Mitschnitt.
#define CAP_REC_MS   (12UL * 60000UL)  // so lange auf den Mitschnitt warten (Modul nimmt hoechstens 10 min auf)
#define CAP_IDLE_MS  30000             // Uebertragung: so lange ohne neues Stueck = abgebrochen
static KcanCap c_st = KCS_IDLE;
static uint32_t c_t = 0, c_total = 0, c_next = 0, c_have = 0, c_t_rx = 0;
static uint8_t c_magic[6], c_err = KR_NONE;
static volatile bool s_ev_cap = false;

static const esp_partition_t *cap_part() {
  static const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "storage");
  return p;
}

// Meldungen fuers Protokoll: der Funk-Task merkt sie nur, geschrieben wird in kcan_loop
static volatile bool s_ev_paired = false, s_ev_result = false, s_ev_first = false;

static int rng(void *, unsigned char *b, size_t n) { esp_fill_random(b, n); return 0; }

// ---------------------------------------------------------------------
// Funk
// ---------------------------------------------------------------------
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *d, int len) {
  if (len <= 0 || len > 250) return;
  uint8_t t = kp_type(d, len);
  if (t != KP_POLL && t != KP_PAIR_REQ && t != KP_OTA_REQ && t != KP_CAP_DATA) return;
  Rx r;
  memcpy(r.mac, info->src_addr, 6);
  r.len = len;
  memcpy(r.d, d, len);
  xQueueSend(s_q, &r, 0);
}

static void send_to(const uint8_t mac[6], const void *d, size_t len) {
  if (!esp_now_is_peer_exist(mac)) {
    esp_now_peer_info_t p = {};
    memcpy(p.peer_addr, mac, 6);
    p.ifidx = WIFI_IF_STA;
    p.channel = 0;               // aktueller Kanal
    esp_now_add_peer(&p);
  }
  esp_now_send(mac, (const uint8_t *)d, len);
}

static void drop_peer(const uint8_t mac[6]) {
  if (esp_now_is_peer_exist(mac)) esp_now_del_peer(mac);
}

static void save_pairing() {
  Preferences p;
  p.begin("i3kcan", false);
  p.putBytes("key", s_key, sizeof(s_key));
  p.putBytes("mac", s_mac, 6);
  p.end();
}

static void forget_locked() {
  if (s_paired) drop_peer(s_mac);
  s_paired = false;
  s_st_valid = false;
  s_seen = 0;
  s_fw[0] = 0;
  memset(s_key, 0, sizeof(s_key));
  Preferences p;
  p.begin("i3kcan", false);
  p.clear();
  p.end();
  s_changes++;
}

static void on_pair_req(const Rx &r) {
  const KpPairReq &q = *(const KpPairReq *)r.d;
  Guard g;
  if (!s_pair_until) return;
  // Nur ein Modul je Kopplung. Dessen Anfrage kommt wiederholt: gleiche Antwort noch einmal.
  if (s_pend && memcmp(q.pub, s_pend_pub, 32) == 0 && memcmp(r.mac, s_pend_mac, 6) == 0) {
    send_to(r.mac, &s_pend_rsp, sizeof(s_pend_rsp));
    return;
  }
  if (s_pend) return;
  if (!kp_shared(s_priv, q.pub, q.pub, s_pub, s_pend_key, rng)) return;
  memcpy(s_pend_pub, q.pub, 32);
  memcpy(s_pend_mac, r.mac, 6);
  kp_head(s_pend_rsp.h, KP_PAIR_RSP);
  memcpy(s_pend_rsp.pub, s_pub, 32);
  kp_sign(s_pend_key, &s_pend_rsp, sizeof(s_pend_rsp));
  s_pend = true;
  send_to(r.mac, &s_pend_rsp, sizeof(s_pend_rsp));
}

// Uhrzeit des Autos (0x2F8) aus der letzten Meldung des Moduls
static bool s_clk_have = false;
static KpClock s_clk = {};
static uint32_t s_clk_rx = 0;      // millis() beim Empfang der Meldung
static bool s_clk_new = false;     // neue Uhrzeit fuer kcan_loop (Uhr stellen)

static void on_poll(const Rx &r) {
  const KpPoll &p = *(const KpPoll *)r.d;
  KpRsp a = {};
  Guard g;
  if (s_pend && memcmp(r.mac, s_pend_mac, 6) == 0 && kp_verify(s_pend_key, r.d, r.len)) {
    // erste Meldung mit dem neuen Schluessel: Kopplung steht
    if (s_paired && memcmp(s_mac, s_pend_mac, 6) != 0) drop_peer(s_mac);
    memcpy(s_key, s_pend_key, sizeof(s_key));
    memcpy(s_mac, s_pend_mac, 6);
    s_paired = true;
    s_pend = false;
    s_pair_until = 0;
    memset(s_priv, 0, sizeof(s_priv));
    memset(s_pend_key, 0, sizeof(s_pend_key));
    s_order = KpOrder();
    save_pairing();
    s_ev_paired = true;
  }
  if (!s_paired || memcmp(r.mac, s_mac, 6) != 0) return;
  if (!kp_verify(s_key, r.d, r.len) || !kp_order_ok(s_order, p.boot, p.seq)) return;

  uint32_t now = millis();
  if (!s_seen) s_ev_first = true;
  s_seen = now ? now : 1;
  if (!s_st_valid || p.st.flags != s_st.flags || p.st.lock != s_st.lock || p.st.doors != s_st.doors) s_changes++;
  s_st = p.st;
  s_st_valid = true;
  memcpy(s_fw, p.fw, sizeof(s_fw));
  s_fw[sizeof(s_fw) - 1] = 0;
  if (r.len == sizeof(KpPollClk)) {
    s_clk = ((const KpPollClk *)r.d)->clk;
    s_clk_rx = now;
    s_clk_have = true;
    s_clk_new = true;
  }

  if (s_c.result == KR_RUNNING) {
    if (p.cmd_id == s_c.id) {
      if (!s_c.taken) { s_c.taken = true; s_c.t_taken = now; }
      if (p.result > KR_RUNNING) {
        s_c.result = p.result;
        s_c.t_end = now;
        s_ev_result = true;
        s_changes++;
      }
    } else if (!s_c.taken) {
      a.cmd = s_c.cmd;                  // gilt nur fuer genau diese Meldung des Moduls
      a.cmd_id = s_c.id;
    }
  }
  kp_head(a.h, KP_RSP);
  memcpy(a.nonce, p.nonce, sizeof(a.nonce));
  a.flags = (net_in_standby() ? KM_STANDBY : 0) | kp_react_flags(cfg.rc_react_s) | KM_CLOCK;
  kp_sign(s_key, &a, sizeof(a));
  send_to(s_mac, &a, sizeof(a));
}

static void on_ota_req(const Rx &r) {
  const KpOtaReq &q = *(const KpOtaReq *)r.d;
  KpOtaData a = {};
  Guard g;
  if (!s_paired || memcmp(r.mac, s_mac, 6) != 0) return;
  if (!kp_verify(s_key, r.d, r.len) || !kp_order_ok(s_order, q.boot, q.seq)) return;
  uint32_t now = millis();
  s_seen = now ? now : 1;
  o_t_req = now;
  a.flags = KO_STOP;
  if (s_ota == KOS_ARMED && q.offset == 0 && q.status == KO_NEED) {
    s_ota = KOS_READY;                     // Modul ist im Update-Modus: Befehl erledigt
    o_t_ready = now;
    if (s_c.cmd == KC_OTA && s_c.result == KR_RUNNING) {
      s_c.result = KR_CONFIRMED;
      s_c.t_end = now;
      s_changes++;
    }
  }
  if (s_ota == KOS_READY || s_ota == KOS_RUN) {
    if (q.status != KO_NEED) {
      o_status = q.status;
      s_ota = q.status == KO_DONE ? KOS_DONE : KOS_FAIL;
      s_changes++;
    } else {
      if (q.offset > o_asked) o_asked = q.offset;     // alles davor hat das Modul geschrieben
      a.total = o_total;
      a.offset = q.offset;
      a.flags = KO_WAIT;
      if (q.offset >= o_base && q.offset < o_base + o_fill) {
        uint32_t n = o_base + o_fill - q.offset;
        a.len = n > KP_OTA_CHUNK ? KP_OTA_CHUNK : n;
        memcpy(a.data, o_buf + (q.offset - o_base), a.len);
        a.flags = KO_DATA;
      }
    }
  }
  kp_head(a.h, KP_OTA_DATA);
  memcpy(a.nonce, q.nonce, sizeof(a.nonce));
  kp_sign(s_key, &a, sizeof(a));
  send_to(s_mac, &a, sizeof(a));
}

// Ein Stueck des Mitschnitts. Laeuft im Funk-Task; Loeschen und Schreiben des Flashs ausserhalb der Sperre.
static void on_cap_data(const Rx &r) {
  const KpCapData &q = *(const KpCapData *)r.d;
  uint8_t key[KP_KEY_LEN], mac[6];
  {
    Guard g;
    if (!s_paired || memcmp(r.mac, s_mac, 6) != 0) return;
    if (!kp_verify(s_key, r.d, r.len) || !kp_order_ok(s_order, q.boot, q.seq)) return;
    s_seen = millis() ? millis() : 1;
    memcpy(key, s_key, sizeof(key));
    memcpy(mac, s_mac, 6);
  }
  const esp_partition_t *p = cap_part();
  KpCapAck a = {};
  a.flags = KCA_NEXT;
  bool ok = true;
  if (!p || q.total > p->size || q.total < sizeof(KcapHead)) {
    a.flags = KCA_STOP;
  } else if (q.offset == 0 && q.len >= 6 && !(c_st == KCS_RECV && c_total == q.total && c_next > 0)) {
    // neuer Mitschnitt (bzw. noch einmal geschickt): Platz loeschen, Kennung zuletzt
    c_have = 0;
    uint32_t sz = (q.total + 4095) & ~4095UL;
    ok = esp_partition_erase_range(p, 0, sz) == ESP_OK;
    memcpy(c_magic, q.data, 6);
    ok = ok && esp_partition_write(p, 6, q.data + 6, q.len - 6) == ESP_OK;
    Guard g;
    c_total = q.total;
    c_next = ok ? q.len : 0;
    c_st = ok ? KCS_RECV : KCS_FAIL;
    c_err = KR_NONE;
    c_t = c_t_rx = millis();
    s_changes++;
  } else if (c_st == KCS_RECV && q.total == c_total && q.offset == c_next) {
    if (q.len) {
      ok = esp_partition_write(p, q.offset, q.data, q.len) == ESP_OK;
      Guard g;
      if (ok) c_next += q.len;
      c_t_rx = millis();
    } else if (q.offset == c_total) {
      ok = esp_partition_write(p, 0, c_magic, 6) == ESP_OK;
      Guard g;
      c_st = ok ? KCS_DONE : KCS_FAIL;
      c_have = ok ? c_total : 0;
      c_t = millis();
      s_changes++;
      s_ev_cap = true;
      if (ok) a.flags = KCA_DONE;
    }
  } else if (c_st == KCS_DONE && q.len == 0 && q.offset == c_total) {
    a.flags = KCA_DONE;                    // Ende noch einmal (unsere Quittung ging verloren)
  }
  if (!ok) a.flags = KCA_STOP;
  a.next = c_next;
  kp_head(a.h, KP_CAP_ACK);
  memcpy(a.nonce, q.nonce, sizeof(a.nonce));
  kp_sign(key, &a, sizeof(a));
  send_to(mac, &a, sizeof(a));
}

// Eigener Task: Die Antwort muss in wenigen ms da sein, auch wenn loop() gerade eine
// Webseite ausliefert oder auf den MQTT-Server wartet
static void link_task(void *) {
  Rx r;
  for (;;) {
    if (xQueueReceive(s_q, &r, portMAX_DELAY) != pdTRUE) continue;
    uint8_t t = kp_type(r.d, r.len);
    if (t == KP_POLL) on_poll(r);
    else if (t == KP_OTA_REQ) on_ota_req(r);
    else if (t == KP_CAP_DATA) on_cap_data(r);
    else on_pair_req(r);
  }
}

// ---------------------------------------------------------------------
// Oeffentliche Funktionen
// ---------------------------------------------------------------------
void kcan_begin() {
  s_lock = xSemaphoreCreateMutex();
  s_q = xQueueCreate(8, sizeof(Rx));
  Preferences p;
  if (p.begin("i3kcan", true)) {
    if (p.getBytesLength("key") == sizeof(s_key) && p.getBytesLength("mac") == 6) {
      p.getBytes("key", s_key, sizeof(s_key));
      p.getBytes("mac", s_mac, 6);
      s_paired = true;
    }
    p.end();
  }
  if (const esp_partition_t *cp = cap_part()) {
    KcapHead h;
    uint32_t n;
    if (esp_partition_read(cp, 0, &h, sizeof(h)) == ESP_OK && (n = kcap_size(h)) && n <= cp->size) c_have = n;
  }
  if (esp_now_init() != ESP_OK) {
    log_event(TXT("K-CAN-Modul: Funk startet nicht", "K-CAN module: radio failed to start"));
    return;
  }
  xTaskCreate(link_task, "kcan", 8192, nullptr, 4, nullptr);
  esp_now_register_recv_cb(on_recv);
}

void kcan_loop() {
  uint32_t now = millis();
  bool paired = false, result = false, first = false, pair_end = false, clk_set = false, cap_done = false;
  KpTime clk_t = {};
  uint32_t clk_age = 0;
  uint8_t c = 0, res = 0;
  {
    Guard g;
    if (s_pair_until && (int32_t)(now - s_pair_until) >= 0) {
      s_pair_until = 0;
      s_pend = false;
      pair_end = true;
      s_changes++;
    }
    if (s_c.result == KR_RUNNING) {
      if (!s_c.taken && now - s_c.t0 > DELIVER_MS) s_c.result = KR_UNREACHABLE;
      else if (s_c.taken && now - s_c.t_taken > RESULT_MS) s_c.result = KR_LOST;
      if (s_c.result != KR_RUNNING) {
        s_c.t_end = now;
        s_ev_result = true;
        s_changes++;
      }
    }
    if (s_ev_paired) { paired = true; s_ev_paired = false; s_changes++; }
    if (s_ev_first) { first = true; s_ev_first = false; }
    if (s_ev_result) { result = true; s_ev_result = false; }
    if (s_clk_new) {
      s_clk_new = false;
      KpTime t;
      // Uhr des Adapters nach dem Auto stellen (hoechstens einen Tag alte Angabe des Moduls)
      if (s_clk.dlc && s_clk.age_s < 0xFFFE && kp_clock_decode(s_clk.raw, s_clk.dlc, t)) {
        clk_t = t;
        clk_age = s_clk.age_s * 1000UL + (now - s_clk_rx);
        clk_set = true;
      }
    }
    // Mitschnitt: Befehl angekommen? Zeitueberschreitungen
    if (c_st == KCS_ARMED && (s_c.cmd == KC_CAPTURE || s_c.cmd == KC_CAP_SEND) && s_c.result != KR_RUNNING) {
      if (s_c.result == KR_CONFIRMED) c_st = KCS_REC;
      else { c_st = KCS_FAIL; c_err = s_c.result; }
      c_t = now;
      s_changes++;
    }
    if ((c_st == KCS_REC && now - c_t > CAP_REC_MS) || (c_st == KCS_RECV && now - c_t_rx > CAP_IDLE_MS)) {
      c_st = KCS_FAIL;
      c_err = KR_LOST;
      c_t = now;
      s_changes++;
    }
    if (s_ev_cap) { s_ev_cap = false; cap_done = true; }
    c = s_c.cmd;
    res = s_c.result;
    // Entkoppeln: Das Modul hat seinen Schluessel geloescht (oder antwortet nicht), dann auch hier
    if (result && c == KC_UNPAIR) forget_locked();
  }
  if (clk_set) net_car_time(clk_t.year, clk_t.mon, clk_t.day, clk_t.hour, clk_t.min, clk_t.sec, clk_age);
  // Modul meldet sich nicht mehr: auch das ist eine Aenderung (MQTT, Weboberflaeche)
  static bool was_online = false;
  KcanInfo i;
  kcan_info(i);
  if (i.online != was_online) {
    was_online = i.online;
    Guard g;
    s_changes++;
  }
  if (paired) log_event(TXT("K-CAN-Modul gekoppelt", "K-CAN module paired"));
  else if (first) log_event(TXT("K-CAN-Modul meldet sich", "K-CAN module is in contact"));
  if (pair_end) log_event(TXT("Koppeln beendet, kein Modul gefunden", "Pairing ended, no module found"));
  if (result) log_event("%s: %s", kcan_cmd_name(c), kcan_result_text(res));
  if (cap_done) log_event(TXT("K-CAN-Mitschnitt angekommen (%lu Bytes)", "K-CAN capture received (%lu bytes)"), (unsigned long)c_have);
}

void kcan_info(KcanInfo &o) {
  memset(&o, 0, sizeof(o));
  Guard g;
  uint32_t now = millis();
  o.paired = s_paired;
  o.age_ms = s_seen ? now - s_seen : UINT32_MAX;
  o.online = s_paired && s_seen && o.age_ms < (net_standby_recent() ? ONLINE_STBY_MS : ONLINE_MS);
  o.st = s_st;
  o.st_valid = s_st_valid;
  memcpy(o.fw, s_fw, sizeof(o.fw));
  memcpy(o.mac, s_mac, 6);
  o.pair_left_s = s_pair_until && (int32_t)(s_pair_until - now) > 0 ? (s_pair_until - now + 999) / 1000 : 0;
  o.cmd = s_c.cmd;
  o.result = s_c.result;
  o.cmd_age_ms = s_c.cmd ? now - (s_c.result == KR_RUNNING ? s_c.t0 : s_c.t_end) : 0;
  o.clk_have = s_clk_have;
  o.clk = s_clk;
  o.clk_age_ms = s_clk_have && s_clk.dlc && s_clk.age_s != 0xFFFF ? now - s_clk_rx + s_clk.age_s * 1000UL : UINT32_MAX;
}

bool kcan_paired() { return s_paired; }
bool kcan_busy() { return s_c.result == KR_RUNNING; }
uint32_t kcan_changes() { return s_changes; }

KcanErr kcan_command(uint8_t cmd, const char *source) {
  if (!s_paired) return KE_NOT_PAIRED;
  if (cmd < KC_UNLOCK || (cmd > KC_FLASH && cmd != KC_MAINT && cmd != KC_UNPAIR && cmd != KC_OTA && cmd != KC_CAPTURE &&
                          cmd != KC_CAP_SEND)) return KE_UNKNOWN;
  {
    Guard g;
    if (s_c.result == KR_RUNNING) return KE_BUSY;
    s_c = Cmd();
    s_c.cmd = cmd;
    do { s_c.id = esp_random(); } while (!s_c.id);
    s_c.t0 = millis();
    s_c.result = KR_RUNNING;
    s_changes++;
  }
  log_event("%s (%s)", kcan_cmd_name(cmd), source);
  return KE_OK;
}

void kcan_pair_start() {
  Guard g;
  if (!kp_keypair(s_priv, s_pub, rng)) return;
  s_pend = false;
  s_pair_until = (millis() + PAIR_MS) | 1;
  s_changes++;
}

void kcan_pair_stop() {
  Guard g;
  s_pair_until = 0;
  s_pend = false;
  s_changes++;
}

void kcan_unpair() { kcan_command(KC_UNPAIR, "Web"); }

void kcan_maint_password(char out[11]) {
  Guard g;
  if (s_paired) kp_maint_password(s_key, out);
  else out[0] = 0;
}

// In Bereitschaft schlaeft der Funk zwischen den WLAN-Beacons, ESP-NOW kommt dann nicht an. Wach bleiben, solange
// ein Befehl oder die Kopplung laeuft, das Auto wach ist, und alle 5 min kurz zum Nachsehen.
bool kcan_need_radio() {
  if (!s_paired) return s_pair_until != 0;
  uint32_t now = millis();
  if (kcan_busy() || s_pair_until || s_ota == KOS_ARMED || s_ota == KOS_READY || s_ota == KOS_RUN) return true;
  if (c_st == KCS_ARMED || c_st == KCS_REC || c_st == KCS_RECV) return true;     // Mitschnitt: Modul schickt von selbst
  if (s_seen && now - s_seen < 10000 && (s_st.flags & KS_BUS_AWAKE)) return true;
  if ((int32_t)(now - s_ear_next) >= 0) {
    s_ear_until = now + EAR_OPEN_MS;
    s_ear_next = now + EAR_EVERY_MS;
  }
  if ((int32_t)(s_ear_until - now) <= 0) return false;
  return !(s_seen && now - s_seen < 1000 && s_ear_until - now < EAR_OPEN_MS - 1000);   // Meldung da: fertig
}

const char *kcan_cmd_name(uint8_t cmd) {
  switch (cmd) {
    case KC_UNLOCK:  return TXT("Entriegeln", "Unlock");
    case KC_LOCK:    return TXT("Verriegeln", "Lock");
    case KC_CLIMATE: return TXT("Klimatisieren", "Climate");
    case KC_FLASH:   return TXT("Lichthupe", "Flash lights");
    case KC_MAINT:   return TXT("Wartung", "Maintenance");
    case KC_UNPAIR:  return TXT("Entkoppeln", "Unpair");
    case KC_OTA:     return TXT("Modul-Update", "Module update");
    case KC_CAPTURE: return TXT("Mitschnitt starten", "Start capture");
    case KC_CAP_SEND: return TXT("Mitschnitt holen", "Fetch capture");
  }
  return "";
}

const char *kcan_result_text(uint8_t r) {
  switch (r) {
    case KR_RUNNING:     return TXT("wird gesendet", "sending");
    case KR_CONFIRMED:   return TXT("erledigt", "done");
    case KR_SENT:        return TXT("gesendet, Wirkung nicht erkannt", "sent, effect not seen");
    case KR_NO_ACK:      return TXT("Auto reagiert nicht", "no reaction from the car");
    case KR_BUS_ERROR:   return TXT("Bus nicht lesbar, Anschluss prüfen", "bus not readable, check wiring");
    case KR_DRIVING:     return TXT("gesperrt, Fahrstufe nicht P", "blocked, not in P");
    case KR_UNSUPPORTED: return TXT("kennt das Modul nicht", "not supported by the module");
    case KR_NO_MEMORY:   return TXT("zu wenig Speicher im Modul", "not enough memory in the module");
    case KR_NO_CAPTURE:  return TXT("das Modul hat keinen Mitschnitt", "the module has no capture");
    case KR_UNREACHABLE: return TXT("Modul nicht erreichbar", "module not reachable");
    case KR_LOST:        return TXT("kein Ergebnis vom Modul", "no result from the module");
  }
  return "";
}

const char *kcan_err_text(KcanErr e) {
  switch (e) {
    case KE_NOT_PAIRED:   return TXT("Kein K-CAN-Modul gekoppelt", "No K-CAN module paired");
    case KE_BUSY:         return TXT("Der vorige Befehl läuft noch", "The previous command is still running");
    case KE_UNKNOWN:      return TXT("Unbekannter Befehl", "Unknown command");
    default:              return "";
  }
}

// ---------------------------------------------------------------------
// Firmware-Update ueber Funk (Weboberflaeche -> Puffer -> Modul)
// ---------------------------------------------------------------------
static void ota_reset_locked(KcanOta st) {
  s_ota = st;
  o_base = o_fill = o_total = o_asked = 0;
  o_eof = false;
  o_status = KO_NEED;
  s_changes++;
}

bool kcan_ota_arm() {
  if (!s_paired) return false;
  if (!o_buf) o_buf = (uint8_t *)malloc(OTA_BUF);
  if (!o_buf) return false;
  {
    Guard g;
    if (s_ota == KOS_RUN || (s_c.result == KR_RUNNING && s_c.cmd != KC_OTA)) return false;
    ota_reset_locked(KOS_ARMED);
    o_t_arm = millis();
  }
  if (s_c.result != KR_RUNNING) kcan_command(KC_OTA, "Web");
  return true;
}

KcanOta kcan_ota_state(uint8_t *pct) {
  Guard g;
  uint32_t now = millis();
  if (s_ota == KOS_ARMED && now - o_t_arm > OTA_ARM_MS) s_ota = KOS_FAIL;
  // Modul kennt den Befehl nicht (Firmware vor 1.12.5)
  if (s_ota == KOS_ARMED && s_c.cmd == KC_OTA && s_c.result != KR_RUNNING && s_c.result != KR_CONFIRMED) {
    s_ota = KOS_FAIL;
    o_status = s_c.result == KR_UNSUPPORTED ? KO_OLD : KO_NEED;
  }
  if ((s_ota == KOS_READY || s_ota == KOS_RUN) && now - o_t_req > OTA_IDLE_MS) s_ota = KOS_FAIL;
  if (s_ota == KOS_READY && now - o_t_ready > 60000) s_ota = KOS_FAIL;      // Upload kam nicht
  if (pct) *pct = o_total ? (uint8_t)((uint64_t)o_asked * 100 / o_total) : 0;
  return s_ota;
}

static String ota_text(uint8_t st) {
  switch (st) {
    case KO_OLD:       return TXT("Die Firmware des Moduls ist älter als 1.12.5 und kann das noch nicht. Einmal per USB mit "
                                  "bmw_i3_kcan_full.bin flashen (Adresse 0x0).",
                                  "The module firmware is older than 1.12.5 and cannot do this yet. Flash it once over USB with "
                                  "bmw_i3_kcan_full.bin (address 0x0).");
    case KO_ERR_FILE:  return TXT("Die Datei ist keine Firmware für das K-CAN-Modul (bmw_i3_kcan_ota.bin).",
                                  "This file is not a firmware for the K-CAN module (bmw_i3_kcan_ota.bin).");
    case KO_ERR_CHECK: return TXT("Prüfsumme falsch, die Datei ist beschädigt.", "Checksum wrong, the file is damaged.");
    case KO_ERR_BEGIN: return TXT("Datei zu groß für das Modul.", "File too large for the module.");
    case KO_ERR_WRITE: return TXT("Modul konnte nicht in den Flash schreiben.", "The module could not write to flash.");
  }
  return TXT("Das Modul hat aufgehört nachzufragen (Funkverbindung?). Die alte Firmware bleibt.",
             "The module stopped asking for data (radio link?). The old firmware stays.");
}

bool kcan_ota_begin(uint32_t size, String &err) {
  Guard g;
  if (s_ota != KOS_READY) {
    err = TXT("Das Modul ist nicht bereit. Seite neu laden und noch einmal.", "The module is not ready. Reload the page and try again.");
    return false;
  }
  if (size < 65536 || size > 1740 * 1024) {
    err = TXT("Keine gültige Datei", "no valid file");
    ota_reset_locked(KOS_FAIL);
    return false;
  }
  o_total = size;
  s_ota = KOS_RUN;
  return true;
}

// Haengt Daten an den Puffer. Ist er voll, wird gewartet, bis das Modul abgeholt hat
// (das bremst den Upload aus dem Browser auf Funkgeschwindigkeit).
bool kcan_ota_write(const uint8_t *d, size_t n, String &err) {
  while (n) {
    {
      Guard g;
      if (s_ota != KOS_RUN) {
        err = s_ota == KOS_FAIL ? ota_text(o_status) : String(TXT("abgebrochen", "aborted"));
        return false;
      }
      if (o_asked > o_base) {                   // Abgeholtes vorne wegwerfen
        uint32_t drop = o_asked - o_base;
        if (drop > o_fill) drop = o_fill;
        memmove(o_buf, o_buf + drop, o_fill - drop);
        o_base += drop;
        o_fill -= drop;
      }
      size_t k = OTA_BUF - o_fill;
      if (k > n) k = n;
      if (k) {
        memcpy(o_buf + o_fill, d, k);
        o_fill += k;
        d += k;
        n -= k;
        continue;
      }
    }
    if (kcan_ota_state(nullptr) == KOS_FAIL) continue;   // Zeitueberschreitung: oben melden
    delay(2);
  }
  return true;
}

bool kcan_ota_end(String &err) {
  {
    Guard g;
    o_eof = true;
  }
  uint32_t t0 = millis();
  for (;;) {
    KcanOta st = kcan_ota_state(nullptr);
    if (st == KOS_DONE) {
      log_event(TXT("K-CAN-Modul: neue Firmware eingespielt, Modul startet neu", "K-CAN module: new firmware installed, module restarting"));
      Guard g;
      ota_reset_locked(KOS_IDLE);
      return true;
    }
    if (st != KOS_RUN || millis() - t0 > 60000) {
      Guard g;
      err = ota_text(o_status);
      ota_reset_locked(KOS_FAIL);
      log_event(TXT("K-CAN-Modul: Update fehlgeschlagen", "K-CAN module: update failed"));
      return false;
    }
    delay(20);
  }
}

void kcan_ota_abort() {
  Guard g;
  if (s_ota != KOS_IDLE) ota_reset_locked(KOS_FAIL);
}

String kcan_ota_error() {
  Guard g;
  return ota_text(o_status);
}

// ---------------------------------------------------------------------
// Mitschnitt (ab 1.12.15)
// ---------------------------------------------------------------------
KcanErr kcan_cap_command(bool start) {
  KcanErr e = kcan_command(start ? KC_CAPTURE : KC_CAP_SEND, "Web");
  if (e != KE_OK) return e;
  Guard g;
  c_st = KCS_ARMED;
  c_err = KR_NONE;
  c_t = millis();
  s_changes++;
  return KE_OK;
}

void kcan_cap_info(KcanCapInfo &o) {
  Guard g;
  o.st = c_st;
  o.secs = (millis() - c_t) / 1000;
  o.pct = c_total ? (uint8_t)((uint64_t)c_next * 100 / c_total) : 0;
  o.have = c_have;
  o.err = c_err;
}

static bool cap_flash_read(uint32_t off, void *buf, uint32_t n, void *) {
  const esp_partition_t *p = cap_part();
  return p && off + n <= p->size && esp_partition_read(p, off, buf, n) == ESP_OK;
}

bool kcan_cap_text(kcap_line_t line, void *ctx, bool de) {
  if (!c_have) return false;
  return kcap_text(cap_flash_read, line, ctx, de);
}
