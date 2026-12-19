#!/bin/sh
# Erzeugt aus den PlatformIO-Builds die fertigen Dateien in bin/:
#   bmw_i3_wican_ota.bin        Update ueber die Weboberflaeche
#   bmw_i3_wican_full.bin       komplettes Image fuer USB (0x0)
#   bmw_i3_kcan_ota.bin         K-CAN-Modul (Ruecksitzbank): Update ueber eine Weboberflaeche
#   bmw_i3_kcan_full.bin        K-CAN-Modul: komplettes Image fuer USB (0x0)
#   bmw_i3_dashboard_full.bin   Display 1,8 Zoll, komplettes Image fuer USB (0x0), falls gebaut
#   bmw_i3_dashboard_ota.bin    Display 1,8 Zoll, Update ueber die Weboberflaeche des WiCAN (ab 1.12.4)
#   bmw_i3_dashboard4_full.bin  Display 4 Zoll, komplettes Image fuer USB (0x0), falls gebaut
#   bmw_i3_dashboard4_ota.bin   Display 4 Zoll, Update ueber die Weboberflaeche des WiCAN (ab 1.12.4)
set -e
cd "$(dirname "$0")/.."
PKG="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages"
ESPTOOL="python3 $PKG/tool-esptoolpy/esptool.py"
BOOT_APP0="$PKG/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
mkdir -p bin

for e in wican kcan; do
  B=.pio/build/$e
  cp $B/firmware.bin bin/bmw_i3_${e}_ota.bin
  $ESPTOOL --chip esp32c3 merge_bin -o bin/bmw_i3_${e}_full.bin --flash_mode keep --flash_freq keep --flash_size keep \
    0x0 $B/bootloader.bin 0x8000 $B/partitions.bin 0xd000 "$BOOT_APP0" 0x10000 $B/firmware.bin >/dev/null
done

for e in dashboard dashboard4; do
  B=.pio/build/$e
  if [ -f $B/firmware.bin ]; then
    cp $B/firmware.bin bin/bmw_i3_${e}_ota.bin
    $ESPTOOL --chip esp32s3 merge_bin -o bin/bmw_i3_${e}_full.bin --flash_mode keep --flash_freq keep --flash_size keep \
      0x0 $B/bootloader.bin 0x8000 $B/partitions.bin 0xe000 "$BOOT_APP0" 0x10000 $B/firmware.bin >/dev/null
  fi
done

(cd bin && sha256sum *.bin > SHA256SUMS.txt && cat SHA256SUMS.txt)
