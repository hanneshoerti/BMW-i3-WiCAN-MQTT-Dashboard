#pragma once
/*
 * kcan_car.h - Bedeutung der K-CAN4-Nachrichten: Befehle und Fahrzeugzustand
 * ------------------------------------------------------------------------
 * Ohne Arduino-Abhaengigkeiten (am PC testbar, tools/test_kcan.cpp).
 */
#include <stdint.h>
#include "kcan_proto.h"

struct CarFrame {
  uint32_t id;
  uint8_t dlc;
  uint8_t data[8];
};

struct Car {
  uint8_t lock = KL_UNKNOWN, lock_raw = 0;
  uint32_t lock_ms = 0;          // letzte Nachricht (0 = nie)
  uint8_t doors = 0;
  bool doors_valid = false;
  bool clim_on = false, clim_valid = false;
  uint32_t clim_ms = 0;
  bool lights_on = false;
  uint32_t lights_ms = 0;
  uint8_t gear = 0;
  uint32_t gear_ms = 0;
  uint8_t clk[8] = {};           // Uhrzeit des Autos (0x2F8), roh
  uint8_t clk_dlc = 0;
  uint32_t clk_ms = 0;           // 0 = nie gesehen
};

// Nachricht auswerten. true = Zustand (Schloss, Tueren, Klima) hat sich geaendert
bool car_on_frame(Car &c, const CarFrame &f, uint32_t now);

// Frame zum Befehl, false = unbekannter Befehl
bool car_command_frame(uint8_t cmd, CarFrame &f);

// Fahrstufe frisch bekannt und nicht P?
bool car_not_parked(const Car &c, uint32_t now);

// Lichtzustand (0x21A) frisch bekannt? Die Nachricht kommt bei wachem Bus mehrmals pro Sekunde
bool car_lights_known(const Car &c, uint32_t now);

// Zustand vor dem Senden merken und danach pruefen, ob der Befehl gewirkt hat
struct CarBefore { bool lights_on; bool lights_known; uint32_t t; };
void car_before(const Car &c, CarBefore &b, uint32_t now);
bool car_confirmed(const Car &c, uint8_t cmd, const CarBefore &b);
