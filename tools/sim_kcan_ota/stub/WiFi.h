#pragma once
#include "esp_wifi.h"
#define WIFI_STA 1
struct WiFiClass { void persistent(bool) {} void mode(int) {} };
extern WiFiClass WiFi;
