# BMW i3 · WiCAN · MQTT & Dashboard

**English** · [Deutsch](README.de.md)

[![Release](https://img.shields.io/github/v/release/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard)](../../releases/latest)
[![Build](../../actions/workflows/build.yml/badge.svg)](../../actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

**Open-source firmware that brings the BMW i3 into your smart home.** It runs on a small ESP32 adapter in the OBD port, reads the battery,
charging, tires and consumption directly from the car, and sends everything via MQTT to **Home Assistant** or **ioBroker**. No BMW
servers, no app, no subscription.

With an optional second ESP32 you can also **lock, unlock, precondition and flash the lights**.

**[Try the live demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/)** with sample data, no adapter and no car needed.

<p align="center"><a href="docs/web_status_charging_en.png"><img src="docs/web_top_charging_en.png" alt="Web dashboard while charging: state of charge, range, power and remote functions" width="820"></a></p>

## What you get

- **Live values:** state of charge, range per drive mode, power, temperatures, consumption, tire pressures, odometer
- **Battery health:** SOH, capacity, cell voltages, aging, with a daily history that shows how your battery ages over the years
- **Charging:** AC single and three phase, voltage, current, power, time remaining, finish time
- **Home Assistant:** all sensors appear by themselves (MQTT discovery). ioBroker and any other MQTT client work too
- **[Web interface](docs/en/web-interface.md)** for phone and PC, in English and German. The car in the picture shows tire pressure, temperatures, open doors and the lock
- **Remote functions (optional):** lock, unlock, climate, headlight flash, plus lock, door and lid status
- **In-car display (optional):** 1.8" AMOLED or 4" touch
- **Easy on the 12 V battery:** the adapter only polls while the car is awake, and goes to sleep with it

<p align="center"><img src="docs/overview_en.svg" alt="Overview: main adapter, optional K-CAN module, smart home, browser and display" width="860"></p>

> [!WARNING]
> **Use at your own risk.** This is a private hobby project, not affiliated with BMW or MeatPi. Flashing custom firmware can brick the
> adapter, and working on the car's data buses can cause fault messages or drain the 12 V battery. There is **no warranty and no
> liability** for any damage (see [license](LICENSE)). The OBD adapter only sends **read-only** diagnostic requests. Only the optional
> [K-CAN module](docs/en/remote-functions.md) triggers anything on the car.

> [!NOTE]
> **Status: beta.** Developed and tested on one car, a 2017 i3 94 Ah (BEV, EU). Reports from other model years, the 60 Ah and 120 Ah battery,
> the i3s and the REx are very welcome as an [issue](../../issues).

## What you need

| Part | For | Required? |
|---|---|---|
| **MeatPi WiCAN-OBD** (ESP32-C3) | Main adapter in the OBD port. **Not** the Pro and not the USB version | yes |
| **MeatPi WiCAN-USB** (ESP32-C3) | [Remote functions](docs/en/remote-functions.md), installed under the rear seat | no |
| **Waveshare ESP32-S3-Touch-AMOLED-1.8** or **-Touch-LCD-4** | [In-car display](docs/en/display.md) | no |

Car: BMW i3 / i3s (I01) with 60, 94 or 120 Ah. The firmware detects the battery size by itself.

Why not the WiCAN Pro? MeatPi's own firmware already has an i3 profile for the Pro, but not for the cheaper C3 version. That gap is what this project
fills.

## Installation

Download the files from the [latest release](../../releases/latest):

| File | For |
|---|---|
| `bmw_i3_wican_ota.bin` | Main adapter, update through a web interface (MeatPi's or this one) |
| `bmw_i3_wican_full.bin` | Main adapter, complete image for USB |
| `bmw_i3_kcan_ota.bin`, `bmw_i3_kcan_full.bin` | K-CAN module for remote functions |
| `bmw_i3_dashboard_full.bin`, `bmw_i3_dashboard_ota.bin` | 1.8" display: USB, or later updates through the WiCAN web interface |
| `bmw_i3_dashboard4_full.bin`, `bmw_i3_dashboard4_ota.bin` | 4" display: USB, or later updates through the WiCAN web interface |

Rule of thumb: **`_full.bin` over USB, `_ota.bin` through a web interface.** An `_ota.bin` written over USB leaves the device in a boot loop until you flash the
`_full.bin`.

> [!WARNING]
> A `_full.bin` erases all settings of the device: on the main adapter Wi-Fi, MQTT, passwords and the pairing with the K-CAN module, on the K-CAN module the
> pairing (pair it again afterwards), on the display brightness and PIN. An update through the web interface keeps everything.

### Option A: through the web interface (recommended)

1. Connect to the WiCAN and open its web interface.
2. Go to the firmware update and upload `bmw_i3_wican_ota.bin`.
3. The WiCAN restarts and opens the hotspot **`BMW-i3`**. Continue with [setup](#setup).

**Safety net:** the new firmware only marks itself as good after running for 60 seconds. If it crashes before that, the adapter goes back to the
previous firmware on the next start.

### Option B: over USB

Connect the WiCAN with a USB-C cable and write `bmw_i3_wican_full.bin` to address `0x0`, either in Chrome or Edge with the
[Espressif web flasher](https://espressif.github.io/esptool-js/) or with esptool:

```
esptool.py --chip esp32c3 write_flash 0x0 bmw_i3_wican_full.bin
```

## Setup

1. Join the Wi-Fi **`BMW-i3`**, password **`i3dashboard`**.
2. The setup page opens by itself (otherwise go to `http://192.168.4.1`).
3. Set *Sprache / Language* to **English**, choose your home Wi-Fi, enter your MQTT broker, then **Save & restart**.
4. From now on the adapter is at `http://bmw-i3.local`, or at the IP address shown in your router.

**Recommended:** change the **hotspot password** under *Settings* and set a **password for the web interface**. The default password is public. If
you use the display, it needs the new hotspot password too.

| Setting | Default | Meaning |
|---|---|---|
| Battery values every | 10 s | With a connected display, voltage and current are read 4 times per second |
| Slow values every | 300 s | SOH, capacity, range, outside temperature |
| Car awake above | 13.2 V | Below this, nothing is sent to the car |
| Sleep after | 3 min | below the threshold, at the earliest 5 min after start |
| Topic prefix | `bmw_i3` | |

**Home Assistant:** set up the MQTT integration, and the device **BMW i3** appears with all sensors. **ioBroker:** the objects are created
automatically (`mqtt.0.bmw_i3.Akku.SOC` and so on). Sample card, automation and details: [Smart home guide](docs/en/smart-home.md).

## Screenshots

<p align="center"><a href="docs/en/web-interface.md#the-car"><img src="docs/web_car_en.gif" alt="Car card in motion: doors and lids open, the lock closes, the car charges" width="760"></a></p>

| Driving and parked | More values | Settings | Phone |
|---|---|---|---|
| <a href="docs/web_status_en.png"><img src="docs/web_top_en.png" width="230" alt="Status page"></a> | <img src="docs/web_more_en.png" width="230" alt="More values"> | <img src="docs/web_config_en.png" width="230" alt="Settings"> | <img src="docs/web_mobile_en.png" width="120" alt="On the phone"> |

**4" display:** driving, charging, trip, battery, tires

<p><img src="docs/display4_drive_en.png" width="155" alt="Driving"> <img src="docs/display4_charging_en.png" width="155" alt="Charging"> <img src="docs/display4_trip_en.png" width="155" alt="Trip"> <img src="docs/display4_battery_en.png" width="155" alt="Battery"> <img src="docs/display4_tires_en.png" width="155" alt="Tires"></p>

**1.8" display:** preconditioning, driving, charging, details

<p><img src="docs/display_parked_en.png" width="155" alt="Preconditioning"> <img src="docs/display_drive_en.png" width="155" alt="Driving"> <img src="docs/display_charging_en.png" width="155" alt="Charging"> <img src="docs/display_details_en.png" width="155" alt="Details"></p>

*All pictures show sample data and were rendered on a PC.*

## Remote functions (optional)

<p align="center"><img src="docs/web_remote_en.png" alt="Remote functions card: lock and door status, buttons for climate, lock, unlock and flash lights" width="720"></p>

The main adapter in the OBD port only reads. For commands you need a second ESP32 (MeatPi **WiCAN-USB**) on the interior CAN bus, connected at the telematics plug
under the rear seat. It only talks to the main adapter, over a signed radio link. You control it through the same web interface, MQTT
and Home Assistant, also while the car is parked.

**[Wiring, setup, topics and security](docs/en/remote-functions.md)**

## Does it wake the car or drain the battery?

**No, polling never wakes the car.** The adapter only sends requests while the 12 V system is above 13.2 V. That is the case when the car charges its 12 V
battery itself: while driving, charging or preconditioning. Below that, the adapter waits 3 minutes and goes to sleep, with CAN and Wi-Fi off.

With a paired **K-CAN module** this changes: the main adapter stays on your home Wi-Fi in a low-power mode so that commands can reach the parked car.
Below 12.2 V it goes fully to sleep. A command does wake the car, of course.

The standby current has not been measured yet. Keep an eye on the 12 V value (`Bordnetz_12V`) for the first few days.

**While charging,** the i3 only answers for 2 to 3 minutes about every 30 minutes. In between, the adapter estimates the state of charge from the charging
power and marks it as estimated. For current values in between, use **Live** or *Refresh now* on the status page.

**Live** on the status page reads the values every half second for up to 10 minutes and keeps the car awake meanwhile. If the car is asleep,
Live wakes it up (from 1.12.17). An awake i3 draws about 0.2 kW from the battery.

## Back to the original firmware

Download the **OBD** file (not Pro, not USB) from the [MeatPi releases](https://github.com/meatpiHQ/wican-fw/releases) and upload it under **Update**. The
partition layout is the same, so this works in both directions.

## Documentation

| | English | Deutsch |
|---|---|---|
| Web interface | [web-interface.md](docs/en/web-interface.md) | [weboberflaeche.md](docs/weboberflaeche.md) |
| All values and MQTT topics | [values.md](docs/en/values.md) | [messwerte.md](docs/messwerte.md) |
| Home Assistant and ioBroker | [smart-home.md](docs/en/smart-home.md) | [smarthome.md](docs/smarthome.md) |
| Remote functions (K-CAN module) | [remote-functions.md](docs/en/remote-functions.md) | [fernfunktionen.md](docs/fernfunktionen.md) |
| In-car display | [display.md](docs/en/display.md) | [display.md](docs/display.md) |
| Building and how it works | [building.md](docs/en/building.md) | [bauen.md](docs/bauen.md) |
| BMW i3 diagnostic identifiers | [protocol.md](docs/en/protocol.md) | [protocol.md](docs/protocol.md) |

## Help wanted

- **Other cars** (60 Ah, 120 Ah, i3s, REx): are all values correct? The *Diagnostics* page shows the raw responses.
- **Three-phase charging:** are voltage and current on phases 2 and 3 correct on an 11 kW charger?
- **Remote functions:** we are still looking for the commands for the horn and for switching the climate off.
- **Your own adapter:** any ESP32 with built-in CAN and a transceiver should work, see [building.md](docs/en/building.md#your-own-adapter).

Bugs and ideas are welcome as an [issue](../../issues).

## Thanks

- [MeatPi WiCAN](https://github.com/meatpiHQ/wican-fw): open hardware and firmware. The pin assignment comes from their source code, no code was copied.
- The app **electrified**, used as a reference for the values
- [OBDb](https://github.com/OBDb/BMW-i3) (CC-BY-SA-4.0) for some of the identifiers (see [protocol.md](docs/en/protocol.md))
- **AgentiMi** from the BMW i3 community for the groundwork behind the [remote functions](docs/en/remote-functions.md#thanks)
- [Barlow](https://github.com/jpt/barlow) font (SIL Open Font License) on the 4" display
- [LVGL](https://lvgl.io), [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org)

BMW and i3 are trademarks of BMW AG. This project is not affiliated with BMW or MeatPi Electronics. Licensed under [MIT](LICENSE).
