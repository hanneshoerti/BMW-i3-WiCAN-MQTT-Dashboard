#pragma once
#include <Arduino.h>
#include <map>
#include <vector>
extern std::map<std::string, std::vector<uint8_t>> g_prefs[2];
struct Preferences {
  std::string ns;
  bool begin(const char *n, bool) { ns = n; return true; }
  void end() {}
  std::map<std::string, std::vector<uint8_t>> &M() { return g_prefs[g_dev]; }
  std::string k(const char *x) { return ns + "/" + x; }
  size_t getBytesLength(const char *x) { auto i = M().find(k(x)); return i == M().end() ? 0 : i->second.size(); }
  size_t getBytes(const char *x, void *b, size_t n) { auto &v = M()[k(x)]; memcpy(b, v.data(), n < v.size() ? n : v.size()); return n; }
  void putBytes(const char *x, const void *b, size_t n) { M()[k(x)] = std::vector<uint8_t>((const uint8_t *)b, (const uint8_t *)b + n); }
  uint8_t getUChar(const char *x, uint8_t d) { auto i = M().find(k(x)); return i == M().end() ? d : i->second[0]; }
  void putUChar(const char *x, uint8_t v) { putBytes(x, &v, 1); }
  uint32_t getUInt(const char *x, uint32_t d) { auto i = M().find(k(x)); if (i == M().end()) return d; uint32_t v; memcpy(&v, i->second.data(), 4); return v; }
  void putUInt(const char *x, uint32_t v) { putBytes(x, &v, 4); }
  void remove(const char *x) { M().erase(k(x)); }
  void clear() { M().clear(); }
};
