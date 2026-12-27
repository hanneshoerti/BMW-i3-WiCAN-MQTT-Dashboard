/*
 * kcan_radio.cpp - siehe kcan_radio.h
 */
#include "kcan_radio.h"
#include "modul_log.h"
#include "version.h"
#include "kcan_bus.h"
#include <WiFi.h>
#include <Preferences.h>
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_random.h"
#include "esp_task_wdt.h"
#include <Update.h>
#include "kcan_cap.h"

extern const char I3_FW_ID[];          // in BMW_i3_KCAN.ino: Kennung, die eine neue Firmware enthalten muss

#define POLL_ACTIVE_MS     500        // Auto wach
// Auto schlaeft, Haupt-Adapter erreichbar: Reaktionszeit, im Haupt-Adapter einstellbar (2, 5 oder 10 s)
#define POLL_LONELY_MS     10000      // seit 12 min kein Kontakt
#define POLL_DEAD_MS       30000      // seit 1 h kein Kontakt (Haupt-Adapter im Tiefschlaf); hoechstens 30 s (Wunsch Besitzer)
#define POLL_DROWSY_MS     30000      // Auto schlaeft seit DROWSY_AFTER_MS: so oft fragen (nie seltener)
#define DROWSY_AFTER_MS    (60UL * 60000UL)
#define LONELY_MS          (12UL * 60000UL)
#define HOP_MS             (330UL * 1000UL)     // im Schlaf: der Haupt-Adapter hoert alle 5 min zu. Verpasst? Kanaele mitpruefen
#define DEAD_MS            (60UL * 60000UL)
#define SWEEP_ACTIVE_MS    3000       // Auto wach, kein Kontakt: so oft alle Kanaele absuchen
#define RSP_WAIT_MS        80         // so lange auf die Antwort warten
#define PAIR_WINDOW_MS     600000     // ohne Kopplung: 10 min nach dem Start suchen
#define REPAIR_WINDOW_MS   300000     // gekoppelt, frisch eingesteckt und kein Kontakt: 5 min neu koppelbar
#define REPAIR_AFTER_MS    30000

static const uint8_t BCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static bool s_on = false, s_paired = false, s_power_on = false;
static uint8_t s_key[KP_KEY_LEN], s_mac[6];
static uint8_t s_ch = 1, s_ch_saved = 0;
static uint32_t s_boot = 0, s_seq = 0;
static uint32_t s_last_ok = 0, s_last_poll = 0, s_last_sweep = 0, s_last_pair = 0;
static bool s_soon = false;
static uint8_t s_react_s = 2;
static bool s_clock_ok = false;   // Haupt-Adapter versteht KpPollClk (KM_CLOCK in seiner Antwort)

// Koppeln: neuer Schluessel gilt erst, wenn eine damit unterschriebene Antwort kam
static uint8_t s_priv[32], s_pub[32];
static bool s_have_keys = false;

// Empfang (WLAN-Task -> loop)
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool s_rx_new = false;
static uint8_t s_rx[250], s_rx_mac[6];
static int s_rx_len = 0;
static volatile int s_tx_state = 0;   // 0 offen, 1 ok, 2 nicht quittiert

static int rng(void *, unsigned char *b, size_t n) { esp_fill_random(b, n); return 0; }

static void on_recv(const esp_now_recv_info_t *info, const uint8_t *d, int len) {
  if (len <= 0 || len > (int)sizeof(s_rx)) return;
  uint8_t t = kp_type(d, len);
  if (t != KP_RSP && t != KP_PAIR_RSP && t != KP_OTA_DATA && t != KP_CAP_ACK) return;
  portENTER_CRITICAL(&s_mux);
  memcpy(s_rx, d, len);
  memcpy(s_rx_mac, info->src_addr, 6);
  s_rx_len = len;
  s_rx_new = true;
  portEXIT_CRITICAL(&s_mux);
}

static void on_sent(const uint8_t *, esp_now_send_status_t st) { s_tx_state = st == ESP_NOW_SEND_SUCCESS ? 1 : 2; }

static bool take_rx(uint8_t *buf, int &len, uint8_t mac[6]) {
  if (!s_rx_new) return false;
  portENTER_CRITICAL(&s_mux);
  len = s_rx_len;
  memcpy(buf, s_rx, len);
  memcpy(mac, s_rx_mac, 6);
  s_rx_new = false;
  portEXIT_CRITICAL(&s_mux);
  return true;
}

static void set_peer(const uint8_t mac[6]) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t p = {};
  memcpy(p.peer_addr, mac, 6);
  p.ifidx = WIFI_IF_STA;
  p.channel = 0;
  esp_now_add_peer(&p);
}

static void radio_on() {
  if (s_on) return;
  esp_wifi_start();
  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_max_tx_power(78);         // 19,5 dBm
  esp_wifi_set_channel(s_ch, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) {
    mlog("Funk: ESP-NOW startet nicht");
    esp_wifi_stop();
    return;
  }
  esp_now_register_recv_cb(on_recv);
  esp_now_register_send_cb(on_sent);
  set_peer(BCAST);
  if (s_paired) set_peer(s_mac);
  s_on = true;
}

void radio_off() {
  if (!s_on) return;
  esp_now_deinit();
  esp_wifi_stop();
  s_on = false;
}

static void save_pairing() {
  Preferences p;
  p.begin("i3kcan", false);
  p.putBytes("key", s_key, sizeof(s_key));
  p.putBytes("mac", s_mac, 6);
  p.putUChar("ch", s_ch);
  p.end();
  s_ch_saved = s_ch;
}

static void remember_channel() {
  if (s_ch == s_ch_saved) return;
  Preferences p;
  p.begin("i3kcan", false);
  p.putUChar("ch", s_ch);
  p.end();
  s_ch_saved = s_ch;
}

void radio_begin(bool power_on) {
  s_power_on = power_on;
  Preferences p;
  p.begin("i3kcan", false);
  s_boot = p.getUInt("boot", 0) + 1;
  p.putUInt("boot", s_boot);             // jeder Start zaehlt: Wiederholungen alter Meldungen fallen auf
  s_paired = p.getBytesLength("key") == sizeof(s_key) && p.getBytesLength("mac") == 6;
  if (s_paired) {
    p.getBytes("key", s_key, sizeof(s_key));
    p.getBytes("mac", s_mac, 6);
  }
  s_ch = s_ch_saved = p.getUChar("ch", 1);
  s_react_s = kp_react_s(kp_react_flags(p.getUChar("react", 2)));
  p.end();
  if (s_ch < 1 || s_ch > 13) s_ch = 1;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  wifi_country_t c = {};
  memcpy(c.cc, "AT", 3);
  c.schan = 1;
  c.nchan = 13;
  c.policy = WIFI_COUNTRY_POLICY_MANUAL;
  esp_wifi_set_country(&c);
  radio_on();
  mlog(s_paired ? "Gekoppelt, suche Haupt-Adapter (Kanal %u)" : "Noch nicht gekoppelt (Kanal %u)", s_ch);
}

// Einstellung kommt mit jeder Antwort des Haupt-Adapters. Gespeichert nur bei einer Aenderung.
static void set_react(uint8_t s) {
  if (s == s_react_s) return;
  s_react_s = s;
  Preferences p;
  p.begin("i3kcan", false);
  p.putUChar("react", s);
  p.end();
  mlog("Reaktionszeit im Stand: %u s", s);
}

uint32_t radio_react_ms() { return s_react_s * 1000UL; }

static void set_channel(uint8_t ch) {
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
}

// Einmal melden und auf die unterschriebene Antwort warten
static bool poll_once(uint8_t ch, const uint8_t *mac, const uint8_t *key) {
  set_channel(ch);
  set_peer(mac);
  // Mit Uhrzeit nur, wenn der Haupt-Adapter das laengere Paket kennt. Bis dahin wie bisher.
  uint8_t pb[sizeof(KpPollClk)] = {};
  KpPoll &p = *(KpPoll *)pb;
  const size_t plen = s_clock_ok ? sizeof(KpPollClk) : sizeof(KpPoll);
  kp_head(p.h, KP_POLL);
  p.boot = s_boot;
  p.seq = ++s_seq;
  esp_fill_random(p.nonce, sizeof(p.nonce));
  modul_fill(p);
  strlcpy(p.fw, FW_VERSION, sizeof(p.fw));
  if (s_clock_ok) modul_fill_clock(((KpPollClk *)pb)->clk);
  kp_sign(key, pb, plen);

  s_rx_new = false;
  s_tx_state = 0;
  if (esp_now_send(mac, pb, plen) != ESP_OK) return false;
  uint32_t t0 = millis();
  while (s_tx_state == 0 && millis() - t0 < 40) { modul_idle(); delay(1); }
  if (s_tx_state != 1) return false;

  t0 = millis();
  while (millis() - t0 < RSP_WAIT_MS) {
    uint8_t b[250], m[6];
    int n;
    if (take_rx(b, n, m) && kp_type(b, n) == KP_RSP && memcmp(m, mac, 6) == 0) {
      const KpRsp &r = *(const KpRsp *)b;
      if (memcmp(r.nonce, p.nonce, sizeof(p.nonce)) == 0 && kp_verify(key, b, n)) {
        if (p.result > KR_RUNNING) modul_result_seen(p.cmd_id);
        if (r.cmd != KC_NONE) modul_command(r.cmd, r.cmd_id);
        set_react(kp_react_s(r.flags));
        s_clock_ok = (r.flags & KM_CLOCK) != 0;
        return true;
      }
    }
    modul_idle();
    delay(1);
  }
  return false;
}

static bool sweep(const uint8_t *mac, const uint8_t *key) {
  for (uint8_t ch = 1; ch <= 13; ch++) {
    if (poll_once(ch, mac, key)) {
      if (ch != s_ch) mlog("Funk: Haupt-Adapter auf Kanal %u", ch);
      s_ch = ch;
      return true;
    }
  }
  set_channel(s_ch);
  return false;
}

static void contact() {
  if (!s_last_ok || millis() - s_last_ok > LONELY_MS) mlog("Kontakt zum Haupt-Adapter (Kanal %u)", s_ch);
  s_last_ok = millis() ? millis() : 1;
  remember_channel();
}

// Auf allen Kanaelen rufen. Der Haupt-Adapter antwortet nur, wenn dort "Koppeln" laeuft.
static void pair_round() {
  if (!s_have_keys) {
    s_have_keys = kp_keypair(s_priv, s_pub, rng);
    if (!s_have_keys) { mlog("Koppeln: Schluessel fehlgeschlagen"); return; }
  }
  KpPairReq q = {};
  kp_head(q.h, KP_PAIR_REQ);
  memcpy(q.pub, s_pub, 32);
  strlcpy(q.fw, FW_VERSION, sizeof(q.fw));
  for (uint8_t ch = 1; ch <= 13; ch++) {
    set_channel(ch);
    s_rx_new = false;
    if (esp_now_send(BCAST, (const uint8_t *)&q, sizeof(q)) != ESP_OK) continue;
    uint32_t t0 = millis();
    while (millis() - t0 < 45) {
      uint8_t b[250], m[6], key[KP_KEY_LEN];
      int n;
      if (take_rx(b, n, m) && kp_type(b, n) == KP_PAIR_RSP) {
        const KpPairRsp &r = *(const KpPairRsp *)b;
        if (kp_shared(s_priv, r.pub, s_pub, r.pub, key, rng) && kp_verify(key, b, n)) {
          // Erst uebernehmen, wenn der Haupt-Adapter mit diesem Schluessel antwortet
          for (int i = 0; i < 10; i++) {
            if (poll_once(ch, m, key)) {
              memcpy(s_key, key, sizeof(s_key));
              memcpy(s_mac, m, 6);
              s_ch = ch;
              s_paired = true;
              save_pairing();
              memset(s_priv, 0, sizeof(s_priv));
              s_have_keys = false;
              contact();
              mlog("Gekoppelt mit %02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
              return;
            }
            delay(50);
          }
        }
      }
      modul_idle();
      delay(1);
    }
  }
  set_channel(s_ch);
}

bool radio_searching() {
  uint32_t now = millis();
  if (!s_paired) return now < PAIR_WINDOW_MS;
  // Haupt-Adapter getauscht oder komplett neu geflasht: Modul kurz vom Strom trennen, dann ist es
  // wieder koppelbar. Nur direkt nach dem Einstecken, nicht nach einem gewoehnlichen Neustart.
  return s_power_on && !s_last_ok && now > REPAIR_AFTER_MS && now < REPAIR_WINDOW_MS;
}

static uint32_t interval() {
  if (modul_active()) return POLL_ACTIVE_MS;
  uint32_t a = radio_contact_age();
  if (a == UINT32_MAX) a = millis();
  if (a > DEAD_MS) return POLL_DEAD_MS;
  if (a > LONELY_MS) return POLL_LONELY_MS;
  // Schlaeft das Auto schon 1 h, reicht alle 30 s: Ein Befehl braucht dann bis zu 30 s (die BMW-App 50-100 s).
  // Auf den Bus schaut das Modul weiter in der eingestellten Reaktionszeit (kostet kaum etwas).
  uint32_t r = radio_react_ms();
  if (bus_quiet_ms() >= DROWSY_AFTER_MS && r < POLL_DROWSY_MS) r = POLL_DROWSY_MS;
  return r;
}

uint32_t radio_sleep_due_ms() {
  if (!s_paired) return POLL_DEAD_MS;
  uint32_t d = millis() - s_last_poll, iv = interval();
  return d >= iv ? 0 : iv - d;
}

void radio_poll_soon() { s_soon = true; }

void radio_loop() {
  uint32_t now = millis();
  if (radio_searching() && now - s_last_pair >= 1000) {
    radio_on();
    if (s_on) pair_round();
    s_last_pair = millis();
  }
  if (!s_paired) return;
  now = millis();
  if (!s_soon && now - s_last_poll < interval()) return;
  s_soon = false;
  s_last_poll = now;
  radio_on();
  if (!s_on) return;
  if (poll_once(s_ch, s_mac, s_key)) {
    contact();
    return;
  }
  // Kein Kontakt: hat der Router den Funkkanal gewechselt?
  uint32_t a = radio_contact_age();
  if (a == UINT32_MAX) a = now;
  if (!modul_active() && a > HOP_MS && a <= LONELY_MS) {
    static uint8_t hop = 0;
    for (int i = 0; i < 2; i++) {               // je Meldung zwei weitere Kanaele, nach 14 s einmal rundherum
      hop = hop % 13 + 1;
      if (hop == s_ch) continue;
      if (poll_once(hop, s_mac, s_key)) {
        s_ch = hop;
        mlog("Funk: Haupt-Adapter auf Kanal %u", hop);
        contact();
        return;
      }
    }
    set_channel(s_ch);
    return;
  }
  bool sw = modul_active() ? (a > 5000 && now - s_last_sweep >= SWEEP_ACTIVE_MS) : a > LONELY_MS;
  if (sw) {
    s_last_sweep = now;
    if (sweep(s_mac, s_key)) contact();
  }
}

bool radio_paired() { return s_paired; }
uint32_t radio_contact_age() { return s_last_ok ? millis() - s_last_ok : UINT32_MAX; }
bool radio_contact(uint32_t ms) { return radio_contact_age() < ms; }
uint8_t radio_channel() { return s_ch; }

void radio_forget() {
  Preferences p;
  p.begin("i3kcan", false);
  p.remove("key");
  p.remove("mac");
  p.end();
  s_paired = false;
  memset(s_key, 0, sizeof(s_key));
}

void radio_maint_password(char out[11]) {
  if (s_paired) kp_maint_password(s_key, out);
  else out[0] = 0;
}

// ---------------------------------------------------------------------
// Firmware-Update ueber Funk (siehe KpOtaReq in kcan_proto.h). Blockiert, bis fertig oder abgebrochen.
// Die laufende Firmware bleibt, bis die neue vollstaendig und geprueft ist. Startet die neue und
// erreicht den Haupt-Adapter 15 min lang nicht, geht das Modul von selbst zurueck (confirm_loop).
// ---------------------------------------------------------------------
#define OTA_SILENT_MS  30000      // keine Antwort vom Haupt-Adapter
#define OTA_NODATA_MS  120000     // Haupt-Adapter antwortet, hat aber keine Daten (Upload kam nicht)

void radio_ota_run() {
  if (!s_paired) return;
  radio_on();
  if (!s_on) return;
  set_channel(s_ch);
  set_peer(s_mac);
  mlog("Update ueber Funk: warte auf Daten");
  uint32_t off = 0, total = 0, t_answer = millis(), t_data = millis(), t_log = 0;
  uint8_t status = KO_NEED;
  bool begun = false;
  KpIdScan id;
  for (;;) {
    esp_task_wdt_reset();
    uint32_t now = millis();
    if (now - t_answer > OTA_SILENT_MS) { mlog("Update: Haupt-Adapter antwortet nicht mehr"); break; }
    if (status == KO_NEED && now - t_data > OTA_NODATA_MS) { mlog("Update: keine Daten bekommen"); break; }

    KpOtaReq q = {};
    kp_head(q.h, KP_OTA_REQ);
    q.boot = s_boot;
    q.seq = ++s_seq;
    esp_fill_random(q.nonce, sizeof(q.nonce));
    q.offset = off;
    q.status = status;
    kp_sign(s_key, &q, sizeof(q));
    s_rx_new = false;
    if (esp_now_send(s_mac, (const uint8_t *)&q, sizeof(q)) != ESP_OK) { delay(5); continue; }

    KpOtaData d;
    bool got = false;
    uint32_t t0 = millis();
    while (!got && millis() - t0 < 60) {
      uint8_t b[250], m[6];
      int n;
      if (take_rx(b, n, m) && kp_type(b, n) == KP_OTA_DATA && memcmp(m, s_mac, 6) == 0) {
        memcpy(&d, b, sizeof(d));
        got = memcmp(d.nonce, q.nonce, sizeof(q.nonce)) == 0 && kp_verify(s_key, b, n);
      }
      if (!got) { modul_idle(); delay(1); }
    }
    if (!got) continue;
    t_answer = millis();
    s_last_ok = t_answer ? t_answer : 1;

    if (d.flags == KO_STOP) {                              // abgebrochen, oder unser Ergebnis ist angekommen
      if (status == KO_NEED) mlog("Update: vom Haupt-Adapter abgebrochen");
      break;
    }
    if (status != KO_NEED) continue;                       // Ergebnis noch nicht bestaetigt: noch einmal melden
    if (d.flags == KO_WAIT || d.offset != off || d.len == 0) {
      if (d.flags == KO_WAIT) delay(15);
      continue;
    }
    if (!begun) {
      total = d.total;
      if (total < 65536 || !Update.begin(total)) {
        mlog("Update: %lu Bytes passen nicht", (unsigned long)total);
        status = KO_ERR_BEGIN;
        continue;
      }
      begun = true;
      mlog("Update: empfange %lu Bytes", (unsigned long)total);
    }
    kp_id_scan(id, I3_FW_ID, d.data, d.len);
    if (d.total != total || Update.write(d.data, d.len) != d.len) {
      Update.abort();
      status = KO_ERR_WRITE;
      mlog("Update: Schreiben fehlgeschlagen");
      continue;
    }
    off += d.len;
    t_data = millis();
    if (t_data - t_log > 10000) {
      t_log = t_data;
      mlog("Update: %u %%", (unsigned)((uint64_t)off * 100 / total));
    }
    if (off >= total) {
      if (!id.found) { Update.abort(); status = KO_ERR_FILE; }
      else if (!Update.end(true)) status = KO_ERR_CHECK;
      else status = KO_DONE;
      mlog(status == KO_DONE ? "Update: geprueft, Neustart" : "Update: Datei abgelehnt (%u)", status);
    }
  }
  if (begun && status == KO_NEED) Update.abort();
  if (status == KO_DONE) {
    delay(200);
    ESP.restart();
  }
}

// ---------------------------------------------------------------------
// Mitschnitt an den Haupt-Adapter schicken (siehe KpCapData in kcan_proto.h). Blockiert, bis alles
// angekommen ist oder der Haupt-Adapter 20 s nicht antwortet. Der Mitschnitt bleibt danach im Speicher
// und kann noch einmal angefordert werden (KC_CAP_SEND).
// ---------------------------------------------------------------------
#define CAP_SILENT_MS 20000

bool radio_cap_send() {
  uint32_t total = cap_size();
  if (!s_paired || !total) return false;
  radio_on();
  if (!s_on) return false;
  set_channel(s_ch);
  set_peer(s_mac);
  mlog("Mitschnitt: schicke %lu Bytes", (unsigned long)total);
  uint32_t off = 0, t_answer = millis();
  for (;;) {
    esp_task_wdt_reset();
    if (millis() - t_answer > CAP_SILENT_MS) { mlog("Mitschnitt: Haupt-Adapter antwortet nicht"); return false; }
    KpCapData q = {};
    kp_head(q.h, KP_CAP_DATA);
    q.boot = s_boot;
    q.seq = ++s_seq;
    esp_fill_random(q.nonce, sizeof(q.nonce));
    q.offset = off;
    q.total = total;
    uint32_t n = total - off;
    q.len = n > KP_CAP_CHUNK ? KP_CAP_CHUNK : n;
    if (q.len) cap_read(off, q.data, q.len);
    kp_sign(s_key, &q, sizeof(q));
    s_rx_new = false;
    if (esp_now_send(s_mac, (const uint8_t *)&q, sizeof(q)) != ESP_OK) { delay(5); continue; }

    KpCapAck a;
    bool got = false;
    uint32_t t0 = millis();
    while (!got && millis() - t0 < 80) {
      uint8_t b[250], m[6];
      int k;
      if (take_rx(b, k, m) && kp_type(b, k) == KP_CAP_ACK && memcmp(m, s_mac, 6) == 0) {
        memcpy(&a, b, sizeof(a));
        got = memcmp(a.nonce, q.nonce, sizeof(q.nonce)) == 0 && kp_verify(s_key, b, k);
      }
      if (!got) { modul_idle(); delay(1); }
    }
    if (!got) continue;
    t_answer = millis();
    s_last_ok = t_answer ? t_answer : 1;
    if (a.flags == KCA_DONE) { mlog("Mitschnitt: angekommen"); return true; }
    if (a.flags == KCA_STOP) { mlog("Mitschnitt: vom Haupt-Adapter abgelehnt"); return false; }
    if (a.next <= total) off = a.next;    // weiter (oder noch einmal ab dort)
  }
}
