#pragma once
bool net_in_standby(); bool net_standby_recent();
#include <stdint.h>
bool net_car_time(int year, int mon, int day, int hour, int min, int sec, uint32_t age_ms);
