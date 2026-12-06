/*
 * web_ui.cpp - siehe web_ui.h
 */
#include "web_ui.h"
#include "web_pages.h"
#include "config.h"
#include "version.h"
#include "net.h"
#include "power.h"
#include "mqtt_link.h"
#include "i3_can.h"
#include <WebServer.h>
#include <Update.h>

static WebServer server(80);
static bool s_restart_pending = false;
static uint32_t s_restart_at = 0;
static bool s_update_ok = false;

// ---------------------------------------------------------------------
// Hilfsfunktionen
// ---------------------------------------------------------------------
static String esc(const char *s) {
  String o;
  for (; *s; s++) {
    switch (*s) {
      case '&': o += "&amp;"; break;
      case '<': o += "&lt;"; break;
      case '>': o += "&gt;"; break;
      case '\'': o += "&#39;"; break;
      case '"': o += "&quot;"; break;
      default: o += *s;
    }
  }
  return o;
}

static String jesc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

static bool auth() {
  power_keep_awake();
  if (!cfg.web_pass[0]) return true;
  if (server.authenticate("admin", cfg.web_pass)) return true;
  server.requestAuthentication(BASIC_AUTH, "BMW i3 WiCAN");
  return false;
}

static String head(const char *title, const char *active) {
  String h = FPSTR(PAGE_HEAD);
  h += "<nav><span class='brand'>BMW i3 · WiCAN</span>";
  const char *links[][2] = { { "/", "Status" }, { "/config", "Einstellungen" }, { "/update", "Update" }, { "/dp", "Diagnose" } };
  for (auto &l : links) {
    h += "<a href='";
    h += l[0];
    h += strcmp(active, l[0]) == 0 ? "' class='act'>" : "'>";
    h += l[1];
    h += "</a>";
  }
  h += "</nav><div class='w'><h1>";
  h += title;
  h += "</h1>";
  return h;
}

static void send_page(const char *title, const char *active, const String &body) {
  String p = head(title, active);
  p += body;
  p += FPSTR(PAGE_FOOT);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", p);
}

static void jnum(String &j, const char *key, float v, bool valid, int dec) {
  j += '"';
  j += key;
  j += "\":";
  if (!valid || isnan(v)) { j += "null"; return; }
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  j += b;
}

static String values_json() {
  String j = "{";
  for (int i = 0; i < V_COUNT; i++) {
    float v;
    bool ok = i3_get(i, v);
    if (i) j += ',';
    jnum(j, I3_VALS[i].key, v, ok, I3_VALS[i].decimals);
  }
  j += "}";
  return j;
}

// ---------------------------------------------------------------------
// Seiten
// ---------------------------------------------------------------------
static void h_root() {
  if (!auth()) return;
  String body;
  if (net_setup_mode()) {
    body += "<div class='info'><b>Willkommen!</b> Noch kein Heim-WLAN eingerichtet. Unter "
            "<a href='/config'>Einstellungen</a> WLAN und MQTT eintragen. Das Dashboard funktioniert auch ohne.</div>";
  }
  body += FPSTR(PAGE_STATUS);
  send_page("BMW i3", "/", body);
}

static String row_in(const char *label, const char *name, const String &value, const char *type = "text",
                     const char *hint = nullptr, const char *extra = "") {
  String r = "<div class='row'><label for='";
  r += name;
  r += "'>";
  r += label;
  r += "</label><input type='";
  r += type;
  r += "' id='";
  r += name;
  r += "' name='";
  r += name;
  r += "' value='";
  r += esc(value.c_str());
  r += "' ";
  r += extra;
  r += ">";
  if (hint) {
    r += "<div class='h'>";
    r += hint;
    r += "</div>";
  }
  r += "</div>";
  return r;
}

static String row_pw(const char *label, const char *name, bool is_set, const char *hint = nullptr) {
  return row_in(label, name, "", "password", hint,
                is_set ? "placeholder='gespeichert – leer lassen = unverändert' autocomplete='new-password'"
                       : "placeholder='nicht gesetzt' autocomplete='new-password'");
}

static String row_cb(const char *label, const char *name, bool on, const char *hint = nullptr) {
  String r = "<div class='row'><label for='";
  r += name;
  r += "'>";
  r += label;
  r += "</label><div><input type='checkbox' id='";
  r += name;
  r += "' name='";
  r += name;
  r += "' value='1'";
  if (on) r += " checked";
  r += "></div>";
  if (hint) {
    r += "<div class='h'>";
    r += hint;
    r += "</div>";
  }
  r += "</div>";
  return r;
}

static void h_config_get() {
  if (!auth()) return;
  String b = "<form method='POST' action='/config'>";

  b += "<div class='card'><h2>Heim-WLAN</h2>";
  b += "<div class='row'><label for='ssid'>WLAN-Name</label><div style='display:flex;gap:8px'>"
       "<input id='ssid' name='ssid' value='" + esc(cfg.wifi_ssid) + "' autocomplete='off'>"
       "<button type='button' class='sm' id='sb' onclick='scan()'>Suchen</button></div>"
       "<div id='nets' class='nets'></div></div>";
  b += row_pw("Passwort", "pass", cfg.wifi_pass[0]);
  b += row_in("2. WLAN (optional)", "ssid2", cfg.wifi2_ssid, "text", "z. B. Garage und Haus");
  b += row_pw("2. Passwort", "pass2", cfg.wifi2_pass[0]);
  b += row_in("Gerätename", "host", cfg.hostname, "text", "erreichbar als http://name.local");
  b += "</div>";

  b += "<div class='card'><h2>Hotspot (Display &amp; Einrichtung)</h2>";
  b += row_in("Hotspot-Name", "apssid", cfg.ap_ssid, "text", "muss im Display gleich eingestellt sein");
  b += row_pw("Hotspot-Passwort", "appass", cfg.ap_pass[0], "mind. 8 Zeichen, Standard: i3dashboard");
  b += row_in("API-PIN (Display)", "apipin", cfg.api_pin, "text",
              "optional, 4–10 Ziffern, schützt /api/data. Im Display gleich eintragen. Leer = aus.",
              "inputmode='numeric' pattern='[0-9]{0,10}'");
  b += "</div>";

  b += "<div class='card'><h2>MQTT</h2>";
  b += row_cb("MQTT aktiv", "mqen", cfg.mqtt_en);
  b += row_in("Server", "mqhost", cfg.mqtt_host, "text", "IP oder Name des Brokers (ioBroker, Mosquitto, Home Assistant)");
  b += row_in("Port", "mqport", String(cfg.mqtt_port), "number");
  b += row_in("Benutzer", "mquser", cfg.mqtt_user);
  b += row_pw("Passwort", "mqpass", cfg.mqtt_pass[0]);
  b += row_in("Topic-Präfix", "mqpre", cfg.mqtt_prefix, "text", "Topics: präfix/soc/state usw.");
  b += row_cb("Home-Assistant-Discovery", "hadisc", cfg.ha_discovery, "legt alle Sensoren in Home Assistant automatisch an");
  b += "<div class='row'><label for='lang'>Namen in Home Assistant</label><select id='lang' name='lang'>"
       "<option value='0'" + String(cfg.lang == 0 ? " selected" : "") + ">Deutsch</option>"
       "<option value='1'" + String(cfg.lang == 1 ? " selected" : "") + ">English</option></select></div>";
  b += "</div>";

  b += "<div class='card'><h2>Abfrage</h2>";
  b += row_in("Batteriewerte alle (s)", "pfast", String(cfg.poll_fast_s), "number",
              "SOC, Spannung, Strom, Temperaturen. Mit verbundenem Display automatisch schneller.", "min='2' max='3600'");
  b += row_in("Seltene Werte alle (s)", "pslow", String(cfg.poll_slow_s), "number",
              "SOH, Kapazität, Reichweite, Außentemperatur", "min='30' max='86400'");
  b += "</div>";

  b += "<div class='card'><h2>Energie</h2>";
  b += "<div class='info'>Der Adapter sendet nur, wenn das Bordnetz über der Wach-Schwelle liegt (DC/DC-Wandler aktiv: "
       "Fahren, Laden, Klimatisierung). So weckt er das Auto nie auf.</div>";
  b += row_in("Auto wach ab (V)", "awakev", String(cfg.awake_v, 1), "number",
              "Standard 13,2 V. 0 = Spannung ignorieren und immer abfragen (nur zum Testen!)", "step='0.1' min='0' max='15'");
  b += row_cb("Schlafmodus", "sleep", cfg.sleep_en, "WLAN und CAN aus, wenn das Auto schläft (gleiches Verfahren wie die Original-Firmware)");
  b += row_in("Schlafen nach (min)", "sleepmin", String(cfg.sleep_delay_min), "number", nullptr, "min='1' max='120'");
  b += "</div>";

  b += "<div class='card'><h2>Weboberfläche</h2>";
  b += row_pw("Passwort", "webpass", cfg.web_pass[0], "Benutzer: admin. Leer lassen = unverändert.");
  b += row_cb("Passwortschutz aus", "webpassoff", false);
  b += "</div>";

  b += "<div class='btns'><input type='submit' value='Speichern &amp; neu starten'></div></form>";
  b += "<div class='card'><h2>Werkseinstellungen</h2><p>Löscht alle Einstellungen dieser Firmware.</p>"
       "<form method='POST' action='/reset' onsubmit=\"return confirm('Wirklich alles zurücksetzen?')\">"
       "<button class='red'>Zurücksetzen</button></form></div>";
  b += FPSTR(CONFIG_SCRIPT);
  send_page("Einstellungen", "/config", b);
}

static void take(const char *name, char *dst, size_t len) {
  if (server.hasArg(name)) strlcpy(dst, server.arg(name).c_str(), len);
}

static void take_pw(const char *name, char *dst, size_t len) {
  if (server.hasArg(name) && server.arg(name).length()) strlcpy(dst, server.arg(name).c_str(), len);
}

static void schedule_restart(const char *title, const char *text) {
  String b = "<div class='card'><p>";
  b += text;
  b += "</p><p class='sub'>Neustart in wenigen Sekunden. Danach ggf. neu verbinden.</p></div>"
       "<script>setTimeout(()=>location.href='/',12000)</script>";
  send_page(title, "", b);
  s_restart_pending = true;
  s_restart_at = millis() + 1500;
}

static void h_config_post() {
  if (!auth()) return;
  take("ssid", cfg.wifi_ssid, sizeof(cfg.wifi_ssid));
  take_pw("pass", cfg.wifi_pass, sizeof(cfg.wifi_pass));
  take("ssid2", cfg.wifi2_ssid, sizeof(cfg.wifi2_ssid));
  take_pw("pass2", cfg.wifi2_pass, sizeof(cfg.wifi2_pass));
  if (!cfg.wifi_ssid[0]) cfg.wifi_pass[0] = 0;
  if (!cfg.wifi2_ssid[0]) cfg.wifi2_pass[0] = 0;
  take("host", cfg.hostname, sizeof(cfg.hostname));
  take("apssid", cfg.ap_ssid, sizeof(cfg.ap_ssid));
  if (server.hasArg("appass") && server.arg("appass").length() >= 8) strlcpy(cfg.ap_pass, server.arg("appass").c_str(), sizeof(cfg.ap_pass));
  take("apipin", cfg.api_pin, sizeof(cfg.api_pin));
  cfg.mqtt_en = server.hasArg("mqen");
  take("mqhost", cfg.mqtt_host, sizeof(cfg.mqtt_host));
  if (server.hasArg("mqport")) cfg.mqtt_port = constrain(server.arg("mqport").toInt(), 1, 65535);
  take("mquser", cfg.mqtt_user, sizeof(cfg.mqtt_user));
  take_pw("mqpass", cfg.mqtt_pass, sizeof(cfg.mqtt_pass));
  if (!cfg.mqtt_user[0]) cfg.mqtt_pass[0] = 0;
  take("mqpre", cfg.mqtt_prefix, sizeof(cfg.mqtt_prefix));
  cfg.ha_discovery = server.hasArg("hadisc");
  if (server.hasArg("lang")) cfg.lang = server.arg("lang").toInt() == 1 ? 1 : 0;
  if (server.hasArg("pfast")) cfg.poll_fast_s = constrain(server.arg("pfast").toInt(), 2, 3600);
  if (server.hasArg("pslow")) cfg.poll_slow_s = constrain(server.arg("pslow").toInt(), 30, 86400);
  if (server.hasArg("awakev")) {
    String v = server.arg("awakev");
    v.replace(',', '.');
    cfg.awake_v = constrain(v.toFloat(), 0.0f, 15.0f);
  }
  cfg.sleep_en = server.hasArg("sleep");
  if (server.hasArg("sleepmin")) cfg.sleep_delay_min = constrain(server.arg("sleepmin").toInt(), 1, 120);
  take_pw("webpass", cfg.web_pass, sizeof(cfg.web_pass));
  if (server.hasArg("webpassoff")) cfg.web_pass[0] = 0;

  // Topic-Praefix und Name ohne Leer-/Sonderzeichen
  for (char *c = cfg.mqtt_prefix; *c; c++) if (*c == ' ' || *c == '#' || *c == '+') *c = '_';
  for (char *c = cfg.hostname; *c; c++) if (!isalnum((unsigned char)*c) && *c != '-') *c = '-';

  config_save();
  log_event("Einstellungen gespeichert");
  schedule_restart("Gespeichert", "Die Einstellungen wurden gespeichert.");
}

static void h_reset() {
  if (!auth()) return;
  config_factory_reset();
  log_event("Werkseinstellungen");
  schedule_restart("Zurückgesetzt", "Alle Einstellungen wurden gelöscht. Der Hotspot heißt wieder \"BMW-i3\" (Passwort i3dashboard).");
}

static void h_update_get() {
  if (!auth()) return;
  send_page("Firmware-Update", "/update", FPSTR(PAGE_UPDATE));
}

static void h_update_done() {
  if (!auth()) return;
  bool ok = s_update_ok && !Update.hasError();
  server.sendHeader("Connection", "close");
  server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : (Update.hasError() ? Update.errorString() : "keine gültige Datei"));
  if (ok) {
    s_restart_pending = true;
    s_restart_at = millis() + 1000;
  }
}

static void h_update_upload() {
  if (cfg.web_pass[0] && !server.authenticate("admin", cfg.web_pass)) return;
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    s_update_ok = false;
    log_event("Update: %s", u.filename.c_str());
    power_keep_awake();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (Update.write(u.buf, u.currentSize) != u.currentSize) Update.printError(Serial);
  } else if (u.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      s_update_ok = true;
      log_event("Update: %u Bytes, Neustart", u.totalSize);
    } else {
      Update.printError(Serial);
    }
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    log_event("Update abgebrochen");
  }
}

static void h_diag() {
  if (!auth()) return;
  send_page("Diagnose", "/dp", FPSTR(PAGE_DIAG));
}

// ---------------------------------------------------------------------
// JSON
// ---------------------------------------------------------------------
static void h_api() {
  if (!auth()) return;
  String j = "{\"v\":" + values_json();
  j += ",\"mode\":\"" + String(power_mode_text()) + "\"";
  j += ",\"awake\":" + String(power_car_awake() ? 1 : 0);
  j += ",\"vbat\":" + String(power_vbat(), 2);
  j += ",\"awakev\":" + String(cfg.awake_v, 1);
  j += ",\"sleep\":" + String(cfg.sleep_en ? 1 : 0);
  j += ",\"sleepin\":" + String(power_sleep_in_s());
  j += ",\"resp\":" + String(i3_responding() ? 1 : 0);
  j += ",\"bus\":\"" + String(i3_bus_state()) + "\"";
  uint32_t age = i3_last_response_age_ms();
  j += ",\"lastresp\":" + (age == UINT32_MAX ? String("null") : String(age));
  j += ",\"chg\":" + String(i3_charging() ? 1 : 0);
  j += ",\"sta\":" + String(net_sta_connected() ? 1 : 0);
  j += ",\"setup\":" + String(net_setup_mode() ? 1 : 0);
  j += ",\"ssid\":\"" + jesc(net_sta_ssid()) + "\"";
  j += ",\"ip\":\"" + net_ip() + "\"";
  j += ",\"rssi\":" + String(net_rssi());
  j += ",\"apssid\":\"" + jesc(cfg.ap_ssid) + "\"";
  j += ",\"apip\":\"" + net_ap_ip() + "\"";
  j += ",\"apn\":" + String(net_ap_clients());
  j += ",\"disp\":" + String(net_display_active() ? 1 : 0);
  j += ",\"mqtt\":\"" + String(mqtt_state_text()) + "\"";
  j += ",\"mqhost\":\"" + jesc(cfg.mqtt_host) + "\"";
  j += ",\"fw\":\"" FW_VERSION "\",\"host\":\"" + jesc(cfg.hostname) + "\"";
  j += ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"up\":" + String(millis() / 1000);
  j += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

static void h_api_dp() {
  if (!auth()) return;
  String j = "{\"req\":[";
  for (int i = 0; i < I3_REQ_COUNT; i++) {
    const ReqDef &r = I3_REQS[i];
    ReqInfo inf;
    i3_req_info(i, inf);
    char b[64];
    if (i) j += ',';
    snprintf(b, sizeof(b), "{\"n\":\"%s\",\"ecu\":\"%02X\",\"did\":\"%04X\",", r.name, r.ecu, r.did);
    j += b;
    j += "\"raw\":\"" + String(inf.raw) + "\",\"age\":" + (inf.age_ms == UINT32_MAX ? String("null") : String(inf.age_ms));
    j += ",\"ok\":" + String(inf.ok) + ",\"fail\":" + String(inf.fail) + ",\"err\":\"" + jesc(inf.last_err) + "\"}";
  }
  j += "],\"log\":[";
  for (int i = 0; i < log_count(); i++) {
    if (i) j += ',';
    j += "\"" + jesc(log_line(i)) + "\"";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

// Fuer das Display: kompakt, ohne Weboberflaechen-Passwort, optional mit API-PIN
static void h_api_data() {
  if (cfg.api_pin[0] && server.arg("pin") != cfg.api_pin) {
    server.send(401, "application/json", "{\"error\":\"pin\"}");
    return;
  }
  net_display_seen();
  String j = "{\"ok\":1,\"v\":" + values_json();
  j += ",\"awake\":" + String(power_car_awake() ? 1 : 0);
  j += ",\"resp\":" + String(i3_responding() ? 1 : 0);
  j += ",\"chg\":" + String(i3_charging() ? 1 : 0);
  j += ",\"vbat\":" + String(power_vbat(), 1);
  j += ",\"sta\":" + String(net_sta_connected() ? 1 : 0);
  j += ",\"mqtt\":" + String(mqtt_connected() ? 1 : 0);
  j += ",\"fw\":\"" FW_VERSION "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

static void h_scan() {
  if (!auth()) return;
  if (server.hasArg("start")) net_scan_start();
  server.send(200, "application/json", net_scan_json());
}

static void h_reboot() {
  if (!auth()) return;
  server.send(200, "text/plain", "OK");
  s_restart_pending = true;
  s_restart_at = millis() + 500;
}

// Captive Portal: im Einrichtungsmodus alles auf die Einstellungen umleiten
static void h_not_found() {
  if (net_setup_mode()) {
    server.sendHeader("Location", String("http://") + net_ap_ip() + "/config", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(404, "text/plain", "Nicht gefunden");
}

void web_begin() {
  server.on("/", HTTP_GET, h_root);
  server.on("/config", HTTP_GET, h_config_get);
  server.on("/config", HTTP_POST, h_config_post);
  server.on("/reset", HTTP_POST, h_reset);
  server.on("/update", HTTP_GET, h_update_get);
  server.on("/update", HTTP_POST, h_update_done, h_update_upload);
  server.on("/dp", HTTP_GET, h_diag);
  server.on("/api", HTTP_GET, h_api);
  server.on("/api/dp", HTTP_GET, h_api_dp);
  server.on("/api/data", HTTP_GET, h_api_data);
  server.on("/scan", HTTP_GET, h_scan);
  server.on("/reboot", HTTP_POST, h_reboot);
  server.onNotFound(h_not_found);
  server.begin();
}

void web_loop() {
  server.handleClient();
  if (s_restart_pending && (int32_t)(millis() - s_restart_at) >= 0) {
    delay(100);
    ESP.restart();
  }
}
