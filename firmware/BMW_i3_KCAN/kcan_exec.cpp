/*
 * kcan_exec.cpp - siehe kcan_exec.h
 */
#include "kcan_exec.h"

#define CHECK_MS      600     // so lange zuhoeren, bevor der Bus als schlafend gilt
#define TX_MS         5000    // so lange darf das Aufwachen dauern
#define EFFECT_MS     5000    // Wirkung (Schloss, Licht)
#define EFFECT_CLIM   9000    // Klimatisierung laeuft langsamer an
#define LINGER_MS     8000    // danach im Normalmodus bleiben (Frames quittieren, bis alle wach sind)
#define MAX_TRIES     3

bool exec_running(const Exec &e) { return e.result == KR_RUNNING; }
bool exec_active(const Exec &e) { return e.phase != Exec::IDLE; }

static void finish(Exec &e, uint8_t result, bool linger, const ExecIo &io, uint32_t now) {
  e.result = result;
  e.t = now;
  if (linger) {
    e.phase = Exec::LINGER;
  } else {
    e.phase = Exec::IDLE;
    io.listen();
  }
}

bool exec_start(Exec &e, uint8_t cmd, uint32_t id, uint32_t now) {
  if (exec_running(e)) return false;
  e.cmd = cmd;
  e.id = id;
  e.result = KR_RUNNING;
  e.phase = Exec::CHECK;
  e.tries = 0;
  e.t = now;
  return true;
}

static void transmit(Exec &e, const Car &car, const ExecIo &io, uint32_t now) {
  CarFrame f;
  if (!car_command_frame(e.cmd, f)) { finish(e, KR_UNSUPPORTED, false, io, now); return; }
  if (e.tries == 0) car_before(car, e.before, now);
  e.tries++;
  e.t = now;
  e.phase = Exec::TX;
  if (!io.send(f)) finish(e, KR_NO_ACK, false, io, now);
}

void exec_loop(Exec &e, const Car &car, const ExecBus &bus, const ExecIo &io, uint32_t now) {
  uint32_t dt = now - e.t;
  switch (e.phase) {
    case Exec::IDLE:
      break;

    case Exec::CHECK:
      if (car_not_parked(car, now)) { finish(e, KR_DRIVING, false, io, now); break; }
      if (bus.awake) {
        e.was_awake = true;
        transmit(e, car, io, now);
      } else if (dt >= CHECK_MS) {
        // Verkehr, der nicht lesbar ist: High/Low vertauscht oder falsche Bitrate. Dann nie senden.
        if (bus.bad) { finish(e, KR_BUS_ERROR, false, io, now); break; }
        e.was_awake = false;
        transmit(e, car, io, now);
      }
      break;

    case Exec::TX:
      if (bus.tx_done) {
        e.phase = Exec::EFFECT;
        e.t = now;
      } else if (dt >= TX_MS) {
        finish(e, KR_NO_ACK, false, io, now);
      }
      break;

    case Exec::EFFECT:
      if (car_confirmed(car, e.cmd, e.before)) {
        finish(e, KR_CONFIRMED, true, io, now);
      } else if (dt >= (e.cmd == KC_CLIMATE ? EFFECT_CLIM : EFFECT_MS)) {
        // Nur nach einem Start aus dem Schlaf wiederholen: bei wachem Bus reicht ein Frame,
        // und beim Entriegeln koennte ein zweiter die uebrigen Tueren oeffnen.
        if (!e.was_awake && e.tries < MAX_TRIES && !car_not_parked(car, now)) transmit(e, car, io, now);
        else finish(e, KR_SENT, true, io, now);
      }
      break;

    case Exec::LINGER:
      if (dt >= LINGER_MS) {
        e.phase = Exec::IDLE;
        io.listen();
      }
      break;
  }
}
