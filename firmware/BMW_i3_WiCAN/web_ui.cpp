/*
 * web_ui.cpp - siehe web_ui.h
 */
#include "web_ui.h"
#include <WiFi.h>
#include "web_pages.h"
#include "config.h"
#include "version.h"
#include "net.h"
#include "power.h"
#include "mqtt_link.h"
#include "i3_can.h"
#include "i18n.h"
#include "history.h"
#include "kcan_link.h"
#include <WebServer.h>
#include <Update.h>
#include "disp_ota.h"
#include "esp_system.h"

static WebServer server(80);
static bool s_restart_pending = false;
static uint32_t s_restart_at = 0;
static bool s_update_ok = false;

// Live-Modus (Knopf auf der Statusseite): das Auto wird deutlich oefter abgefragt. Endet nach
// WEB_LIVE_MAX_MS von selbst und sofort, sobald keine sichtbare Seite mehr nachfragt (?live=1).
#define WEB_LIVE_MAX_MS  600000
#define WEB_LIVE_SEEN_MS 6000
static uint32_t s_live_until = 0;   // 0 = aus
static uint32_t s_live_seen = 0;

static uint32_t live_left_ms() {
  if (!s_live_until) return 0;
  int32_t d = (int32_t)(s_live_until - millis());
  if (d <= 0) { s_live_until = 0; return 0; }
  return (uint32_t)d;
}

static bool live_active() { return live_left_ms() && millis() - s_live_seen < WEB_LIVE_SEEN_MS; }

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

// Das Standard-Passwort des Hotspots steht im Internet. Mit gekoppeltem K-CAN-Modul koennte sonst jeder neben dem
// Auto entriegeln, oder sich den Weg dahin ueber Einstellungen, Update oder das Heim-WLAN-Passwort holen. Deshalb
// duerfen Geraete am Hotspot dann nur zusehen. Aus dem Heimnetz (und ueber MQTT) geht alles.
// Keine Sperre: eigenes Hotspot-Passwort, Passwort fuer die Weboberflaeche, Einrichtung ohne Heim-WLAN,
// und 10 min nach dem Einstecken (wer den Adapter abziehen kann, sitzt schon im Auto).
#define PLUGGED_MS 600000
static bool hotspot_guarded() {
  if (!kcan_paired() || cfg.web_pass[0] || net_setup_mode()) return false;
  if (cfg.ap_pass[0] && strcmp(cfg.ap_pass, AP_PASS_DEFAULT) != 0) return false;
  return !(esp_reset_reason() == ESP_RST_POWERON && millis() < PLUGGED_MS);
}

static bool view_only() {
  if (!hotspot_guarded()) return false;
  IPAddress c = server.client().remoteIP(), ap = WiFi.softAPIP();
  return c[0] == ap[0] && c[1] == ap[1] && c[2] == ap[2];
}

static const char *view_only_text() {
  return TXT("Über den Hotspot gesperrt, solange er das Standard-Passwort hat. Im Heim-WLAN geht alles. Oder den Adapter kurz "
             "abziehen, dann ist hier 10 Minuten lang alles frei.",
             "Blocked on the hotspot while it has the default password. Everything works from the home Wi-Fi. Or briefly unplug "
             "the adapter, then everything is available here for 10 minutes.");
}

static String head_nav(const char *title, const char *active) {
  String h = "<nav><span class='brand'>BMW i3 WiCAN<small class='ver'>" FW_VERSION "</small></span>";
  const char *links[][2] = { { "/", "Status" }, { "/mehr", TXT("Mehr Werte", "More values") },
                             { "/config", TXT("Einstellungen", "Settings") }, { "/update", "Update" },
                             { "/dp", TXT("Diagnose", "Diagnostics") } };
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

// Seite aus mehreren Teilen senden, ohne sie im RAM zusammenzubauen: erst die Laenge zaehlen, dann in
// 1,4-kB-Stuecken uebertragen. Die festen Teile kommen direkt aus dem Flash.
static char s_out[1436];
static size_t s_out_n = 0, s_total = 0;

static void sink_count(const char *, size_t n) { s_total += n; }

static void out_flush() {
  if (s_out_n) server.sendContent(s_out, s_out_n);
  s_out_n = 0;
}

static void sink_send(const char *d, size_t n) {
  while (n) {
    size_t k = sizeof(s_out) - s_out_n;
    if (k > n) k = n;
    memcpy(s_out + s_out_n, d, k);
    s_out_n += k;
    d += k;
    n -= k;
    if (s_out_n == sizeof(s_out)) out_flush();
  }
}

static void send_page(const char *title, const char *active, const char *a, const char *b = "", const char *c = "",
                      const char *d = "") {
  String hn = head_nav(title, active);
  const char *const parts[] = { PAGE_HEAD, hn.c_str(), a, b, c, d, PAGE_FOOT };
  s_total = 0;
  for (const char *p : parts) i18n_stream(p, sink_count);
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(s_total);
  server.send(200, "text/html; charset=utf-8", "");
  s_out_n = 0;
  for (const char *p : parts) i18n_stream(p, sink_send);
  out_flush();
}

// Fuer Seiten, die etwas aendern
static bool auth_full() {
  if (!auth()) return false;
  if (!view_only()) return true;
  String b = "<div class='warn'>" + String(view_only_text()) + "</div>";
  send_page(TXT("Gesperrt", "Blocked"), "", b.c_str());
  return false;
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
  send_page("BMW i3", "/", net_setup_mode() ? "<div class='info'>{{welcome}}</div>" : "", PAGE_STATUS);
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
                is_set ? TXT("placeholder='gespeichert – leer lassen = unverändert' autocomplete='new-password'",
                             "placeholder='saved – leave empty to keep' autocomplete='new-password'")
                       : TXT("placeholder='nicht gesetzt' autocomplete='new-password'",
                             "placeholder='not set' autocomplete='new-password'"));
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
  if (!auth_full()) return;
  // Platz vorab holen: Ein abgeschnittenes Formular wuerde beim Speichern Einstellungen loeschen
  String b;
  if (!b.reserve(20000)) {
    server.send(503, "text/plain; charset=utf-8", TXT("Zu wenig Speicher, bitte Seite neu laden.", "Out of memory, please reload."));
    return;
  }
  b = F("<form method='POST' action='/config'>");

  b += "<div class='card'><h2>Sprache / Language</h2>";
  b += "<div class='row'><label for='lang'>Sprache / Language</label><select id='lang' name='lang'>"
       "<option value='0'" + String(cfg.lang == 0 ? " selected" : "") + ">Deutsch</option>"
       "<option value='1'" + String(cfg.lang == 1 ? " selected" : "") + ">English</option></select>"
       "<div class='h'>" + String(TXT("Weboberfläche, Home Assistant und Display", "Web interface, Home Assistant and display")) +
       "</div></div></div>";

  b += "<div class='card'><h2>" + String(TXT("Heim-WLAN", "Home Wi-Fi")) + "</h2>";
  b += "<div class='row'><label for='ssid'>" + String(TXT("WLAN-Name", "Network name")) + "</label><div style='display:flex;gap:8px'>"
       "<input id='ssid' name='ssid' value='" + esc(cfg.wifi_ssid) + "' autocomplete='off'>"
       "<button type='button' class='sm' id='sb' onclick='scan()'>" + String(TXT("Suchen", "Scan")) + "</button></div>"
       "<div id='nets' class='nets'></div></div>";
  b += row_pw(TXT("Passwort", "Password"), "pass", cfg.wifi_pass[0]);
  b += row_in(TXT("2. WLAN (optional)", "2nd network (optional)"), "ssid2", cfg.wifi2_ssid, "text", TXT("z. B. Garage und Haus", "e.g. garage and house"));
  b += row_pw(TXT("2. Passwort", "2nd password"), "pass2", cfg.wifi2_pass[0]);
  b += row_in(TXT("Gerätename", "Device name"), "host", cfg.hostname, "text", TXT("erreichbar als http://name.local", "reachable as http://name.local"));
  b += "</div>";

  b += "<div class='card'><h2>" + String(TXT("Hotspot (Display &amp; Einrichtung)", "Hotspot (display &amp; setup)")) + "</h2>";
  b += row_in(TXT("Hotspot-Name", "Hotspot name"), "apssid", cfg.ap_ssid, "text",
              TXT("muss im Display gleich eingestellt sein", "must match the display configuration"));
  b += row_pw(TXT("Hotspot-Passwort", "Hotspot password"), "appass", cfg.ap_pass[0],
              TXT("mind. 8 Zeichen, Standard: i3dashboard", "at least 8 characters, default: i3dashboard"));
  b += row_in("API-PIN (Display)", "apipin", cfg.api_pin, "text",
              TXT("optional, 4–10 Ziffern, schützt /api/data. Im Display gleich eintragen. Leer = aus.",
                  "optional, 4–10 digits, protects /api/data. Enter the same PIN on the display. Empty = off."),
              "inputmode='numeric' pattern='[0-9]{0,10}'");
  b += "</div>";

  b += "<div class='card'><h2>MQTT</h2>";
  b += row_cb(TXT("MQTT aktiv", "MQTT enabled"), "mqen", cfg.mqtt_en);
  b += row_in("Server", "mqhost", cfg.mqtt_host, "text",
              TXT("IP oder Name des Brokers (ioBroker, Mosquitto, Home Assistant)", "IP or name of the broker (ioBroker, Mosquitto, Home Assistant)"));
  b += row_in("Port", "mqport", String(cfg.mqtt_port), "number");
  b += row_in(TXT("Benutzer", "User"), "mquser", cfg.mqtt_user);
  b += row_pw(TXT("Passwort", "Password"), "mqpass", cfg.mqtt_pass[0]);
  b += row_in(TXT("Topic-Präfix", "Topic prefix"), "mqpre", cfg.mqtt_prefix, "text", TXT("Topics: präfix/Akku/SOC usw.", "topics: prefix/Akku/SOC etc."));
  b += row_cb("Home Assistant Discovery", "hadisc", cfg.ha_discovery,
              TXT("legt alle Sensoren in Home Assistant automatisch an", "creates all sensors in Home Assistant automatically"));
  b += "</div>";

  b += "<div class='card'><h2>" + String(TXT("Abfrage", "Polling")) + "</h2>";
  b += row_in(TXT("Batteriewerte alle (s)", "Battery values every (s)"), "pfast", String(cfg.poll_fast_s), "number",
              TXT("SOC, Spannung, Strom, Temperaturen. Mit verbundenem Display automatisch schneller.",
                  "SOC, voltage, current, temperatures. Automatically faster while the display is connected."),
              "min='2' max='3600'");
  b += row_in(TXT("Seltene Werte alle (s)", "Slow values every (s)"), "pslow", String(cfg.poll_slow_s), "number",
              TXT("SOH, Kapazität, Reichweite, Außentemperatur", "SOH, capacity, range, outside temperature"), "min='30' max='86400'");
  b += "</div>";

  b += "<div class='card'><h2>" + String(TXT("Energie", "Power management")) + "</h2>";
  b += "<div class='info'>" +
       String(TXT("Der Adapter sendet nur, wenn das Bordnetz über der Wach-Schwelle liegt (DC/DC-Wandler aktiv: "
                  "Fahren, Laden, Klimatisierung). So weckt er das Auto nie auf.",
                  "The adapter only transmits while the 12 V system is above the wake threshold (DC/DC converter "
                  "running: driving, charging, climate control). It never wakes the car.")) + "</div>";
  b += String("<div class='row'><label for='battah'>") + TXT("Akku", "Battery") + "</label><select id='battah' name='battah'>";
  {
    static const int OPT[] = { 0, 60, 94, 120 };
    for (int o : OPT) {
      b += "<option value='" + String(o) + "'" + (cfg.batt_ah == o ? " selected" : "") + ">";
      b += o == 0 ? String(TXT("Automatisch erkennen", "Detect automatically"))
                  : String(o) + " Ah" + (o == 60 ? " (2013–2016, 22 kWh)" : o == 94 ? " (2016–2018, 33 kWh)" : " (2018–2022, 42 kWh)");
      b += "</option>";
    }
  }
  b += String("</select><div class='h'>") +
       TXT("Bezug für den Kapazitätsbalken. Automatisch: aus gemessener Kapazität und SOH.",
           "Reference for the capacity bar. Automatic: from measured capacity and SOH.") + "</div></div>";
  b += row_cb(TXT("Beim Laden aktuell halten", "Keep values live while charging"), "chgkeep", cfg.chg_keep,
              TXT("Der i3 antwortet beim Laden sonst nur alle ~30 min. Mit dieser Option fragt der Adapter alle 15 s nach und "
                  "hält damit den Diagnosezugang wach – nur solange die Ladeelektronik „lädt“ meldet. Kostet etwas Energie beim Laden.",
                  "Otherwise the i3 only answers every ~30 min while charging. With this option the adapter asks every 15 s and "
                  "keeps the diagnostic access awake – only while the charger reports charging. Costs a little energy while charging."));
  b += row_in(TXT("Auto wach ab (V)", "Car awake above (V)"), "awakev", String(cfg.awake_v, 1), "number",
              TXT("Standard 13,2 V. 0 = Spannung ignorieren und immer abfragen (nur zum Testen!)",
                  "Default 13.2 V. 0 = ignore voltage and always poll (testing only!)"),
              "step='0.1' min='0' max='15'");
  b += row_cb(TXT("Schlafmodus", "Sleep mode"), "sleep", cfg.sleep_en,
              TXT("WLAN und CAN aus, wenn das Auto schläft (gleiches Verfahren wie die Original-Firmware)",
                  "Wi-Fi and CAN off while the car sleeps (same method as the stock firmware)"));
  b += row_in(TXT("Schlafen nach (min)", "Sleep after (min)"), "sleepmin", String(cfg.sleep_delay_min), "number", nullptr,
              "min='1' max='120'");
  b += "</div>";

  // Fernfunktionen: Optionen nur mit gekoppeltem Modul, das Koppeln selbst steht unter dem Formular
  if (kcan_paired()) {
    b += "<div class='card'><h2>" + String(TXT("Fernfunktionen", "Remote functions")) + "</h2><input type='hidden' name='rcform' value='1'>";
    b += row_cb(TXT("Befehle über MQTT", "Commands via MQTT"), "rcmqtt", cfg.rc_mqtt,
                TXT("Topics präfix/Ansteuern/Verriegeln, Entriegeln, Klimatisieren, Lichthupe. Den MQTT-Server mit Benutzer und Passwort schützen.",
                    "Topics prefix/Ansteuern/Verriegeln (lock), Entriegeln (unlock), Klimatisieren (climate), Lichthupe (flash). Protect the broker with a password."));
    b += row_cb(TXT("Im Schlaf erreichbar", "Reachable while asleep"), "rcstby", cfg.rc_standby,
                TXT("Bei geparktem Auto bleibt das Heim-WLAN sparsam an, damit Befehle ankommen. Aus: Befehle gehen nur, solange das Auto wach ist.",
                    "Keeps the home Wi-Fi on in a low-power mode while parked so commands arrive. Off: commands only work while the car is awake."));
    b += row_in(TXT("Ganz schlafen unter (V)", "Full sleep below (V)"), "rcminv", String(cfg.rc_min_v, 1), "number",
                TXT("Schont die 12-V-Batterie. Dann sind Befehle erst wieder möglich, wenn das Auto einmal wach war.",
                    "Protects the 12 V battery. Commands then only work again after the car has been awake."),
                "step='0.1' min='11.5' max='13'");
    b += String("<div class='row'><label for='rcreact'>") + TXT("Reaktionszeit im Stand", "Response time while parked") +
         "</label><select id='rcreact' name='rcreact'>";
    for (int o : { 2, 5, 10 }) {
      b += "<option value='" + String(o) + "'" + (cfg.rc_react_s == o ? " selected" : "") + ">" + String(o) + " s";
      if (o == 2) b += TXT(" (Standard)", " (default)");
      b += "</option>";
    }
    b += String("</select><div class='h'>") +
         TXT("So oft fragt das Modul bei schlafendem Auto nach Befehlen. Länger spart Strom, ein Befehl kommt dafür später an.",
             "How often the module asks for commands while the car sleeps. Longer saves power, but a command takes longer to arrive.") +
         "</div></div>";
    b += "</div>";
  }

  b += "<div class='card'><h2>" + String(TXT("Weboberfläche", "Web interface")) + "</h2>";
  b += row_pw(TXT("Passwort", "Password"), "webpass", cfg.web_pass[0],
              TXT("Benutzer: admin. Leer lassen = unverändert.", "User: admin. Leave empty to keep."));
  b += row_cb(TXT("Passwortschutz aus", "Disable password"), "webpassoff", false);
  b += "</div>";

  b += "<div class='btns'><input type='submit' value='" + String(TXT("Speichern &amp; neu starten", "Save &amp; restart")) +
       "'></div></form>";
  String r = "<div class='card'><h2>" + String(TXT("Werkseinstellungen", "Factory reset")) + "</h2><p>" +
       String(TXT("Löscht alle Einstellungen dieser Firmware. Die Kopplung mit dem K-CAN-Modul bleibt.",
                  "Deletes all settings of this firmware. The pairing with the K-CAN module is kept.")) +
       "</p><form method='POST' action='/reset' onsubmit=\"return confirm('" +
       String(TXT("Wirklich alles zurücksetzen?", "Really reset everything?")) + "')\"><button class='red'>" +
       String(TXT("Zurücksetzen", "Reset")) + "</button></form></div>";
  send_page(TXT("Einstellungen", "Settings"), "/config", b.c_str(), KCAN_CARD, r.c_str(), CONFIG_SCRIPT);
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
  b += "</p><p class='sub'>" + String(TXT("Neustart in wenigen Sekunden. Danach ggf. neu verbinden.",
                                          "Restarting in a few seconds. Reconnect afterwards if needed.")) + "</p></div>"
       "<script>setTimeout(()=>location.href='/',12000)</script>";
  send_page(title, "", b.c_str());
  s_restart_pending = true;
  s_restart_at = millis() + 1500;
}

static void h_config_post() {
  if (!auth_full()) return;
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
  cfg.chg_keep = server.hasArg("chgkeep");
  if (server.hasArg("rcform")) {
    cfg.rc_mqtt = server.hasArg("rcmqtt");
    cfg.rc_standby = server.hasArg("rcstby");
    String v = server.arg("rcminv");
    v.replace(',', '.');
    cfg.rc_min_v = constrain(v.toFloat(), 11.5f, 13.0f);
    int r = server.arg("rcreact").toInt();
    cfg.rc_react_s = (r == 5 || r == 10) ? r : 2;
  }
  if (server.hasArg("battah")) {
    int a = server.arg("battah").toInt();
    cfg.batt_ah = (a == 60 || a == 94 || a == 120) ? a : 0;
  }
  if (server.hasArg("sleepmin")) cfg.sleep_delay_min = constrain(server.arg("sleepmin").toInt(), 1, 120);
  take_pw("webpass", cfg.web_pass, sizeof(cfg.web_pass));
  if (server.hasArg("webpassoff")) cfg.web_pass[0] = 0;

  // Topic-Praefix und Name ohne Leer-/Sonderzeichen
  for (char *c = cfg.mqtt_prefix; *c; c++) if (*c == ' ' || *c == '#' || *c == '+') *c = '_';
  for (char *c = cfg.hostname; *c; c++) if (!isalnum((unsigned char)*c) && *c != '-') *c = '-';

  config_save();
  log_event(TXT("Einstellungen gespeichert", "Settings saved"));
  schedule_restart(TXT("Gespeichert", "Saved"), TXT("Die Einstellungen wurden gespeichert.", "The settings have been saved."));
}

static void h_reset() {
  if (!auth_full()) return;
  config_factory_reset();
  log_event(TXT("Werkseinstellungen", "Factory reset"));
  schedule_restart(TXT("Zurückgesetzt", "Reset done"),
                   TXT("Alle Einstellungen wurden gelöscht. Der Hotspot heißt wieder \"BMW-i3\" (Passwort i3dashboard).",
                       "All settings have been deleted. The hotspot is \"BMW-i3\" again (password i3dashboard)."));
}

static void h_update_get() {
  if (!auth_full()) return;
  send_page("Firmware-Update", "/update", PAGE_UPDATE);
}

static void h_update_done() {
  if (!auth_full()) return;
  bool ok = s_update_ok && !Update.hasError();
  server.sendHeader("Connection", "close");
  server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : (Update.hasError() ? Update.errorString() : TXT("keine gültige Datei", "no valid file")));
  if (ok) {
    s_restart_pending = true;
    s_restart_at = millis() + 1000;
  }
}

// Upload-Handler laufen auch fuer POSTs ohne Formular (als Rohdaten), dann gibt es kein server.upload()
static bool is_form_upload() { return server.header("Content-Type").startsWith("multipart/form-data"); }

static void h_update_upload() {
  if (!is_form_upload()) return;
  if (cfg.web_pass[0] && !server.authenticate("admin", cfg.web_pass)) return;
  if (view_only()) return;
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
      log_event(TXT("Update: %u Bytes, Neustart", "Update: %u bytes, restarting"), u.totalSize);
    } else {
      Update.printError(Serial);
    }
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    log_event(TXT("Update abgebrochen", "Update aborted"));
  }
}

// Display-Update: Datei geht beim Hochladen direkt weiter ans Display (siehe disp_ota.h)
static bool own_page();
static void send_err(int code, const char *text);
static bool s_dupd_run = false, s_dupd_ok = false;
static String s_dupd_err;

static void h_dupd_get() {
  if (!auth()) return;
  server.send(200, "application/json", String("{\"disp\":") + (net_display_active() ? 1 : 0) + ",\"ver\":\"" + jesc(disp_ota_version()) +
                                           "\",\"st\":\"" + disp_ota_state() + "\"}");
}

// Eigene Adresse ohne Upload-Handler: Einen leeren POST an eine Upload-Adresse behandelt der
// WebServer als Rohdaten und wertet dann die Parameter der Adresse nicht aus (ab Arduino-Core 3).
static void h_dupd_arm() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  if (disp_ota_arm()) server.send(200, "application/json", "{\"ok\":1}");
  else send_err(409, TXT("Kein Display verbunden. Das Display braucht Strom und Verbindung zum WiCAN.",
                         "No display connected. The display needs power and a connection to the WiCAN."));
}

static void h_dupd_post() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  server.sendHeader("Connection", "close");
  server.send(s_dupd_ok ? 200 : 500, "text/plain", s_dupd_ok ? "OK" : (s_dupd_err.length() ? s_dupd_err : String(TXT("keine gültige Datei", "no valid file"))));
}

static void h_dupd_upload() {
  if (!is_form_upload()) return;
  if (cfg.web_pass[0] && !server.authenticate("admin", cfg.web_pass)) return;
  if (view_only() || server.header("X-I3") != "1") return;
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    s_dupd_ok = false;
    s_dupd_err = "";
    power_keep_awake();
    s_dupd_run = disp_ota_begin(server.arg("size").toInt(), s_dupd_err);
    log_event(TXT("Display-Update: %s", "Display update: %s"), u.filename.c_str());
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (s_dupd_run && !disp_ota_write(u.buf, u.currentSize, s_dupd_err)) s_dupd_run = false;
  } else if (u.status == UPLOAD_FILE_END) {
    if (s_dupd_run) s_dupd_ok = disp_ota_end(s_dupd_err);
    s_dupd_run = false;
    log_event(s_dupd_ok ? TXT("Display-Update fertig, Display startet neu", "Display update done, display restarting")
                        : TXT("Display-Update fehlgeschlagen", "Display update failed"));
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    disp_ota_abort();
    s_dupd_run = false;
  }
}

// K-CAN-Modul ueber Funk aktualisieren (siehe kcan_link.h)
static bool s_kupd_run = false, s_kupd_ok = false;
static String s_kupd_err;

static void h_kupd_get() {
  if (!auth()) return;
  KcanInfo k;
  kcan_info(k);
  uint8_t pct = 0;
  KcanOta st = kcan_ota_state(&pct);
  static const char *const N[] = { "idle", "armed", "ready", "run", "done", "fail" };
  String j = String("{\"paired\":") + (k.paired ? 1 : 0) + ",\"online\":" + (k.online ? 1 : 0) + ",\"fw\":\"" + jesc(k.fw) +
             "\",\"st\":\"" + N[st] + "\",\"pct\":" + pct;
  if (st == KOS_FAIL) j += ",\"err\":\"" + jesc(kcan_ota_error()) + "\"";
  server.send(200, "application/json", j + "}");
}

static void h_kupd_arm() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  if (kcan_ota_arm()) server.send(200, "application/json", "{\"ok\":1}");
  else send_err(409, kcan_paired() ? TXT("Gerade läuft ein anderer Befehl, bitte gleich noch einmal.", "Another command is running, please try again shortly.")
                                   : kcan_err_text(KE_NOT_PAIRED));
}

static void h_kupd_post() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  server.sendHeader("Connection", "close");
  server.send(s_kupd_ok ? 200 : 500, "text/plain", s_kupd_ok ? "OK" : (s_kupd_err.length() ? s_kupd_err : String(TXT("keine gültige Datei", "no valid file"))));
}

static void h_kupd_upload() {
  if (!is_form_upload()) return;
  if (cfg.web_pass[0] && !server.authenticate("admin", cfg.web_pass)) return;
  if (view_only() || server.header("X-I3") != "1") return;
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    s_kupd_ok = false;
    s_kupd_err = "";
    power_keep_awake();
    s_kupd_run = kcan_ota_begin(server.arg("size").toInt(), s_kupd_err);
    log_event(TXT("K-CAN-Modul-Update: %s", "K-CAN module update: %s"), u.filename.c_str());
  } else if (u.status == UPLOAD_FILE_WRITE) {
    power_keep_awake();
    if (s_kupd_run && !kcan_ota_write(u.buf, u.currentSize, s_kupd_err)) s_kupd_run = false;
  } else if (u.status == UPLOAD_FILE_END) {
    if (s_kupd_run) s_kupd_ok = kcan_ota_end(s_kupd_err);
    s_kupd_run = false;
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    kcan_ota_abort();
    s_kupd_run = false;
  }
}

static void h_diag() {
  if (!auth()) return;
  send_page(TXT("Diagnose", "Diagnostics"), "/dp", PAGE_DIAG);
}

static void h_more() {
  if (!auth()) return;
  send_page(TXT("Mehr Werte", "More values"), "/mehr", PAGE_MORE);
}

// ---------------------------------------------------------------------
// JSON
// ---------------------------------------------------------------------
// K-CAN-Modul: p gekoppelt, on erreichbar, l Schloss (0 unbekannt, 1 zu, 2 offen, 3 nur Fahrertuer),
// d Tueren/Klappen als Bitmaske (null = unbekannt), k Klimatisierung, c/r/a letzter Befehl, Ergebnis, Alter
static String kcan_json() {
  KcanInfo k;
  kcan_info(k);
  if (!k.paired && !k.pair_left_s) return "{\"p\":0}";
  String j = "{\"p\":" + String(k.paired ? 1 : 0) + ",\"on\":" + String(k.online ? 1 : 0);
  j += ",\"pl\":" + String(k.pair_left_s);
  j += ",\"age\":" + (k.age_ms == UINT32_MAX ? String("null") : String(k.age_ms));
  j += ",\"ul\":" + String(view_only() ? 0 : 1);
  if (k.st_valid) {
    const KpState &s = k.st;
    j += ",\"bus\":" + String(s.flags & KS_BUS_AWAKE ? 1 : 0) + ",\"bad\":" + String(s.flags & KS_BUS_BAD ? 1 : 0);
    j += ",\"l\":" + String(s.lock) + ",\"lr\":" + String(s.lock_raw);
    j += ",\"d\":" + (s.flags & KS_DOORS_VALID ? String(s.doors) : String("null"));
    j += ",\"k\":" + (s.flags & KS_CLIM_VALID ? String(s.flags & KS_CLIM_ON ? 1 : 0) : String("null"));
    j += ",\"fr\":" + String(s.frames) + ",\"er\":" + String(s.errors) + ",\"up\":" + String(s.uptime_s);
    j += ",\"rr\":" + String(s.reset_reason);
  }
  char mac[18];
  snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X", k.mac[0], k.mac[1], k.mac[2], k.mac[3], k.mac[4], k.mac[5]);
  j += ",\"mac\":\"" + String(mac) + "\",\"fw\":\"" + jesc(k.fw) + "\"";
  if (k.cmd) {
    j += ",\"c\":" + String(k.cmd) + ",\"r\":" + String(k.result) + ",\"a\":" + String(k.cmd_age_ms);
    j += ",\"ct\":\"" + String(kcan_cmd_name(k.cmd)) + "\",\"rt\":\"" + String(kcan_result_text(k.result)) + "\"";
  }
  // Uhrzeit des Autos (0x2F8), zum Pruefen: ck = Datum/Zeit oder 0 (unplausibel), cr = Rohbytes, ca = Alter in s
  // Fehlt ck ganz, schickt das Modul noch keine Uhrzeit (vor 1.12.11). cr leer = 0x2F8 noch nie gesehen.
  if (k.clk_have) {
    char raw[25] = "";
    for (int i = 0; i < k.clk.dlc && i < 8; i++) snprintf(raw + strlen(raw), sizeof(raw) - strlen(raw), i ? " %02X" : "%02X", k.clk.raw[i]);
    KpTime t;
    if (kp_clock_decode(k.clk.raw, k.clk.dlc, t)) {
      char b[24];
      snprintf(b, sizeof(b), "[%u,%u,%u,%u,%u,%u]", t.year, t.mon, t.day, t.hour, t.min, t.sec);
      j += ",\"ck\":" + String(b);
    } else {
      j += ",\"ck\":0";
    }
    j += ",\"cr\":\"" + String(raw) + "\"";
    j += ",\"ca\":" + (k.clk_age_ms == UINT32_MAX ? String("null") : String(k.clk_age_ms / 1000));
  }
  if (net_time_valid()) {
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    char b[24];
    snprintf(b, sizeof(b), "[%d,%d,%d,%d,%d,%d]", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec);
    j += ",\"nt\":" + String(b) + ",\"ns\":\"" + String(net_time_source()) + "\"";
  }
  // Mitschnitt: cs Zustand (KcanCap), csec Sekunden darin, cp Fortschritt %, ch gespeicherte Datei (Bytes), ce Grund
  KcanCapInfo ci;
  kcan_cap_info(ci);
  j += ",\"cs\":" + String(ci.st) + ",\"csec\":" + String(ci.secs) + ",\"cp\":" + String(ci.pct) + ",\"ch\":" + String(ci.have);
  if (ci.err) j += ",\"ce\":\"" + String(kcan_result_text(ci.err)) + "\"";
  j += "}";
  return j;
}

static void h_api() {
  if (!auth()) return;
  if (server.arg("live") == "1") s_live_seen = millis();   // Seite ist sichtbar
  String j = "{\"v\":" + values_json();
  j += ",\"live\":" + String((live_left_ms() + 999) / 1000);
  j += ",\"mode\":\"" + String(power_mode_text()) + "\"";
  j += ",\"awake\":" + String(power_car_awake() ? 1 : 0);
  j += ",\"vbat\":" + String(power_vbat(), 2);
  j += ",\"awakev\":" + String(cfg.awake_v, 1);
  j += ",\"sleep\":" + String(cfg.sleep_en ? 1 : 0);
  j += ",\"sleepin\":" + String(power_sleep_in_s());
  j += ",\"resp\":" + String(i3_responding() ? 1 : 0);
  j += ",\"bus\":\"" + String(i3_bus_state()) + "\",\"busc\":" + String(i3_bus_code());
  uint32_t age = i3_last_response_age_ms();
  j += ",\"lastresp\":" + (age == UINT32_MAX ? String("null") : String(age));
  j += ",\"chg\":" + String(i3_charging() ? 1 : 0);
  j += ",\"nom\":" + String(i3_nominal_ah());
  j += ",\"chgend\":" + String(i3_charge_end_s());
  j += ",\"socest\":" + String(i3_soc_estimated() ? 1 : 0);
  j += ",\"sta\":" + String(net_sta_connected() ? 1 : 0);
  j += ",\"setup\":" + String(net_setup_mode() ? 1 : 0);
  j += ",\"ssid\":\"" + jesc(net_sta_ssid()) + "\"";
  j += ",\"ip\":\"" + net_ip() + "\"";
  j += ",\"rssi\":" + String(net_rssi());
  j += ",\"apssid\":\"" + jesc(cfg.ap_ssid) + "\"";
  j += ",\"apip\":\"" + net_ap_ip() + "\"";
  j += ",\"apn\":" + String(net_ap_clients());
  j += ",\"disp\":" + String(net_display_active() ? 1 : 0);
  j += ",\"dver\":\"" + jesc(disp_ota_version()) + "\"";
  j += ",\"mqtt\":\"" + String(mqtt_state_text()) + "\",\"mq\":" + String(mqtt_state_code());
  j += ",\"mqhost\":\"" + jesc(cfg.mqtt_host) + "\"";
  j += ",\"kc\":" + kcan_json();
  j += ",\"fw\":\"" FW_VERSION "\",\"host\":\"" + jesc(cfg.hostname) + "\"";
  j += ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"up\":" + String(millis() / 1000);
  j += ",\"ls\":\"" + jesc(power_last_sleep()) + "\"";
  j += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

// Beschreibung aller Werte fuer die Seite "Mehr Werte":
// g = Gruppennamen, v = [Schluessel, Name, Einheit, Nachkommastellen, Gruppe, Pruefstufe, binaer]
static void h_api_meta() {
  if (!auth()) return;
  static const char *const GDE[G_COUNT] = { "Akku", "Reichweite und Verbrauch", "Laden", "Reifen", "Innenraum und Klima", "Antrieb" };
  static const char *const GEN[G_COUNT] = { "Battery", "Range and consumption", "Charging", "Tires", "Cabin and climate", "Drivetrain" };
  bool en = cfg.lang == 1;
  String j = "{\"g\":[";
  for (int g = 0; g < G_COUNT; g++) {
    if (g) j += ',';
    j += "\"" + String(en ? GEN[g] : GDE[g]) + "\"";
  }
  j += "],\"v\":[";
  for (int i = 0; i < V_COUNT; i++) {
    const ValDef &d = I3_VALS[i];
    if (i) j += ',';
    j += "[\"" + String(d.key) + "\",\"" + jesc(en ? d.name_en : d.name_de) + "\",\"" + String(d.unit ? d.unit : "") + "\",";
    j += String(d.decimals) + "," + String(i3_val_group(i)) + "," + String(i3_val_check(i)) + "," + String(d.binary ? 1 : 0) + "]";
  }
  j += "]}";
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
  disp_ota_seen(server.client().remoteIP(), server.arg("dupd"), server.arg("dv"));
  String j = "{\"ok\":1,\"v\":" + values_json();
  if (disp_ota_token()[0]) j += ",\"dupd\":\"" + String(disp_ota_token()) + "\"";
  if (net_time_valid()) {               // Uhrzeit fuers Display (vom Auto oder NTP, laeuft im Schlaf weiter)
    time_t t = time(nullptr);
    struct tm tm;
    localtime_r(&t, &tm);
    char hm[8];
    snprintf(hm, sizeof(hm), "%02d:%02d", tm.tm_hour, tm.tm_min);
    j += ",\"hm\":\"" + String(hm) + "\"";
    j += ",\"sod\":" + String(tm.tm_hour * 3600L + tm.tm_min * 60L + tm.tm_sec);   // Sekunden seit Mitternacht (Display-Uhr)
  }
  j += ",\"awake\":" + String(power_car_awake() ? 1 : 0);
  j += ",\"resp\":" + String(i3_responding() ? 1 : 0);
  j += ",\"chg\":" + String(i3_charging() ? 1 : 0);
  j += ",\"vbat\":" + String(power_vbat(), 1);
  j += ",\"sta\":" + String(net_sta_connected() ? 1 : 0);
  j += ",\"mqtt\":" + String(mqtt_connected() ? 1 : 0);
  j += ",\"lang\":" + String(cfg.lang);
  j += ",\"nom\":" + String(i3_nominal_ah());
  j += ",\"chgend\":" + String(i3_charge_end_s());
  j += ",\"socest\":" + String(i3_soc_estimated() ? 1 : 0);
  {
    KcanInfo k;                         // K-CAN-Modul: -1 = keins gekoppelt, 0 = meldet sich nicht, 1 = verbunden
    kcan_info(k);
    j += ",\"kcan\":" + String(!k.paired ? -1 : k.online ? 1 : 0);
    if (k.paired && k.fw[0]) j += ",\"kfw\":\"" + jesc(k.fw) + "\"";   // Firmware des Moduls fuers Display
    // Fahrlicht (fuer Tag/Nacht am Display): nur, wenn das Modul es gerade vom Bus kennt
    if (k.online && k.st_valid && (k.st.flags & KS_LIGHTS_VALID))
      j += ",\"lgt\":" + String(k.st.flags & KS_LIGHTS_ON ? 1 : 0);
  }
  j += ",\"fw\":\"" FW_VERSION "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

// Uebergabe der Heim-WLAN-Daten an das Display. Nur im eigenen Hotspot des WiCAN
// (Client 192.168.4.x) und mit API-PIN, falls gesetzt - nie ueber das Heimnetz.
static void h_api_home() {
  IPAddress c = server.client().remoteIP(), ap = WiFi.softAPIP();
  bool on_ap = c[0] == ap[0] && c[1] == ap[1] && c[2] == ap[2];
  if (!on_ap || hotspot_guarded() || (cfg.api_pin[0] && server.arg("pin") != cfg.api_pin)) {
    server.send(403, "application/json", "{\"error\":\"forbidden\"}");
    return;
  }
  const char *ssid = cfg.wifi_ssid, *pass = cfg.wifi_pass;
  if (net_sta_connected() && cfg.wifi2_ssid[0] && WiFi.SSID() == cfg.wifi2_ssid) {
    ssid = cfg.wifi2_ssid;
    pass = cfg.wifi2_pass;
  }
  String j = "{\"ssid\":\"" + jesc(ssid) + "\",\"pass\":\"" + jesc(pass) + "\"";
  j += ",\"host\":\"" + jesc(cfg.hostname) + "\"";
  j += ",\"ip\":\"" + (net_sta_connected() ? WiFi.localIP().toString() : String("")) + "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

static void h_refresh() {
  if (!auth()) return;
  i3_refresh_now();
  server.send(200, "application/json", "{\"ok\":1}");
}

// Alles, was am Auto etwas ausloest: nur von der eigenen Seite aus. Der Zusatz-Header sorgt dafuer, dass
// eine fremde Webseite im selben Browser keine Befehle abschicken kann (CORS).
static bool own_page() {
  if (server.header("X-I3") == "1") return true;
  server.send(403, "application/json", "{\"err\":\"X-I3\"}");
  return false;
}

static void send_err(int code, const char *text) {
  server.send(code, "application/json", "{\"err\":\"" + jesc(text) + "\"}");
}

static void h_remote() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  String c = server.arg("cmd");
  uint8_t cmd = c == "entriegeln" ? KC_UNLOCK : c == "verriegeln" ? KC_LOCK : c == "klimatisieren" ? KC_CLIMATE
              : c == "lichthupe" ? KC_FLASH : KC_NONE;
  KcanErr e = kcan_command(cmd, "Web");
  if (e != KE_OK) { send_err(e == KE_BUSY ? 409 : 403, kcan_err_text(e)); return; }
  server.send(200, "application/json", "{\"ok\":1}");
}

static void h_kcan() {
  if (!auth() || !own_page()) return;
  if (view_only()) { send_err(403, view_only_text()); return; }
  String d = server.arg("do");
  if (d == "pair") {
    kcan_pair_start();
  } else if (d == "stop") {
    kcan_pair_stop();
  } else if (d == "unpair") {
    kcan_unpair();
  } else if (d == "cap_start" || d == "cap_send") {
    KcanErr e = kcan_cap_command(d == "cap_start");
    if (e != KE_OK) { send_err(409, kcan_err_text(e)); return; }
  } else if (d == "maint") {
    KcanErr e = kcan_command(KC_MAINT, "Web");
    if (e != KE_OK) { send_err(409, kcan_err_text(e)); return; }
    char pw[11];
    kcan_maint_password(pw);
    server.send(200, "application/json", "{\"ok\":1,\"ssid\":\"BMW-i3-KCAN\",\"pass\":\"" + String(pw) + "\"}");
    return;
  } else {
    send_err(400, "?");
    return;
  }
  server.send(200, "application/json", "{\"ok\":1}");
}

// Mitschnitt des K-CAN als Textdatei (zweimal aus dem Flash: erst Laenge zaehlen, dann senden)
static void cap_count(const char *l, void *) { s_total += strlen(l) + 1; }
static void cap_out(const char *l, void *) {
  sink_send(l, strlen(l));
  sink_send("\n", 1);
}

static void h_kcap() {
  if (!auth()) return;
  bool de = cfg.lang != 1;
  s_total = 0;
  if (!kcan_cap_text(cap_count, nullptr, de)) {
    server.send(404, "text/plain; charset=utf-8", TXT("Kein Mitschnitt gespeichert", "No capture stored"));
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition", "attachment; filename=\"i3_kcan_mitschnitt.txt\"");
  server.setContentLength(s_total);
  server.send(200, "text/plain; charset=utf-8", "");
  s_out_n = 0;
  kcan_cap_text(cap_out, nullptr, de);
  out_flush();
}

static void h_live() {
  if (!auth()) return;
  if (server.arg("on") == "1") {
    s_live_until = (millis() + WEB_LIVE_MAX_MS) | 1;
    s_live_seen = millis();
  } else {
    s_live_until = 0;
  }
  i3_set_web_live(live_active());
  server.send(200, "application/json", "{\"live\":" + String((live_left_ms() + 999) / 1000) + "}");
}

static void h_sohhist() {
  if (!auth()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", soh_history_json());
}

static void h_hist() {
  if (!auth()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", history_json());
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
  server.send(404, "text/plain", TXT("Nicht gefunden", "Not found"));
}

void web_begin() {
  server.on("/", HTTP_GET, h_root);
  server.on("/config", HTTP_GET, h_config_get);
  server.on("/config", HTTP_POST, h_config_post);
  server.on("/reset", HTTP_POST, h_reset);
  server.on("/update", HTTP_GET, h_update_get);
  server.on("/update", HTTP_POST, h_update_done, h_update_upload);
  server.on("/dp", HTTP_GET, h_diag);
  server.on("/mehr", HTTP_GET, h_more);
  server.on("/api/meta", HTTP_GET, h_api_meta);
  server.on("/api", HTTP_GET, h_api);
  server.on("/api/dp", HTTP_GET, h_api_dp);
  server.on("/api/data", HTTP_GET, h_api_data);
  server.on("/api/home", HTTP_GET, h_api_home);
  server.on("/scan", HTTP_GET, h_scan);
  server.on("/api/hist", HTTP_GET, h_hist);
  server.on("/api/sohhist", HTTP_GET, h_sohhist);
  server.on("/reboot", HTTP_POST, h_reboot);
  server.on("/api/refresh", HTTP_POST, h_refresh);
  server.on("/api/live", HTTP_POST, h_live);
  server.on("/api/remote", HTTP_POST, h_remote);
  server.on("/api/kcan", HTTP_POST, h_kcan);
  server.on("/api/kcap.txt", HTTP_GET, h_kcap);
  server.on("/api/dispupd", HTTP_GET, h_dupd_get);
  server.on("/api/kcanupd", HTTP_GET, h_kupd_get);
  server.on("/api/kcanupd/arm", HTTP_POST, h_kupd_arm);
  server.on("/api/kcanupd", HTTP_POST, h_kupd_post, h_kupd_upload);
  server.on("/api/dispupd/arm", HTTP_POST, h_dupd_arm);
  server.on("/api/dispupd", HTTP_POST, h_dupd_post, h_dupd_upload);
  static const char *HDR[] = { "X-I3", "Content-Type" };
  server.collectHeaders(HDR, 2);
  server.onNotFound(h_not_found);
  server.begin();
}

void web_loop() {
  server.handleClient();
  i3_set_web_live(live_active());
  // Live beim schlafenden Auto (12 V messbar, also nicht USB): trotzdem abfragen, das weckt das Auto und
  // haelt es fuer die Dauer des Live-Modus wach (hoechstens 10 min, endet ohne sichtbare Seite nach 6 s)
  i3_set_live_wake(live_active() && power_mode() == PM_LOW);
  if (s_restart_pending && (int32_t)(millis() - s_restart_at) >= 0) {
    delay(100);
    ESP.restart();
  }
}
