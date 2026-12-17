#!/bin/sh
# Rendert die Display-Ansichten am PC (LVGL 8.4) nach docs/display_*.png
#   LVGL=/pfad/zu/lvgl-8.4.0  LV_CONF=/pfad/zu/lv_conf.h  ./tools/render_dashboard.sh
# lv_conf.h: die aus dem Waveshare-Paket, mit groesserem LV_MEM_SIZE (z. B. 256 KB).
set -e
cd "$(dirname "$0")/.."
: "${LVGL:?LVGL=/pfad/zu/lvgl setzen}"
: "${LV_CONF:?LV_CONF=/pfad/zu/lv_conf.h setzen}"
B=$(mktemp -d)
D=dashboard/BMW_i3_Dashboard
cp "$LV_CONF" "$B/lv_conf.h"
# Arduino-String-Ersatz fuer die Platzhalter in render_dashboard.cpp
cat > "$B/Arduino.h" <<'EOF'
#pragma once
#include <string>
#include <cstdint>
#include <cstring>
struct String : std::string { using std::string::string; String(const std::string &s) : std::string(s) {} };
EOF
OBJ=""
for f in $(find "$LVGL/src" -name '*.c'); do
  o="$B/$(echo "$f" | md5sum | cut -c1-12).o"
  gcc -c -O1 -DLV_CONF_INCLUDE_SIMPLE -I"$B" -I"$LVGL" "$f" -o "$o"
  OBJ="$OBJ $o"
done
for f in $D/font_*.c; do
  o="$B/$(basename "$f" .c).o"
  gcc -c -O1 -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I"$B" -I"$LVGL" "$f" -o "$o"
  OBJ="$OBJ $o"
done
g++ -std=c++17 -O1 -DLV_CONF_INCLUDE_SIMPLE -I"$B" -I"$LVGL" -I"$LVGL/src" -include "$B/Arduino.h" \
  tools/render_dashboard.cpp $D/dashboard_ui.cpp $D/settings_ui.cpp $D/battery_widget.cpp $D/ui_lang.cpp $OBJ -o "$B/render"
"$B/render" "$B"
for n in parked drive charging details parked_en drive_en charging_en details_en; do
  python3 - "$B/display_$n.raw" "docs/display_$n.png" <<'EOF'
import sys
from PIL import Image
W, H = 368, 448
raw = open(sys.argv[1], 'rb').read()
img = Image.new('RGB', (W, H))
px = img.load()
for i in range(W * H):
    v = raw[2 * i] | (raw[2 * i + 1] << 8)
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    px[i % W, i // W] = (r * 255 // 31, g * 255 // 63, b * 255 // 31)
img.save(sys.argv[2])
EOF
done
echo "fertig: docs/display_*.png"
