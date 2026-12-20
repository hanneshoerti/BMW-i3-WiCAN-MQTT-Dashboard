#!/bin/sh
# K-CAN-Modul am PC pruefen: gemeinsame Dateien gleich? Protokoll, Kopplung, Befehlsablauf.
set -e
cd "$(dirname "$0")/.."
for f in kcan_proto.h kcan_proto.cpp; do
  cmp firmware/BMW_i3_WiCAN/$f firmware/BMW_i3_KCAN/$f || { echo "$f ist in beiden Firmwares unterschiedlich"; exit 1; }
done
K=firmware/BMW_i3_KCAN
g++ -std=c++17 -Wall -Wextra -I$K tools/test_kcan.cpp $K/kcan_proto.cpp $K/kcan_car.cpp $K/kcan_exec.cpp $K/kcan_cap.cpp -lmbedcrypto -o "${TMPDIR:-/tmp}/test_kcan"
"${TMPDIR:-/tmp}/test_kcan"
