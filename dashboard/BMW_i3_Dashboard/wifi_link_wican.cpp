/*
 * wifi_link_wican.cpp - siehe wifi_link_wican.h
 */
#include "wifi_link_wican.h"
#include "dashboard_config.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <HWCDC.h>
#include <Update.h>

extern HWCDC USBSerial;

#define RECONNECT_INTERVAL_MS 20000   // laufende Anmeldung nicht abbrechen (WPA2 + DHCP am WiCAN dauern teils > 5 s)
#define CONNECT_GRACE_MS      15000   // so lange nach WiFi.begin() nichts anfassen
#define WIFI_TASK_STACK 8192

static wican_state_cb_t s_on_state = nullptr;
static wican_data_cb_t s_on_data = nullptr;
static char s_ssid[33] = "";
static char s_pass[65] = "";
static bool s_was_connected = false;

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static i3_data_t s_shared;
static volatile bool s_has_new = false;
static volatile uint32_t s_last_ok_ms = 0;
static volatile bool s_ever = false;
static volatile bool s_pin_rejected = false;
static char s_pin[12] = "";
static TaskHandle_t s_task = nullptr;

// Update ueber WLAN (Gegenstueck: firmware/BMW_i3_WiCAN/disp_ota.h)
#define UPD_PORT    8267
#define UPD_WAIT_MS 60000
static char s_upd_token[17] = "";
static WiFiServer *s_upd_srv = nullptr;
static uint32_t s_upd_until = 0;
static volatile int s_upd_progress = -1;

// Ergebnis der letzten WLAN-Suche (fuer die Detailseite und den seriellen Monitor)
static volatile int s_scan_count = -1;    // -1 = noch nicht gesucht
static volatile int s_scan_rssi = 0;
static volatile int s_scan_channel = 0;   // 0 = Hotspot nicht gefunden
static volatile bool s_force = false;
static volatile int s_reason = 0;          // letzter Abbruchgrund der Anmeldung (ESP-IDF wifi_err_reason_t)
static volatile bool s_assoc = false;      // am Hotspot angemeldet (Passwort ok), wartet evtl. noch auf IP
static volatile int s_scan_auth = -1;      // Verschluesselung des Hotspots laut Suche

static void sta_event(arduino_event_id_t e, arduino_event_info_t info) {
  if (e == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
    s_assoc = true;
    s_reason = 0;
  } else if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    s_assoc = false;
    int r = info.wifi_sta_disconnected.reason;
    if (r != WIFI_REASON_ASSOC_LEAVE) s_reason = r;   // 8 = selbst getrennt (vor neuer Suche), kein Fehler
  }
}
static uint32_t s_last_attempt = 0;

// Welches Netz: 0 = Hotspot des WiCAN, 1 = Heim-WLAN (WiCAN ueber seine Adresse im Heimnetz)
static volatile int s_net = 0;
static IPAddress s_home_ip;          // aufgeloeste Adresse des WiCAN im Heimnetz
static bool s_mdns_started = false;
// Heim-WLAN: aus dashboard_config.h oder automatisch vom WiCAN uebernommen (gespeichert)
static char s_home_ssid[33] = HOME_WIFI_SSID;
static char s_home_pass[65] = HOME_WIFI_PASS;
static char s_home_host[33] = WICAN_HOME_HOST;
static char s_home_ip_hint[16] = "";
static bool s_home_checked = false;  // pro Hotspot-Verbindung einmal abfragen

static void home_load() {
  Preferences p;
  if (!p.begin("i3home", true)) return;
  if (p.isKey("ssid")) {
    p.getString("ssid", s_home_ssid, sizeof(s_home_ssid));
    p.getString("pass", s_home_pass, sizeof(s_home_pass));
    p.getString("host", s_home_host, sizeof(s_home_host));
    p.getString("ip", s_home_ip_hint, sizeof(s_home_ip_hint));
  }
  p.end();
}

// Im Hotspot: Heim-WLAN-Daten vom WiCAN holen, damit das Display spaeter auch im Haus verbindet
static void home_fetch(const char *pin) {
  HTTPClient http;
  http.setConnectTimeout(1000);
  http.setTimeout(1500);
  String url = "http://192.168.4.1/api/home";
  if (pin[0]) url += String("?pin=") + pin;
  if (!http.begin(url.c_str())) return;
  int code = http.GET();
  if (code != HTTP_CODE_OK) { http.end(); return; }   // alte WiCAN-Firmware oder PIN falsch
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, http.getString());
  http.end();
  s_home_checked = true;
  if (e) return;
  const char *ss = doc["ssid"] | "", *pw = doc["pass"] | "", *ho = doc["host"] | "", *ip = doc["ip"] | "";
  if (!ss[0]) return;
  if (strcmp(ss, s_home_ssid) || strcmp(pw, s_home_pass) || strcmp(ho, s_home_host) || strcmp(ip, s_home_ip_hint)) {
    strlcpy(s_home_ssid, ss, sizeof(s_home_ssid));
    strlcpy(s_home_pass, pw, sizeof(s_home_pass));
    if (ho[0]) strlcpy(s_home_host, ho, sizeof(s_home_host));
    strlcpy(s_home_ip_hint, ip, sizeof(s_home_ip_hint));
    Preferences p;
    if (p.begin("i3home", false)) {
      p.putString("ssid", s_home_ssid);
      p.putString("pass", s_home_pass);
      p.putString("host", s_home_host);
      p.putString("ip", s_home_ip_hint);
      p.end();
    }
    USBSerial.printf("[WLAN] Heim-WLAN \"%s\" vom WiCAN uebernommen (WiCAN %s / %s.local)\n", s_home_ssid, ip, s_home_host);
  }
}

static bool resolve_home_wican() {
  if (s_home_ip.fromString(s_home_host)) return true;              // feste IP eingetragen
  if (!s_mdns_started) s_mdns_started = MDNS.begin("bmw-i3-display");
  IPAddress ip = MDNS.queryHost(s_home_host, 2000);
  if (ip == IPAddress(0, 0, 0, 0)) {
    // mDNS antwortet nicht (manche Router blocken das): zuletzt bekannte IP probieren
    if (s_home_ip_hint[0] && s_home_ip.fromString(s_home_ip_hint)) return true;
    USBSerial.printf("[WLAN] WiCAN \"%s.local\" im Heimnetz nicht gefunden\n", s_home_host);
    return false;
  }
  s_home_ip = ip;
  USBSerial.printf("[WLAN] WiCAN im Heimnetz: %s\n", ip.toString().c_str());
  return true;
}

void wican_set_callbacks(wican_state_cb_t on_state, wican_data_cb_t on_data) {
  s_on_state = on_state;
  s_on_data = on_data;
}

void wican_set_api_pin(const char *pin) {
  portENTER_CRITICAL(&s_mux);
  strlcpy(s_pin, pin ? pin : "", sizeof(s_pin));
  portEXIT_CRITICAL(&s_mux);
}

bool wican_is_connected() { return WiFi.status() == WL_CONNECTED; }
int wican_rssi() { return wican_is_connected() ? WiFi.RSSI() : 0; }
String wican_ip() { return wican_is_connected() ? WiFi.localIP().toString() : String(""); }
bool wican_pin_rejected() { return s_pin_rejected; }
int wican_wifi_status() { return (int)WiFi.status(); }

uint32_t wican_data_age_ms() {
  if (!s_ever) return UINT32_MAX;
  return millis() - s_last_ok_ms;
}

static i3_value_t val(JsonVariantConst v) {
  i3_value_t r;
  r.valid = v.is<float>() || v.is<int>();
  r.v = r.valid ? v.as<float>() : 0.0f;
  return r;
}

static void poll_once() {
  HTTPClient http;
  http.setConnectTimeout(1000);
  http.setTimeout(1000);

  char pin[12];
  portENTER_CRITICAL(&s_mux);
  strlcpy(pin, s_pin, sizeof(pin));
  portEXIT_CRITICAL(&s_mux);
  String url;
  if (s_net == 1) {
    if (s_home_ip == IPAddress(0, 0, 0, 0) && !resolve_home_wican()) return;
    url = "http://" + s_home_ip.toString() + "/api/data";
  } else {
    url = String(WICAN_API_URL);
  }
  url += String("?dv=" DISP_FW_VERSION);
  if (pin[0]) url += String("&pin=") + pin;
  if (s_upd_srv) url += String("&dupd=") + s_upd_token;   // bereit fuer das Update

  if (!http.begin(url.c_str())) return;
  int code = http.GET();
  if (code < 0 && s_net == 1) s_home_ip = IPAddress(0, 0, 0, 0);   // WiCAN hat evtl. neue IP -> neu aufloesen
  if (code != HTTP_CODE_OK) {
    s_pin_rejected = (code == 401);
    if (code == 401) USBSerial.println("[WLAN] /api/data -> 401: API-PIN fehlt oder falsch");
    http.end();
    return;
  }
  s_pin_rejected = false;
  String payload = http.getString();
  http.end();
  if (s_net == 0 && !s_home_checked) home_fetch(pin);

  JsonDocument doc;
  if (deserializeJson(doc, payload)) return;
  JsonVariantConst v = doc["v"];

  i3_data_t d;
  d.soc = val(v["soc"]);
  d.soc_hv = val(v["soc_hv"]);
  d.soc_max = val(v["soc_max"]);
  d.soc_min = val(v["soc_min"]);
  d.volt = val(v["spannung"]);
  d.curr = val(v["strom"]);
  d.power = val(v["leistung"]);
  d.t_min = val(v["temp_min"]);
  d.t_max = val(v["temp_max"]);
  d.t_avg = val(v["temp_avg"]);
  d.c_min = val(v["zelle_min"]);
  d.c_max = val(v["zelle_max"]);
  d.c_avg = val(v["zelle_avg"]);
  d.cap = val(v["kapazitaet"]);
  d.cap_min = val(v["kapazitaet_min"]);
  d.cap_max = val(v["kapazitaet_max"]);
  d.soh = val(v["soh"]);
  d.range = val(v["reichweite"]);
  // Anzeige: maximale Reichweite (ECO PRO+). Hoechster Wert aller Modi, damit es auch passt,
  // falls die Zuordnung der Modi im Kombi anders ist als vermutet.
  for (const char *k : { "reichweite_comfort", "reichweite_ecopro", "reichweite_ecoproplus" }) {
    i3_value_t m = val(v[k]);
    if (m.valid && m.v > 0 && m.v < 1000 && (!d.range.valid || m.v > d.range.v)) d.range = m;
  }
  d.out_t = val(v["aussentemp"]);
  d.ac_volt = val(v["ac_spannung"]);
  d.ac_curr = val(v["ac_strom"]);
  d.ac_power = val(v["ac_leistung"]);
  d.chg_remain = val(v["restladezeit"]);
  static const char *const WHEEL[4] = { "vl", "vr", "hl", "hr" };
  for (int i = 0; i < 4; i++) {
    char k[24];
    snprintf(k, sizeof(k), "reifen_%s", WHEEL[i]);
    d.tire[i] = val(v[k]);
    snprintf(k, sizeof(k), "reifen_soll_%s", WHEEL[i]);
    d.tire_soll[i] = val(v[k]);
    snprintf(k, sizeof(k), "reifentemp_%s", WHEEL[i]);
    d.tire_t[i] = val(v[k]);
  }
  d.aux = val(v["nebenverbraucher"]);
  d.cons_trip = val(v["verbrauch_fahrt"]);
  d.cons_reset = val(v["verbrauch_reset"]);
  // Motor: der hoehere der beiden Messpunkte
  d.motor_t = val(v["motortemp_1"]);
  i3_value_t m2 = val(v["motortemp_2"]);
  if (m2.valid && (!d.motor_t.valid || m2.v > d.motor_t.v)) d.motor_t = m2;
  d.cabin_t = val(v["innentemp"]);
  d.vbat = doc["vbat"] | 0.0f;
  d.awake = (doc["awake"] | 0) != 0;
  d.responding = (doc["resp"] | 0) != 0;
  d.charging = (doc["chg"] | 0) != 0;
  d.dc = (doc["dc"] | 0) != 0;
  d.sta = (doc["sta"] | 0) != 0;
  d.mqtt = (doc["mqtt"] | 0) != 0;
  d.kcan = doc["kcan"] | -1;   // aeltere WiCAN-Firmware ohne Feld: wie kein Modul
  strlcpy(d.hm, doc["hm"] | "", sizeof(d.hm));
  d.sod = doc["sod"] | -1L;
  strlcpy(d.kfw, doc["kfw"] | "", sizeof(d.kfw));
  d.lights = doc["lgt"] | -1;  // fehlt ohne Modul, bei schlafendem Bus und bei aelterer Firmware
  d.doors = doc["door"] | -1; // ebenso
  const char *tok = doc["dupd"] | "";
  if (tok[0] && strcmp(tok, s_upd_token)) {          // neues Update angefordert: zuhoeren
    strlcpy(s_upd_token, tok, sizeof(s_upd_token));
    if (!s_upd_srv) {
      s_upd_srv = new WiFiServer(UPD_PORT);
      s_upd_srv->begin();
    }
    s_upd_until = millis() + UPD_WAIT_MS;
    USBSerial.println("[Update] WiCAN kuendigt ein Update an, warte auf die Datei");
  }
  strlcpy(d.fw, doc["fw"] | "", sizeof(d.fw));
  d.lang = doc["lang"] | -1;   // -1 = aeltere WiCAN-Firmware ohne Sprachfeld
  d.nom_ah = doc["nom"] | 0;
  d.soc_est = (doc["socest"] | 0) != 0;
  // Restladezeit vom WiCAN um das Alter korrigiert (das Auto antwortet beim Laden nur alle ~30 min)
  long ce = doc["chgend"] | -2L;
  if (ce >= 0) { d.chg_remain.v = ce / 60.0f; d.chg_remain.valid = true; }

  portENTER_CRITICAL(&s_mux);
  s_shared = d;
  s_has_new = true;
  portEXIT_CRITICAL(&s_mux);
  s_last_ok_ms = millis();
  s_ever = true;
}

// Sucht nach dem Hotspot und meldet sich direkt bei ihm an (BSSID + Kanal aus der Suche).
// Laeuft im WLAN-Task, damit die Oberflaeche waehrend der Suche (2-3 s) fluessig bleibt.
static void scan_and_connect() {
  s_home_checked = false;
  WiFi.disconnect();
  vTaskDelay(pdMS_TO_TICKS(100));
  int n = WiFi.scanNetworks(false, false);
  int best = -1, home = -1;
  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i) == s_ssid && (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best))) best = i;
    if (s_home_ssid[0] && WiFi.SSID(i) == s_home_ssid && (home < 0 || WiFi.RSSI(i) > WiFi.RSSI(home))) home = i;
  }
  s_scan_count = n < 0 ? 0 : n;
  USBSerial.printf("[WLAN] Suche: %d Netze, \"%s\" %s\n", n, s_ssid, best >= 0 ? "gefunden" : "NICHT gefunden");
  for (int i = 0; i < n && i < 8; i++) {
    USBSerial.printf("[WLAN]   %-24s %4d dBm  Kanal %2d\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
  }
  if (best >= 0) {                       // Hotspot hat Vorrang (im Auto)
    s_net = 0;
    s_scan_rssi = WiFi.RSSI(best);
    s_scan_channel = WiFi.channel(best);
    s_scan_auth = WiFi.encryptionType(best);
    WiFi.begin(s_ssid, s_pass, WiFi.channel(best), WiFi.BSSID(best));
  } else if (home >= 0) {                // sonst Heim-WLAN, WiCAN ueber das Heimnetz
    s_net = 1;
    s_scan_channel = 0;
    s_home_ip = IPAddress(0, 0, 0, 0);
    USBSerial.printf("[WLAN] Hotspot nicht da, verbinde mit Heim-WLAN \"%s\" (%d dBm)\n", s_home_ssid, WiFi.RSSI(home));
    WiFi.begin(s_home_ssid, s_home_pass, WiFi.channel(home), WiFi.BSSID(home));
  } else {
    s_net = 0;
    s_scan_channel = 0;
    WiFi.begin(s_ssid, s_pass);
  }
  WiFi.scanDelete();
  s_last_attempt = millis();
}

static bool read_line(WiFiClient &c, char *out, size_t n, uint32_t timeout_ms) {
  size_t i = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < timeout_ms && c.connected()) {
    while (c.available()) {
      char ch = c.read();
      if (ch == '\n') { out[i] = 0; return true; }
      if (ch != '\r' && i + 1 < n) out[i++] = ch;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  return false;
}

static void upd_close() {
  if (!s_upd_srv) return;
  s_upd_srv->end();
  delete s_upd_srv;
  s_upd_srv = nullptr;
}

// Nimmt die Datei vom WiCAN an. Laeuft im WLAN-Task, die Oberflaeche zeigt den Fortschritt.
static void upd_receive(WiFiClient &c) {
  IPAddress want = s_net == 1 ? s_home_ip : IPAddress(192, 168, 4, 1);
  if (c.remoteIP() != want) { c.stop(); return; }              // nur vom WiCAN
  char line[64], tok[17] = "";
  unsigned long size = 0;
  if (!read_line(c, line, sizeof(line), 3000) || sscanf(line, "I3UPD %16s %lu", tok, &size) != 2 || strcmp(tok, s_upd_token)) {
    c.print("ERR token\n");
    c.stop();
    return;
  }
  upd_close();
  if (!Update.begin(size)) {
    c.printf("ERR %s\n", Update.errorString());
    c.stop();
    return;
  }
  USBSerial.printf("[Update] empfange %lu Bytes\n", size);
  s_upd_progress = 0;
  c.print("GO\n");

  static uint8_t buf[4096];
  const size_t id_len = strlen(I3_FW_ID) + 1;                 // mit Nullbyte: "dashboard" passt nicht auf "dashboard4"
  size_t got = 0, id_pos = 0;
  bool id_ok = false, write_ok = true;
  uint32_t last = millis();
  while (got < size && write_ok) {
    int a = c.available();
    if (a <= 0) {
      if (!c.connected() || millis() - last > 10000) break;
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    size_t want_n = size - got < sizeof(buf) ? size - got : sizeof(buf);
    int n = c.read(buf, want_n);
    if (n <= 0) continue;
    last = millis();
    for (int i = 0; i < n && !id_ok; i++) {
      if (buf[i] == (uint8_t)I3_FW_ID[id_pos]) { if (++id_pos == id_len) id_ok = true; }
      else id_pos = buf[i] == (uint8_t)I3_FW_ID[0] ? 1 : 0;
    }
    write_ok = Update.write(buf, n) == (size_t)n;
    got += n;
    int p = got * 100 / size;
    s_upd_progress = p > 99 ? 99 : p;
  }

  const char *err = nullptr;
  if (!write_ok) err = Update.errorString();
  else if (got < size) err = "short";
  else if (!id_ok) err = "file";
  if (err) {
    Update.abort();
    USBSerial.printf("[Update] abgebrochen: %s\n", err);
    c.printf("ERR %s\n", err);
    c.stop();
    s_upd_progress = -1;
    return;
  }
  if (!Update.end(true)) {
    USBSerial.printf("[Update] Pruefung fehlgeschlagen: %s\n", Update.errorString());
    c.printf("ERR %s\n", Update.errorString());
    c.stop();
    s_upd_progress = -1;
    return;
  }
  c.print("OK\n");
  vTaskDelay(pdMS_TO_TICKS(300));
  c.stop();
  USBSerial.println("[Update] fertig, Neustart");
  s_upd_progress = 101;
  vTaskDelay(pdMS_TO_TICKS(1500));
  ESP.restart();
}

static void upd_service() {
  if (!s_upd_srv) return;
  WiFiClient c = s_upd_srv->accept();
  if (c) upd_receive(c);
  else if ((int32_t)(millis() - s_upd_until) > 0) upd_close();
}

int wican_update_progress() { return s_upd_progress; }

static void wifi_task(void *arg) {
  (void)arg;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      poll_once();
      upd_service();
      vTaskDelay(pdMS_TO_TICKS(WICAN_POLL_MS));
      continue;
    }
    uint32_t since = millis() - s_last_attempt;
    if (s_force || (since >= RECONNECT_INTERVAL_MS) || (s_scan_count < 0 && since >= 3000)) {
      s_force = false;
      scan_and_connect();
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

int wican_scan_count() { return s_scan_count; }
int wican_fail_reason() { return s_reason; }
bool wican_associated() { return s_assoc; }
int wican_scan_auth() { return s_scan_auth; }
bool wican_via_home() { return s_net == 1; }
const char *wican_home_ssid() { return s_home_ssid; }
String wican_target() { return s_net == 1 ? (s_home_ip == IPAddress(0, 0, 0, 0) ? String(s_home_host) + ".local" : s_home_ip.toString()) : String("192.168.4.1"); }
int wican_scan_rssi() { return s_scan_rssi; }
int wican_scan_channel() { return s_scan_channel; }

void wican_start(const char *ssid, const char *pass) {
  strlcpy(s_ssid, ssid, sizeof(s_ssid));
  strlcpy(s_pass, pass, sizeof(s_pass));
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);            // keine Funk-Pausen: stabilere Verbindung zum Hotspot
  home_load();
  WiFi.onEvent(sta_event);
  WiFi.setAutoReconnect(false);    // Wiederverbinden macht der WLAN-Task (mit Suche)
  USBSerial.printf("[WLAN] Verbinde mit \"%s\"...\n", s_ssid);
  WiFi.begin(s_ssid, s_pass);
  s_last_attempt = millis();
  if (!s_task) xTaskCreatePinnedToCore(wifi_task, "wican_wifi", WIFI_TASK_STACK, nullptr, 1, &s_task, 0);
}

void wican_reconnect() { s_force = true; }

void wican_loop() {
  bool connected = wican_is_connected();
  if (connected != s_was_connected) {
    s_was_connected = connected;
    USBSerial.println(connected ? "[WLAN] Verbunden mit dem WiCAN" : "[WLAN] Verbindung zum WiCAN verloren");
    if (s_on_state) s_on_state(connected);
  }
  static uint32_t last_dbg = 0;
  if (!connected && millis() - last_dbg > 10000) {   // im seriellen Monitor sichtbar, warum es nicht klappt
    last_dbg = millis();
    USBSerial.printf("[WLAN] nicht verbunden, Status %d, Grund %d, angemeldet %d (15/202/204 = Passwort, 200/205 = Signal)\n",
                     (int)WiFi.status(), (int)s_reason, (int)s_assoc);
  }
  if (s_has_new) {
    i3_data_t local;
    portENTER_CRITICAL(&s_mux);
    local = s_shared;
    s_has_new = false;
    portEXIT_CRITICAL(&s_mux);
    if (s_on_data) s_on_data(&local);
  }
}
