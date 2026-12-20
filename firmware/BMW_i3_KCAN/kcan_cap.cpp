/*
 * kcan_cap.cpp - siehe kcan_cap.h
 */
#include "kcan_cap.h"
#include "kcan_proto.h"
#include <stdlib.h>
#include <string.h>

#define CAP_EVENTS 1024
#define CAP_IDS    256

struct IdSlot { KcapId s; uint8_t last[8]; };

static KcapHead s_h;
static KcapFrame *s_ev = nullptr, *s_win = nullptr;
static IdSlot *s_ids = nullptr;
static uint16_t s_win_cap = 0, s_win_pos = 0, s_win_n = 0;
static bool s_rec = false, s_ready = false, s_due = false, s_win_frozen = false;
static uint32_t s_t0 = 0, s_trig_at = 0;
static bool s_light_known = false, s_light_on = false;

size_t cap_bytes_for(uint16_t win) {
  return (size_t)CAP_EVENTS * sizeof(KcapFrame) + (size_t)win * sizeof(KcapFrame) + (size_t)CAP_IDS * sizeof(IdSlot);
}

void cap_free() {
  free(s_ev);
  free(s_win);
  free(s_ids);
  s_ev = s_win = nullptr;
  s_ids = nullptr;
  s_rec = s_ready = s_due = false;
}

bool cap_start(uint32_t now, const char *fw, size_t budget) {
  cap_free();
  // Fenster so gross wie moeglich: halbieren, bis es ins Budget passt und der Speicher es hergibt
  static const uint16_t WINS[] = { 3072, 2048, 1024, 512 };
  uint16_t win = 0;
  for (uint16_t w : WINS) {
    win = w;
    if (cap_bytes_for(win) > budget) { win = 0; continue; }
    s_ev = (KcapFrame *)malloc(CAP_EVENTS * sizeof(KcapFrame));
    s_win = (KcapFrame *)malloc(win * sizeof(KcapFrame));
    s_ids = (IdSlot *)malloc(CAP_IDS * sizeof(IdSlot));
    if (s_ev && s_win && s_ids) break;
    cap_free();
    win = 0;
  }
  if (!win) return false;
  memset(&s_h, 0, sizeof(s_h));
  memcpy(s_h.magic, "I3CAP", 6);
  s_h.ver = KCAP_VER;
  strncpy(s_h.fw, fw, KP_FW_LEN);
  s_h.trig_ms = 0xFFFFFFFF;
  s_win_cap = win;
  s_win_pos = s_win_n = 0;
  s_win_frozen = false;
  s_t0 = now;
  s_trig_at = 0;
  s_light_known = s_light_on = false;
  s_rec = true;
  return true;
}

// Beobachtete IDs: jede Aenderung, ohne Grenze je ID
static bool watched(uint32_t id) { return (id >= 0x5E0 && id <= 0x5FF) || id == 0x3A3 || id == 0x2A2; }

static void add_ev(const CarFrame &f, uint32_t t, uint8_t kind) {
  if (s_h.n_ev >= CAP_EVENTS) { s_h.ev_full = 1; return; }
  KcapFrame &e = s_ev[s_h.n_ev++];
  e.t_ms = t;
  e.id = (uint16_t)f.id;
  e.dlc = f.dlc;
  e.kind = kind;
  memcpy(e.d, f.data, 8);
}

static void trigger(uint32_t t, uint8_t kind) {
  if (s_h.trig_ms != 0xFFFFFFFF) return;
  s_h.trig_ms = t;
  s_h.trig_kind = kind;
  s_trig_at = t;
}

void cap_frame(const CarFrame &f, uint32_t now) {
  if (!s_rec || f.id > 0x7FF) return;
  uint32_t t = now - s_t0;
  s_h.frames++;
  uint8_t d[8] = {};
  memcpy(d, f.data, f.dlc > 8 ? 8 : f.dlc);

  // je ID: erste Nachricht, Aenderungen
  IdSlot *s = nullptr;
  for (uint16_t i = 0; i < s_h.n_ids; i++)
    if (s_ids[i].s.id == f.id) { s = &s_ids[i]; break; }
  if (!s) {
    if (s_h.n_ids < CAP_IDS) {
      s = &s_ids[s_h.n_ids++];
      memset(s, 0, sizeof(*s));
      s->s.id = (uint16_t)f.id;
      s->s.first_ms = t;
    }
    add_ev(f, t, KK_NEW);
  } else if (s->s.dlc != f.dlc || memcmp(s->last, d, 8) != 0) {
    if (watched(f.id) || s->s.changes < CAP_CHANGES) {
      add_ev(f, t, KK_CHANGE);
      if (s->s.changes < 255) s->s.changes++;
    } else if (s->s.changes < 255) {
      s->s.changes = 255;                  // mehr als aufgezeichnet
    }
  }
  if (s) {
    s->s.count++;
    s->s.last_ms = t;
    s->s.dlc = f.dlc;
    memcpy(s->last, d, 8);
  }

  // Fenster: alle Frames, bis kurz nach dem Ausloeser
  if (!s_win_frozen) {
    KcapFrame &w = s_win[s_win_pos];
    w.t_ms = t;
    w.id = (uint16_t)f.id;
    w.dlc = f.dlc;
    w.kind = KK_WIN;
    memcpy(w.d, d, 8);
    s_win_pos = (s_win_pos + 1) % s_win_cap;
    if (s_win_n < s_win_cap) s_win_n++;
  }

  // Ausloeser: Licht geht an (vorher bekannt aus), oder 0x5E1 60 F1 (Befehl der Telematik)
  if (f.id == 0x21A && f.dlc >= 1) {
    bool on = d[0] & 0x05;
    if (s_light_known && !s_light_on && on) trigger(t, KT_LIGHT);
    s_light_known = true;
    s_light_on = on;
  }
  if (f.id == 0x5E1 && f.dlc >= 2 && d[0] == 0x60 && d[1] == 0xF1) trigger(t, KT_5E1);
}

static void finish(uint32_t now) {
  s_rec = false;
  s_h.dur_ms = now - s_t0;
  s_h.n_win = s_win_n;
  s_ready = true;
  s_due = true;
}

void cap_loop(uint32_t now) {
  if (!s_rec) return;
  uint32_t t = now - s_t0;
  if (s_h.trig_ms != 0xFFFFFFFF && t - s_trig_at >= CAP_AFTER_MS) {
    s_win_frozen = true;
    finish(now);
  } else if (t >= CAP_MAX_MS) {
    s_h.trig_kind = s_h.trig_ms != 0xFFFFFFFF ? s_h.trig_kind : KT_TIME;
    finish(now);
  }
}

void cap_stop(uint32_t now, uint8_t why) {
  if (!s_rec) return;
  if (s_h.trig_ms == 0xFFFFFFFF) s_h.trig_kind = why;
  finish(now);
}

bool cap_recording() { return s_rec; }
bool cap_ready() { return s_ready; }
bool cap_send_due() { return s_due; }
void cap_sent(bool) { s_due = false; }       // auch ohne Erfolg nicht dauernd neu versuchen: Haupt-Adapter kann neu anfordern

uint32_t cap_size() { return s_ready ? kcap_size(s_h) : 0; }

// Datei = Kopf, Ereignisse, Fenster (aelteste zuerst), IDs
bool cap_read(uint32_t off, uint8_t *buf, uint32_t n) {
  if (!s_ready || off + n > cap_size()) return false;
  const uint32_t a = sizeof(KcapHead), b = a + s_h.n_ev * sizeof(KcapFrame), c = b + s_h.n_win * sizeof(KcapFrame);
  // Startpunkt im Ring: voll = aelteste an s_win_pos
  uint16_t start = s_win_n < s_win_cap ? 0 : s_win_pos;
  while (n) {
    uint8_t v;
    if (off < a) v = ((const uint8_t *)&s_h)[off];
    else if (off < b) v = ((const uint8_t *)s_ev)[off - a];
    else if (off < c) {
      uint32_t k = (off - b) / sizeof(KcapFrame), r = (off - b) % sizeof(KcapFrame);
      v = ((const uint8_t *)&s_win[(start + k) % s_win_cap])[r];
    } else {
      uint32_t k = (off - c) / sizeof(KcapId), r = (off - c) % sizeof(KcapId);
      v = ((const uint8_t *)&s_ids[k].s)[r];
    }
    *buf++ = v;
    off++;
    n--;
  }
  return true;
}
