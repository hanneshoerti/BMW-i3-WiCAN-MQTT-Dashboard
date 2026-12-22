#include "config.h"
#include <Preferences.h>

Config cfg;

static void set_defaults() {
  memset(&cfg, 0, sizeof(cfg));
  strlcpy(cfg.hostname, "bmw-i3", sizeof(cfg.hostname));
  strlcpy(cfg.ap_ssid, "BMW-i3", sizeof(cfg.ap_ssid));
  strlcpy(cfg.ap_pass, AP_PASS_DEFAULT, sizeof(cfg.ap_pass));
  cfg.mqtt_en = true;
  cfg.mqtt_port = 1883;
  strlcpy(cfg.mqtt_prefix, "bmw_i3", sizeof(cfg.mqtt_prefix));
  cfg.ha_discovery = true;
  cfg.lang = 0;
  cfg.poll_fast_s = 10;
  cfg.poll_slow_s = 300;
  cfg.sleep_en = true;
  cfg.awake_v = 13.2f;
  cfg.sleep_delay_min = 3;
  cfg.batt_ah = 0;
  cfg.chg_keep = false;
  cfg.rc_mqtt = true;
  cfg.rc_standby = true;
  cfg.rc_min_v = 12.2f;
  cfg.rc_react_s = 2;
}

static void get_str(Preferences &p, const char *key, char *dst, size_t len) {
  if (p.isKey(key)) p.getString(key, dst, len);
}

void config_load() {
  set_defaults();
  Preferences p;
  if (!p.begin("i3cfg", true)) return;   // noch nie gespeichert -> Standardwerte
  get_str(p, "host", cfg.hostname, sizeof(cfg.hostname));
  get_str(p, "ssid", cfg.wifi_ssid, sizeof(cfg.wifi_ssid));
  get_str(p, "pass", cfg.wifi_pass, sizeof(cfg.wifi_pass));
  get_str(p, "ssid2", cfg.wifi2_ssid, sizeof(cfg.wifi2_ssid));
  get_str(p, "pass2", cfg.wifi2_pass, sizeof(cfg.wifi2_pass));
  get_str(p, "apssid", cfg.ap_ssid, sizeof(cfg.ap_ssid));
  get_str(p, "appass", cfg.ap_pass, sizeof(cfg.ap_pass));
  cfg.mqtt_en = p.getBool("mqen", cfg.mqtt_en);
  get_str(p, "mqhost", cfg.mqtt_host, sizeof(cfg.mqtt_host));
  cfg.mqtt_port = p.getUShort("mqport", cfg.mqtt_port);
  get_str(p, "mquser", cfg.mqtt_user, sizeof(cfg.mqtt_user));
  get_str(p, "mqpass", cfg.mqtt_pass, sizeof(cfg.mqtt_pass));
  get_str(p, "mqpre", cfg.mqtt_prefix, sizeof(cfg.mqtt_prefix));
  cfg.mqtt_old = cfg.mqtt_host[0] && p.getUChar("mqstruct", 1) < 2;
  cfg.ha_discovery = p.getBool("hadisc", cfg.ha_discovery);
  cfg.lang = p.getUChar("lang", cfg.lang);
  cfg.poll_fast_s = p.getUShort("pfast", cfg.poll_fast_s);
  cfg.poll_slow_s = p.getUShort("pslow", cfg.poll_slow_s);
  cfg.sleep_en = p.getBool("sleep", cfg.sleep_en);
  cfg.awake_v = p.getFloat("awakev", cfg.awake_v);
  cfg.sleep_delay_min = p.getUShort("sleepmin", cfg.sleep_delay_min);
  cfg.batt_ah = p.getUChar("battah", cfg.batt_ah);
  cfg.chg_keep = p.getBool("chgkeep", cfg.chg_keep);
  cfg.rc_mqtt = p.getBool("rcmqtt", cfg.rc_mqtt);
  cfg.rc_standby = p.getBool("rcstby", cfg.rc_standby);
  cfg.rc_min_v = p.getFloat("rcminv", cfg.rc_min_v);
  cfg.rc_react_s = p.getUChar("rcreact", cfg.rc_react_s);
  if (cfg.batt_ah != 60 && cfg.batt_ah != 94 && cfg.batt_ah != 120) cfg.batt_ah = 0;
  get_str(p, "apipin", cfg.api_pin, sizeof(cfg.api_pin));
  get_str(p, "webpass", cfg.web_pass, sizeof(cfg.web_pass));
  p.end();

  // Plausibilitaet
  if (cfg.poll_fast_s < 2) cfg.poll_fast_s = 2;
  if (cfg.poll_slow_s < 30) cfg.poll_slow_s = 30;
  if (cfg.awake_v < 0.0f || cfg.awake_v > 15.0f) cfg.awake_v = 13.2f;
  if (!(cfg.rc_min_v >= 11.5f && cfg.rc_min_v <= 13.0f)) cfg.rc_min_v = 12.2f;
  if (cfg.rc_react_s != 5 && cfg.rc_react_s != 10) cfg.rc_react_s = 2;
  if (cfg.sleep_delay_min < 1) cfg.sleep_delay_min = 1;
  if (strlen(cfg.ap_pass) > 0 && strlen(cfg.ap_pass) < 8) strlcpy(cfg.ap_pass, AP_PASS_DEFAULT, sizeof(cfg.ap_pass));
  if (!cfg.ap_ssid[0]) strlcpy(cfg.ap_ssid, "BMW-i3", sizeof(cfg.ap_ssid));
  if (!cfg.mqtt_prefix[0]) strlcpy(cfg.mqtt_prefix, "bmw_i3", sizeof(cfg.mqtt_prefix));
  if (!cfg.hostname[0]) strlcpy(cfg.hostname, "bmw-i3", sizeof(cfg.hostname));
}

void config_save() {
  Preferences p;
  p.begin("i3cfg", false);
  p.putString("host", cfg.hostname);
  p.putString("ssid", cfg.wifi_ssid);
  p.putString("pass", cfg.wifi_pass);
  p.putString("ssid2", cfg.wifi2_ssid);
  p.putString("pass2", cfg.wifi2_pass);
  p.putString("apssid", cfg.ap_ssid);
  p.putString("appass", cfg.ap_pass);
  p.putBool("mqen", cfg.mqtt_en);
  p.putString("mqhost", cfg.mqtt_host);
  p.putUShort("mqport", cfg.mqtt_port);
  p.putString("mquser", cfg.mqtt_user);
  p.putString("mqpass", cfg.mqtt_pass);
  p.putString("mqpre", cfg.mqtt_prefix);
  p.putUChar("mqstruct", cfg.mqtt_old ? 1 : 2);
  p.putBool("hadisc", cfg.ha_discovery);
  p.putUChar("lang", cfg.lang);
  p.putUShort("pfast", cfg.poll_fast_s);
  p.putUShort("pslow", cfg.poll_slow_s);
  p.putBool("sleep", cfg.sleep_en);
  p.putFloat("awakev", cfg.awake_v);
  p.putUShort("sleepmin", cfg.sleep_delay_min);
  p.putUChar("battah", cfg.batt_ah);
  p.putBool("chgkeep", cfg.chg_keep);
  p.putBool("rcmqtt", cfg.rc_mqtt);
  p.putBool("rcstby", cfg.rc_standby);
  p.putFloat("rcminv", cfg.rc_min_v);
  p.putUChar("rcreact", cfg.rc_react_s);
  p.putString("apipin", cfg.api_pin);
  p.putString("webpass", cfg.web_pass);
  p.end();
}

void config_mqtt_old_done() {
  cfg.mqtt_old = false;
  Preferences p;
  p.begin("i3cfg", false);
  p.putUChar("mqstruct", 2);
  p.end();
}

void config_factory_reset() {
  Preferences p;
  p.begin("i3cfg", false);
  p.clear();
  p.end();
  set_defaults();
}

bool config_has_wifi() {
  return cfg.wifi_ssid[0] != 0 || cfg.wifi2_ssid[0] != 0;
}
