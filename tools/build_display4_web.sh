#!/bin/sh
# Uebersetzt die Oberflaeche des 4-Zoll-Displays mit Emscripten fuer die Online-Demo (eine Datei, WebAssembly eingebettet).
#   sudo apt-get install emscripten          (einmalig)
#   ./tools/fetch_display_libs.sh            (einmalig, legt lib_display4/ an)
#   ./tools/build_display4_web.sh ziel.js    (ruft tools/build_demo.py auf)
set -e
cd "$(dirname "$0")/.."
OUT="${1:?Zieldatei fehlt}"
L=lib_display4
D=dashboard/BMW_i3_Dashboard_4Zoll
B="${BUILD:-$(mktemp -d)}"
command -v emcc >/dev/null || { echo "emcc fehlt: sudo apt-get install emscripten" >&2; exit 1; }
[ -d "$L/lvgl" ] || { echo "$L fehlt: ./tools/fetch_display_libs.sh" >&2; exit 1; }
mkdir -p "$B/lv" "$(dirname "$OUT")"
sed -E '/#define LV_MEM_POOL_(INCLUDE|ALLOC)/d' "$L/lv_conf.h" > "$B/lv_conf.h"      # im Browser gibt es kein PSRAM
cat > "$B/Arduino.h" <<'EOT'
#pragma once
#include <string>
#include <cstdint>
#include <cstring>
struct String : std::string { using std::string::string; String(const std::string &s) : std::string(s) {} };
EOT
F="-O2 -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I$B -I$L/lvgl"
if [ ! -f "$B/liblv.a" ]; then
  emcc -c -xc /dev/null -o "$B/warm.o"      # legt die Systembibliotheken an, bevor parallel uebersetzt wird
  find "$L/lvgl/src" -name '*.c' | xargs -P "$(nproc)" -I{} sh -c 'emcc -c '"$F"' "$1" -o "'"$B"'/lv/$(echo "$1" | md5sum | cut -c1-12).o"' _ {}
  emar rcs "$B/liblv.a" "$B"/lv/*.o
fi
for f in "$D"/f4_*.c; do echo "$f"; done | xargs -P "$(nproc)" -I{} sh -c 'emcc -c '"$F"' "$1" -o "'"$B"'/$(basename "$1" .c).o"' _ {}
em++ -std=c++17 -Wall $F -include "$B/Arduino.h" tools/demo_display4/main.cpp "$D/ui4.cpp" "$D/ui4_settings.cpp" \
  "$D/ring_gauge.cpp" "$D/shared_ui_lang.cpp" "$B"/f4_*.o "$B/liblv.a" -o "$OUT" \
  -s SINGLE_FILE=1 -s MODULARIZE=1 -s EXPORT_NAME=Display4 -s ENVIRONMENT=web -s FILESYSTEM=0 \
  -s EXPORTED_RUNTIME_METHODS=cwrap,HEAPU8
echo "$OUT: $(wc -c < "$OUT") Byte"
