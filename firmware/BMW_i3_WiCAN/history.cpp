/*
 * history.cpp - siehe history.h
 */
#include "history.h"
#include "i3_can.h"

#define HIST_STEP_MS  30000
#define HIST_LEN      240      // 240 x 30 s = 2 h

struct Sample {
  uint32_t t;      // millis() / 1000
  int16_t soc10;   // SOC x 10
  int16_t kw100;   // Leistung x 100 (32767 = unbekannt)
};

static Sample s_buf[HIST_LEN];
static int s_head = 0, s_count = 0;
static uint32_t s_last = 0;

void history_loop() {
  uint32_t now = millis();
  if (s_last && now - s_last < HIST_STEP_MS) return;
  s_last = now;
  float soc, kw;
  uint32_t age_soc, age_kw;
  if (!i3_get(V_SOC, soc, &age_soc) || age_soc > 60000) return;   // Auto schlaeft: Luecke im Verlauf
  bool have_kw = i3_get(V_POWER, kw, &age_kw) && age_kw < 60000;
  Sample &s = s_buf[s_head];
  s.t = now / 1000;
  s.soc10 = (int16_t)lroundf(soc * 10.0f);
  s.kw100 = have_kw ? (int16_t)constrain(lroundf(kw * 100.0f), -32000, 32000) : 32767;
  s_head = (s_head + 1) % HIST_LEN;
  if (s_count < HIST_LEN) s_count++;
}

String history_json() {
  uint32_t now = millis() / 1000;
  String j;
  j.reserve(s_count * 22 + 32);
  j = "{\"step\":30,\"p\":[";
  for (int i = 0; i < s_count; i++) {
    const Sample &s = s_buf[(s_head - s_count + i + HIST_LEN) % HIST_LEN];
    char b[40];
    if (s.kw100 == 32767) snprintf(b, sizeof(b), "%s[%lu,%.1f,null]", i ? "," : "", (unsigned long)(now - s.t), s.soc10 / 10.0f);
    else snprintf(b, sizeof(b), "%s[%lu,%.1f,%.2f]", i ? "," : "", (unsigned long)(now - s.t), s.soc10 / 10.0f, s.kw100 / 100.0f);
    j += b;
  }
  j += "]}";
  return j;
}
