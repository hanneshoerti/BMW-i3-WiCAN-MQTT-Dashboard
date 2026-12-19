#pragma once
#include <Arduino.h>
#include <vector>
struct UpdateClass {
  std::vector<uint8_t> got; size_t want = 0; bool on = false;
  bool begin(size_t n) { got.clear(); want = n; on = true; return n < 1740 * 1024; }
  size_t write(const uint8_t *d, size_t n) { if (!on) return 0; got.insert(got.end(), d, d + n); return n; }
  bool end(bool);   // in sim.cpp: Pruefsumme = Vergleich mit dem Original
  void abort() { on = false; got.clear(); }
};
extern UpdateClass Update;
