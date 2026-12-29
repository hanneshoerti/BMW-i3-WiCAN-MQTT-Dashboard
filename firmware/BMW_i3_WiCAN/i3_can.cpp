/*
 * i3_can.cpp - siehe i3_can.h
 */
#include "i3_can.h"
#include "hw_wican.h"
#include "config.h"
#include "i18n.h"
#include "power.h"
#include "driver/twai.h"
#include <Preferences.h>
#include <stdarg.h>
#include <time.h>

#define REQ_TIMEOUT_MS       1000   // bis zur ersten Antwort bzw. zwischen den Frames
#define REQ_PENDING_MS       3000   // nach "7F 22 78" (Steuergeraet braucht laenger)
#define REQ_GAP_MS           15     // Pause zwischen zwei Anfragen
#define LIVE_INTERVAL_MS     250    // Spannung/Strom (= Leistungsbalken) bei verbundenem Display
#define DISPLAY_FAST_MS      10000  // uebrige Batteriewerte bei verbundenem Display
#define DISPLAY_SLOW_MS      60000  // Reichweite usw. bei verbundenem Display
#define WEB_LIVE_MS          500    // Live-Modus der Weboberflaeche: Spannung/Strom
#define WEB_FAST_MS          2000   // ... Batteriewerte
#define WEB_CHG_MS           5000   // ... Laden
#define WEB_SLOW_MS          10000  // ... Reichweite, Geschwindigkeit, Reifen, Motortemperatur usw.
#define RAW_INTERVAL_MS      600000 // Rohdaten (noch nicht entschluesselt)
#define PROBE_INTERVAL_MS    60000  // Batteriesteuergeraet still (Auto aber wach): jede Minute nachsehen
#define PROBE_ON_TRAFFIC_MS  5000   // CAN-Verkehr erkannt: sofort nachsehen, hoechstens alle 5 s
#define CHARGE_SESSION_MS    (12UL * 3600UL * 1000UL)   // so lange gilt ein Ladevorgang ohne Antwort hoechstens als laufend
#define CHARGE_END_MAX_AGE   (45UL * 60UL * 1000UL)     // Restladezeit so lange als Grundlage fuer das Ladeende nutzen
#define MAX_PRIMARY_FAILS    3
#define RETRY_FAILED_MS      60000  // fehlgeschlagene Anfrage frueher wiederholen
#define HOLD_AFTER_FAILS     3      // Steuergeraet (ausser SME) antwortet so oft in Folge nicht ...
#define HOLD_MS              300000 // ... dann so lange auslassen (blockiert sonst jede Runde 1 s)
#define STORE_INTERVAL_MS    900000 // letzte Werte alle 15 min im Flash sichern (nur bei Aenderung)
#define CHARGE_MIN_A         0.5f   // ab diesem Ladestrom ...
#define CHARGE_HOLD_MS       60000  // ... und so lange am Stueck gilt "laedt"

// ---------------------------------------------------------------------
// Gemeinsame Daten (Task <-> Rest), geschuetzt durch s_mux
// ---------------------------------------------------------------------
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

static float s_val[V_COUNT];
static uint32_t s_ts[V_COUNT];       // millis() der letzten Aktualisierung, 0 = nie, 1 = aus dem Flash (alt)

// Diese Werte werden gesichert und nach einem Neustart als "letzte bekannte" angezeigt.
// Nicht dabei: Strom, Leistung und alles zum Laden (waere nach dem Neustart irrefuehrend).
static bool persist(int id) {
  switch (id) {
    case V_CURR: case V_POWER: case V_AC_VOLT: case V_AC_CURR: case V_AC_POWER: case V_CHG_REMAIN: case V_AC_PHASES:
    case V_CHG_KIND: case V_CHG_STATE:
    case V_AC_VOLT2: case V_AC_VOLT3: case V_AC_CURR2: case V_AC_CURR3: case V_CHG_HV_VOLT: case V_CHG_HV_CURR:
    case V_GRID_HZ: case V_CHG_DERATE: case V_PILOT_ON: case V_PILOT_A:
    case V_AUX_KW: case V_SPEED: case V_PARKBRAKE: case V_ACC_STAT: case V_ACC_PWM: case V_HVAC_OFF:
    case V_CHG_CONN: case V_READY: case V_CABLE_A: case V_PLUG_ST: case V_EM_T1: case V_EM_T2:
      return false;
    default:
      return true;
  }
}
static bool s_store_dirty = false;
static uint32_t s_last_store = 0;
static ValMask s_dirty;

struct ReqState {
  uint32_t last_try;
  uint32_t last_ok;
  uint32_t ok, fail;
  uint8_t streak;       // Fehlversuche in Folge
  uint32_t hold_until;  // Steuergeraet antwortet nicht: bis dahin auslassen (0 = nicht)
  char raw[120];
  char err[24];
};
static ReqState s_req[I3_MAX_REQS];

static volatile bool s_allowed = false;
// "Jetzt abfragen" aus der Weboberflaeche: einmal alles lesen, auch wenn das Auto schlaeft
static volatile bool s_refresh_req = false;
static volatile uint32_t s_force_until = 0;
#define FORCE_WINDOW_MS 45000
static volatile bool s_live_wake = false;   // Live-Modus beim schlafenden Auto: trotzdem abfragen (weckt es)
static bool can_go() { return s_allowed || s_live_wake || (s_force_until && (int32_t)(s_force_until - millis()) > 0); }
static volatile bool s_display = false;
static volatile bool s_web_live = false;
static volatile bool s_driver_on = false;
static volatile bool s_charging = false;
static volatile bool s_dc = false;          // laedt mit Gleichstrom (nur zusammen mit s_charging)
// Laufender Ladevorgang: das Auto antwortet beim Laden nur alle ~30 min fuer 2-3 min.
// Dazwischen bleibt "laedt" gesetzt, solange das Bordnetz hoch ist (DC/DC-Wandler laeuft).
static volatile bool s_chg_session = false;
static uint32_t s_chg_session_ms = 0;
static volatile uint32_t s_last_resp = 0;
static volatile uint8_t s_bus = 0;   // 0 aus, 1 ok, 2 Fehler, 3 Bus-Off
static int s_primary_fails = 0;
static uint32_t s_charge_since = 0;

// ---------------------------------------------------------------------
// Ereignisprotokoll
// ---------------------------------------------------------------------
// Jeder Eintrag merkt sich die Laufzeit (ms). Angezeigt wird die Uhrzeit, sobald der Adapter sie kennt
// (vom Auto oder NTP), auch fuer Eintraege von davor: Uhrzeit jetzt minus vergangene Zeit.
// Ohne Uhrzeit wie bisher die Laufzeit (h:mm:ss seit dem Start, mit "+" davor).
#define LOG_LINES 30
struct LogEntry { uint32_t ms; char msg[80]; };
static LogEntry s_log[LOG_LINES];
static int s_log_head = 0, s_log_n = 0;
static portMUX_TYPE s_log_mux = portMUX_INITIALIZER_UNLOCKED;

void log_event(const char *fmt, ...) {
  LogEntry e;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(e.msg, sizeof(e.msg), fmt, ap);
  va_end(ap);
  e.ms = millis();
  portENTER_CRITICAL(&s_log_mux);
  s_log[s_log_head] = e;
  s_log_head = (s_log_head + 1) % LOG_LINES;
  if (s_log_n < LOG_LINES) s_log_n++;
  portEXIT_CRITICAL(&s_log_mux);
  uint32_t s = e.ms / 1000;
  Serial.printf("%02lu:%02lu:%02lu  %s\n", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60), e.msg);
}

int log_count() { return s_log_n; }

String log_line(int i) {
  if (i < 0 || i >= s_log_n) return String();
  LogEntry e;
  portENTER_CRITICAL(&s_log_mux);
  e = s_log[(s_log_head - 1 - i + LOG_LINES) % LOG_LINES];
  portEXIT_CRITICAL(&s_log_mux);
  char ts[24];
  time_t now = time(nullptr);
  if (now > 1700000000) {
    time_t t = now - (time_t)((millis() - e.ms) / 1000);
    struct tm lt, ln;
    localtime_r(&t, &lt);
    localtime_r(&now, &ln);
    if (lt.tm_yday == ln.tm_yday && lt.tm_year == ln.tm_year) strftime(ts, sizeof(ts), "%H:%M:%S", &lt);
    else strftime(ts, sizeof(ts), "%d.%m. %H:%M:%S", &lt);      // aelter als heute: mit Datum
  } else {
    uint32_t s = e.ms / 1000;
    snprintf(ts, sizeof(ts), "+%lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  }
  return String(ts) + "  " + e.msg;
}

// ---------------------------------------------------------------------
// TWAI-Treiber
// ---------------------------------------------------------------------
static bool driver_start() {
  if (s_driver_on) return true;
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)PIN_CAN_TX, (gpio_num_t)PIN_CAN_RX, TWAI_MODE_NORMAL);
  g.rx_queue_len = 32;
  g.tx_queue_len = 4;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  // Alles empfangen: Antworten (0x6xx) werden in run_request herausgesucht, alle anderen
  // Botschaften (z. B. 0x130) zeigen nur, dass das Auto gerade aufgewacht ist.
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) != ESP_OK) {
    log_event(TXT("CAN: Treiber-Installation fehlgeschlagen", "CAN: driver install failed"));
    return false;
  }
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    log_event(TXT("CAN: Start fehlgeschlagen", "CAN: start failed"));
    return false;
  }
  digitalWrite(PIN_CAN_STBY, LOW);  // Transceiver aktiv
  s_driver_on = true;
  s_bus = 1;
  log_event(TXT("CAN: gestartet (500 kbit/s)", "CAN: started (500 kbit/s)"));
  return true;
}

static void driver_stop() {
  if (!s_driver_on) return;
  digitalWrite(PIN_CAN_STBY, HIGH);
  twai_stop();
  twai_driver_uninstall();
  s_driver_on = false;
  s_bus = 0;
  log_event(TXT("CAN: gestoppt", "CAN: stopped"));
}

static void bus_health() {
  if (!s_driver_on) return;
  twai_status_info_t st;
  if (twai_get_status_info(&st) != ESP_OK) return;
  if (st.state == TWAI_STATE_BUS_OFF) {
    if (s_bus != 3) log_event(TXT("CAN: Bus-Off, starte Wiederherstellung", "CAN: bus-off, recovering"));
    s_bus = 3;
    twai_initiate_recovery();
  } else if (st.state == TWAI_STATE_STOPPED) {
    twai_start();   // nach erfolgreicher Wiederherstellung
    s_bus = 1;
  } else {
    s_bus = (st.tx_error_counter > 127 || st.rx_error_counter > 127) ? 2 : 1;
  }
}

static bool send_frame(const uint8_t *d8) {
  twai_message_t m = {};
  m.identifier = I3_TESTER_ID;
  m.data_length_code = 8;
  memcpy(m.data, d8, 8);
  return twai_transmit(&m, pdMS_TO_TICKS(50)) == ESP_OK;
}

// ---------------------------------------------------------------------
// Eine Anfrage ausfuehren (blockierend, nur im CAN-Task)
// ---------------------------------------------------------------------
static int run_request(const ReqDef &r, uint8_t *out, char *err, size_t err_len) {
  twai_clear_receive_queue();
  uint8_t req[8] = { r.ecu, 0x03, 0x22, (uint8_t)(r.did >> 8), (uint8_t)(r.did & 0xFF), 0, 0, 0 };
  if (!send_frame(req)) {
    strlcpy(err, TXT("Senden fehlgeschlagen", "send failed"), err_len);
    return -1;
  }

  static IsoTpRx rx;
  isotp_reset(rx);
  uint32_t deadline = millis() + REQ_TIMEOUT_MS;
  const uint32_t rx_id = 0x600u + r.ecu;

  while ((int32_t)(deadline - millis()) > 0) {
    twai_message_t m;
    if (twai_receive(&m, pdMS_TO_TICKS(10)) != ESP_OK) {
      continue;
    }
    if (m.extd || m.rtr || m.identifier != rx_id) continue;
    switch (isotp_feed(rx, m.data, m.data_length_code)) {
      case ISOTP_FC_NEEDED: {
        uint8_t fc[8] = { r.ecu, 0x30, 0x00, 0x00, 0, 0, 0, 0 };
        send_frame(fc);
        deadline = millis() + REQ_TIMEOUT_MS;
        break;
      }
      case ISOTP_PENDING:
        deadline = millis() + REQ_PENDING_MS;
        break;
      case ISOTP_DONE:
        memcpy(out, rx.buf, rx.len);
        return rx.len;
      case ISOTP_ERROR:
        strlcpy(err, TXT("Sequenzfehler", "sequence error"), err_len);
        return -1;
      default:
        break;
    }
  }
  strlcpy(err, rx.multi ? TXT("Antwort unvollständig", "incomplete response") : TXT("keine Antwort", "no response"), err_len);
  return rx.multi ? -1 : -2;   // -2: Steuergeraet hat gar nicht geantwortet
}

// ---------------------------------------------------------------------
// Werte speichern
// ---------------------------------------------------------------------
static void sink(int id, float v, void *ctx) {
  (void)ctx;
  if (id < 0 || id >= V_COUNT || isnan(v)) return;
  portENTER_CRITICAL(&s_mux);
  s_val[id] = v;
  uint32_t t = millis();
  s_ts[id] = t > 1 ? t : 2;   // 0 = nie, 1 = aus dem Flash
  s_dirty.set(id);
  if (persist(id)) s_store_dirty = true;
  portEXIT_CRITICAL(&s_mux);
}

static void hex_into(char *dst, size_t len, const uint8_t *p, int n) {
  size_t pos = 0;
  dst[0] = 0;
  for (int i = 0; i < n && pos + 4 < len; i++) {
    pos += snprintf(dst + pos, len - pos, i ? " %02X" : "%02X", p[i]);
  }
  if (n * 3 > (int)len - 1 && pos + 4 < len) strlcat(dst, " …", len);
}

static uint32_t interval_for(const ReqDef &r);
static bool live_due() {
  uint32_t now = millis();
  for (int i = 0; i < I3_REQ_COUNT; i++)
    if (I3_REQS[i].kind == K_LIVE && (!s_req[i].last_try || now - s_req[i].last_try >= interval_for(I3_REQS[i]))) return true;
  return false;
}

static uint32_t interval_for(const ReqDef &r) {
  bool disp = s_display;
  uint32_t fast = (uint32_t)cfg.poll_fast_s * 1000;
  uint32_t slow = (uint32_t)cfg.poll_slow_s * 1000;
  if (s_web_live) {   // Weboberflaeche im Live-Modus (Knopf, laeuft von selbst ab)
    switch (r.kind) {
      case K_LIVE: return disp ? LIVE_INTERVAL_MS : WEB_LIVE_MS;
      case K_FAST: return min(fast, (uint32_t)WEB_FAST_MS);
      case K_SLOW: return min(slow, (uint32_t)WEB_SLOW_MS);
      case K_CHG:  return min(fast, (uint32_t)WEB_CHG_MS);
      default:     return RAW_INTERVAL_MS;
    }
  }
  switch (r.kind) {
    case K_LIVE: return disp ? LIVE_INTERVAL_MS : fast;
    case K_FAST: return disp ? min(fast, (uint32_t)DISPLAY_FAST_MS) : fast;
    case K_SLOW: return disp ? min(slow, (uint32_t)DISPLAY_SLOW_MS) : slow;
    case K_CHG:  return disp ? min(fast, (uint32_t)DISPLAY_FAST_MS) : fast;
    default:     return RAW_INTERVAL_MS;
  }
}

static bool fresh(int id, uint32_t now, uint32_t max_age) {
  return s_ts[id] > 1 && (now - s_ts[id]) < max_age;
}

// ---------------------------------------------------------------------
// Letzte Werte im Flash (Preferences "i3vals")
// ---------------------------------------------------------------------
struct StoredVals {
  ValMask mask;
  float v[V_COUNT];
};

static void load_values() {
  Preferences p;
  if (!p.begin("i3vals", true)) return;
  StoredVals sv;
  size_t n = p.getBytes("v", &sv, sizeof(sv));
  p.end();
  if (n != sizeof(sv)) return;   // anderes Format (z. B. neue Werte) -> verwerfen
  int cnt = 0;
  for (int i = 0; i < V_COUNT; i++) {
    if (sv.mask.has(i) && persist(i) && !isnan(sv.v[i]) && i3_val_plausible(i, sv.v[i])) {
      s_val[i] = sv.v[i];
      s_ts[i] = 1;
      cnt++;
    }
  }
  s_dirty.all();
  log_event(TXT("%d letzte Werte aus dem Flash geladen", "%d last known values loaded from flash"), cnt);
}

void i3_store_values() {
  StoredVals sv;
  memset(&sv, 0, sizeof(sv));
  portENTER_CRITICAL(&s_mux);
  for (int i = 0; i < V_COUNT; i++) {
    if (s_ts[i] && persist(i)) {
      sv.mask.set(i);
      sv.v[i] = s_val[i];
    }
  }
  s_store_dirty = false;
  portEXIT_CRITICAL(&s_mux);
  Preferences p;
  p.begin("i3vals", false);
  p.putBytes("v", &sv, sizeof(sv));
  p.end();
}

// ---------------------------------------------------------------------
// SOC hochrechnen, waehrend das Auto beim Laden schlaeft
// Grundlage: Anstieg zwischen den letzten zwei echten Werten (sobald es zwei Wach-Phasen
// gab), sonst die gemessene Ladeleistung am Akku / nutzbare Energie. Jeder echte Wert
// ersetzt die Schaetzung sofort.
// ---------------------------------------------------------------------
#define SOC_EST_EVERY_MS  30000
#define SOC_GAP_MS        (10UL * 60UL * 1000UL)   // Abstand, ab dem zwei Werte aus verschiedenen Wach-Phasen stammen
static float s_soc_real = NAN, s_soc_prev = NAN;
static uint32_t s_soc_real_ms = 0, s_soc_prev_ms = 0, s_soc_est_last = 0;
static float s_chg_kw = 0;          // geglaettete Ladeleistung am Akku (kW)
static volatile bool s_soc_est = false;

static float usable_kwh() {
  int n = i3_nominal_ah();
  float k = n == 60 ? 18.8f : n == 120 ? 37.9f : 27.2f;   // nutzbar laut BMW
  float soh;
  if (i3_get(V_SOH, soh) && soh >= 50 && soh <= 110) k *= soh / 100.0f;
  return k;
}

static void soc_real_update() {
  float v;
  if (!i3_get(V_SOC, v)) return;
  uint32_t now = millis();
  if (!s_chg_session) {
    s_soc_prev = NAN;
  } else if (!isnan(s_soc_real) && now - s_soc_real_ms > SOC_GAP_MS && v > s_soc_real) {
    s_soc_prev = s_soc_real;          // letzter Wert der vorigen Wach-Phase
    s_soc_prev_ms = s_soc_real_ms;
  }
  s_soc_real = v;
  s_soc_real_ms = now;
  s_soc_est = false;
}

static void soc_estimate(uint32_t now) {
  if (!s_charging || !s_chg_session || s_primary_fails < MAX_PRIMARY_FAILS || isnan(s_soc_real)) return;
  if (now - s_soc_est_last < SOC_EST_EVERY_MS) return;
  s_soc_est_last = now;
  float rate;   // Prozentpunkte pro Stunde
  if (!isnan(s_soc_prev) && s_soc_real > s_soc_prev && s_soc_real_ms > s_soc_prev_ms)
    rate = (s_soc_real - s_soc_prev) / ((s_soc_real_ms - s_soc_prev_ms) / 3600000.0f);
  else if (s_chg_kw > 0.2f)
    rate = s_chg_kw / usable_kwh() * 100.0f;
  else
    return;
  if (rate <= 0 || rate > 250) return;
  float est = s_soc_real + rate * ((now - s_soc_real_ms) / 3600000.0f);
  if (est > 100) est = 100;
  sink(V_SOC, est, nullptr);
  s_soc_est = true;
}

static void derived_values(uint32_t now) {
  float u = 0, i = 0;
  bool have = false;
  portENTER_CRITICAL(&s_mux);
  if (fresh(V_VOLT, now, 3000) && fresh(V_CURR, now, 3000)) {
    u = s_val[V_VOLT];
    i = s_val[V_CURR];
    have = true;
  }
  bool curr_fresh = fresh(V_CURR, now, 120000);
  float curr = s_val[V_CURR];
  bool ac = fresh(V_AC_VOLT, now, 120000) && fresh(V_AC_CURR, now, 120000);
  float acw = s_val[V_AC_VOLT] * s_val[V_AC_CURR];   // Leistung aller Phasen in W
  if (fresh(V_AC_VOLT2, now, 120000) && fresh(V_AC_CURR2, now, 120000)) acw += s_val[V_AC_VOLT2] * s_val[V_AC_CURR2];
  if (fresh(V_AC_VOLT3, now, 120000) && fresh(V_AC_CURR3, now, 120000)) acw += s_val[V_AC_VOLT3] * s_val[V_AC_CURR3];
  bool st_fresh = fresh(V_AC_PHASES, now, 120000);
  float st = s_val[V_AC_PHASES];
  bool dc = fresh(V_CHG_KIND, now, 120000) && fresh(V_CHG_STATE, now, 120000) && curr_fresh &&
            i3_dc_charging(s_val[V_CHG_KIND], s_val[V_CHG_STATE], curr, fresh(V_READY, now, 120000) && s_val[V_READY] > 0.5f) &&
            !(st_fresh && st >= 0.5f);
  portEXIT_CRITICAL(&s_mux);

  if (have) {
    float p = u * i / 1000.0f;
    sink(V_POWER, p, nullptr);
    if (s_charging && p > 0.2f) s_chg_kw = s_chg_kw > 0 ? 0.9f * s_chg_kw + 0.1f * p : p;
  }
  // Ladeleistung: AC aus dem Netz, bei DC das, was am Akku ankommt
  if (dc) { if (have) sink(V_AC_POWER, u * i / 1000.0f, nullptr); }
  else if (ac) sink(V_AC_POWER, acw / 1000.0f, nullptr);

  // "Laedt": AC ueber die Zahl der AC-Phasen (DF25), DC ueber Ladeverfahren und Ladestatus (DE6E).
  // DF25 ist bei DC 0. Bis 1.15.5 galt das als "laedt nicht".
  if (dc) s_dc = true;
  else if (st_fresh) s_dc = false;   // antwortet das Auto kurz nicht, bleibt die Art stehen
  if (st_fresh || dc) {
    s_charging = dc || st >= 0.5f;
    s_chg_session = s_charging;
    if (s_charging) s_chg_session_ms = now;
    s_charge_since = 0;
    return;
  }

  // Auto antwortet gerade nicht, hat aber zuletzt geladen: weiter "laedt", solange das
  // Bordnetz hoch ist (beim Laden laeuft der DC/DC-Wandler, ~14 V)
  if (s_chg_session && s_primary_fails >= MAX_PRIMARY_FAILS) {
    if (now - s_chg_session_ms < CHARGE_SESSION_MS && power_vbat() >= cfg.awake_v - 0.3f) {
      s_charging = true;
      return;
    }
    s_chg_session = false;
  }

  // Sonst: Strom fliesst laenger als CHARGE_HOLD_MS am Stueck in den Akku.
  // Rekuperation beim Fahren dauert praktisch nie so lange ohne Unterbrechung.
  if (curr_fresh && curr > CHARGE_MIN_A) {
    if (!s_charge_since) s_charge_since = now;
    s_charging = (now - s_charge_since) >= CHARGE_HOLD_MS;
  } else {
    s_charge_since = 0;
    s_charging = false;
  }
}

// ---------------------------------------------------------------------
// Task
// ---------------------------------------------------------------------
static void can_task(void *arg) {
  (void)arg;
  static uint8_t resp[ISOTP_MAX];
  uint32_t last_probe = 0;

  for (;;) {

    if (s_refresh_req) {
      s_refresh_req = false;
      s_force_until = millis() + FORCE_WINDOW_MS;
      s_primary_fails = 0;                      // nicht "schlafend": gleich alle Anfragen
      last_probe = 0;
      for (int i = 0; i < I3_REQ_COUNT; i++) s_req[i].last_try = s_req[i].hold_until = 0;
      log_event(TXT("Abfrage von Hand angestoßen", "Manual refresh requested"));
    }
    if (s_force_until && (int32_t)(s_force_until - millis()) <= 0) s_force_until = 0;

    if (!can_go()) {
      if (s_driver_on) driver_stop();
      s_charging = false;
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (!s_driver_on && !driver_start()) {
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    bus_health();

    uint32_t now = millis();
    bool asleep = s_primary_fails >= MAX_PRIMARY_FAILS;

    if (asleep) {
      // Wacht das Auto auf (z. B. beim Laden alle ~30 min), ist sofort Verkehr auf dem Bus; sonst jede Minute
      // nachfragen. Die Option "beim Laden aktuell halten" (alle 15 s) ist ab 1.13.4 weg: Sie hielt den
      // Diagnosezugang nicht wach (er schlief auch bei Abfragen alle 10 s ein) und weckte nur unnoetig.
      uint32_t iv = PROBE_INTERVAL_MS;
      twai_message_t m;
      bool traffic = twai_receive(&m, pdMS_TO_TICKS(200)) == ESP_OK;
      now = millis();
      if (traffic && now - last_probe >= PROBE_ON_TRAFFIC_MS) {
        twai_clear_receive_queue();
      } else if (now - last_probe < iv) {
        derived_values(now);
        soc_estimate(now);
        continue;
      }
    }

    // Steuergeraete, die in diesem Durchlauf gar nicht geantwortet haben (z. B. Kombi bei
    // ausgeschalteter Zuendung): ihre weiteren Anfragen bis zum naechsten Mal auslassen,
    // statt fuer jede eine Sekunde auf die Zeitueberschreitung zu warten
    uint8_t dead[8];
    int ndead = 0;
    auto is_dead = [&](uint8_t ecu) { for (int k = 0; k < ndead; k++) if (dead[k] == ecu) return true; return false; };

    for (int i = 0; i < I3_REQ_COUNT && can_go(); i++) {
      const ReqDef &r = I3_REQS[i];
      if (asleep && !r.primary) continue;
      ReqState &st = s_req[i];
      now = millis();
      if (!asleep && st.last_try && now - st.last_try < interval_for(r)) continue;
      if (!asleep && st.hold_until && (int32_t)(st.hold_until - now) > 0) continue;
      // Zweites und drittes Ladegeraet nur beim AC-Laden fragen (oder bei "Jetzt abfragen")
      if (i3_req_ac_only(r) && !s_force_until && !(fresh(V_AC_PHASES, now, 120000) && s_val[V_AC_PHASES] >= 0.5f)) continue;
      if (!asleep && is_dead(r.ecu)) {
        // wie ein Fehlversuch behandeln (frueher wieder versuchen), aber ohne Wartezeit
        uint32_t iv0 = interval_for(r);
        st.last_try = iv0 > RETRY_FAILED_MS ? now - iv0 + RETRY_FAILED_MS : now;
        if (iv0 < RETRY_FAILED_MS && r.ecu != ECU_SME) st.hold_until = (now + RETRY_FAILED_MS) | 1;   // Live-Modus: nicht alle paar Sekunden
        continue;
      }
      st.last_try = now;
      if (asleep) last_probe = now;
      uint32_t iv = interval_for(r);

      char err[24] = "";
      int n = run_request(r, resp, err, sizeof(err));
      if (n == -2 && !r.primary && ndead < (int)sizeof(dead)) dead[ndead++] = r.ecu;
      bool ok = false;
      if (n > 0 && resp[0] == 0x7F) {
        snprintf(err, sizeof(err), TXT("abgelehnt (NRC %02X)", "rejected (NRC %02X)"), n >= 3 ? resp[2] : 0);
      } else if (n > 0) {
        ok = i3_decode(i, resp, n, sink, nullptr);
        if (ok && r.did == 0xDDBC) soc_real_update();
        if (!ok) strlcpy(err, TXT("unerwartete Antwort", "unexpected response"), sizeof(err));
      }

      portENTER_CRITICAL(&s_mux);
      if (n > 0) hex_into(st.raw, sizeof(st.raw), resp, n);
      if (ok) {
        st.ok++;
        st.last_ok = millis();
        st.err[0] = 0;
        st.streak = 0;
        st.hold_until = 0;
      } else {
        st.fail++;
        strlcpy(st.err, err, sizeof(st.err));
        // seltene Werte nicht erst nach 5 min wieder versuchen
        if (iv > RETRY_FAILED_MS) st.last_try = millis() - iv + RETRY_FAILED_MS;
        // ... und kurze Abstaende (Display, Live-Modus) nicht mit Zeitueberschreitungen fuellen
        else if (r.ecu != ECU_SME && r.kind != K_LIVE) st.hold_until = (millis() + RETRY_FAILED_MS) | 1;
        // Schnell abgefragte Werte anderer Steuergeraete (z. B. Lader) nach mehreren Fehlversuchen
        // eine Weile auslassen; Kombi-Werte (nur bei Zuendung) laufen ohnehin langsam
        if (st.streak < 255) st.streak++;
        if (r.ecu != ECU_SME && (r.kind == K_FAST || r.kind == K_CHG) && st.streak >= HOLD_AFTER_FAILS)
          st.hold_until = (millis() + HOLD_MS) | 1;
      }
      portEXIT_CRITICAL(&s_mux);

      if (r.primary) {
        if (ok) {
          if (s_primary_fails >= MAX_PRIMARY_FAILS) {
            log_event(TXT("Auto antwortet wieder", "Car responding again"));
            for (int k = 0; k < I3_REQ_COUNT; k++) s_req[k].hold_until = s_req[k].streak = 0;   // Auto ist wach: alles neu versuchen
          }
          s_primary_fails = 0;
          s_last_resp = millis();
          asleep = false;
        } else {
          s_primary_fails++;
          if (s_primary_fails == MAX_PRIMARY_FAILS)
            log_event(TXT("Batteriesteuergerät antwortet nicht (%s), frage seltener", "Battery ECU not responding (%s), polling less often"), err);
          break;   // ohne Batteriesteuergeraet den Rest dieses Durchlaufs sparen
        }
      } else if (ok && r.ecu == ECU_SME) {
        s_last_resp = millis();
      }
      if (r.kind == K_LIVE) derived_values(millis());   // Leistung sofort neu, nicht erst am Ende der Runde
      vTaskDelay(pdMS_TO_TICKS(REQ_GAP_MS));
      // Nach einer langsamen Anfrage zuerst wieder Spannung/Strom, damit der Leistungsbalken fluessig bleibt
      if (r.kind != K_LIVE && !asleep && live_due()) i = -1;
    }

    derived_values(millis());
    if (s_store_dirty && millis() - s_last_store >= STORE_INTERVAL_MS) {
      s_last_store = millis();
      i3_store_values();
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ---------------------------------------------------------------------
// Oeffentliche Funktionen
// ---------------------------------------------------------------------
void i3_begin() {
  pinMode(PIN_CAN_STBY, OUTPUT);
  digitalWrite(PIN_CAN_STBY, HIGH);   // Standby, bis gesendet werden darf
  pinMode(PIN_LED_ACTIVE, OUTPUT);
  digitalWrite(PIN_LED_ACTIVE, HIGH);
  memset(s_ts, 0, sizeof(s_ts));
  memset(s_req, 0, sizeof(s_req));
  load_values();
  s_last_store = millis();
  xTaskCreate(can_task, "i3_can", 6144, nullptr, 3, nullptr);
}

void i3_set_allowed(bool allowed) {
  if (allowed != s_allowed) log_event(allowed ? TXT("Abfrage freigegeben", "Polling enabled") : TXT("Abfrage pausiert", "Polling paused"));
  if (allowed && !s_allowed) s_primary_fails = 0;   // gleich wieder normal abfragen
  s_allowed = allowed;
}

bool i3_is_allowed() { return s_allowed; }
void i3_refresh_now() { s_refresh_req = true; }
bool i3_refreshing() { return s_refresh_req || s_force_until != 0; }

void i3_set_display_active(bool active) { s_display = active; }

void i3_set_live_wake(bool on) {
  if (on && !s_live_wake) log_event(TXT("Live-Modus: weckt das Auto", "Live mode: waking the car"));
  s_live_wake = on;
}

void i3_set_web_live(bool active) {
  if (active != s_web_live) log_event(active ? TXT("Live-Modus der Weboberfläche an", "Web live mode on") : TXT("Live-Modus aus", "Live mode off"));
  s_web_live = active;
}

// Kapazitaet des Akkus im Neuzustand (Bezug fuer den Kapazitaetsbalken):
// 60 Ah (2013-2016, 22 kWh), 94 Ah (2016-2018, 33 kWh), 120 Ah (ab 2018, 42 kWh).
// Automatisch: gemessene Kapazitaet / SOH ergibt den Neuwert, davon das naechstliegende Modell.
// Sekunden bis zum Ladeende (aus der Restladezeit, um deren Alter korrigiert), -1 = unbekannt
bool i3_soc_estimated() { return s_soc_est; }

long i3_charge_end_s() {
  float rest;
  uint32_t age;
  if (!s_charging || !i3_get(V_CHG_REMAIN, rest, &age) || rest <= 0 || age > CHARGE_END_MAX_AGE) return -1;
  long s = (long)(rest * 60.0f) - (long)(age / 1000);
  return s > 0 ? s : 0;
}

int i3_nominal_ah() {
  if (cfg.batt_ah) return cfg.batt_ah;
  float cap, soh;
  if (!i3_get(V_CAP, cap)) return 0;
  float est = cap;
  if (i3_get(V_SOH, soh) && soh >= 50 && soh <= 110) est = cap * 100.0f / soh;
  static const int NOM[] = { 60, 94, 120 };
  int best = NOM[0];
  for (int n : NOM)
    if (fabsf(est - n) < fabsf(est - best)) best = n;
  return best;
}

void i3_shutdown() {
  s_allowed = false;
  uint32_t t0 = millis();
  while (s_driver_on && millis() - t0 < 2000) delay(20);
  digitalWrite(PIN_CAN_STBY, HIGH);
}

bool i3_get(int id, float &value, uint32_t *age_ms) {
  if (id < 0 || id >= V_COUNT) return false;
  portENTER_CRITICAL(&s_mux);
  uint32_t ts = s_ts[id];
  value = s_val[id];
  portEXIT_CRITICAL(&s_mux);
  if (age_ms) *age_ms = ts == 0 ? UINT32_MAX : ts == 1 ? 0x7FFFFFFF : millis() - ts;   // 1 = aus dem Flash: sehr alt
  return ts != 0;
}

void i3_take_dirty(ValMask &out) {
  portENTER_CRITICAL(&s_mux);
  out.merge(s_dirty);
  s_dirty.clear();
  portEXIT_CRITICAL(&s_mux);
}

bool i3_charging() { return s_charging; }
bool i3_charging_dc() { return s_charging && s_dc; }

uint32_t i3_last_response_age_ms() {
  uint32_t t = s_last_resp;
  return t ? millis() - t : UINT32_MAX;
}

bool i3_responding() { return i3_last_response_age_ms() < 120000; }

const char *i3_bus_state() {
  switch (s_bus) {
    case 1: return "ok";
    case 2: return TXT("Fehler", "error");
    case 3: return "Bus-Off";
    default: return TXT("aus", "off");
  }
}

int i3_bus_code() { return s_bus; }

void i3_req_info(int index, ReqInfo &out) {
  memset(&out, 0, sizeof(out));
  if (index < 0 || index >= I3_REQ_COUNT) return;
  portENTER_CRITICAL(&s_mux);
  const ReqState &st = s_req[index];
  strlcpy(out.raw, st.raw, sizeof(out.raw));
  strlcpy(out.last_err, st.err, sizeof(out.last_err));
  out.ok = st.ok;
  out.fail = st.fail;
  uint32_t lo = st.last_ok;
  portEXIT_CRITICAL(&s_mux);
  out.age_ms = lo ? millis() - lo : UINT32_MAX;
}
