#pragma once
#include <Arduino.h>

// Kleines Ereignisprotokoll (seriell und auf der Wartungsseite)
void mlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int mlog_count();
String mlog_line(int i);   // 0 = neuester Eintrag
