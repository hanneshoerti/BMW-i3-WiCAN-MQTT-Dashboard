#pragma once
#include <random>
#include <cstdint>
inline uint32_t esp_random() { static thread_local std::mt19937 g(std::random_device{}()); return g(); }
inline void esp_fill_random(void *b, size_t n) { for (size_t i = 0; i < n; i++) ((uint8_t *)b)[i] = esp_random(); }
