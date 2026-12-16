#!/bin/sh
# Holt die Bibliotheken fuer die Displays nach lib_display/ und lib_display4/ (fuer PlatformIO und GitHub Actions):
#   Waveshare-Paket (GFX, DriveBus, XCA9554, BusIO, lvgl 8.4, XPowersLib, lv_conf.h) + ArduinoJson 7
set -e
cd "$(dirname "$0")/.."
D=lib_display
rm -rf "$D" && mkdir -p "$D"
T=$(mktemp -d)
git clone -q --depth 1 https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8.git "$T/ws"
W="$T/ws/examples/arduino/libraries"
for l in Adafruit_BusIO Adafruit_XCA9554 Arduino_DriveBus GFX_Library_for_Arduino lvgl XPowersLib; do
  cp -r "$W/$l" "$D/"
done
cp "$W/lv_conf.h" "$D/lv_conf.h"
git clone -q --depth 1 -b v7.2.1 https://github.com/bblanchon/ArduinoJson.git "$D/ArduinoJson"

# 4-Zoll-Display (ESP32-S3-Touch-LCD-4): GFX und lvgl 8.4 aus dem Zweig V3.0 (passt auch fuer V4)
D4=lib_display4
rm -rf "$D4" && mkdir -p "$D4"
git clone -q --depth 1 -b V3.0 https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4.git "$T/ws4"
W="$T/ws4/examples/Arduino-v3.1.3/libraries"
cp -r "$W/GFX_Library_for_Arduino" "$W/lvgl" "$D4/"
cp -r "$D/ArduinoJson" "$D4/"
# LVGL-Speicher ins PSRAM: der interne Speicher wird fuer WLAN und das RGB-Panel gebraucht
sed -E -e 's|^( *#define LV_MEM_SIZE ).*|\1(160U * 1024U)|' \
       -e 's|^( *)#undef LV_MEM_POOL_INCLUDE|\1#define LV_MEM_POOL_INCLUDE "esp32-hal-psram.h"|' \
       -e 's|^( *)#undef LV_MEM_POOL_ALLOC|\1#define LV_MEM_POOL_ALLOC ps_malloc|' \
       "$W/lv_conf.h" > "$D4/lv_conf.h"
grep -q "LV_MEM_POOL_ALLOC ps_malloc" "$D4/lv_conf.h"
rm -rf "$T"
echo "Bibliotheken in $D/ und $D4/"
