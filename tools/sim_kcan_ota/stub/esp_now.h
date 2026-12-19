#pragma once
#include <Arduino.h>
#define ESP_OK 0
typedef int esp_err_t;
struct esp_now_recv_info_t { const uint8_t *src_addr; };
enum esp_now_send_status_t { ESP_NOW_SEND_SUCCESS = 0, ESP_NOW_SEND_FAIL = 1 };
#define WIFI_IF_STA 0
struct esp_now_peer_info_t { uint8_t peer_addr[6]; int ifidx; int channel; };
typedef void (*esp_now_recv_cb_t)(const esp_now_recv_info_t *, const uint8_t *, int);
typedef void (*esp_now_send_cb_t)(const uint8_t *, esp_now_send_status_t);
esp_err_t esp_now_init();
esp_err_t esp_now_deinit();
esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t);
esp_err_t esp_now_register_send_cb(esp_now_send_cb_t);
inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t *) { return 0; }
inline esp_err_t esp_now_del_peer(const uint8_t *) { return 0; }
inline bool esp_now_is_peer_exist(const uint8_t *) { return true; }
esp_err_t esp_now_send(const uint8_t *mac, const uint8_t *d, size_t n);
