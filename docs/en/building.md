# Building and how it works

**English** · [Deutsch](../bauen.md) · [Back to the overview](../../README.md)

## PlatformIO

```
pip install platformio
pio run -e wican                 # main adapter
pio run -e wican -t upload       # flash over USB
pio run -e kcan                  # K-CAN module (remote functions)

./tools/fetch_display_libs.sh    # once: libraries for the displays
pio run -e dashboard             # 1.8 inch display
pio run -e dashboard4            # 4 inch display

./tools/make_bins.sh             # ready-made files in bin/
```

GitHub Actions builds all firmwares and runs the tests on every pull request and every push to `main`. For a release it attaches the ready-made files.

## Arduino IDE

| | Main adapter | K-CAN module |
|---|---|---|
| Sketch folder | `firmware/BMW_i3_WiCAN` | `firmware/BMW_i3_KCAN` |
| Board | ESP32C3 Dev Module | ESP32C3 Dev Module |
| USB CDC On Boot | Enabled | Enabled |
| Flash Size | 4 MB | 4 MB |
| Libraries | PubSubClient | none |

Use the *esp32* board package by Espressif, 3.1 or newer. The `partitions.csv` in the sketch folder is used automatically.

### Displays

Sketch folder [`dashboard/BMW_i3_Dashboard`](../../dashboard/BMW_i3_Dashboard) (1.8 inch):

1. Libraries **lvgl 8.4.0** (not 9.x), **ArduinoJson 7** and **XPowersLib**, plus *GFX Library for Arduino*, *Arduino_DriveBus*, *Adafruit XCA9554* and
   *Adafruit BusIO* from the [Waveshare package](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8) (`examples/arduino/libraries`).
2. Copy `lv_conf.h` from the same folder to `Arduino/libraries/`.
3. Board *ESP32S3 Dev Module*, flash 16 MB, PSRAM *OPI PSRAM*, USB Mode *Hardware CDC and JTAG*.
4. Check the hotspot name and password in `dashboard_config.h`, then upload.

The 4 inch display is best built with PlatformIO.

## Your own adapter

The firmware is made for the MeatPi WiCAN-OBD but is not tied to it. An ESP32-C3 with a CAN transceiver (3.3 V, e.g. SN65HVD230) should be enough.
**Nobody has tried this yet**, so reports are welcome.

- OBD pin 6 = CAN high, pin 14 = CAN low, pins 4/5 = ground, pin 16 = permanent 12 V (through a voltage converter)
- Adjust the pins in [`hw_wican.h`](../../firmware/BMW_i3_WiCAN/hw_wican.h)
- 12 V measurement: a voltage divider on an ADC pin, then adjust `VBAT_DIVIDER` and `VBAT_OFFSET_V`. Without it the adapter cannot tell whether the car is awake
  and does not poll anything.
- Other ESP32 chips with built-in CAN (e.g. the ESP32-S3) also need their own PlatformIO environment.

## How it works

On the OBD port, the i3 answers BMW diagnostic requests with *extended addressing*: the first data byte of every CAN frame is the address of the control unit. The
original C3 firmware emulates an ELM327 and cannot do this. This firmware drives the CAN controller directly, builds the requests itself and reassembles multi-part
responses (ISO-TP). The identifiers are listed in [protocol.md](protocol.md).

```
firmware/BMW_i3_WiCAN/              main adapter on the OBD port
  i3_protocol.*   identifiers, conversions, ISO-TP (no Arduino, testable on a PC)
  i3_can.*        CAN driver, polling schedule, value store
  power.*         12 V measurement, car awake/asleep, sleep mode, standby
  net.*           hotspot, home Wi-Fi, setup page, mDNS, time
  mqtt_link.*     MQTT, Home Assistant discovery, commands
  web_ui.*        web interface and JSON API
  kcan_link.*     radio link to the K-CAN module
  kcan_proto.*    radio protocol (identical in both firmwares)
firmware/BMW_i3_KCAN/               K-CAN module under the rear seat
  kcan_bus.*      CAN driver, normally listening only
  kcan_car.*      meaning of the messages, commands
  kcan_exec.*     how a command runs: check, send, wait for the effect
  kcan_radio.*    radio link to the main adapter, pairing
  maint.*         maintenance hotspot for updates
dashboard/BMW_i3_Dashboard/         1.8 inch display
dashboard/BMW_i3_Dashboard_4Zoll/   4 inch display
```

## Tests and tools

| File in `tools/` | Purpose |
|---|---|
| `test_protocol.cpp` | checks ISO-TP and conversions against a real recording |
| `test_mqtt.sh` | checks the main adapter's topics, true/false values and commands against an in-memory broker |
| `test_kcan.sh` | checks the K-CAN module's radio protocol and command sequence |
| `web_preview.py` | web interface with sample data on a PC (`--shots` for screenshots, `--en`, `--charging`) |
| `build_demo.py` | builds the online demo with the web interface and the 4 inch display (`--no-display4`: web interface only, no Emscripten needed) |
| `build_display4_web.sh`, `demo_display4/` | compiles the user interface of the 4 inch display for the browser (needs `emscripten` and `fetch_display_libs.sh`) |
| `make_diagrams.py` | draws the overview and the wiring diagram in both languages |
| `render_dashboard.sh`, `render_dashboard4.sh` | render the displays on a PC |
| `make_fonts4.py` | creates the fonts, icons and car picture for the 4 inch display (only needed when changing them) |
| `meta_dump.cpp` | description of all values for the preview and the demo |
| `fetch_display_libs.sh` | downloads the display libraries |
| `make_bins.sh` | creates the ready-made files in `bin/` |
| `check_versions.sh` | checks that all firmwares carry the same version number (`version.h` in both firmware folders, `DISP_FW_VERSION` in `wifi_link_wican.h`); runs in CI, and on a release also against the tag |

The comments in the source code are in German.
