#pragma once
#include <Arduino.h>
#define mlog(...) do { printf("[Modul %6u] ", millis()); printf(__VA_ARGS__); printf("\n"); } while (0)
