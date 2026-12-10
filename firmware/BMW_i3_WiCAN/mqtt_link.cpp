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
static uint32_t s_last_status = 0;
static uint32_t s_last_full = 0;
static uint32_t s_last_flush = 0;
static ValMask s_pending;          // geaenderte Werte, noch nicht gesendet
static bool s_disc_cleared = false;
static bool s_last_awake = false, s_last_charging = false, s_last_can = false;
static int s_last_bus = -1;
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
             "\",\"val_tpl\":\"{{ 'ON' if value == 'online' else 'OFF' }}\",\"dev_cla\":\"connectivity\","
             "\"ent_cat\":\"diagnostic\"," + device_json() + "}";
  s_mqtt.publish(disc_topic("binary_sensor", "online").c_str(), p.c_str(), true);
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
  String cid = mqtt_device_id();
  bool ok = s_mqtt.connect(cid.c_str(), cfg.mqtt_user[0] ? cfg.mqtt_user : nullptr,
                           cfg.mqtt_user[0] ? cfg.mqtt_pass : nullptr, status_topic().c_str(), 1, true, "offline");
  if (!ok) {
    s_state = MQ_ERROR;
    s_err = s_mqtt.state();
    log_event(TXT("MQTT: Verbindung zu %s:%u fehlgeschlagen (%d)", "MQTT: connection to %s:%u failed (%d)"), cfg.mqtt_host,
              cfg.mqtt_port, s_err);
    return false;
  }
  s_state = MQ_CONNECTED;
  log_event(TXT("MQTT: verbunden mit %s:%u", "MQTT: connected to %s:%u"), cfg.mqtt_host, cfg.mqtt_port);
  pub(status_topic(), "online");
  clear_gone();
  if (cfg.ha_discovery) {
    publish_discovery();
  } else if (!s_disc_cleared) {
    clear_discovery();
    s_disc_cleared = true;
  }
  publish_values(nullptr);
  publish_status();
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
    return;
  }
  if (!s_mqtt.connected()) {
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

  s_mqtt.loop();

  if (s_pending.any() && now - s_last_flush >= DIRTY_FLUSH_MS) {
    s_last_flush = now;
    ValMask m = s_pending;
    s_pending.clear();
    publish_values(&m);
  }
  if (power_car_awake() != s_last_awake || i3_charging() != s_last_charging || i3_responding() != s_last_can ||
      i3_bus_code() != s_last_bus || now - s_last_status >= STATUS_MS) {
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
  pub(status_topic(), "sleep");
  s_mqtt.loop();
  delay(200);
  s_mqtt.disconnect();   // sauber trennen: kein Last Will, Status bleibt "sleep"
}
