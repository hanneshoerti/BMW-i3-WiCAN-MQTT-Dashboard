#pragma once
/*
 * board4.h - Waveshare ESP32-S3-Touch-LCD-4 (480 x 480), Version 3 und 4
 * ------------------------------------------------------------------------
 * Beide Versionen haben dasselbe Panel und dieselbe Pinbelegung, aber einen
 * anderen IO-Baustein. Er wird beim Start an seiner I2C-Adresse erkannt:
 *   V3  TCA9554   0x20   Backlight nur an/aus -> Helligkeit per Software
 *   V4  CH32V003  0x24   Backlight per PWM dimmbar
 */
#include <Arduino.h>
#include "lvgl.h"

enum board_t { BOARD_UNKNOWN, BOARD_V3, BOARD_V4 };

board_t board_begin(bool flipped);          // IO-Baustein, Panel, Touch, LVGL-Treiber
const char *board_name();
bool board_has_touch();
bool board_soft_dim();                      // true = Backlight nicht dimmbar
void board_set_brightness(int percent);     // 5..100
void board_set_backlight(bool on);
void board_set_flipped(bool flipped);
uint32_t board_last_touch_ms();
