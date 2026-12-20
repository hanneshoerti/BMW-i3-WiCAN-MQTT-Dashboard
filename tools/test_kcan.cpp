/*
 * test_kcan.cpp - prueft Funkprotokoll, Kopplung und Befehlsablauf des K-CAN-Moduls am PC.
 * Bauen und starten: tools/test_kcan.sh (braucht libmbedtls-dev)
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "kcan_proto.h"
#include "kcan_car.h"
#include "kcan_exec.h"
#include "kcan_cap.h"
#include <string>

static int bad = 0, n = 0;
#define CHECK(c) do { n++; if (!(c)) { bad++; printf("FEHLER Zeile %d: %s\n", __LINE__, #c); } } while (0)

static int rng(void *, unsigned char *b, size_t l) {
  static FILE *f = fopen("/dev/urandom", "rb");
  return fread(b, 1, l, f) == l ? 0 : -1;
}

static void test_proto() {
  uint8_t sp[32], sP[32], mp[32], mP[32], ep[32], eP[32], k1[32], k2[32], k3[32];
  CHECK(kp_keypair(sp, sP, rng) && kp_keypair(mp, mP, rng) && kp_keypair(ep, eP, rng));
  CHECK(kp_shared(sp, mP, sP, mP, k1, rng));
  CHECK(kp_shared(mp, sP, sP, mP, k2, rng));
  CHECK(!memcmp(k1, k2, 32));                                  // beide Seiten: gleicher Schluessel
  CHECK(kp_shared(ep, sP, sP, mP, k3, rng) && memcmp(k1, k3, 32));   // Lauscher: anderer
  uint8_t zero[32] = { 0 };
  CHECK(!kp_shared(mp, zero, zero, mP, k3, rng));              // entarteter oeffentlicher Schluessel

  KpRsp r = {};
  kp_head(r.h, KP_RSP);
  r.cmd = KC_LOCK;
  r.cmd_id = 4711;
  kp_sign(k1, &r, sizeof(r));
  CHECK(kp_type((uint8_t *)&r, sizeof(r)) == KP_RSP);
  CHECK(kp_verify(k1, &r, sizeof(r)));
  CHECK(!kp_verify(k3, &r, sizeof(r)));
  for (size_t i = 0; i < sizeof(r); i++) {                     // jedes veraenderte Byte faellt auf
    KpRsp x = r;
    ((uint8_t *)&x)[i] ^= 1;
    CHECK(!kp_verify(k1, &x, sizeof(x)));
  }
  CHECK(kp_type((uint8_t *)&r, sizeof(r) - 1) == 0);
  CHECK(kp_type((uint8_t *)"abc", 3) == 0);
  // Ein Paket laesst sich nicht als anderer Typ verwenden, und alles passt in ein ESP-NOW-Paket
  CHECK(sizeof(KpPoll) != sizeof(KpRsp) && sizeof(KpPairReq) != sizeof(KpPairRsp));
  CHECK(sizeof(KpPoll) <= 250 && sizeof(KpPairReq) <= 250 && sizeof(KpPairRsp) <= 250);
  {
    // POLL mit Uhrzeit (ab 1.12.11): beide Laengen gueltig, gemeinsamer Teil gleich
    KpPollClk pc = {};
    kp_head(pc.h, KP_POLL);
    pc.seq = 7;
    pc.clk.dlc = 8;
    kp_sign(k1, &pc, sizeof(pc));
    CHECK(kp_type((uint8_t *)&pc, sizeof(pc)) == KP_POLL && kp_verify(k1, &pc, sizeof(pc)));
    CHECK(((KpPoll *)&pc)->seq == 7);
    CHECK(kp_type((uint8_t *)&pc, sizeof(pc) - 1) == 0);
    CHECK(sizeof(KpPollClk) != sizeof(KpRsp) && sizeof(KpPollClk) != sizeof(KpOtaReq) && sizeof(KpPollClk) != sizeof(KpPairReq));
  }

  // Update ueber Funk: Pakete passen, sind eindeutig und unterschrieben
  {
    size_t sz[] = { sizeof(KpPairReq), sizeof(KpPairRsp), sizeof(KpPoll), sizeof(KpRsp), sizeof(KpOtaReq), sizeof(KpOtaData) };
    for (size_t i = 0; i < 6; i++)
      for (size_t j = i + 1; j < 6; j++) CHECK(sz[i] != sz[j]);
    CHECK(sizeof(KpOtaData) <= 250 && sizeof(KpOtaReq) <= 250);
    KpOtaData d = {};
    kp_head(d.h, KP_OTA_DATA);
    d.offset = 400;
    d.total = 1100000;
    d.len = KP_OTA_CHUNK;
    memset(d.data, 0x5A, sizeof(d.data));
    kp_sign(k1, &d, sizeof(d));
    CHECK(kp_type((uint8_t *)&d, sizeof(d)) == KP_OTA_DATA && kp_verify(k1, &d, sizeof(d)) && !kp_verify(k3, &d, sizeof(d)));
    KpOtaData x = d;
    x.data[123] ^= 0x01;
    CHECK(!kp_verify(k1, &x, sizeof(x)));                     // veraenderte Firmware-Bytes fallen auf
    x = d;
    x.len = KP_OTA_CHUNK + 1;
    CHECK(kp_type((uint8_t *)&x, sizeof(x)) == 0);            // Laenge ueber dem Puffer: kein gueltiges Paket
    KpOtaReq q = {};
    kp_head(q.h, KP_OTA_REQ);
    kp_sign(k1, &q, sizeof(q));
    CHECK(kp_type((uint8_t *)&q, sizeof(q)) == KP_OTA_REQ && kp_verify(k1, &q, sizeof(q)));
  }

  // Kennung im Datenstrom, auch ueber Stueckgrenzen; laengere Kennung zaehlt nicht
  {
    const char *id = "I3FW-ID:kcan";
    const char img[] = "xxI3FW-I3FW-ID:kcan2\0yyI3FW-ID:kcan\0zz";
    KpIdScan a;
    kp_id_scan(a, id, (const uint8_t *)img, 22);               // nur bis hinter "kcan2"
    CHECK(!a.found);
    for (size_t i = 0; i < sizeof(img); i += 3) kp_id_scan(a, id, (const uint8_t *)img + i, sizeof(img) - i < 3 ? sizeof(img) - i : 3);
    CHECK(a.found);
    KpIdScan b;
    const char other[] = "I3FW-ID:dashboard4\0I3FW-ID:kca";
    kp_id_scan(b, id, (const uint8_t *)other, sizeof(other) - 1);
    CHECK(!b.found);
  }

  KpOrder o;
  CHECK(kp_order_ok(o, 5, 10) && kp_order_ok(o, 5, 11));
  CHECK(!kp_order_ok(o, 5, 11) && !kp_order_ok(o, 5, 3) && !kp_order_ok(o, 4, 999));   // Wiederholung
  CHECK(kp_order_ok(o, 6, 1));                                 // Modul neu gestartet

  char pw[11], pw2[11];
  kp_maint_password(k1, pw);
  kp_maint_password(k3, pw2);
  CHECK(strlen(pw) == 10 && strcmp(pw, pw2));

  // Reaktionszeit im Stand: hin und zurueck, Bereitschafts-Bit bleibt unberuehrt
  for (uint8_t s : { 2, 5, 10 }) {
    uint8_t f = kp_react_flags(s);
    CHECK(!(f & KM_STANDBY) && !(f & ~KM_REACT) && kp_react_s(f | KM_STANDBY) == s);
  }
  CHECK(kp_react_flags(7) == 0 && kp_react_s(0) == 2 && kp_react_s(KM_STANDBY) == 2);   // alter Haupt-Adapter: 2 s
  CHECK(kp_react_s(KM_REACT) == 2);                                                    // unbekannter Wert: 2 s
}

// --- Auto simulieren --------------------------------------------------------
static Car car;
static std::vector<CarFrame> sent;
static bool tx_done;
static int listens;
static bool io_send(const CarFrame &f) { sent.push_back(f); tx_done = false; return true; }
static void io_listen() { listens++; }
static const ExecIo IO = { io_send, io_listen };

struct Sim {
  bool awake = false, bad = false;
  int wake_after = 0;        // Sendeversuche bis das BDC reagiert (bei schlafendem Bus)
  int ack_ms = 300;          // so lange dauert das Aufwachen; -1 = nie
  uint8_t lock = 0x82, gear = 0xC3, light = 0x00;
  bool clim = false, deaf = false;
};

static uint8_t run(Sim s, uint8_t cmd, uint32_t *dur = nullptr) {
  car = Car();
  sent.clear();
  listens = 0;
  tx_done = false;
  Exec e;
  uint32_t t = 100000, t0 = t, sent_at = 0, last_frame = 0;
  size_t seen = 0;
  CHECK(exec_start(e, cmd, 1, t));
  CHECK(!exec_start(e, cmd, 2, t));
  for (; t < t0 + 120000 && exec_running(e); t += 5) {
    if (sent.size() > seen) { seen = sent.size(); sent_at = t; }
    if (seen && !tx_done && s.ack_ms >= 0 && t - sent_at >= (uint32_t)(s.awake ? 5 : s.ack_ms)) {
      tx_done = true;
      bool acts = !s.deaf && (int)seen > s.wake_after;
      s.awake = true;
      if (acts) {
        const CarFrame &f = sent.back();
        if (f.id == 0x3A3) s.lock = f.data[0] == 0xC8 ? 0x83 : 0x82;
        if (f.id == 0x2A2) s.clim = true;
        if (f.id == 0x5E1) s.light = 0x05;
      }
    }
    if (s.awake && t - last_frame >= 100) {
      last_frame = t;
      car_on_frame(car, { 0x2FC, 3, { s.lock, 0, 0 } }, t);
      car_on_frame(car, { 0x2F0, 3, { (uint8_t)(s.clim ? 0x75 : 0x35), 0, 0 } }, t);
      car_on_frame(car, { 0x21A, 2, { s.light, 0 } }, t);
      car_on_frame(car, { 0x3F9, 8, { 0, 0, 0, 0, 0, 0, s.gear, 0 } }, t);
    }
    ExecBus b = { s.awake && t - last_frame < 1500 && last_frame, s.bad, tx_done };
    exec_loop(e, car, b, IO, t);
  }
  if (dur) *dur = t - t0;
  // Nachlauf: kehrt immer ins reine Mithoeren zurueck
  for (uint32_t t1 = t; t < t1 + 12000 && exec_active(e); t += 5) exec_loop(e, car, { s.awake, s.bad, tx_done }, IO, t);
  CHECK(!exec_active(e) && listens >= 1);
  return e.result;
}

static void test_lights() {
  Car c;
  CHECK(!car_lights_known(c, 1000));                           // nie gesehen
  car_on_frame(c, { 0x21A, 2, { 0x00, 0x3C } }, 1000);         // aus, Tagfahrlicht
  CHECK(car_lights_known(c, 1500) && !c.lights_on);
  car_on_frame(c, { 0x21A, 2, { 0x04, 0x1E } }, 2000);         // Standlicht
  CHECK(c.lights_on);
  car_on_frame(c, { 0x21A, 2, { 0x85, 0x1E } }, 2100);         // Abblendlicht + Bremse
  CHECK(c.lights_on);
  CHECK(car_lights_known(c, 5000) && !car_lights_known(c, 5200));   // nach 3 s ohne Nachricht unbekannt
}

static void test_exec() {
  Sim w; w.awake = true;
  Sim z;                                                      // schlaeft
  for (uint8_t c : { KC_UNLOCK, KC_LOCK, KC_CLIMATE, KC_FLASH }) {
    Sim a = w; if (c == KC_LOCK) a.lock = 0x81;
    CHECK(run(a, c) == KR_CONFIRMED && sent.size() == 1);      // wach: genau ein Frame
    Sim b = z; if (c == KC_LOCK) b.lock = 0x81;
    CHECK(run(b, c) == KR_CONFIRMED && sent.size() == 1);      // aus dem Schlaf
    b.wake_after = 1;
    CHECK(run(b, c) == KR_CONFIRMED && sent.size() == 2);      // erster Frame weckt nur
  }
  Sim d = w; d.deaf = true;
  CHECK(run(d, KC_UNLOCK) == KR_SENT && sent.size() == 1);     // wach ohne Wirkung: NICHT wiederholen
  Sim e = z; e.deaf = true;
  CHECK(run(e, KC_CLIMATE) == KR_SENT && sent.size() == 3);    // Schlaf ohne Wirkung: hoechstens 3x
  Sim f = z; f.ack_ms = -1;
  CHECK(run(f, KC_LOCK) == KR_NO_ACK && sent.size() == 1);     // nicht angeschlossen
  Sim g = z; g.bad = true;
  CHECK(run(g, KC_LOCK) == KR_BUS_ERROR && sent.empty());      // unlesbarer Verkehr: nie senden
  CHECK(run(w, 77) == KR_UNSUPPORTED && sent.empty());
  Sim l = w; l.light = 0x05;
  CHECK(run(l, KC_FLASH) == KR_SENT && sent.size() == 1);      // Licht schon an: nicht pruefbar
  // Fahrstufe D/R/N: kein Befehl. Die Fahrstufe muss vor dem Befehl bekannt sein (Bus laeuft ja).
  for (uint8_t gear : { 0xC5, 0xC2, 0xC1 }) {
    car = Car(); sent.clear();
    Exec x;
    car_on_frame(car, { 0x3F9, 8, { 0, 0, 0, 0, 0, 0, gear, 0 } }, 1000);
    exec_start(x, KC_UNLOCK, 9, 1100);
    exec_loop(x, car, { true, false, false }, IO, 1105);
    CHECK(x.result == KR_DRIVING && sent.empty());
  }
  uint32_t dur;
  Sim worst = z; worst.deaf = true; worst.ack_ms = 4900;
  run(worst, KC_CLIMATE, &dur);
  printf("laengster Ablauf eines Befehls: %.1f s\n", dur / 1000.0);
  CHECK(dur < 40000);                                         // Haupt-Adapter wartet 45 s
}

static void test_car() {
  Car c;
  CHECK(car_on_frame(c, { 0x2FC, 3, { 0x81, 0x11, 0x05 } }, 10));
  CHECK(c.lock == KL_UNLOCKED && c.doors == (KD_FL | KD_RL | KD_TRUNK | KD_HOOD));
  CHECK(!car_on_frame(c, { 0x2FC, 3, { 0x81, 0x11, 0x05 } }, 20));   // unveraendert
  CHECK(car_on_frame(c, { 0x2FC, 3, { 0x21, 0, 0 } }, 30) && c.lock == KL_UNLOCKED);   // verriegelt gerade
  car_on_frame(c, { 0x2FC, 3, { 0x84, 0, 0 } }, 40);
  CHECK(c.lock == KL_LOCKED);
  car_on_frame(c, { 0x2FC, 3, { 0x83, 0, 0 } }, 50);
  CHECK(c.lock == KL_DRIVER);
  CHECK(!car_on_frame(c, { 0x2FC, 1, { 0x82 } }, 60) && c.lock == KL_DRIVER);           // zu kurz
  CarFrame f;
  CHECK(car_command_frame(KC_UNLOCK, f) && f.id == 0x3A3 && f.dlc == 2 && f.data[0] == 0xC8 && f.data[1] == 0xFF);
  CHECK(car_command_frame(KC_LOCK, f) && f.id == 0x3A3 && f.dlc == 2 && f.data[0] == 0xD0 && f.data[1] == 0xFF);
  CHECK(car_command_frame(KC_CLIMATE, f) && f.id == 0x2A2 && f.dlc == 2 && f.data[0] == 0x00 && f.data[1] == 0xF2);
  const uint8_t fl[8] = { 0x60, 0xF1, 0x01, 0x02, 0x00, 0xFF, 0xFF, 0xFF };
  CHECK(car_command_frame(KC_FLASH, f) && f.id == 0x5E1 && f.dlc == 8 && !memcmp(f.data, fl, 8));
  CHECK(!car_command_frame(KC_NONE, f));

  // Uhrzeit (0x2F8): roh merken, 19.12.2026 21:16:05
  Car u;
  CHECK(!u.clk_ms);
  CHECK(!car_on_frame(u, { 0x2F8, 8, { 21, 16, 5, 19, 0xC2, 0xEA, 0x07, 0xF2 } }, 70) && u.clk_ms == 70 && u.clk_dlc == 8);
  KpTime t;
  CHECK(kp_clock_decode(u.clk, u.clk_dlc, t) && t.year == 2026 && t.mon == 12 && t.day == 19 && t.hour == 21 && t.min == 16 && t.sec == 5);
  CHECK(!kp_clock_decode(u.clk, 6, t));                                                    // zu kurz
  const uint8_t bad1[8] = { 25, 0, 0, 1, 0x10, 0xEA, 0x07 }, bad2[8] = { 1, 2, 3, 1, 0x00, 0xEA, 0x07 },
                bad3[8] = { 1, 2, 3, 1, 0x10, 0xFF, 0xFF };
  CHECK(!kp_clock_decode(bad1, 8, t) && !kp_clock_decode(bad2, 8, t) && !kp_clock_decode(bad3, 8, t));
}

// Mitschnitt: Auto wacht auf, 0x21A geht an, Fenster bleibt danach stehen. Datei lesen, als Text ausgeben.
static std::vector<uint8_t> g_file;
static bool file_read(uint32_t off, void *b, uint32_t n, void *) {
  if (off + n > g_file.size()) return false;
  memcpy(b, g_file.data() + off, n);
  return true;
}
static void text_line(const char *l, void *ctx) { ((std::string *)ctx)->append(l).append("\n"); }

static void test_capture() {
  CHECK(!cap_start(0, "1.12.15", 1000));                       // zu wenig Speicher
  CHECK(cap_start(1000, "1.12.15", cap_bytes_for(2048)));      // Fenster 2048 Frames
  CHECK(cap_recording() && !cap_ready() && !cap_size());
  uint32_t t = 1000;
  // 30 s Bus: 20 IDs je alle 50 ms, eine mit Zaehler (aendert sich jedes Mal), Licht aus
  for (int k = 0; k < 600; k++, t += 50) {
    for (int i = 0; i < 20; i++) {
      CarFrame f = { (uint32_t)(0x100 + i), 8, { (uint8_t)i, 0, 0, 0, 0, 0, 0, 0 } };
      if (i == 0) f.data[1] = (uint8_t)k;                      // Zaehler
      cap_frame(f, t);
    }
    cap_frame({ 0x21A, 2, { 0x00, 0x3C } }, t);
    cap_loop(t);
  }
  cap_frame({ 0x123, 2, { 0xAB, 0xCD } }, t);                  // neue ID kurz vor dem Ausloeser
  cap_frame({ 0x5E1, 8, { 0x60, 0xF1, 0x01, 0x02, 0x00, 0xFF, 0xFF, 0xFF } }, t + 5);   // Ausloeser
  uint32_t trig = t + 5 - 1000;
  for (int k = 0; k < 100 && cap_recording(); k++, t += 50) {
    cap_frame({ 0x21A, 2, { (uint8_t)(k < 10 ? 0x00 : 0x05), 0x3C } }, t + 10);
    cap_loop(t + 10);
  }
  CHECK(!cap_recording() && cap_ready() && cap_send_due());
  uint32_t sz = cap_size();
  CHECK(sz > sizeof(KcapHead));
  g_file.assign(sz, 0);
  CHECK(cap_read(0, g_file.data(), sz) && !cap_read(sz - 1, g_file.data(), 2));
  KcapHead h;
  memcpy(&h, g_file.data(), sizeof(h));
  CHECK(kcap_size(h) == sz && h.trig_kind == KT_5E1 && h.trig_ms == trig);
  CHECK(h.n_ids == 23 && h.n_win == 2048);                     // 20 + 0x21A + 0x123 + 0x5E1
  CHECK(h.dur_ms >= trig + CAP_AFTER_MS - 1000);
  // Ereignisse: 0x100 hoechstens CAP_CHANGES Aenderungen, 0x123 neu
  int ch100 = 0;
  bool saw123 = false;
  for (int i = 0; i < h.n_ev; i++) {
    KcapFrame f;
    memcpy(&f, g_file.data() + sizeof(KcapHead) + i * sizeof(KcapFrame), sizeof(f));
    if (f.id == 0x100 && f.kind == KK_CHANGE) ch100++;
    if (f.id == 0x123 && f.kind == KK_NEW) saw123 = true;
  }
  CHECK(ch100 == CAP_CHANGES && saw123);
  // Fenster: zeitlich sortiert, endet CAP_AFTER_MS nach dem Ausloeser
  KcapFrame a, z;
  uint32_t wo = sizeof(KcapHead) + h.n_ev * sizeof(KcapFrame);
  memcpy(&a, g_file.data() + wo, sizeof(a));
  memcpy(&z, g_file.data() + wo + (h.n_win - 1) * sizeof(z), sizeof(z));
  CHECK(a.t_ms < trig && z.t_ms >= trig && z.t_ms - trig <= CAP_AFTER_MS + 100);
  bool sorted = true;
  for (int i = 1; i < h.n_win; i++) {
    KcapFrame p, q;
    memcpy(&p, g_file.data() + wo + (i - 1) * sizeof(p), sizeof(p));
    memcpy(&q, g_file.data() + wo + i * sizeof(q), sizeof(q));
    if (q.t_ms < p.t_ms) sorted = false;
  }
  CHECK(sorted);
  std::string txt;
  CHECK(kcap_text(file_read, text_line, &txt, true));
  CHECK(txt.find("K-CAN-Modul 1.12.15") != std::string::npos && txt.find("5E1  [8]  60 F1 01 02 00 FF FF FF") != std::string::npos);
  CHECK(txt.find("123  [2]  AB CD") != std::string::npos && txt.find("0x5E1 60 F1") != std::string::npos);
  g_file[0] = 'X';                                             // ohne Kennung: keine Datei
  CHECK(!kcap_text(file_read, text_line, &txt, true));
  // ohne Ausloeser: von Hand beendet
  CHECK(cap_start(0, "x", cap_bytes_for(512)));
  cap_frame({ 0x100, 1, { 1 } }, 10);
  cap_stop(20, KT_STOP);
  KcapHead h2;
  CHECK(cap_read(0, (uint8_t *)&h2, sizeof(h2)) && h2.trig_kind == KT_STOP && h2.trig_ms == 0xFFFFFFFF && h2.n_win == 1);
  // Hoechstdauer
  CHECK(cap_start(0, "x", cap_bytes_for(512)));
  cap_loop(CAP_MAX_MS);
  CHECK(cap_ready() && cap_read(0, (uint8_t *)&h2, sizeof(h2)) && h2.trig_kind == KT_TIME);
  cap_free();
  CHECK(!cap_ready() && !cap_size());
  // Pakete: Groesse und Typ
  KpCapData d = {};
  kp_head(d.h, KP_CAP_DATA);
  d.len = KP_CAP_CHUNK;
  CHECK(kp_type((const uint8_t *)&d, sizeof(d)) == KP_CAP_DATA);
  d.len = KP_CAP_CHUNK + 1;
  CHECK(kp_type((const uint8_t *)&d, sizeof(d)) == 0);
  KpCapAck k = {};
  kp_head(k.h, KP_CAP_ACK);
  CHECK(kp_type((const uint8_t *)&k, sizeof(k)) == KP_CAP_ACK);
}

int main() {
  test_proto();
  test_car();
  test_lights();
  test_exec();
  test_capture();
  printf("%d Pruefungen, %d Fehler\n", n, bad);
  return bad ? 1 : 0;
}
