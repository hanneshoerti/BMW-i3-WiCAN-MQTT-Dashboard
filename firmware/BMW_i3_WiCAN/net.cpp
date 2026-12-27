/*
 * net.cpp - siehe net.h
 */
#include "net.h"
#include "config.h"
#include "i3_can.h"
#include "hw_wican.h"
#include "i18n.h"
#include "kcan_link.h"
#include "disp_ota.h"
#include "power.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "esp_sntp.h"
#include "esp_wifi.h"
#include "esp_now.h"

#define STA_TIMEOUT_MS          20000    // so lange auf eine Verbindung warten (schwaches Signal braucht laenger)
#define STA_RETRY_MS            30000    // naechster Versuch
#define STA_RETRY_DISPLAY_MS    120000   // ... wenn das Display am Hotspot haengt und ohnehin gesucht werden muss
#define WEAK_RSSI               -75      // darunter nach einem besseren Zugangspunkt suchen ...
#define WEAK_MS                 600000   // ... wenn es 10 min so bleibt
#define ROAM_AGAIN_MS           1800000  // hoechstens alle 30 min
#define DISPLAY_ACTIVE_MS       5000

static DNSServer s_dns;
static bool s_dns_on = false;
static bool s_sta_was = false;
static uint32_t s_sta_try_at = 0;
static uint32_t s_sta_started = 0;
static bool s_sta_connecting = false;
static int s_sta_net = 0;                 // 0 = erstes, 1 = zweites Heim-WLAN
static int s_sta_fails = 0;               // Fehlversuche seit der letzten Verbindung

// Gemerkter Kanal je Heim-WLAN. Bis 1.13.1 wurde auch der Zugangspunkt (BSSID) festgenagelt: Bei
// mehreren Zugangspunkten mit derselben SSID (Mesh, UniFi) blieb der Adapter am einmal gemerkten,
// womoeglich weit entfernten haengen, und die normale Suche nahm den ersten gefundenen statt des
// staerksten. Jetzt: immer der staerkste ueber alle Kanaele. Nur solange das Display am Hotspot
// haengt, schnell auf dem gemerkten Kanal (ein Suchlauf ueber alle Kanaele unterbricht den Hotspot).
// bssid bleibt nur wegen des gespeicherten Formats.
struct StaHint {
  uint8_t bssid[6];
  uint8_t channel;   // 0 = unbekannt
  char ssid[33];
};
static StaHint s_hint[2];

static void load_hints() {
  Preferences p;
  if (!p.begin("i3net", true)) return;
  p.getBytes("h0", &s_hint[0], sizeof(StaHint));
  p.getBytes("h1", &s_hint[1], sizeof(StaHint));
  p.end();
}

static void save_hint(int n) {
  Preferences p;
  p.begin("i3net", false);
  p.putBytes(n ? "h1" : "h0", &s_hint[n], sizeof(StaHint));
  p.end();
}
static uint32_t s_display_seen = 0;
static bool s_mdns = false;
static bool s_ntp = false;
// Woher kommt die Uhrzeit? Die Uhr des Autos hat Vorrang (Wunsch: Display und Tacho gleich),
// NTP nur, solange seit dem Start keine Zeit vom Auto kam.
enum { TS_NONE, TS_NTP, TS_CAR };
static volatile uint8_t s_tsrc = TS_NONE;
static void on_ntp_sync(struct timeval *) {
  if (s_tsrc != TS_CAR) s_tsrc = TS_NTP;
}

static const char *ssid_of(int n) { return n == 0 ? cfg.wifi_ssid : cfg.wifi2_ssid; }
static const char *pass_of(int n) { return n == 0 ? cfg.wifi_pass : cfg.wifi2_pass; }

static void start_sta(int n) {
  if (!ssid_of(n)[0]) n = 1 - n;
  if (!ssid_of(n)[0]) return;
  s_sta_net = n;
  const StaHint &h = s_hint[n];
  bool quick = net_display_active() && h.channel >= 1 && h.channel <= 13 && strcmp(h.ssid, ssid_of(n)) == 0 &&
               (s_sta_fails & 1) == 0;                     // jeder zweite Versuch trotzdem ueber alle Kanaele
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  if (quick) {
    WiFi.setScanMethod(WIFI_FAST_SCAN);
    log_event(TXT("WLAN: verbinde mit \"%s\" (Kanal %u, schnell)", "Wi-Fi: connecting to \"%s\" (channel %u, quick)"),
              ssid_of(n), h.channel);
    WiFi.begin(ssid_of(n), pass_of(n), h.channel);
  } else {
    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
    log_event(TXT("WLAN: verbinde mit \"%s\" (stärkster Zugangspunkt)", "Wi-Fi: connecting to \"%s\" (strongest access point)"),
              ssid_of(n));
    WiFi.begin(ssid_of(n), pass_of(n));
  }
  s_sta_connecting = true;
  s_sta_started = millis();
}

// Wer meldet sich am Hotspot an? (Ereignisse kommen im WLAN-Task, geloggt wird in net_loop)
static volatile uint8_t s_ap_ev = 0;      // Bit 0 angemeldet, Bit 1 IP vergeben, Bit 2 abgemeldet
static uint8_t s_ap_mac[6], s_ap_mac_off[6];
static volatile uint32_t s_ap_ip = 0;

static void ap_event(arduino_event_id_t e, arduino_event_info_t info) {
  if (e == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
    memcpy(s_ap_mac, info.wifi_ap_staconnected.mac, 6);
    s_ap_ev |= 1;
  } else if (e == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) {
    s_ap_ip = info.wifi_ap_staipassigned.ip.addr;
    s_ap_ev |= 2;
  } else if (e == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
    memcpy(s_ap_mac_off, info.wifi_ap_stadisconnected.mac, 6);
    s_ap_ev |= 4;
  }
}

static void log_ap_events() {
  uint8_t ev = s_ap_ev;
  if (!ev) return;
  s_ap_ev = 0;
  char m[18];
  if (ev & 1) {
    snprintf(m, sizeof(m), "%02X:%02X:%02X:%02X:%02X:%02X", s_ap_mac[0], s_ap_mac[1], s_ap_mac[2], s_ap_mac[3], s_ap_mac[4], s_ap_mac[5]);
    log_event(TXT("Hotspot: Gerät %s angemeldet (Passwort ok)", "Hotspot: device %s joined (password ok)"), m);
  }
  if (ev & 2) log_event(TXT("Hotspot: IP %s vergeben", "Hotspot: assigned IP %s"), IPAddress(s_ap_ip).toString().c_str());
  if (ev & 4) {
    snprintf(m, sizeof(m), "%02X:%02X:%02X:%02X:%02X:%02X", s_ap_mac_off[0], s_ap_mac_off[1], s_ap_mac_off[2], s_ap_mac_off[3], s_ap_mac_off[4], s_ap_mac_off[5]);
    log_event(TXT("Hotspot: Gerät %s getrennt", "Hotspot: device %s left"), m);
  }
}

void net_begin() {
  // Zeitzone gleich beim Start: Die Uhr laeuft im Tiefschlaf weiter, auch ohne Heim-WLAN nach dem Aufwachen
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
  pinMode(PIN_LED_CONNECTED, OUTPUT);
  digitalWrite(PIN_LED_CONNECTED, HIGH);

  WiFi.persistent(false);
  WiFi.onEvent(ap_event);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(cfg.hostname);
  WiFi.setAutoReconnect(false);   // Wiederverbinden steuern wir selbst (zwei Netze, Display)
  WiFi.setSleep(false);           // kein Modem-Sleep: Hotspot antwortet zuverlaessig
  WiFi.setTxPower(WIFI_POWER_19_5dBm);   // volle Sendeleistung (Auto in der Garage, schwaches Heim-WLAN)
  WiFi.softAP(cfg.ap_ssid, cfg.ap_pass[0] ? cfg.ap_pass : nullptr);
  load_hints();
  log_event(TXT("Hotspot \"%s\" auf %s", "Hotspot \"%s\" on %s"), cfg.ap_ssid, WiFi.softAPIP().toString().c_str());

  if (config_has_wifi()) {
    start_sta(0);
  } else {
    s_dns.start(53, "*", WiFi.softAPIP());
    s_dns_on = true;
    log_event(TXT("Einrichtung: Captive Portal aktiv", "Setup: captive portal active"));
  }
}

static void on_sta_connected() {
  // Router und Kanal fuer die naechste direkte Anmeldung merken (nur bei Aenderung schreiben)
  StaHint h = {};
  memcpy(h.bssid, WiFi.BSSID(), 6);
  h.channel = WiFi.channel();
  strlcpy(h.ssid, WiFi.SSID().c_str(), sizeof(h.ssid));
  int n = strcmp(h.ssid, cfg.wifi2_ssid) == 0 && cfg.wifi2_ssid[0] ? 1 : 0;
  if (memcmp(&h, &s_hint[n], sizeof(h)) != 0) {
    s_hint[n] = h;
    save_hint(n);
  }
  const uint8_t *b = WiFi.BSSID();
  log_event(TXT("WLAN: verbunden mit \"%s\" (AP ..%02X:%02X, Kanal %u), IP %s, %d dBm",
                "Wi-Fi: connected to \"%s\" (AP ..%02X:%02X, channel %u), IP %s, %d dBm"),
            WiFi.SSID().c_str(), b ? b[4] : 0, b ? b[5] : 0, (unsigned)WiFi.channel(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
  if (!s_mdns) {
    s_mdns = MDNS.begin(cfg.hostname);
    if (s_mdns) MDNS.addService("http", "tcp", 80);
  }
  if (!s_ntp && s_tsrc != TS_CAR) {        // Uhr vom Auto schon da: kein NTP
    sntp_set_time_sync_notification_cb(on_ntp_sync);
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");
    s_ntp = true;
  }
}

static bool s_standby = false, s_ps = false;
static uint32_t s_standby_end = 0;
static uint32_t s_lost_since = 0;

// Funk sparsam (Bereitschaft) oder dauernd an. ESP-NOW haelt das Funkteil in der Grundeinstellung (Fenster
// maximal) dauernd an, auch mit WIFI_PS_MIN_MODEM: Bis 1.13.5 sparte die Bereitschaft deshalb fast nichts
// (24 mA bei 12 V gemessen). Fenster 0 = nur fuer die WLAN-Beacons wach, Senden geht trotzdem jederzeit.
static void radio_save(bool on) {
  esp_err_t e = esp_now_set_wake_window(on ? 0 : 65535);
  if (e != ESP_OK) log_event(TXT("Funk: Stromsparen nicht möglich (%d)", "Radio: power save not possible (%d)"), (int)e);
  WiFi.setSleep(on ? WIFI_PS_MIN_MODEM : WIFI_PS_NONE);
}

void net_set_standby(bool on) {
  if (on == s_standby) return;
  s_standby = on;
  if (on) {
    WiFi.softAPdisconnect(true);
  } else {
    radio_save(false);
    s_ps = false;
    s_standby_end = millis() ? millis() : 1;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(cfg.ap_ssid, cfg.ap_pass[0] ? cfg.ap_pass : nullptr);
  }
}

void net_reconnect(const char *why) {
  log_event(TXT("WLAN: neu verbinden (%s)", "Wi-Fi: reconnecting (%s)"), why);
  WiFi.disconnect(false, false);           // net_loop merkt den Verlust und verbindet nach 2 s neu
}

bool net_in_standby() { return s_standby; }
bool net_standby_recent() { return s_standby || (s_standby_end && millis() - s_standby_end < 60000); }
uint32_t net_sta_lost_ms() { return s_lost_since ? millis() - s_lost_since : 0; }

void net_loop() {
  if (s_standby) {
    // Stromsparendes WLAN nur, wenn nichts Grosses laeuft. Im Modem-Sleep kommen die Daten eines
    // Display-Updates so stockend an, dass das Display nach 10 s ohne Daten abbricht (bis 1.12.9).
    bool want = !kcan_need_radio() && !disp_ota_busy();
    if (want != s_ps) {
      s_ps = want;
      radio_save(want);
    }
  }
  if (s_dns_on) s_dns.processNextRequest();
  log_ap_events();

  bool up = WiFi.status() == WL_CONNECTED;
  uint32_t now = millis();
  if (up) s_lost_since = 0;
  else if (!s_lost_since) s_lost_since = now ? now : 1;

  // Schwaches Signal ueber 10 min: neu verbinden, die Suche nimmt den staerksten Zugangspunkt
  // (Roaming, das der ESP selbst nicht macht). Nicht, solange das Display am Hotspot haengt.
  static uint32_t weak_since = 0, roam_at = 0;
  if (up && s_sta_was && WiFi.RSSI() < WEAK_RSSI && !net_display_active()) {
    if (!weak_since) weak_since = now ? now : 1;
    if (now - weak_since >= WEAK_MS && (!roam_at || now - roam_at >= ROAM_AGAIN_MS)) {
      roam_at = now ? now : 1;
      weak_since = 0;
      net_reconnect(TXT("schwaches Signal, suche stärkeren Zugangspunkt", "weak signal, looking for a stronger access point"));
      return;
    }
  } else {
    weak_since = 0;
  }

  if (up && !s_sta_was) {
    s_sta_connecting = false;
    s_sta_fails = 0;
    on_sta_connected();
  } else if (!up && s_sta_was) {
    log_event(TXT("WLAN: Verbindung verloren", "Wi-Fi: connection lost"));
    s_sta_try_at = now + 2000;
  }
  s_sta_was = up;

  if (up || !config_has_wifi()) return;

  if (s_sta_connecting && now - s_sta_started > STA_TIMEOUT_MS) {
    s_sta_connecting = false;
    WiFi.disconnect(false, false);
    // Jeder Suchlauf wechselt den Funkkanal und unterbricht kurz den eigenen Hotspot.
    // Haengt ein Geraet (Display, Handy) am Hotspot oder klappt es wiederholt nicht
    // (unterwegs, schwaches Heim-WLAN), nur noch alle 5 min suchen.
    s_sta_fails++;
    bool slow = net_display_active() && !s_hint[s_sta_net].channel;   // ohne gemerkten Kanal stoert die Suche das Display
    s_sta_try_at = now + (slow ? STA_RETRY_DISPLAY_MS : STA_RETRY_MS);
    log_event(TXT("WLAN: keine Verbindung (%d), nächster Versuch in %u s", "Wi-Fi: not connected (%d), next attempt in %u s"),
              (int)WiFi.status(), (unsigned)((slow ? STA_RETRY_DISPLAY_MS : STA_RETRY_MS) / 1000));
    if (cfg.wifi2_ssid[0]) s_sta_net = 1 - s_sta_net;   // naechstes Mal das andere Netz
  }
  if (!s_sta_connecting && (int32_t)(now - s_sta_try_at) >= 0) start_sta(s_sta_net);
}

bool net_sta_connected() { return WiFi.status() == WL_CONNECTED; }
String net_sta_ssid() { return net_sta_connected() ? WiFi.SSID() : String(); }
String net_ip() { return net_sta_connected() ? WiFi.localIP().toString() : String(); }
int net_rssi() { return net_sta_connected() ? WiFi.RSSI() : 0; }
int net_ap_clients() { return WiFi.softAPgetStationNum(); }
String net_ap_ip() { return WiFi.softAPIP().toString(); }
bool net_setup_mode() { return !config_has_wifi(); }

bool net_time_valid() {
  time_t t = time(nullptr);
  return t > 1700000000;
}

bool net_car_time(int year, int mon, int day, int hour, int min, int sec, uint32_t age_ms) {
  struct tm t = {};
  t.tm_year = year - 1900;
  t.tm_mon = mon - 1;
  t.tm_mday = day;
  t.tm_hour = hour;
  t.tm_min = min;
  t.tm_sec = sec;
  t.tm_isdst = -1;                         // Sommerzeit aus der Zeitzone (TZ ist ab dem Start gesetzt)
  time_t e = mktime(&t);
  if (e < 1700000000) return false;        // Uhr im Auto nicht gestellt
  e += (age_ms + 500) / 1000;
  if (esp_sntp_enabled()) esp_sntp_stop();  // NTP darf die Zeit vom Auto nicht zurueckstellen
  time_t now = time(nullptr);
  long diff = (long)(now - e);
  // 0x2F8 hat nur ganze Sekunden: kleine Abweichungen nicht hin und her korrigieren
  bool set = s_tsrc != TS_CAR || diff > 2 || diff < -2;
  if (set) {
    struct timeval tv = { e, 0 };
    settimeofday(&tv, nullptr);
    if (s_tsrc != TS_CAR || diff > 60 || diff < -60)
      log_event(TXT("Uhrzeit vom Auto übernommen (%+ld s)", "Time taken from the car (%+ld s)"), now > 1700000000 ? -diff : 0L);
  }
  s_tsrc = TS_CAR;
  return set;
}

const char *net_time_source() {
  if (s_tsrc == TS_CAR) return "car";
  if (s_tsrc == TS_NTP) return "ntp";
  return "";
}

void net_display_seen() { s_display_seen = millis(); }

bool net_display_active() { return s_display_seen && millis() - s_display_seen < DISPLAY_ACTIVE_MS; }

void net_scan_start() {
  if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) return;
  WiFi.scanDelete();
  WiFi.scanNetworks(true, false);
}

String net_scan_json() {
  int n = WiFi.scanComplete();
  if (n < 0) return "[]";
  String j = "[";
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    s.replace("\\", "\\\\");
    s.replace("\"", "\\\"");
    if (j.length() > 1) j += ",";
    j += "{\"s\":\"" + s + "\",\"r\":" + String(WiFi.RSSI(i)) + ",\"e\":" +
         String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "}";
  }
  j += "]";
  return j;
}
