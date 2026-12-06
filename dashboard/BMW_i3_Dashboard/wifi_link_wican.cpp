/*
 * wifi_link_wican.cpp - siehe wifi_link_wican.h
 */
#include "wifi_link_wican.h"
#include "dashboard_config.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <HWCDC.h>

extern HWCDC USBSerial;

#define RECONNECT_INTERVAL_MS 20000   // laufende Anmeldung nicht abbrechen (WPA2 + DHCP am WiCAN dauern teils > 5 s)
#define WIFI_TASK_STACK 8192

static wican_state_cb_t s_on_state = nullptr;
static wican_data_cb_t s_on_data = nullptr;
static char s_ssid[33] = "";
static char s_pass[65] = "";
static bool s_was_connected = false;
static uint32_t s_last_reconnect_ms = 0;

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static i3_data_t s_shared;
static volatile bool s_has_new = false;
static volatile uint32_t s_last_ok_ms = 0;
static volatile bool s_ever = false;
static volatile bool s_pin_rejected = false;
static char s_pin[12] = "";
static TaskHandle_t s_task = nullptr;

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
  String url = String(WICAN_API_URL);
  if (pin[0]) url += String("?pin=") + pin;

  if (!http.begin(url.c_str())) return;
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    s_pin_rejected = (code == 401);
    if (code == 401) USBSerial.println("[WLAN] /api/data -> 401: API-PIN fehlt oder falsch");
    http.end();
    return;
  }
  s_pin_rejected = false;
  String payload = http.getString();
  http.end();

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
  d.out_t = val(v["aussentemp"]);
  d.ac_volt = val(v["ac_spannung"]);
  d.ac_curr = val(v["ac_strom"]);
  d.ac_power = val(v["ac_leistung"]);
  d.chg_remain = val(v["restladezeit"]);
  d.vbat = doc["vbat"] | 0.0f;
  d.awake = (doc["awake"] | 0) != 0;
  d.responding = (doc["resp"] | 0) != 0;
  d.charging = (doc["chg"] | 0) != 0;
  d.sta = (doc["sta"] | 0) != 0;
  d.mqtt = (doc["mqtt"] | 0) != 0;
  strlcpy(d.fw, doc["fw"] | "", sizeof(d.fw));
  d.lang = doc["lang"] | -1;   // -1 = aeltere WiCAN-Firmware ohne Sprachfeld

  portENTER_CRITICAL(&s_mux);
  s_shared = d;
  s_has_new = true;
  portEXIT_CRITICAL(&s_mux);
  s_last_ok_ms = millis();
  s_ever = true;
}

static void wifi_task(void *arg) {
  (void)arg;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) poll_once();
    vTaskDelay(pdMS_TO_TICKS(WICAN_POLL_MS));
  }
}

void wican_start(const char *ssid, const char *pass) {
  strlcpy(s_ssid, ssid, sizeof(s_ssid));
  strlcpy(s_pass, pass, sizeof(s_pass));
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);            // keine Funk-Pausen: stabilere Verbindung zum Hotspot
  WiFi.setAutoReconnect(true);
  USBSerial.printf("[WLAN] Verbinde mit \"%s\"...\n", s_ssid);
  WiFi.begin(s_ssid, s_pass);
  s_last_reconnect_ms = millis();
  if (!s_task) xTaskCreatePinnedToCore(wifi_task, "wican_wifi", WIFI_TASK_STACK, nullptr, 1, &s_task, 0);
}

void wican_reconnect() {
  WiFi.disconnect();
  WiFi.begin(s_ssid, s_pass);
  s_last_reconnect_ms = millis();
}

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
    USBSerial.printf("[WLAN] nicht verbunden, Status %d (1 = Hotspot nicht gefunden, 4 = abgelehnt, 6 = getrennt)\n",
                     (int)WiFi.status());
  }
  // Nur neu anstossen, wenn der letzte Versuch wirklich vorbei ist (nicht mitten in der Anmeldung)
  if (!connected && millis() - s_last_reconnect_ms >= RECONNECT_INTERVAL_MS) {
    wl_status_t st = WiFi.status();
    if (st == WL_DISCONNECTED || st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL || st == WL_CONNECTION_LOST ||
        st == WL_IDLE_STATUS) {
      s_last_reconnect_ms = millis();
      USBSerial.printf("[WLAN] Neuer Versuch (Status %d)\n", (int)st);
      WiFi.disconnect();
      WiFi.begin(s_ssid, s_pass);
    }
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
