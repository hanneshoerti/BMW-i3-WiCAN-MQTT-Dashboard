#!/bin/sh
# Holt die Bibliotheken fuer das Display nach lib_display/ (fuer PlatformIO und GitHub Actions):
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
rm -rf "$T"
echo "Bibliotheken in $D/"
