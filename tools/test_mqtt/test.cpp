// MQTT am PC pruefen: Aufbau des Baums, Ja/Nein als true/false, Befehle, einmaliges Aufraeumen.
#include "mqtt_link.cpp"
#include <algorithm>
#include <cstdarg>
uint32_t g_ms = 100000;
thread_local int g_dev = 0;
EspClass ESP; WiFiClass WiFi; Broker B; Config cfg;
static int g_done = 0, g_ok = 0, g_bad = 0;
static std::vector<int> g_cmds;
static bool g_paired = true;
static uint32_t g_changes = 1;
#define CHECK(c) do { if (c) g_ok++; else { g_bad++; printf("FEHLER Zeile %d: %s\n", __LINE__, #c); } } while (0)

void config_mqtt_old_done() { cfg.mqtt_old = false; g_done++; }
void log_event(const char *, ...) {}
String net_ip() { return "192.168.100.100"; }
int net_rssi() { return -60; }
bool net_sta_connected() { return true; }
bool net_time_valid() { return true; }
bool net_display_active() { return true; }
void net_reconnect(const char *) {}
float power_vbat() { return 12.6f; }
bool power_car_awake() { return true; }
bool power_standby() { return false; }
const char *power_sleep_reason() { return "Test"; }
const char *power_last_sleep() { return "Test"; }
bool i3_get(int id, float &v, uint32_t *) { v = I3_VALS[id].binary ? 1 : 12; return true; }
void i3_take_dirty(ValMask &) {}
bool i3_charging() { return false; }
bool i3_charging_dc() { return false; }
bool i3_soc_estimated() { return false; }
long i3_charge_end_s() { return -1; }
bool i3_responding() { return true; }
uint32_t i3_last_response_age_ms() { return 1000; }
int i3_bus_code() { return 1; }
void kcan_info(KcanInfo &k) {
  memset(&k, 0, sizeof(k));
  k.paired = k.online = k.st_valid = true;
  k.st.lock = KL_LOCKED;
  k.st.flags = KS_DOORS_VALID | KS_CLIM_VALID | KS_LIGHTS_VALID;
  k.st.doors = KD_FL;
  k.cmd = KC_LOCK;
}
bool kcan_paired() { return g_paired; }
uint32_t kcan_changes() { return g_changes; }
KcanErr kcan_command(uint8_t c, const char *) { g_cmds.push_back(c); return KE_OK; }
const char *kcan_cmd_name(uint8_t) { return "Verriegeln"; }
const char *kcan_result_text(uint8_t) { return "erledigt"; }
const char *kcan_err_text(KcanErr) { return "Fehler"; }

static std::vector<int> send(const char *t, const char *p, bool ret = false) {
  g_cmds.clear();
  s_mqtt.deliver(std::string(cfg.mqtt_prefix) + "/" + t, p, ret);
  B.kept[std::string(cfg.mqtt_prefix) + "/" + t] = p;
  mqtt_loop();
  return g_cmds;
}
typedef std::vector<int> L;

int main() {
  strcpy(cfg.mqtt_host, "h");
  strcpy(cfg.mqtt_prefix, "BMW_i3");
  cfg.mqtt_en = cfg.ha_discovery = cfg.rc_mqtt = true;
  cfg.mqtt_old = true;
  // Reste einer 1.12.x
  for (const char *t : { "BMW_i3/soc/state", "BMW_i3/status", "BMW_i3/entriegeln/set", "BMW_i3/tuer_vl/state", "BMW_i3/frontklappe/state",
                         "BMW_i3/can_bus/state", "BMW_i3/verriegelung/set", "BMW_i3/schlafgrund/state" }) B.kept[t] = "x";
  mqtt_loop();
  mqtt_loop();

  // Tabelle: eindeutig, vollstaendig, nichts ist zugleich Ordner und Wert
  std::set<std::string> keys, topics;
  for (const TopicDef &d : MQTT_TOPICS) {
    CHECK(keys.insert(d.key).second);
    CHECK(topics.insert(d.topic).second);
  }
  for (const auto &t : topics) for (const auto &u : topics) CHECK(u.rfind(t + "/", 0) != 0);
  for (int i = 0; i < V_COUNT; i++) CHECK(keys.count(I3_VALS[i].key));

  // Was wirklich im Broker steht
  int values = 0;
  for (const auto &kv : B.kept) {
    if (kv.first.rfind("homeassistant/", 0) == 0) continue;
    values++;
    if (!topics.count(kv.first.substr(7))) printf("  unerwartet: %s\n", kv.first.c_str());
    CHECK(topics.count(kv.first.substr(7)));
    CHECK(kv.second != "ON" && kv.second != "OFF" && kv.second != "LOCKED" && kv.second != "UNLOCKED");
  }
  CHECK(values == MQTT_TOPIC_COUNT - 1);   // nur "schlafgrund" kommt erst vor dem Schlafen
  for (int i = 0; i < V_COUNT; i++) if (I3_VALS[i].binary) CHECK(B.kept[tp(I3_VALS[i].key).s] == "true");
  CHECK(B.kept["BMW_i3/Verriegelt"] == "true");
  CHECK(B.kept["BMW_i3/Tueren/Vorne_Links_offen"] == "true");
  CHECK(B.kept["BMW_i3/Tueren/Vorne_Rechts_offen"] == "false");
  CHECK(B.kept["BMW_i3/Laedt"] == "false");
  CHECK(B.kept["BMW_i3/System/Adapter_Status"] == "online");
  CHECK(B.will == "BMW_i3/System/Adapter_Status");
  CHECK(B.subs.size() == 4);
  for (const auto &t : B.subs) { CHECK(t.rfind("BMW_i3/Ansteuern/", 0) == 0); CHECK(B.kept[t] == "false"); }

  // Befehle: in den ersten 5 s und retained nie
  CHECK(send("Ansteuern/Entriegeln", "true") == L{});
  g_ms += 6000;
  CHECK(send("Ansteuern/Entriegeln", "true", true) == L{});
  CHECK(send("Ansteuern/Entriegeln", "false") == L{});
  CHECK(send("Ansteuern/Verriegeln", "false") == L{});
  CHECK(send("Ansteuern/Entriegeln", "0") == L{});
  CHECK(send("Ansteuern/Entriegeln", "true") == L{ KC_UNLOCK });
  mqtt_loop();
  CHECK(B.kept["BMW_i3/Ansteuern/Entriegeln"] == "false");
  CHECK(send("Ansteuern/Verriegeln", "true") == L{ KC_LOCK });
  CHECK(send("Ansteuern/Klimatisieren", "PRESS") == L{ KC_CLIMATE });
  CHECK(send("Ansteuern/Lichthupe", "1") == L{ KC_FLASH });
  CHECK(send("Ansteuern/Verriegeln", "UNLOCK") == L{ KC_UNLOCK });      // Schloss in Home Assistant
  mqtt_loop();
  CHECK(B.kept["BMW_i3/Ansteuern/Verriegeln"] == "false");
  CHECK(send("Ansteuern/Lichthupe", "UNLOCK") == L{});
  CHECK(send("Ansteuern/Entriegeln", "UNLOCK") == L{});
  CHECK(send("Ansteuern/Verriegeln/set", "true") == L{ KC_LOCK });      // ioBroker, eigene Topics fuer set und get
  B.kept.erase("BMW_i3/Ansteuern/Verriegeln/set");
  CHECK(send("Verriegelt", "true") == L{});
  CHECK(send("entriegeln/set", "true") == L{});

  // Aufraeumen genau einmal
  CHECK(g_done == 1);
  B.up = false;
  B.sent.clear();
  g_ms += 20000;
  mqtt_loop();
  CHECK(B.up && !B.sent.empty());
  for (const auto &m : B.sent) CHECK(!m.second.empty());

  // Laengstes Praefix passt in den Puffer (Home-Assistant-Discovery)
  strcpy(cfg.mqtt_prefix, "abcdefghijklmnopqrstuvwxyz123456");
  B.up = false;
  g_ms += 20000;
  mqtt_loop();
  CHECK(!B.too_big);

  // Schlafen gehen
  mqtt_prepare_sleep();
  CHECK(B.kept[tp("status").s] == "sleep" && B.kept[tp("schlafgrund").s] == "Test");
  printf("%d Pruefungen ok, %d Fehler, %d Topics, groesstes Paket %zu Byte\n", g_ok, g_bad, MQTT_TOPIC_COUNT, B.max_packet);
  return g_bad ? 1 : 0;
}
