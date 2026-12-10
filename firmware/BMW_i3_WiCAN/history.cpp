/*
 * history.cpp - siehe history.h
 */
#include "history.h"
#include "i3_can.h"
#include "net.h"
#include "i18n.h"
#include <Preferences.h>
#include <time.h>

#define HIST_STEP_MS  30000
#define HIST_LEN      240      // 240 x 30 s = 2 h

#define HIST_NONE     32767    // Wert unbekannt
#define HIST_CAN_MS   (HIST_STEP_MS + 5000)   // Batteriesteuergeraet hat seit dem letzten Punkt geantwortet

struct Sample {
  uint32_t t;      // millis() / 1000
  int16_t soc10;   // SOC x 10 (HIST_NONE = unbekannt)
  int16_t kw100;   // Leistung x 100 (HIST_NONE = unbekannt)
  uint8_t can;     // 1 = CAN-Bus aktiv (Auto hat geantwortet)
};

static Sample s_buf[HIST_LEN];
static int s_head = 0, s_count = 0;
static uint32_t s_last = 0;

static void soh_loop();

void history_loop() {
  soh_loop();
  uint32_t now = millis();
  if (s_last && now - s_last < HIST_STEP_MS) return;
  s_last = now;
  // Jeder Punkt wird gespeichert, auch wenn das Auto schlaeft: dann ohne SOC/Leistung, aber mit
  // CAN-Zustand, damit der Verlauf zeigt, wann der Bus aktiv war
  float soc, kw;
  uint32_t age_soc, age_kw;
  bool have_soc = i3_get(V_SOC, soc, &age_soc) && age_soc < 60000;
  bool have_kw = i3_get(V_POWER, kw, &age_kw) && age_kw < 60000;
  Sample &s = s_buf[s_head];
  s.t = now / 1000;
  s.soc10 = have_soc ? (int16_t)lroundf(soc * 10.0f) : HIST_NONE;
  s.kw100 = have_kw ? (int16_t)constrain(lroundf(kw * 100.0f), -32000, 32000) : HIST_NONE;
  s.can = i3_last_response_age_ms() < HIST_CAN_MS ? 1 : 0;
  s_head = (s_head + 1) % HIST_LEN;
  if (s_count < HIST_LEN) s_count++;
}

String history_json() {
  uint32_t now = millis() / 1000;
  String j;
  j.reserve(s_count * 26 + 32);
  j = "{\"step\":30,\"p\":[";
  for (int i = 0; i < s_count; i++) {
    const Sample &s = s_buf[(s_head - s_count + i + HIST_LEN) % HIST_LEN];
    char b[56], soc[12], kw[12];
    if (s.soc10 == HIST_NONE) strcpy(soc, "null"); else snprintf(soc, sizeof(soc), "%.1f", s.soc10 / 10.0f);
    if (s.kw100 == HIST_NONE) strcpy(kw, "null"); else snprintf(kw, sizeof(kw), "%.2f", s.kw100 / 100.0f);
    snprintf(b, sizeof(b), "%s[%lu,%s,%s,%u]", i ? "," : "", (unsigned long)(now - s.t), soc, kw, (unsigned)s.can);
    j += b;
  }
  j += "]}";
  return j;
}

// ---------------------------------------------------------------------
// Langzeit-Verlauf SOH / Kapazitaet
// ---------------------------------------------------------------------
#define SOH_MAX        400                  // Punkte (je 5 Bytes im Flash)
#define SOH_DAY0       19358                // 01.01.2023 in Tagen seit 1970 (Tage passen so in 16 Bit)
#define SOH_CHECK_MS   60000
#define SOH_SAVE_MS    3600000UL            // Aenderungen am selben Tag hoechstens stuendlich sichern
#define SOH_MAX_AGE    600000UL             // nur frisch gelesene Werte (nicht aus dem Flash)

struct __attribute__((packed)) SohPt {
  uint16_t day;     // Tage seit SOH_DAY0
  uint8_t soh;      // %
  uint16_t cap;     // Kapazitaet x 100 (Ah)
};

static SohPt s_soh[SOH_MAX];
static int s_soh_n = -1;   // -1 = noch nicht geladen
static bool s_soh_dirty = false;
static uint32_t s_soh_saved = 0, s_soh_check = 0;

static void soh_load() {
  s_soh_n = 0;
  Preferences p;
  if (!p.begin("i3soh", true)) return;
  size_t n = p.getBytesLength("d");
  if (n && n % sizeof(SohPt) == 0 && n <= sizeof(s_soh)) {
    p.getBytes("d", s_soh, n);
    s_soh_n = n / sizeof(SohPt);
  }
  p.end();
}

void soh_history_store() {
  if (s_soh_n <= 0 || !s_soh_dirty) return;
  Preferences p;
  if (!p.begin("i3soh", false)) return;
  p.putBytes("d", s_soh, s_soh_n * sizeof(SohPt));
  p.end();
  s_soh_dirty = false;
  s_soh_saved = millis();
}

// Speicher voll: neuere Haelfte bleibt taeglich, von der aelteren nur jeder zweite Punkt
static void soh_thin() {
  int half = SOH_MAX / 2, w = 0;
  for (int i = 0; i < half; i += 2) s_soh[w++] = s_soh[i];
  for (int i = half; i < s_soh_n; i++) s_soh[w++] = s_soh[i];
  s_soh_n = w;
}

static void soh_loop() {
  uint32_t now = millis();
  if (s_soh_check && now - s_soh_check < SOH_CHECK_MS) return;
  s_soh_check = now;
  if (s_soh_n < 0) soh_load();
  if (s_soh_dirty && now - s_soh_saved >= SOH_SAVE_MS) soh_history_store();
  if (!net_time_valid()) return;
  float soh, cap;
  uint32_t a1, a2;
  if (!i3_get(V_SOH, soh, &a1) || a1 > SOH_MAX_AGE || !i3_get(V_CAP, cap, &a2) || a2 > SOH_MAX_AGE) return;
  if (soh < 30 || soh > 120 || cap < 10 || cap > 300) return;   // unplausibel
  long d = (long)(time(nullptr) / 86400) - SOH_DAY0;
  if (d < 0 || d > 65000) return;
  SohPt pt = { (uint16_t)d, (uint8_t)lroundf(soh), (uint16_t)lroundf(cap * 100.0f) };
  if (s_soh_n > 0 && s_soh[s_soh_n - 1].day == pt.day) {
    SohPt &last = s_soh[s_soh_n - 1];
    if (last.soh != pt.soh || last.cap != pt.cap) {
      last = pt;
      s_soh_dirty = true;
    }
    return;
  }
  if (s_soh_n >= SOH_MAX) soh_thin();
  s_soh[s_soh_n++] = pt;
  s_soh_dirty = true;
  soh_history_store();   // neuer Tag: gleich sichern
  log_event(TXT("Akku-Verlauf: Punkt für heute gespeichert (SOH %d %%, %.2f Ah)", "Battery history: point saved for today (SOH %d %%, %.2f Ah)"),
            pt.soh, pt.cap / 100.0f);
}

String soh_history_json() {
  if (s_soh_n < 0) soh_load();
  String j;
  j.reserve(s_soh_n * 20 + 16);
  j = "{\"p\":[";
  for (int i = 0; i < s_soh_n; i++) {
    char b[40];
    snprintf(b, sizeof(b), "%s[%u,%u,%.2f]", i ? "," : "", (unsigned)(s_soh[i].day + SOH_DAY0), (unsigned)s_soh[i].soh,
             s_soh[i].cap / 100.0f);
    j += b;
  }
  j += "]}";
  return j;
}
