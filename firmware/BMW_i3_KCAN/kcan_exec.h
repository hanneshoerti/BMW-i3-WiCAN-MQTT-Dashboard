#pragma once
/*
 * kcan_exec.h - Ablauf eines Befehls: pruefen, senden, Wirkung abwarten
 * ------------------------------------------------------------------------
 * Ohne Arduino-Abhaengigkeiten (am PC testbar, tools/test_kcan.cpp).
 *
 * Wacher Bus:        genau ein Frame, danach auf die Wirkung warten.
 * Schlafender Bus:   der CAN-Controller wiederholt den Frame, bis ein Steuergeraet wach ist
 *                    und quittiert. Bleibt die Wirkung aus (das BDC war noch nicht so weit),
 *                    wird hoechstens zweimal neu gesendet.
 */
#include <stdint.h>
#include "kcan_car.h"

struct ExecIo {
  bool (*send)(const CarFrame &f);   // Bus in den Normalmodus schalten und Frame uebergeben
  void (*listen)();                  // zurueck auf reines Mithoeren
};

struct ExecBus {
  bool awake;      // gerade lesbare Frames
  bool bad;        // Verkehr, aber nichts lesbar
  bool tx_done;    // letzter Frame wurde quittiert
};

struct Exec {
  enum Phase : uint8_t { IDLE, CHECK, TX, EFFECT, LINGER } phase = IDLE;
  uint8_t cmd = 0, result = KR_NONE, tries = 0;
  uint32_t id = 0, t = 0;
  bool was_awake = false;
  CarBefore before = {};
};

// Befehl uebernehmen. false = es laeuft noch einer
bool exec_start(Exec &e, uint8_t cmd, uint32_t id, uint32_t now);
void exec_loop(Exec &e, const Car &car, const ExecBus &bus, const ExecIo &io, uint32_t now);
bool exec_running(const Exec &e);    // Ergebnis steht noch aus
bool exec_active(const Exec &e);     // ... oder der Bus laeuft noch im Normalmodus nach
