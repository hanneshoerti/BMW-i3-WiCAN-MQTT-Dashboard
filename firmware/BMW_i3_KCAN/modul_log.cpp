#include "modul_log.h"
#include <stdarg.h>

#define LINES 40
static char s_l[LINES][110];
static int s_head = 0, s_n = 0;

void mlog(const char *fmt, ...) {
  char m[88];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(m, sizeof(m), fmt, ap);
  va_end(ap);
  unsigned long s = millis() / 1000;
  snprintf(s_l[s_head], sizeof(s_l[0]), "%02lu:%02lu:%02lu  %s", s / 3600, s / 60 % 60, s % 60, m);
  Serial.println(s_l[s_head]);    // eingebauter USB des C3 (falls direkt angeschlossen)
  Serial0.println(s_l[s_head]);   // UART0: beim WiCAN-USB haengt hier der USB-Seriell-Chip (CH343)
  s_head = (s_head + 1) % LINES;
  if (s_n < LINES) s_n++;
}

int mlog_count() { return s_n; }
String mlog_line(int i) { return (i < 0 || i >= s_n) ? String() : String(s_l[(s_head - 1 - i + LINES) % LINES]); }
