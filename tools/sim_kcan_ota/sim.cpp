// Haupt-Adapter (kcan_link.cpp) und K-CAN-Modul (kcan_radio.cpp) gegeneinander, Funk simuliert.
// Prueft das Firmware-Update ueber Funk mit Paketverlust, falscher Datei und Abbruch. Start: tools/sim_kcan_ota.sh
#include <Arduino.h>
#include <cstdarg>
#include <atomic>
#include <random>
#include "esp_now.h"
#include "Update.h"
#include "Preferences.h"
#include "WiFi.h"
#include "modul_log.h"
#include <unistd.h>
#include "config.h"
#include "kcan_link.h"
#include "kcan_radio.h"

thread_local int g_dev = 0;        // 0 = Haupt-Adapter, 1 = Modul
EspClass ESP;
WiFiClass WiFi;
UpdateClass Update;
Config cfg;
std::map<std::string, std::vector<uint8_t>> g_prefs[2];
bool net_in_standby() { return false; }
bool net_standby_recent() { return false; }
static int g_car_time_hm = -1;                 // zuletzt gestellte Uhrzeit (hh*100+mm)
bool net_car_time(int, int, int, int hour, int min, int, uint32_t) { g_car_time_hm = hour * 100 + min; return true; }
void log_event(const char *fmt, ...) {
  va_list a; va_start(a, fmt); printf("[Haupt %6u] ", millis()); vprintf(fmt, a); printf("\n"); va_end(a);
}

// --- Funk ---
static const uint8_t MAC[2][6] = { { 2, 0, 0, 0, 0, 1 }, { 2, 0, 0, 0, 0, 2 } };
static esp_now_recv_cb_t s_rcb[2];
static esp_now_send_cb_t s_scb[2];
static double g_loss = 0.0;
static std::atomic<long> g_sent{0}, g_lost{0};
struct Air { int to; std::string d; uint32_t at; };
static std::mutex s_am;
static std::deque<Air> s_air;
esp_err_t esp_now_init() { return 0; }
esp_err_t esp_now_deinit() { return 0; }
esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t c) { s_rcb[g_dev] = c; return 0; }
esp_err_t esp_now_register_send_cb(esp_now_send_cb_t c) { s_scb[g_dev] = c; return 0; }
esp_err_t esp_now_send(const uint8_t *, const uint8_t *d, size_t n) {
  static std::mt19937 r(7);
  static std::mutex rm;
  bool lost;
  { std::lock_guard<std::mutex> l(rm); lost = std::uniform_real_distribution<>(0, 1)(r) < g_loss; }
  g_sent++;
  int from = g_dev;
  if (lost) g_lost++;
  else { std::lock_guard<std::mutex> l(s_am); s_air.push_back({ 1 - from, std::string((const char *)d, n), millis() + 1 }); }
  if (s_scb[from]) s_scb[from](MAC[1 - from], lost ? ESP_NOW_SEND_FAIL : ESP_NOW_SEND_SUCCESS);
  return 0;
}
static void air_thread() {
  for (;;) {
    Air a; bool have = false;
    { std::lock_guard<std::mutex> l(s_am); if (!s_air.empty() && s_air.front().at <= millis()) { a = s_air.front(); s_air.pop_front(); have = true; } }
    if (!have) { std::this_thread::sleep_for(std::chrono::microseconds(200)); continue; }
    g_dev = a.to;
    esp_now_recv_info_t i = { MAC[1 - a.to] };
    if (s_rcb[a.to]) s_rcb[a.to](&i, (const uint8_t *)a.d.data(), (int)a.d.size());
  }
}

// --- Modul: Teile aus BMW_i3_KCAN.ino ---
extern const char I3_FW_ID[] = "I3FW-ID:kcan";
static std::vector<uint8_t> g_img;       // was im Browser hochgeladen wird
static std::atomic<int> g_restarts{0};
static bool m_ota = false;
static uint32_t m_id = 0, m_cmd = 0, m_res = 0, m_last = 0;
bool UpdateClass::end(bool) { bool ok = on && got.size() == want && got == g_img; on = false; return ok; }
bool modul_command(uint8_t cmd, uint32_t id) {
  if (!id || id == m_last) return false;
  m_last = id; m_id = id; m_cmd = cmd;
  if (cmd == KC_OTA) { m_res = KR_CONFIRMED; m_ota = true; }
  else m_res = KR_UNSUPPORTED;
  radio_poll_soon();
  return true;
}
void modul_fill(KpPoll &p) { p.cmd_id = m_id; p.cmd = m_cmd; p.result = m_res; }
void modul_fill_clock(KpClock &c) { c.dlc = 8; const uint8_t r[8] = { 21, 16, 5, 19, 0xC2, 0xEA, 0x07, 0 }; memcpy(c.raw, r, 8); c.age_s = 1; }
void modul_result_seen(uint32_t) {}
void modul_idle() {}
bool modul_active() { return true; }
static std::atomic<bool> g_stop{false};
static void module_thread() {
  g_dev = 1;
  for (;;) {
    try {
      radio_begin(false);
      while (!g_stop) {
        radio_loop();
        if (m_ota) { m_ota = false; radio_ota_run(); }
        delay(2);
      }
      return;
    } catch (SimRestart &) {
      g_restarts++;
      mlog("*** Neustart ***");
      m_ota = false;
    }
  }
}

// --- Haupt-Adapter: Upload wie aus der Weboberflaeche ---
static int run_upload(const std::vector<uint8_t> &img, size_t abort_at, String &err) {
  g_dev = 0;
  g_img = img;
  if (!kcan_ota_arm()) { err = "arm"; return 0; }
  uint32_t t0 = millis();
  while (kcan_ota_state(nullptr) != KOS_READY) {
    if (kcan_ota_state(nullptr) == KOS_FAIL || millis() - t0 > 20000) { err = kcan_ota_error(); return 0; }
    delay(20);
  }
  if (!kcan_ota_begin(img.size(), err)) return 0;
  for (size_t o = 0; o < img.size(); o += 1436) {
    if (abort_at && o >= abort_at) { kcan_ota_abort(); err = "abgebrochen"; return 0; }
    size_t n = img.size() - o < 1436 ? img.size() - o : 1436;
    if (!kcan_ota_write(img.data() + o, n, err)) return 0;
  }
  return kcan_ota_end(err) ? 1 : 0;
}

static std::vector<uint8_t> image(size_t n, const char *id) {
  std::vector<uint8_t> v(n);
  std::mt19937 r(n);
  for (auto &b : v) b = r();
  if (id) memcpy(v.data() + n / 3 - 5, id, strlen(id) + 1);   // ueber eine 200-Byte-Grenze
  return v;
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  uint8_t key[32];
  for (int i = 0; i < 32; i++) key[i] = i * 7 + 1;
  for (int d = 0; d < 2; d++) {
    g_prefs[d]["i3kcan/key"] = std::vector<uint8_t>(key, key + 32);
    g_prefs[d]["i3kcan/mac"] = std::vector<uint8_t>(MAC[1 - d], MAC[1 - d] + 6);
  }
  g_dev = 0;
  kcan_begin();
  std::thread(air_thread).detach();
  std::thread([] { g_dev = 0; for (;;) { kcan_loop(); delay(10); } }).detach();
  std::thread(module_thread).detach();
  int fails = 0;
  auto check = [&](bool c, const char *what) { printf("%s %s\n", c ? "OK    " : "FEHLER", what); if (!c) fails++; };
  String err;

  // 1. passende Datei, 5 % Paketverlust
  g_loss = 0.05;
  auto img = image(300000, "I3FW-ID:kcan");
  uint32_t t0 = millis();
  int ok = run_upload(img, 0, err);
  printf("Dauer %u ms, Pakete %ld, verloren %ld, Fehler: %s\n", millis() - t0, (long)g_sent, (long)g_lost, err.c_str());
  delay(500);
  check(ok == 1 && g_restarts == 1, "Update mit 5 % Verlust: eingespielt, Modul startet neu");

  // 2. falsche Datei (Display-Firmware)
  delay(1500);
  err = "";
  ok = run_upload(image(200000, "I3FW-ID:dashboard4"), 0, err);
  printf("Fehler: %s\n", err.c_str());
  check(ok == 0 && g_restarts == 1 && err.startsWith("Die Datei ist keine Firmware"), "falsche Datei: abgelehnt, kein Neustart");

  // 3. Upload bricht in der Mitte ab
  delay(1500);
  err = "";
  ok = run_upload(image(200000, "I3FW-ID:kcan"), 100000, err);
  delay(500);
  check(ok == 0 && g_restarts == 1, "Abbruch mitten im Upload: kein Neustart");
  check(!Update.on, "Modul hat das halbe Update verworfen");

  // 4. danach geht ein normales Update wieder, auch mit 20 % Verlust
  delay(1500);
  g_loss = 0.20;
  err = "";
  t0 = millis();
  ok = run_upload(image(150000, "I3FW-ID:kcan"), 0, err);
  delay(500);
  printf("Dauer %u ms, Fehler: %s\n", millis() - t0, err.c_str());
  check(ok == 1 && g_restarts == 2, "Update nach Abbruch, 20 % Verlust: eingespielt");

  {
    KcanInfo k;
    kcan_info(k);
    check(k.clk_have && k.clk.dlc == 8 && k.clk.raw[0] == 21 && k.clk_age_ms != UINT32_MAX, "Uhrzeit 0x2F8 kommt beim Haupt-Adapter an");
    check(g_car_time_hm == 2116, "Haupt-Adapter stellt seine Uhr nach dem Auto");
  }
  printf("%d Fehler\n", fails);
  g_stop = true;
  fflush(stdout);
  _exit(fails ? 1 : 0);
}
