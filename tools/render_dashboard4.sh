#!/bin/sh
# Rendert die Ansichten des 4-Zoll-Displays am PC (LVGL 8.4).
#   ./tools/fetch_display_libs.sh            (einmalig, legt lib_display4/ an)
#   ./tools/render_dashboard4.sh [Zielordner]   (Standard: docs, dort nur die Bilder fuer die README)
set -e
cd "$(dirname "$0")/.."
LVGL="${LVGL:-lib_display4/lvgl}"
LV_CONF="${LV_CONF:-lib_display4/lv_conf.h}"
OUT="${1:-}"
B="${BUILD:-$(mktemp -d)}"
D=dashboard/BMW_i3_Dashboard_4Zoll
mkdir -p "$B/lv"
# 64-Bit-Zeiger brauchen mehr Speicher, und am PC gibt es kein PSRAM
sed -E -e 's/(#define LV_MEM_SIZE ).*/\1(512U * 1024U)/' -e '/#define LV_MEM_POOL_(INCLUDE|ALLOC)/d' "$LV_CONF" > "$B/lv_conf.h"
cat > "$B/Arduino.h" <<'EOF'
#pragma once
#include <string>
#include <cstdint>
#include <cstring>
struct String : std::string { using std::string::string; String(const std::string &s) : std::string(s) {} };
EOF
F="-O1 -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I$B -I$LVGL"
if [ ! -f "$B/liblv.a" ]; then
  find "$LVGL/src" -name '*.c' | xargs -P "$(nproc)" -I{} sh -c 'gcc -c '"$F"' "$1" -o "'"$B"'/lv/$(echo "$1" | md5sum | cut -c1-12).o"' _ {}
  ar rcs "$B/liblv.a" "$B"/lv/*.o
fi
for f in $D/f4_*.c; do gcc -c $F "$f" -o "$B/$(basename "$f" .c).o"; done
g++ -std=c++17 -Wall $F -include "$B/Arduino.h" tools/render_dashboard4.cpp $D/ui4.cpp $D/ui4_settings.cpp \
  $D/ring_gauge.cpp $D/shared_ui_lang.cpp "$B"/f4_*.o "$B/liblv.a" -lm -o "$B/render"
"$B/render" "$B"
python3 - "$B" "$OUT" <<'EOF'
import glob, os, sys
from PIL import Image
b, out = sys.argv[1], sys.argv[2]
docs = "drive regen door door_all charging trip battery tires tires_red settings".split()
docs += [n + "_en" for n in docs]
for f in sorted(glob.glob(b + "/*.raw")):
    n = os.path.basename(f)[:-4]
    if not out and n not in docs:
        continue
    raw = open(f, "rb").read()
    img = Image.frombytes("RGB", (480, 480), raw, "raw", "BGR;16")
    img.save(f"{out or 'docs'}/display4_{n}.png")
EOF
echo fertig
