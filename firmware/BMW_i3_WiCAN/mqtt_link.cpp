/*
 * mqtt_link.cpp - siehe mqtt_link.h
 */
#include "mqtt_link.h"
#include "config.h"
#include "version.h"
#include "net.h"
#include "power.h"
#include "i3_can.h"
#include "i18n.h"
#include "kcan_link.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>

#define RECONNECT_MS     15000
#define STATUS_MS        60000    // Bordnetz, WLAN, Laufzeit
#define FULL_REFRESH_MS  600000   // alle Werte erneut senden
#define DIRTY_FLUSH_MS   2000

static WiFiClient s_net;
static PubSubClient s_mqtt(s_net);
static uint32_t s_last_try = 0;
// Waechter: WLAN gilt als verbunden, aber der MQTT-Server ist nicht erreichbar. Laeuft das 3 min so,
// haengt meist die WLAN-Verbindung (Router hat den Adapter im Stromsparmodus abgemeldet, der ESP merkt
// es nicht). Dann WLAN neu verbinden, hoechstens alle 10 min.
#define STUCK_MS        180000
#define STUCK_AGAIN_MS  600000
static uint32_t s_fail_since = 0, s_kick_at = 0;
static int s_err_logged = 0;
static uint32_t s_err_log_at = 0;
static uint32_t s_last_status = 0;
static uint32_t s_last_full = 0;
static uint32_t s_last_flush = 0;
static ValMask s_pending;          // geaenderte Werte, noch nicht gesendet
static bool s_disc_cleared = false;
static bool s_last_awake = false, s_last_charging = false, s_last_can = false, s_last_disp = false;
static int s_last_bus = -1;
static bool s_last_standby = false;
enum MqState { MQ_OFF, MQ_NO_SERVER, MQ_NO_WIFI, MQ_CONNECTED, MQ_LOST, MQ_ERROR };
static MqState s_state = MQ_OFF;
static int s_err = 0;

String mqtt_device_id() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char b[20];
  snprintf(b, sizeof(b), "bmw_i3_%02x%02x%02x", mac[3], mac[4], mac[5]);
  return String(b);
}

static String tp(const char *key) { return String(cfg.mqtt_prefix) + "/" + key + "/state"; }
static String status_topic() { return String(cfg.mqtt_prefix) + "/status"; }
static String set_topic(const char *key) { return String(cfg.mqtt_prefix) + "/" + key + "/set"; }

static bool pub(const String &topic, const String &payload, bool retain = true) {
  return s_mqtt.publish(topic.c_str(), payload.c_str(), retain);
}

static String fmt(float v, int dec) {
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  return String(b);
}

// ---------------------------------------------------------------------
// Home Assistant Discovery
// ---------------------------------------------------------------------
struct ExtraDef {
  const char *comp;       // sensor | binary_sensor
  const char *key;
  const char *de;
  const char *en;
  const char *unit;
  const char *dev_class;
  const char *icon;
  bool diag;
};

static const ExtraDef EXTRAS[] = {
  { "sensor",        "bordnetz",  "12-V-Bordnetz",        "12 V battery",        "V",   "voltage",          nullptr,            false },
  { "binary_sensor", "auto_wach", "Auto wach",            "Car awake",           nullptr, "power",          "mdi:car-electric", false },
  { "binary_sensor", "laden",     "Lädt",                 "Charging",            nullptr, "battery_charging", nullptr,          false },
  { "binary_sensor", "soc_geschaetzt", "SOC geschätzt",   "SOC estimated",       nullptr, nullptr,          "mdi:approximately-equal", false },
  { "binary_sensor", "can_aktiv", "CAN-Bus aktiv",        "CAN bus active",      nullptr, "connectivity",   "mdi:car-connected", false },
  { "binary_sensor", "display",   "Display verbunden",    "Display connected",   nullptr, "connectivity",   "mdi:monitor-dashboard", false },
  { "sensor",        "can_bus",   "CAN-Controller",       "CAN controller",      nullptr, nullptr,          "mdi:expansion-card", true },
  { "sensor",        "zuletzt",   "Letzte Abfrage",       "Last update",         nullptr, "timestamp",      nullptr,            false },
  { "sensor",        "ladeende",  "Ladeende",             "Charging end",        nullptr, "timestamp",      nullptr,            false },
  { "sensor",        "rssi",      "WLAN-Signal",          "Wi-Fi signal",        "dBm", "signal_strength",  nullptr,            true  },
  { "sensor",        "ip",        "IP-Adresse",           "IP address",          nullptr, nullptr,          "mdi:ip-network",   true  },
  { "sensor",        "uptime",    "Laufzeit Adapter",     "Adapter uptime",      "s",   "duration",         nullptr,            true  },
};
static const int EXTRA_COUNT = sizeof(EXTRAS) / sizeof(EXTRAS[0]);

static String disc_topic(const char *comp, const char *key) {
  return String("homeassistant/") + comp + "/" + mqtt_device_id() + "/" + key + "/config";
}

static String device_json() {
  String ip = net_ip();
  String j = "\"dev\":{\"ids\":[\"" + mqtt_device_id() + "\"],\"name\":\"BMW i3\","
             "\"mf\":\"BMW\",\"mdl\":\"i3 (I01) via MeatPi WiCAN\",\"sw\":\"" FW_VERSION "\"";
  if (ip.length()) j += ",\"cu\":\"http://" + ip + "/\"";
  j += "}";
  return j;
}

static void publish_entity(const char *comp, const char *key, const char *name, const char *unit,
                           const char *dev_class, const char *icon, bool diag, const char *stat_cla,
                           bool bin01 = false) {
  String id = mqtt_device_id();
  String p = "{\"name\":\"" + String(name) + "\",\"uniq_id\":\"" + id + "_" + key + "\","
             "\"stat_t\":\"" + tp(key) + "\",";
  if (bin01) p += "\"pl_on\":\"1\",\"pl_off\":\"0\",";   // Messwerte als 0/1
  if (unit) p += "\"unit_of_meas\":\"" + String(unit) + "\",";
  if (dev_class) p += "\"dev_cla\":\"" + String(dev_class) + "\",";
  if (icon) p += "\"ic\":\"" + String(icon) + "\",";
  if (stat_cla) p += "\"stat_cla\":\"" + String(stat_cla) + "\",";
  if (diag) p += "\"ent_cat\":\"diagnostic\",";
  p += device_json() + "}";
  s_mqtt.publish(disc_topic(comp, key).c_str(), p.c_str(), true);
  s_mqtt.loop();
}

// ---------------------------------------------------------------------
// Fernfunktionen (K-CAN-Modul)
// ---------------------------------------------------------------------
struct KcDef { const char *key, *de, *en, *dev_class, *icon; };
static const KcDef KC_BIN[] = {
  { "tuer_vl",        "Tür vorne links",       "Door front left",   "door", nullptr },
  { "tuer_vr",        "Tür vorne rechts",      "Door front right",  "door", nullptr },
  { "tuer_hl",        "Tür hinten links",      "Door rear left",    "door", nullptr },
  { "tuer_hr",        "Tür hinten rechts",     "Door rear right",   "door", nullptr },
  { "klappe_vorn",    "Fronthaube",            "Front hood",        "opening", "mdi:car-lifted-pickup" },
  { "klappe_hinten",  "Heckklappe",            "Tailgate",          "opening", "mdi:car-back" },
  { "klimatisierung", "Standklimatisierung",   "Preconditioning",   "running", "mdi:air-conditioner" },
  { "fahrlicht",      "Fahrlicht",             "Headlights",        "light", "mdi:car-light-dimmed" },
  { "kcan_modul",     "K-CAN-Modul",           "K-CAN module",      "connectivity", nullptr },
};
static const struct { const char *key, *de, *en, *icon; uint8_t cmd; } KC_BTN[] = {
  { "klimatisieren", "Klimatisieren", "Start climate", "mdi:air-conditioner", KC_CLIMATE },
  { "lichthupe",     "Lichthupe",     "Flash lights",  "mdi:car-light-high",  KC_FLASH },
  { "verriegeln",    "Verriegeln",    "Lock",          "mdi:lock",            KC_LOCK },
  { "entriegeln",    "Entriegeln",    "Unlock",        "mdi:lock-open",       KC_UNLOCK },
};
#define KC_BTN_N (int)(sizeof(KC_BTN) / sizeof(KC_BTN[0]))

// Bedienbar nur, wenn Adapter und Modul erreichbar sind
static String kcan_avail() {
  return "\"avty\":[{\"t\":\"" + status_topic() + "\",\"val_tpl\":\"{{ 'ON' if value in ('online','standby') else 'OFF' }}\","
         "\"pl_avail\":\"ON\",\"pl_not_avail\":\"OFF\"},{\"t\":\"" + tp("kcan_modul") +
         "\",\"pl_avail\":\"ON\",\"pl_not_avail\":\"OFF\"}],\"avty_mode\":\"all\",";
}

static void kcan_discovery() {
  bool en = cfg.lang == 1;
  String id = mqtt_device_id();
  for (const KcDef &d : KC_BIN)
    publish_entity("binary_sensor", d.key, en ? d.en : d.de, nullptr, d.dev_class, d.icon, !strcmp(d.key, "kcan_modul"), nullptr);
  publish_entity("sensor", "fernbefehl", en ? "Last remote command" : "Letzter Fernbefehl", nullptr, nullptr, "mdi:remote", true, nullptr);
  for (int i = 0; i < KC_BTN_N; i++) {
    if (!cfg.rc_mqtt || KC_BTN[i].cmd == KC_LOCK || KC_BTN[i].cmd == KC_UNLOCK) continue;   // dafuer gibt es das Schloss
    String p = "{\"name\":\"" + String(en ? KC_BTN[i].en : KC_BTN[i].de) + "\",\"uniq_id\":\"" + id + "_" + KC_BTN[i].key +
               "\",\"cmd_t\":\"" + set_topic(KC_BTN[i].key) + "\",\"pl_prs\":\"PRESS\",\"ic\":\"" + KC_BTN[i].icon + "\"," +
               kcan_avail() + device_json() + "}";
    s_mqtt.publish(disc_topic("button", KC_BTN[i].key).c_str(), p.c_str(), true);
    s_mqtt.loop();
  }
  if (cfg.rc_mqtt) {
    String p = "{\"name\":\"" + String(en ? "Central locking" : "Zentralverriegelung") + "\",\"uniq_id\":\"" + id + "_verriegelung\",\"stat_t\":\"" +
               tp("verriegelung") + "\",\"cmd_t\":\"" + set_topic("verriegelung") + "\"," + kcan_avail() + device_json() + "}";
    s_mqtt.publish(disc_topic("lock", "verriegelung").c_str(), p.c_str(), true);
    s_mqtt.loop();
  }
}

// nach dem Entkoppeln: alles wieder entfernen
static void kcan_clear() {
  for (const KcDef &d : KC_BIN) {
    s_mqtt.publish(disc_topic("binary_sensor", d.key).c_str(), "", true);
    s_mqtt.publish(tp(d.key).c_str(), "", true);
    s_mqtt.loop();
  }
  for (int i = 0; i < KC_BTN_N; i++) {
    s_mqtt.publish(disc_topic("button", KC_BTN[i].key).c_str(), "", true);
    s_mqtt.publish(set_topic(KC_BTN[i].key).c_str(), "", true);
    s_mqtt.loop();
  }
  s_mqtt.publish(disc_topic("sensor", "fernbefehl").c_str(), "", true);
  s_mqtt.publish(tp("fernbefehl").c_str(), "", true);
  s_mqtt.publish(disc_topic("lock", "verriegelung").c_str(), "", true);
  s_mqtt.publish(tp("verriegelung").c_str(), "", true);
  s_mqtt.publish(set_topic("verriegelung").c_str(), "", true);
}

static void kcan_publish() {
  KcanInfo k;
  kcan_info(k);
  if (!k.paired) return;
  pub(tp("kcan_modul"), k.online ? "ON" : "OFF");
  if (k.st_valid) {
    uint8_t l = k.st.lock;
    pub(tp("verriegelung"), l == KL_LOCKED ? "LOCKED" : l == KL_UNKNOWN ? "None" : "UNLOCKED");
    if (k.st.flags & KS_DOORS_VALID) {
      static const struct { const char *key; uint8_t bit; } D[] = {
        { "tuer_vl", KD_FL }, { "tuer_vr", KD_FR }, { "tuer_hl", KD_RL }, { "tuer_hr", KD_RR },
        { "klappe_vorn", KD_HOOD }, { "klappe_hinten", KD_TRUNK },
      };
      for (const auto &d : D) pub(tp(d.key), k.st.doors & d.bit ? "ON" : "OFF");
    }
    if (k.st.flags & KS_CLIM_VALID) pub(tp("klimatisierung"), k.st.flags & KS_CLIM_ON ? "ON" : "OFF");
    if (k.online && (k.st.flags & KS_LIGHTS_VALID)) pub(tp("fahrlicht"), k.st.flags & KS_LIGHTS_ON ? "ON" : "OFF");
  }
  if (k.cmd && k.cmd <= KC_FLASH) pub(tp("fernbefehl"), String(kcan_cmd_name(k.cmd)) + ": " + kcan_result_text(k.result));
}

// --- Befehle empfangen ---
// Ein Befehl darf nie von selbst noch einmal kommen. Sonst sperrt das Auto auf, nur weil der Adapter sich neu
// verbindet: Mosquitto liefert "retained" Nachrichten beim Abonnieren erneut aus, der ioBroker-Broker je nach
// Einstellung den letzten Wert jedes Datenpunkts. Deshalb dreifach:
//   1. vor dem Abonnieren und nach jedem Befehl steht auf dem Topic wieder "OFF",
//   2. Nachrichten mit Retain-Kennung gelten nie als Befehl,
//   3. in den ersten Sekunden nach dem Abonnieren gilt gar nichts als Befehl.
#define CMD_SETTLE_MS 5000
static uint32_t s_sub_at = 0;
static bool s_was_paired = false;
static uint8_t s_rx_cmd = KC_NONE;
static int s_rx_reset = 0;        // Bitmaske: Topic zuruecksetzen (Bit KC_BTN_N = verriegelung)
static bool s_rx_old = false;

static bool is_press(const char *s) {
  return !strcasecmp(s, "PRESS") || !strcasecmp(s, "ON") || !strcasecmp(s, "TRUE") || !strcmp(s, "1");
}

// PubSubClient reicht die Retain-Kennung nicht durch. Das Paket liegt aber noch im Puffer: topic zeigt hinein, davor
// stehen 2 Byte Laenge (um 1 verschoben), die Restlaenge (1-4 Byte) und das Kopfbyte mit dem Retain-Bit.
static bool is_retained(const char *topic, unsigned int len) {
  uint32_t rest = 2 + strlen(topic) + len;
  int ll = rest < 128 ? 1 : rest < 16384 ? 2 : 3;
  uint8_t h = ((const uint8_t *)topic)[-(ll + 2)];
  return (h & 0xF0) == 0x30 && (h & 0x01);
}

static void on_message(char *topic, uint8_t *payload, unsigned int len) {
  char v[12] = "";
  if (len >= sizeof(v)) return;
  memcpy(v, payload, len);
  v[len] = 0;
  uint8_t cmd = KC_NONE;
  int reset = 0;
  if (set_topic("verriegelung") == topic) {
    if (!strcasecmp(v, "LOCK")) cmd = KC_LOCK;
    else if (!strcasecmp(v, "UNLOCK")) cmd = KC_UNLOCK;
    if (cmd) reset = 1 << KC_BTN_N;
  } else {
    for (int i = 0; i < KC_BTN_N; i++)
      if (set_topic(KC_BTN[i].key) == topic && is_press(v)) { cmd = KC_BTN[i].cmd; reset = 1 << i; }
  }
  if (!cmd) return;
  s_rx_reset |= reset;
  if (is_retained(topic, len) || millis() - s_sub_at < CMD_SETTLE_MS) { s_rx_old = true; return; }
  s_rx_cmd = cmd;
}

static void reset_topics(int mask) {
  for (int i = 0; i < KC_BTN_N; i++)
    if (mask & (1 << i)) pub(set_topic(KC_BTN[i].key), "OFF");
  if (mask & (1 << KC_BTN_N)) pub(set_topic("verriegelung"), "OFF");
}

static void kcan_subscribe() {
  if (!kcan_paired() || !cfg.rc_mqtt) return;
  reset_topics((1 << (KC_BTN_N + 1)) - 1);
  s_sub_at = millis();
  for (int i = 0; i < KC_BTN_N; i++) s_mqtt.subscribe(set_topic(KC_BTN[i].key).c_str());
  s_mqtt.subscribe(set_topic("verriegelung").c_str());
}

static void kcan_mqtt_loop() {
  if (s_rx_reset) {
    int m = s_rx_reset;
    s_rx_reset = 0;
    reset_topics(m);
  }
  if (s_rx_old) {
    s_rx_old = false;
    log_event(TXT("MQTT: alter Befehl vom Broker ignoriert", "MQTT: ignored an old command from the broker"));
  }
  if (s_rx_cmd) {
    uint8_t c = s_rx_cmd;
    s_rx_cmd = KC_NONE;
    KcanErr e = kcan_command(c, "MQTT");
    if (e != KE_OK) pub(tp("fernbefehl"), String(kcan_cmd_name(c)) + ": " + kcan_err_text(e));
  }
  static uint32_t seen = 0;
  bool p = kcan_paired();
  if (p != s_was_paired) {
    if (p) {
      if (cfg.ha_discovery) kcan_discovery();
      kcan_subscribe();
    } else {
      kcan_clear();
    }
    s_was_paired = p;
  }
  uint32_t ch = kcan_changes();
  if (ch != seen) {
    seen = ch;
    kcan_publish();
  }
}

static void publish_discovery() {
  bool en = cfg.lang == 1;
  for (int i = 0; i < V_COUNT; i++) {
    const ValDef &d = I3_VALS[i];
    const char *name = en ? d.name_en : d.name_de;
    if (d.binary) {
      publish_entity("binary_sensor", d.key, name, nullptr, d.dev_class, d.icon, d.diag, nullptr, true);
    } else {
      // Kilometerstand steigt nur: fuer die HA-Statistik "total_increasing"
      const char *sc = i == V_ODO ? "total_increasing" : "measurement";
      publish_entity("sensor", d.key, name, d.unit, d.dev_class, d.icon, d.diag, sc);
    }
  }
  for (int i = 0; i < EXTRA_COUNT; i++) {
    const ExtraDef &e = EXTRAS[i];
    bool meas = !strcmp(e.comp, "sensor") && e.unit && strcmp(e.key, "uptime");
    publish_entity(e.comp, e.key, en ? e.en : e.de, e.unit, e.dev_class, e.icon, e.diag, meas ? "measurement" : nullptr);
  }
  // Verbindungsstatus des Adapters selbst
  String id = mqtt_device_id();
  // Status kann online / sleep / offline sein -> per Template auf ON/OFF abbilden
  String p = "{\"name\":\"Adapter online\",\"uniq_id\":\"" + id + "_online\",\"stat_t\":\"" + status_topic() +
             "\",\"val_tpl\":\"{{ 'ON' if value in ('online','standby') else 'OFF' }}\",\"dev_cla\":\"connectivity\","
             "\"ent_cat\":\"diagnostic\"," + device_json() + "}";
  s_mqtt.publish(disc_topic("binary_sensor", "online").c_str(), p.c_str(), true);
  if (kcan_paired()) kcan_discovery();
  log_event(TXT("MQTT: Home-Assistant-Discovery gesendet", "MQTT: Home Assistant discovery sent"));
}

// Werte, die es nicht mehr gibt (ab 1.9.0): Discovery und letzten Wert (retained) loeschen,
// damit sie in Home Assistant verschwinden
struct GoneDef { const char *comp; const char *key; };
static const GoneDef GONE[] = {
  { "binary_sensor", "tuer_fahrer" }, { "binary_sensor", "tuer_beifahrer" },
  { "binary_sensor", "tuer_fahrer_hinten" }, { "binary_sensor", "tuer_beifahrer_hinten" },
  { "binary_sensor", "frontklappe" }, { "binary_sensor", "heckklappe" },
  { "binary_sensor", "entriegelt" }, { "sensor", "verriegelung_code" },
  { "sensor", "widerstand_min" }, { "sensor", "widerstand_max" },
};

static void clear_gone() {
  for (const GoneDef &g : GONE) {
    s_mqtt.publish(disc_topic(g.comp, g.key).c_str(), "", true);
    s_mqtt.publish(tp(g.key).c_str(), "", true);
    s_mqtt.loop();
  }
}

static void clear_discovery() {
  for (int i = 0; i < V_COUNT; i++)
    s_mqtt.publish(disc_topic(I3_VALS[i].binary ? "binary_sensor" : "sensor", I3_VALS[i].key).c_str(), "", true);
  for (int i = 0; i < EXTRA_COUNT; i++) s_mqtt.publish(disc_topic(EXTRAS[i].comp, EXTRAS[i].key).c_str(), "", true);
  s_mqtt.publish(disc_topic("binary_sensor", "online").c_str(), "", true);
  for (const KcDef &d : KC_BIN) s_mqtt.publish(disc_topic("binary_sensor", d.key).c_str(), "", true);
  for (int i = 0; i < KC_BTN_N; i++) s_mqtt.publish(disc_topic("button", KC_BTN[i].key).c_str(), "", true);
  s_mqtt.publish(disc_topic("lock", "verriegelung").c_str(), "", true);
  s_mqtt.publish(disc_topic("sensor", "fernbefehl").c_str(), "", true);
}

// ---------------------------------------------------------------------
// Werte senden
// ---------------------------------------------------------------------
static void publish_values(const ValMask *mask) {   // nullptr = alle
  for (int i = 0; i < V_COUNT; i++) {
    if (mask && !mask->has(i)) continue;
    float v;
    if (i3_get(i, v)) pub(tp(I3_VALS[i].key), fmt(v, I3_VALS[i].decimals));
    s_mqtt.loop();
  }
}

static void publish_status() {
  pub(tp("bordnetz"), fmt(power_vbat(), 1));
  pub(tp("auto_wach"), power_car_awake() ? "ON" : "OFF");
  pub(tp("laden"), i3_charging() ? "ON" : "OFF");
  pub(tp("soc_geschaetzt"), i3_soc_estimated() ? "ON" : "OFF");
  // CAN-Bus aktiv = Auto antwortet auf Abfragen (letzte Antwort < 2 min)
  pub(tp("can_aktiv"), i3_responding() ? "ON" : "OFF");
  static const char *const BUS[] = { "off", "ok", "error", "bus_off" };
  int bc = i3_bus_code();
  pub(tp("can_bus"), (bc >= 0 && bc <= 3) ? BUS[bc] : "unknown");
  s_last_can = i3_responding();
  s_last_bus = bc;
  pub(tp("rssi"), String(net_rssi()));
  pub(tp("ip"), net_ip());
  pub(tp("uptime"), String(millis() / 1000));
  s_last_awake = power_car_awake();
  s_last_charging = i3_charging();
  pub(tp("display"), net_display_active() ? "ON" : "OFF");
  s_last_disp = net_display_active();

  auto iso = [](time_t t) {
    struct tm tmv;
    gmtime_r(&t, &tmv);
    char b[32];
    strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%SZ", &tmv);
    return String(b);
  };
  uint32_t age = i3_last_response_age_ms();
  if (age != UINT32_MAX && net_time_valid()) pub(tp("zuletzt"), iso(time(nullptr) - age / 1000));

  // Ladeende = jetzt + Restladezeit ("None" = unbekannt fuer Home Assistant)
  long end_s = i3_charge_end_s();
  if (end_s >= 0 && net_time_valid()) {
    pub(tp("ladeende"), iso(time(nullptr) + end_s));
  } else {
    pub(tp("ladeende"), "None");
  }
}

static bool try_connect() {
  s_mqtt.setServer(cfg.mqtt_host, cfg.mqtt_port);
  s_mqtt.setBufferSize(1200);
  s_mqtt.setKeepAlive(30);
  s_mqtt.setCallback(on_message);
  String cid = mqtt_device_id();
  bool ok = s_mqtt.connect(cid.c_str(), cfg.mqtt_user[0] ? cfg.mqtt_user : nullptr,
                           cfg.mqtt_user[0] ? cfg.mqtt_pass : nullptr, status_topic().c_str(), 1, true, "offline");
  if (!ok) {
    s_state = MQ_ERROR;
    s_err = s_mqtt.state();
    // Nicht alle 15 s ins Protokoll (30 Zeilen): sonst ist beim Nachsehen alles andere schon weg
    if (s_err != s_err_logged || millis() - s_err_log_at >= 600000) {
      s_err_logged = s_err;
      s_err_log_at = millis();
      log_event(TXT("MQTT: Verbindung zu %s:%u fehlgeschlagen (%d)", "MQTT: connection to %s:%u failed (%d)"), cfg.mqtt_host,
                cfg.mqtt_port, s_err);
    }
    return false;
  }
  s_err_logged = 0;
  s_state = MQ_CONNECTED;
  log_event(TXT("MQTT: verbunden mit %s:%u", "MQTT: connected to %s:%u"), cfg.mqtt_host, cfg.mqtt_port);
  s_last_standby = power_standby();
  pub(status_topic(), s_last_standby ? "standby" : "online");
  if (power_last_sleep()[0]) pub(tp("letzter_tiefschlaf"), power_last_sleep());   // Grund steht sonst nur im Protokoll
  clear_gone();
  if (cfg.ha_discovery) {
    publish_discovery();
  } else if (!s_disc_cleared) {
    clear_discovery();
    s_disc_cleared = true;
  }
  publish_values(nullptr);
  publish_status();
  if (s_was_paired && !kcan_paired()) kcan_clear();   // waehrend der Trennung entkoppelt
  s_was_paired = kcan_paired();
  kcan_publish();
  kcan_subscribe();
  s_last_status = s_last_full = millis();
  return true;
}

void mqtt_begin() {}

void mqtt_loop() {
  uint32_t now = millis();
  i3_take_dirty(s_pending);   // auch ohne Verbindung sammeln

  if (!cfg.mqtt_en || !cfg.mqtt_host[0]) {
    s_state = cfg.mqtt_en ? MQ_NO_SERVER : MQ_OFF;
    if (s_mqtt.connected()) s_mqtt.disconnect();
    return;
  }
  if (!net_sta_connected()) {
    s_state = MQ_NO_WIFI;
    s_fail_since = 0;
    return;
  }
  if (!s_mqtt.connected()) {
    if (!s_fail_since) s_fail_since = now ? now : 1;
    if (now - s_fail_since >= STUCK_MS && (!s_kick_at || now - s_kick_at >= STUCK_AGAIN_MS)) {
      s_kick_at = now ? now : 1;
      s_fail_since = 0;
      net_reconnect(TXT("MQTT seit 3 min nicht erreichbar", "MQTT unreachable for 3 min"));
      return;
    }
    if (s_state == MQ_CONNECTED) {
      s_state = MQ_LOST;
      log_event(TXT("MQTT: Verbindung verloren", "MQTT: connection lost"));
    }
    if (s_last_try == 0 || now - s_last_try >= RECONNECT_MS) {
      s_last_try = now;
      if (try_connect()) s_pending.clear();
    }
    return;
  }

  s_fail_since = 0;
  s_mqtt.loop();
  kcan_mqtt_loop();
  if (power_standby() != s_last_standby) {
    s_last_standby = power_standby();
    pub(status_topic(), s_last_standby ? "standby" : "online");
  }

  if (s_pending.any() && now - s_last_flush >= DIRTY_FLUSH_MS) {
    s_last_flush = now;
    ValMask m = s_pending;
    s_pending.clear();
    publish_values(&m);
  }
  if (power_car_awake() != s_last_awake || i3_charging() != s_last_charging || i3_responding() != s_last_can ||
      net_display_active() != s_last_disp ||
      i3_bus_code() != s_last_bus || now - s_last_status >= (power_standby() ? 5 * STATUS_MS : STATUS_MS)) {
    s_last_status = now;
    publish_status();
  }
  if (now - s_last_full >= FULL_REFRESH_MS) {
    s_last_full = now;
    publish_values(nullptr);
  }
}

bool mqtt_connected() { return s_mqtt.connected(); }
const char *mqtt_state_text() {
  static char b[32];
  switch (s_state) {
    case MQ_CONNECTED: return TXT("verbunden", "connected");
    case MQ_NO_SERVER: return TXT("kein Server", "no server");
    case MQ_NO_WIFI:   return TXT("kein WLAN", "no Wi-Fi");
    case MQ_LOST:      return TXT("getrennt", "disconnected");
    case MQ_ERROR:
      snprintf(b, sizeof(b), TXT("Fehler (%d)", "error (%d)"), s_err);
      return b;
    default:           return TXT("aus", "off");
  }
}

int mqtt_state_code() { return s_state == MQ_CONNECTED ? 1 : s_state == MQ_OFF ? 0 : 2; }

void mqtt_prepare_sleep() {
  if (!s_mqtt.connected()) return;
  pub(tp("auto_wach"), "OFF");
  pub(tp("laden"), "OFF");
  pub(tp("can_aktiv"), "OFF");
  pub(tp("can_bus"), "off");
  pub(tp("bordnetz"), fmt(power_vbat(), 1));
  pub(tp("schlafgrund"), power_sleep_reason());
  if (kcan_paired()) pub(tp("kcan_modul"), "OFF");
  pub(status_topic(), "sleep");
  s_mqtt.loop();
  delay(200);
  s_mqtt.disconnect();   // sauber trennen: kein Last Will, Status bleibt "sleep"
}
