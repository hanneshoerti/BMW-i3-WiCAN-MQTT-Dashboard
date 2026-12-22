#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <mutex>
#include <thread>
#include <chrono>
#include <deque>
#include <condition_variable>
#include <functional>
inline uint32_t millis() { using namespace std::chrono; static auto t0 = steady_clock::now(); return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - t0).count(); }
inline void delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
// strlcpy kommt aus glibc
class String {
 public:
  std::string s;
  String() {}
  String(const char *c) : s(c ? c : "") {}
  String(const std::string &x) : s(x) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  size_t length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
  bool startsWith(const char *p) const { return s.rfind(p, 0) == 0; }
  String substring(size_t a) const { return a < s.size() ? String(s.substr(a)) : String(); }
  String substring(size_t a, size_t b) const { return a < b && a < s.size() ? String(s.substr(a, b - a)) : String(); }
  bool endsWith(const char *p) const { size_t n = strlen(p); return s.size() >= n && !s.compare(s.size() - n, n, p); }
  String &operator+=(const String &o) { s += o.s; return *this; }
  String &operator+=(const char *o) { s += o; return *this; }
  String &operator+=(char c) { s += c; return *this; }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  bool operator==(const char *o) const { return s == o; }
  bool operator!=(const char *o) const { return s != o; }
};
inline String operator+(const String &a, const String &b) { return String(a.s + b.s); }
inline String operator+(const String &a, const char *b) { return String(a.s + b); }
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }
// FreeRTOS
#define pdTRUE 1
#define portMAX_DELAY 0xffffffff
struct SimQ { std::mutex m; std::condition_variable cv; std::deque<std::string> q; size_t sz, cap; };
typedef SimQ *QueueHandle_t;
inline QueueHandle_t xQueueCreate(int n, size_t sz) { auto *q = new SimQ; q->sz = sz; q->cap = n; return q; }
inline int xQueueSend(QueueHandle_t q, const void *it, uint32_t) { std::lock_guard<std::mutex> l(q->m); if (q->q.size() >= q->cap) return 0; q->q.emplace_back((const char *)it, q->sz); q->cv.notify_one(); return 1; }
inline int xQueueReceive(QueueHandle_t q, void *it, uint32_t) { std::unique_lock<std::mutex> l(q->m); q->cv.wait(l, [&] { return !q->q.empty(); }); memcpy(it, q->q.front().data(), q->sz); q->q.pop_front(); return 1; }
typedef std::recursive_mutex *SemaphoreHandle_t;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return new std::recursive_mutex; }
inline int xSemaphoreTake(SemaphoreHandle_t s, uint32_t) { s->lock(); return 1; }
inline int xSemaphoreGive(SemaphoreHandle_t s) { s->unlock(); return 1; }
extern thread_local int g_dev;
inline int xTaskCreate(void (*f)(void *), const char *, int, void *a, int, void *) { int d = g_dev; std::thread([=] { g_dev = d; f(a); }).detach(); return 1; }
struct portMUX_TYPE { std::mutex m; };
#define portMUX_INITIALIZER_UNLOCKED {}
#define portENTER_CRITICAL(x) (x)->m.lock()
#define portEXIT_CRITICAL(x) (x)->m.unlock()
struct SimRestart {};
struct EspClass { void restart() { throw SimRestart(); } };
extern EspClass ESP;
void log_event(const char *fmt, ...);
