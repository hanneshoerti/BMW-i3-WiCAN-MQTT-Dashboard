#pragma once
// Broker im Speicher: behaelt retained Werte, zaehlt Nachrichten, prueft die Puffergroesse
#include <Arduino.h>
#include <map>
#include <set>
#include <vector>
struct Broker {
  std::map<std::string, std::string> kept;
  std::vector<std::pair<std::string, std::string>> sent;
  std::set<std::string> subs;
  std::string will;
  size_t max_packet = 0;
  bool too_big = false, up = false;
};
extern Broker B;
struct PubSubClient {
  size_t buf = 256;
  void (*cb)(char *, uint8_t *, unsigned int) = nullptr;
  PubSubClient(WiFiClient &) {}
  void setServer(const char *, uint16_t) {}
  void setBufferSize(size_t n) { buf = n; }
  void setKeepAlive(int) {}
  void setCallback(void (*f)(char *, uint8_t *, unsigned int)) { cb = f; }
  bool connect(const char *, const char *, const char *, const char *w, int, bool, const char *) { B.will = w; B.up = true; B.subs.clear(); return true; }
  bool connected() { return B.up; }
  void disconnect() { B.up = false; }
  int state() { return 0; }
  bool loop() { return true; }
  bool subscribe(const char *t) { B.subs.insert(t); return true; }
  bool publish(const char *t, const char *p, bool) {
    size_t n = strlen(t) + strlen(p) + 7;
    if (n > B.max_packet) B.max_packet = n;
    if (n > buf) { B.too_big = true; return false; }
    B.sent.push_back({ t, p });
    if (*p) B.kept[t] = p; else B.kept.erase(t);
    return true;
  }
  // Nachricht vom Broker, Speicherbild wie in PubSubClient (is_retained liest das Kopfbyte vor dem Topic)
  void deliver(const std::string &t, const std::string &p, bool retained) {
    size_t rest = 2 + t.size() + p.size();
    std::vector<uint8_t> b;
    b.push_back(0x30 | (retained ? 1 : 0));
    if (rest < 128) b.push_back(rest); else { b.push_back(rest % 128 | 0x80); b.push_back(rest / 128); }
    b.push_back(t.size() & 0xFF);          // Laenge um 1 Byte nach vorn verschoben, danach Topic mit Nullbyte
    b.insert(b.end(), t.begin(), t.end());
    size_t at = b.size() - t.size();
    b.push_back(0);
    size_t pat = b.size();
    b.insert(b.end(), p.begin(), p.end());
    b.push_back(0);
    cb((char *)&b[at], &b[pat], p.size());
  }
};
