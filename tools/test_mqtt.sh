#!/bin/sh
# MQTT-Baum und Befehle am PC pruefen (echtes mqtt_link.cpp gegen einen Broker im Speicher).
set -e
cd "$(dirname "$0")/.."
W=firmware/BMW_i3_WiCAN
g++ -std=c++17 -Wall -Itools/test_mqtt/stub -I$W tools/test_mqtt/test.cpp $W/i3_protocol.cpp -o "${TMPDIR:-/tmp}/test_mqtt"
"${TMPDIR:-/tmp}/test_mqtt"
