#pragma once
#include <Arduino.h>
struct WiFiClient {};
struct WiFiClass { void macAddress(uint8_t *m) { for (int i = 0; i < 6; i++) m[i] = 0xA0 + i; } };
extern WiFiClass WiFi;
