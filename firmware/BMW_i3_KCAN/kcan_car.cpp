/*
 * kcan_car.cpp - siehe kcan_car.h
 * ------------------------------------------------------------------------
 * Befehle: am BMW i3 94 Ah (2017) durch Senden bestaetigt (16.12.2026).
 * Andere Baujahre / Softwarestaende koennen abweichen.
 */
#include "kcan_car.h"
#include <string.h>

#define ID_REMOTE    0x3A3   // Ver-/Entriegeln
#define ID_CLIMATE   0x2A2   // Standklimatisierung
#define ID_FLASH     0x5E1   // Lichthupe
#define ID_DOORS     0x2FC   // Schloss, Tueren, Klappen
#define ID_LIGHTS    0x21A   // Aussenlicht
#define ID_GEAR      0x3F9   // Fahrstufe
#define ID_CLIM_ST   0x2F0   // Status der Standklimatisierung (aus eigenem Mitschnitt, vermutet)
#define ID_CLOCK     0x2F8   // Uhrzeit und Datum (aus eigenem Mitschnitt, vermutet)

bool car_command_frame(uint8_t cmd, CarFrame &f) {
  static const struct { uint8_t cmd; CarFrame f; } CMDS[] = {
    { KC_UNLOCK,  { ID_REMOTE,  2, { 0xC8, 0xFF } } },
    { KC_LOCK,    { ID_REMOTE,  2, { 0xD0, 0xFF } } },
    { KC_CLIMATE, { ID_CLIMATE, 2, { 0x00, 0xF2 } } },
    { KC_FLASH,   { ID_FLASH,   8, { 0x60, 0xF1, 0x01, 0x02, 0x00, 0xFF, 0xFF, 0xFF } } },
  };
  for (const auto &c : CMDS)
    if (c.cmd == cmd) { f = c.f; return true; }
  return false;
}

static uint8_t lock_state(uint8_t raw, uint8_t prev) {
  switch (raw) {
    case 0x82: case 0x84: case 0x22: return KL_LOCKED;     // 0x84 stand vor dem Entriegeln da
    case 0x81: case 0x12:            return KL_UNLOCKED;
    case 0x83:                       return KL_DRIVER;
    case 0x21: case 0x11:            return prev;          // gerade in Bewegung
    default:                         return KL_UNKNOWN;
  }
}

bool car_on_frame(Car &c, const CarFrame &f, uint32_t now) {
  if (!now) now = 1;
  switch (f.id) {
    case ID_DOORS: {
      if (f.dlc < 3) return false;
      uint8_t l = lock_state(f.data[0], c.lock);
      uint8_t d = 0;
      if (f.data[1] & 0x01) d |= KD_FL;
      if (f.data[1] & 0x04) d |= KD_FR;
      if (f.data[1] & 0x10) d |= KD_RL;
      if (f.data[1] & 0x40) d |= KD_RR;
      if (f.data[2] & 0x01) d |= KD_TRUNK;
      if (f.data[2] & 0x04) d |= KD_HOOD;
      bool ch = l != c.lock || d != c.doors || !c.doors_valid;
      c.lock = l;
      c.lock_raw = f.data[0];
      c.lock_ms = now;
      c.doors = d;
      c.doors_valid = true;
      return ch;
    }
    case ID_CLIM_ST: {
      if (f.dlc < 1) return false;
      bool on = f.data[0] & 0x40;            // 35 DD F0 = aus, 75 EE F8 = laeuft
      bool ch = on != c.clim_on || !c.clim_valid;
      c.clim_on = on;
      c.clim_valid = true;
      c.clim_ms = now;
      return ch;
    }
    case ID_LIGHTS:
      if (f.dlc < 1) return false;
      c.lights_on = f.data[0] & 0x05;
      c.lights_ms = now;
      return false;
    case ID_CLOCK:
      c.clk_dlc = f.dlc > 8 ? 8 : f.dlc;
      for (int i = 0; i < 8; i++) c.clk[i] = i < c.clk_dlc ? f.data[i] : 0;
      c.clk_ms = now;
      return false;
    case ID_GEAR:
      if (f.dlc < 7) return false;
      c.gear = f.data[6];
      c.gear_ms = now;
      return false;
  }
  return false;
}

bool car_not_parked(const Car &c, uint32_t now) {
  if (!c.gear_ms || now - c.gear_ms > 5000) return false;
  return c.gear == 0xC2 || c.gear == 0xC1 || c.gear == 0xC5;   // R, N, D
}

bool car_lights_known(const Car &c, uint32_t now) { return c.lights_ms && now - c.lights_ms < 3000; }

void car_before(const Car &c, CarBefore &b, uint32_t now) {
  b.lights_known = car_lights_known(c, now);
  b.lights_on = b.lights_known && c.lights_on;
  b.t = now;
}

// "a liegt nach b", auch beim Ueberlauf von millis()
static bool after(uint32_t a, uint32_t b) { return a && (int32_t)(a - b) > 0; }

bool car_confirmed(const Car &c, uint8_t cmd, const CarBefore &b) {
  switch (cmd) {
    case KC_LOCK:    return after(c.lock_ms, b.t) && c.lock == KL_LOCKED;
    case KC_UNLOCK:  return after(c.lock_ms, b.t) && (c.lock == KL_UNLOCKED || c.lock == KL_DRIVER);
    case KC_CLIMATE: return after(c.clim_ms, b.t) && c.clim_on;
    case KC_FLASH:   return !b.lights_on && after(c.lights_ms, b.t) && c.lights_on;
  }
  return false;
}
