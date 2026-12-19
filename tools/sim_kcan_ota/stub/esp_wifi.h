#pragma once
#include "esp_now.h"
#define WIFI_PS_NONE 0
#define WIFI_SECOND_CHAN_NONE 0
#define WIFI_COUNTRY_POLICY_MANUAL 1
struct wifi_country_t { char cc[3]; int schan, nchan, policy; };
inline int esp_wifi_start() { return 0; } inline int esp_wifi_stop() { return 0; }
inline int esp_wifi_set_ps(int) { return 0; } inline int esp_wifi_set_max_tx_power(int) { return 0; }
inline int esp_wifi_set_channel(int, int) { return 0; } inline int esp_wifi_set_country(const wifi_country_t *) { return 0; }
