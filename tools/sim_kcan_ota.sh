#!/bin/sh
# Firmware-Update des K-CAN-Moduls ueber Funk am PC durchspielen (beide Seiten echt, Funk simuliert).
# Die Dateien in tools/sim_kcan_ota/stub ersetzen Arduino, ESP-NOW, Flash und FreeRTOS.
set -e
cd "$(dirname "$0")/.."
T="${TMPDIR:-/tmp}/sim_kcan_ota"
rm -rf "$T" && mkdir -p "$T"
cp firmware/BMW_i3_WiCAN/kcan_link.cpp firmware/BMW_i3_WiCAN/kcan_link.h "$T/"
cp firmware/BMW_i3_KCAN/kcan_radio.cpp firmware/BMW_i3_KCAN/kcan_radio.h firmware/BMW_i3_KCAN/kcan_proto.h firmware/BMW_i3_KCAN/kcan_proto.cpp "$T/"
cp tools/sim_kcan_ota/sim.cpp "$T/"
g++ -std=c++17 -O1 -Wall -Itools/sim_kcan_ota/stub -I"$T" "$T/sim.cpp" "$T/kcan_link.cpp" "$T/kcan_radio.cpp" "$T/kcan_proto.cpp" \
  -lmbedcrypto -lpthread -o "$T/sim"
"$T/sim" | grep -v "Update: [0-9]* %"
