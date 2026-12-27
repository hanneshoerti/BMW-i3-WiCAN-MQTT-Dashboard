/*
 * kcan_bus.cpp - siehe kcan_bus.h
 */
#include "kcan_bus.h"
#include "hw_usb.h"
#include "modul_log.h"
#include "kcan_cap.h"
#include "driver/twai.h"

Car car;

static BusMode s_mode = BUS_OFF;
static uint32_t s_frames = 0, s_err_total = 0;
static uint32_t s_err_seen = 0;         // Zaehlerstand des Treibers
static uint32_t s_last_frame = 0;
static uint32_t s_err_win_t = 0, s_err_win = 0;
static bool s_bad = false, s_tx_done = false, s_changed = false;

void bus_begin() {
  pinMode(PIN_CAN_STBY, OUTPUT);
  digitalWrite(PIN_CAN_STBY, HIGH);
  pinMode(PIN_CAN_RX, INPUT);
}

void bus_transceiver_off() { digitalWrite(PIN_CAN_STBY, HIGH); }

BusMode bus_mode() { return s_mode; }

void bus_set(BusMode m) {
  if (m == s_mode) return;
  if (s_mode != BUS_OFF) {
    twai_stop();
    twai_driver_uninstall();
  }
  s_mode = BUS_OFF;
  s_err_seen = 0;
  s_err_win = 0;
  s_err_win_t = millis();
  s_bad = false;
  if (m == BUS_OFF) {
    bus_transceiver_off();
    return;
  }
  digitalWrite(PIN_CAN_STBY, LOW);
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)PIN_CAN_TX, (gpio_num_t)PIN_CAN_RX,
                                                        m == BUS_NORMAL ? TWAI_MODE_NORMAL : TWAI_MODE_LISTEN_ONLY);
  g.rx_queue_len = 256;
  g.tx_queue_len = m == BUS_NORMAL ? 2 : 0;
  g.alerts_enabled = TWAI_ALERT_TX_SUCCESS;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) != ESP_OK) {
    mlog("CAN: Treiber laesst sich nicht installieren");
    bus_transceiver_off();
    return;
  }
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    bus_transceiver_off();
    mlog("CAN: Start fehlgeschlagen");
    return;
  }
  s_mode = m;
}

void bus_loop() {
  if (s_mode == BUS_OFF) return;
  uint32_t now = millis();
  twai_message_t m;
  while (twai_receive(&m, 0) == ESP_OK) {
    s_frames++;
    s_last_frame = now ? now : 1;
    if (m.extd || m.rtr) continue;
    CarFrame f;
    f.id = m.identifier;
    f.dlc = m.data_length_code > 8 ? 8 : m.data_length_code;
    memcpy(f.data, m.data, 8);
    if (car_on_frame(car, f, now)) s_changed = true;
    cap_frame(f, now);
  }
  uint32_t al = 0;
  if (twai_read_alerts(&al, 0) == ESP_OK && (al & TWAI_ALERT_TX_SUCCESS)) s_tx_done = true;

  // Busfehler je Sekunde: viele Fehler ohne einen lesbaren Frame = falsch angeschlossen
  twai_status_info_t st;
  if (twai_get_status_info(&st) == ESP_OK) {
    uint32_t d = st.bus_error_count - s_err_seen;
    s_err_seen = st.bus_error_count;
    s_err_total += d;
    if (s_mode == BUS_LISTEN) {
      s_err_win += d;
      if (s_err_win >= 10 && !bus_recent(1000)) s_bad = true;
      if (now - s_err_win_t >= 1000) {
        if (s_err_win < 10 || bus_recent(1000)) s_bad = false;
        s_err_win = 0;
        s_err_win_t = now;
      }
    }
  }
}

bool bus_send(const CarFrame &f) {
  bus_set(BUS_NORMAL);
  if (s_mode != BUS_NORMAL) return false;
  uint32_t al;
  twai_read_alerts(&al, 0);
  s_tx_done = false;
  twai_message_t m = {};
  m.identifier = f.id;
  m.data_length_code = f.dlc;
  memcpy(m.data, f.data, f.dlc);
  esp_err_t e = twai_transmit(&m, pdMS_TO_TICKS(10));
  mlog("CAN: sende %03lX [%u]%s", (unsigned long)f.id, f.dlc, e == ESP_OK ? "" : " - fehlgeschlagen");
  return e == ESP_OK;
}

bool bus_recent(uint32_t ms) { return s_last_frame && millis() - s_last_frame < ms; }
bool bus_awake() { return bus_recent(1500); }
uint32_t bus_quiet_ms() { return s_last_frame ? millis() - s_last_frame : millis(); }

ExecBus bus_info() {
  ExecBus b;
  b.awake = bus_awake();
  b.bad = s_bad;
  b.tx_done = s_tx_done;
  return b;
}

bool bus_changed() {
  bool c = s_changed;
  s_changed = false;
  return c;
}

uint32_t bus_frames() { return s_frames; }
uint32_t bus_errors() { return s_err_total; }

bool bus_probe() {
  if (s_mode != BUS_OFF) return true;
  digitalWrite(PIN_CAN_STBY, LOW);
  delay(2);                              // Transceiver einschwingen lassen
  int edges = 0;
  int last = digitalRead(PIN_CAN_RX);
  uint32_t t0 = micros();
  while (micros() - t0 < 10000 && edges < 20) {     // wacher K-CAN sendet laufend, 10 ms reichen
    int v = digitalRead(PIN_CAN_RX);
    if (v != last) { edges++; last = v; }
  }
  bus_transceiver_off();
  return edges >= 20;
}
