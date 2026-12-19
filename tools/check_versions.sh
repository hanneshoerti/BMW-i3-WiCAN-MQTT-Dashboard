#!/bin/sh
# Alle Firmwares tragen dieselbe Versionsnummer (Haupt-Adapter, K-CAN-Modul, beide Displays).
# Optional: erwartete Nummer als Argument, z. B. der Release-Tag (v1.12.8 oder 1.12.8).
set -e
cd "$(dirname "$0")/.."
get() { sed -n "s/^#define $2 \"\\([^\"]*\\)\".*/\\1/p" "$1"; }
W=$(get firmware/BMW_i3_WiCAN/version.h FW_VERSION)
K=$(get firmware/BMW_i3_KCAN/version.h FW_VERSION)
D=$(get dashboard/BMW_i3_Dashboard/wifi_link_wican.h DISP_FW_VERSION)
echo "Haupt-Adapter $W, K-CAN-Modul $K, Displays $D"
if [ -z "$W" ] || [ "$W" != "$K" ] || [ "$W" != "$D" ]; then
  echo "FEHLER: Versionen unterschiedlich" >&2
  exit 1
fi
if [ -n "$1" ] && [ "${1#v}" != "$W" ]; then
  echo "FEHLER: Release $1, Firmware aber $W" >&2
  exit 1
fi
echo "ok"
