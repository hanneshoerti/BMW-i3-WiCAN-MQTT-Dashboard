#pragma once
// wie bei sim_kcan_ota, aber mit stellbarer Uhr
#define millis sim_real_millis
#define delay sim_real_delay
#include "../../sim_kcan_ota/stub/Arduino.h"
#undef millis
#undef delay
extern uint32_t g_ms;
inline uint32_t millis() { return g_ms; }
inline void delay(uint32_t ms) { g_ms += ms; }
