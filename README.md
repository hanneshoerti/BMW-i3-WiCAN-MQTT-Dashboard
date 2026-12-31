# BMW i3 · WiCAN · MQTT & Dashboard

**English** · [Deutsch](README.de.md)

[![Release](https://img.shields.io/github/v/release/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard)](../../releases/latest)
[![Build](../../actions/workflows/build.yml/badge.svg)](../../actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Donate with PayPal](https://img.shields.io/badge/PayPal-buy_me_a_beer-0070BA?logo=paypal&logoColor=white)](https://paypal.me/hanneshoerti)

**Open-source firmware that brings the BMW i3 into your smart home.** It runs on a small ESP32 adapter in the OBD port, reads the battery,
charging, tires and consumption directly from the car, and sends everything via MQTT to **Home Assistant** or **ioBroker**. No BMW
servers, no app, no subscription.

With an optional second ESP32 you can also **lock, unlock, precondition and flash the lights**.

**[Try the live demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/)** with sample data, no adapter and no car needed. The
**[4 inch display](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/display4.html)** runs there in your browser, too.

🍺 **Countless hours of my free time went into this project.** If it helps you, I would be very happy about [a beer via PayPal](https://paypal.me/hanneshoerti).

<p align="center"><a href="docs/web_status_charging_en.png"><img src="docs/web_top_charging_en.png" alt="Web dashboard while charging: state of charge, range, power and remote functions" width="820"></a></p>

## Contents

1. [What you get](#what-you-get)
2. [How it fits together](#how-it-fits-together)
3. [Web interface](#web-interface)
4. [Remote functions](#remote-functions)
5. [In-car display](#in-car-display)
6. [All values](#all-values)
7. [Home Assistant](#home-assistant)
8. [ioBroker and MQTT](#iobroker-and-mqtt)
9. [What you need](#what-you-need)
10. [Installation](#installation)
11. [Setup](#setup)
12. [Updating](#updating)
13. [Does it wake the car or drain the battery?](#does-it-wake-the-car-or-drain-the-battery)
14. [Security](#security)
15. [Common questions](#common-questions)
16. [How does it work?](#how-does-it-work)
17. [Back to the original firmware](#back-to-the-original-firmware)
18. [Documentation](#documentation), [Help wanted](#help-wanted), [Buy me a beer](#buy-me-a-beer) and [Thanks](#thanks)

## What you get

- **Live values:** state of charge, range per drive mode, power, temperatures, consumption, tire pressures, odometer
- **Battery health:** SOH, capacity, cell voltages, aging, with a daily history that shows how your battery ages over the years
- **Charging:** AC single and three phase and DC, voltage, current, power, time remaining, finish time
- **Home Assistant:** all sensors appear by themselves (MQTT discovery). ioBroker and any other MQTT client work too
- **[Web interface](#web-interface)** for phone and PC, in English and German. The car in the picture shows charge level, tire pressure, temperatures, open doors and the lock
- **[Remote functions](#remote-functions) (optional):** lock, unlock, climate, headlight flash, plus lock, door and lid status
- **[In-car display](#in-car-display) (optional):** 1.8" AMOLED or 4" touch
- **Easy on the 12 V battery:** the adapter only polls while the car is awake, and goes to sleep with it
- **Updates without a cable:** adapter, display and K-CAN module are all updated through the same web interface

> [!WARNING]
> **Use at your own risk.** This is a private hobby project, not affiliated with BMW or MeatPi. Flashing custom firmware can brick the
> adapter, and working on the car's data buses can cause fault messages or drain the 12 V battery. There is **no warranty and no
> liability** for any damage (see [license](LICENSE)). The OBD adapter only sends **read-only** diagnostic requests. Only the optional
> [K-CAN module](docs/en/remote-functions.md) triggers anything on the car.

> [!NOTE]
> **Status: beta.** Developed and tested on one car, a 2017 i3 94 Ah (BEV, EU). Reports from other model years, the 60 Ah and 120 Ah battery,
> the i3s and the REx are very welcome as an [issue](../../issues).

## How it fits together

<p align="center"><img src="docs/overview_en.svg" alt="Overview: main adapter, optional K-CAN module, smart home, browser and display" width="860"></p>

The **main adapter** sits in the OBD port and is the only connection to your network. It reads the car, serves the web interface and passes the values on
via MQTT. The **K-CAN module** and the **display** are extras and only talk to the main adapter.

| Feature | Main adapter alone | with K-CAN module | with display |
|---|:---:|:---:|:---:|
| All values, history, web interface | ✓ | ✓ | ✓ |
| Home Assistant, ioBroker, MQTT | ✓ | ✓ | ✓ |
| See doors, lids and lock | | ✓ | |
| Lock, unlock, climate, headlight flash | | ✓ | |
| Reachable over home Wi-Fi while parked | | ✓ | |
| Clock time directly from the car | | ✓ | |
| Live values in the car, without a phone | | | ✓ |
| Day and night switched by the headlights | | ✓ | ✓ (needs both) |

## Web interface

The web interface runs on the adapter itself, without an app and without internet. On your home Wi-Fi it is at `http://bmw-i3.local`, on the adapter's hotspot
at `http://192.168.4.1`. You can try everything in the **[live demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/)**.

### The car

<p align="center"><a href="docs/en/web-interface.md#the-car"><img src="docs/web_car_en.gif" alt="Car card in motion: doors and lids open, the lock closes, the car charges" width="820"></a></p>

- **Tires:** pressure, target pressure and temperature at each wheel. Orange means at least 0.2 bar too low, red at least 0.4 bar. It also shows how long the
  tire sensor batteries will last.
- **Battery:** the eight cells in the floor fill up with the state of charge. Their color shows the temperature.
- **Temperatures:** motor, battery, cabin and outside. Each has a thermometer, the tires too: blue below 10 °C, green up to 40 °C, orange up to 80 °C, red above that.
- **Doors, front hood, tailgate and lock** move in the picture (with the [K-CAN module](#remote-functions)). Open parts are yellow. The car blinks once when
  locking and twice when unlocking.
- **While charging,** the car glows green, the cable is plugged in, and the cell being charged pulses.

| Low tire pressure | Driver door and tailgate open |
|---|---|
| <img src="docs/web_car_tire_en.png" width="410" alt="Front right red, rear left orange"> | <img src="docs/web_car_door_en.png" width="410" alt="Driver door and tailgate open"> |
| **Everything open, motor hot** | **While charging** |
| <img src="docs/web_car_open_en.png" width="410" alt="All doors and lids open, motor red"> | <img src="docs/web_car_charging_en.png" width="410" alt="Car while charging, glowing green"> |

### Status page

<p align="center"><img src="docs/web_status_en.png" alt="The whole status page" width="760"></p>

- **Connections** at the top: car, CAN, Wi-Fi, MQTT, display and K-CAN module at a glance.
- **State of charge and range:** for Comfort, ECO PRO and ECO PRO+, plus the value shown in the instrument cluster.
- **Power:** consumption to the right up to 125 kW, regeneration and charging to the left up to 50 kW.
- **Battery:** health (SOH), capacity compared to new, temperature range, cell voltages and their spread, aging factor.
- **Consumption:** auxiliaries such as the heater, the average of this trip and since the reset.
- **History:** state of charge and power of the last 2 hours. Point or tap to read any value.
- **Battery history:** health and capacity with one point per day, up to 400 points. It survives restarts.
- **Live:** one tap reads every half second for up to 10 minutes, handy while driving. *Refresh now* reads everything once.

The last known values stay visible while the car sleeps or after the adapter restarts.

### Charging

<p align="center"><img src="docs/web_top_charging_en.png" alt="Status page while charging: state of charge, charging power, finish time" width="820"></p>

- **At the top:** state of charge, power into the battery and when it will be full.
- **AC charging card:** power, voltage and current per phase, the current allowed by the wallbox, and grid frequency.
- **DC charging card:** power, voltage and current at the battery, and the end of charging.
- **Between two answers:** the i3 falls asleep now and then while charging. The adapter then estimates the state of charge and marks it with "≈".

### More values, settings, diagnostics and phone

| More values | Settings |
|---|---|
| <img src="docs/web_more_en.png" width="410" alt="More values"> | <img src="docs/web_config_en.png" width="410" alt="Settings"> |
| All values by group. Values not yet confirmed on the car are marked "unverified". | Wi-Fi, hotspot, MQTT, polling, power management, K-CAN module and language. |
| **Diagnostics** | **On the phone** |
| <img src="docs/web_diagnose_en.png" width="410" alt="Diagnostics"> | <img src="docs/web_mobile_en.png" width="200" alt="Status page on the phone"> <img src="docs/web_car_mobile_en.png" width="185" alt="Car card on the phone"> |
| Raw answers to all requests and the log, in case something does not work. | Everything on one page to scroll through, no app needed. |

All the details: **[Web interface](docs/en/web-interface.md)**

## Remote functions

<p align="center"><img src="docs/web_remote_en.png" alt="Remote functions card: lock and door status, buttons for climate, lock, unlock and flash lights" width="760"></p>

The main adapter in the OBD port only reads. For commands you need a second ESP32 (MeatPi **WiCAN-USB**) on the interior CAN bus, connected at the telematics
plug under the rear seat. The original control unit stays plugged in.

| Command | What happens | Status |
|---|---|---|
| **Climate** | starts preconditioning | tested on an i3 94 Ah (2017) |
| **Lock** | locks the car | tested |
| **Unlock** | unlocks the driver door. Tap twice in the web interface | tested |
| **Flash lights** | flashes the headlights briefly | also while parked, confirmed after unlocking |

The module also reports what is going on with the car: lock, all four doors, front hood, tailgate, preconditioning and headlights.

- **Control:** through the web interface, MQTT, Home Assistant or ioBroker, also while the car is parked.
- **Feedback:** *done* means the effect was visible on the bus. So you know whether the car is really locked.
- **Speed:** a command takes a few seconds, even if the car has been parked for a long time (response time adjustable: 2, 5 or 10 seconds).
- **Radio:** every message is signed and valid only once. Recording it and sending it again later has no effect.

<p align="center"><img src="docs/wiring_en.svg" alt="Wiring diagram: telematics plug, voltage converter and WiCAN-USB" width="820"></p>

**[Wiring, setup, topics and security](docs/en/remote-functions.md)**

## In-car display

A small display shows the values live while you drive. It gets them over the adapter's hotspot and needs no other Wi-Fi.

### 4 inch (Waveshare ESP32-S3-Touch-LCD-4)

**[Try the display in your browser](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/display4.html)**: this is the real user interface of the firmware with sample data. You can swipe,
switch between day and night, open the settings and play through driving, charging, an open door or low tire pressure.

<p align="center"><a href="https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/display4.html"><img src="docs/demo_display4_en.png" alt="Live demo of the 4 inch display in the browser" width="820"></a></p>

| Driving | Charging | Trip |
|---|---|---|
| <img src="docs/display4_drive_en.png" width="270" alt="Driving"> | <img src="docs/display4_charging_en.png" width="270" alt="Charging"> | <img src="docs/display4_trip_en.png" width="270" alt="Trip"> |
| Power with needle and lines up to the peaks of the trip, temperatures, state of charge, range | State of charge, charging power and the time when the battery will be full | Power over the last 3 minutes, consumption and auxiliaries |
| **Battery** | **Tires** | **Settings** |
| <img src="docs/display4_battery_en.png" width="270" alt="Battery"> | <img src="docs/display4_tires_en.png" width="270" alt="Tires"> | <img src="docs/display4_settings_en.png" width="270" alt="Settings"> |
| Health, capacity, temperature range and cell voltages | Pressure, target and temperature, with a warning when the pressure is low | Brightness for day and night, connection, PIN and rotation |
| **Regeneration** | **Door open** | **Low pressure** |
| <img src="docs/display4_regen_en.png" width="270" alt="Regeneration"> | <img src="docs/display4_door_en.png" width="270" alt="Door open"> | <img src="docs/display4_tires_red_en.png" width="270" alt="Low pressure"> |
| Needle and scale turn green when energy flows into the battery | With the K-CAN module, shows which door or lid is open | The affected tire turns yellow or red and is named at the bottom |

- **Swipe** to change the page. The large clock always stays at the top right.
- **Day and night** switch automatically with the headlights if you have the K-CAN module.
- **While charging,** the display goes almost dark after 10 minutes. Tap it to make it bright again.

### 1.8 inch (Waveshare ESP32-S3-Touch-AMOLED-1.8)

| Preconditioning | Driving | Charging | Details |
|---|---|---|---|
| <img src="docs/display_parked_en.png" width="195" alt="Preconditioning"> | <img src="docs/display_drive_en.png" width="195" alt="Driving"> | <img src="docs/display_charging_en.png" width="195" alt="Charging"> | <img src="docs/display_details_en.png" width="195" alt="Details"> |

Power, state of charge, range and temperatures on one page, plus a details page with battery health, capacity and cells.

**[Which version to buy, flashing, power supply and controls](docs/en/display.md)**

*All pictures show sample data and were rendered on a PC.*

## All values

Every value has its own MQTT topic under the prefix `bmw_i3` (configurable). The topic names are German in both languages.

| Area | Values | Topics (selection) |
|---|---|---|
| **Battery** | State of charge as in the cluster and gross, voltage, current, power, temperature (min, max, average) | `Akku/SOC`, `Akku/Spannung`, `Akku/Leistung`, `Akku/Temperatur` |
| **Battery health** | SOH, capacity, aging factor, internal resistance, cell voltage, cell SOC and open-circuit voltage (min, max, average each) | `Akku/SOH`, `Akku/Kapazitaet`, `Akku/Zellspannung_Min` |
| **Range** | Maximum, as in the cluster, Comfort, ECO PRO, ECO PRO+ | `Reichweite`, `Fahren/Reichweite_Tacho` |
| **Driving** | Consumption and average speed of this trip and since the reset, auxiliaries, motor temperatures, odometer | `Fahren/Verbrauch_Fahrt`, `Fahren/Nebenverbraucher`, `Kilometerstand` |
| **Charging** | Charging or not, voltage and current per phase, power, time remaining, finish time, wallbox and cable, grid frequency | `Laedt`, `Laden/Art`, `Laden/Leistung`, `Laden/Ende` |
| **Tires** | Pressure, target pressure, temperature and remaining sensor battery life for each wheel | `Reifen/Druck_VL`, `Reifen/Temperatur_VL` |
| **Climate** | Outside and cabin temperature, A/C compressor | `Aussentemperatur`, `Innentemperatur` |
| **Doors and lock** ¹ | Four doors, front hood, tailgate, lock, preconditioning, headlights | `Verriegelt`, `Tueren/Vorne_Links_offen` |
| **Adapter** | 12 V system, car awake, Wi-Fi signal, uptime, status | `Bordnetz_12V`, `Auto_wach`, `System/Adapter_Status` |

¹ only with the K-CAN module

The full list with all topics and units: **[Values and MQTT topics](docs/en/values.md)**. Where each value comes from and how it is converted is described
in **[protocol.md](docs/en/protocol.md)**.

## Home Assistant

1. Set up the MQTT integration in Home Assistant with a broker, for example the "Mosquitto broker" add-on.
2. In the adapter's web interface, enter the broker under *Settings → MQTT* and save.
3. The device **BMW i3** appears under *Settings → Devices & services → MQTT* with all sensors, and with lock and buttons if you have the K-CAN module.

While the car sleeps, the last state of charge stays visible instead of turning "unavailable".

**Example: notification at 80 %**

```yaml
alias: i3 at 80 %
triggers:
  - trigger: numeric_state
    entity_id: sensor.bmw_i3_state_of_charge
    above: 80
conditions:
  - condition: state
    entity_id: binary_sensor.bmw_i3_charging
    state: "on"
actions:
  - action: notify.notify
    data:
      message: "BMW i3 has reached 80 %"
```

**Example: preheat on cold weekdays** (with the K-CAN module)

```yaml
alias: Preheat i3
triggers:
  - trigger: time
    at: "06:45:00"
conditions:
  - condition: time
    weekday: [mon, tue, wed, thu, fri]
  - condition: numeric_state
    entity_id: sensor.bmw_i3_outside_temperature
    below: 5
actions:
  - action: button.press
    target:
      entity_id: button.bmw_i3_start_climate
```

A ready-made dashboard card and more: **[Smart home guide](docs/en/smart-home.md)**

## ioBroker and MQTT

In ioBroker, all you need is the **MQTT Broker/Client** adapter (`mqtt.0`). The objects are created by themselves, neatly sorted into folders:

```
mqtt.0.bmw_i3
├── Akku          battery: SOC, SOH, voltage, current, power, temperature, cells …
├── Ansteuern     commands: lock, unlock, climate, flash lights
├── Fahren        driving: ranges, consumption, motor temperature …
├── Klima         preconditioning, compressor
├── Laden         charging: phases, power, time remaining, finish time …
├── Reifen        tires: pressure, target, temperature, sensor battery per wheel
├── System        adapter status, Wi-Fi signal, uptime …
├── Tueren        doors, front hood, tailgate
└── Reichweite, Kilometerstand, Aussentemperatur, Innentemperatur, Bordnetz_12V,
    Auto_wach, Fahrbereit, Laedt, Fahrlicht, Verriegelt
```

- **Only `Ansteuern` switches anything:** setting a value to `true` triggers the command, then it returns to `false` by itself.
- **Yes/no values** are always `true` or `false`, so ioBroker creates them as booleans.
- **All values are *retained*.** Changes are sent every 2 seconds at most, and everything is sent once every 10 minutes.

Any other MQTT client works the same way, for example Node-RED or openHAB: just subscribe to `bmw_i3/#`.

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

## Updating

Everything runs through the main adapter's web interface under **Update**. Settings, pairing and history are kept.

| Device | File | What happens |
|---|---|---|
| Main adapter | `bmw_i3_wican_ota.bin` | It restarts. If the new firmware crashes within the first 60 seconds, the old one runs again afterwards |
| K-CAN module | `bmw_i3_kcan_ota.bin` | Sent to the module by radio, takes one to two minutes. No need to remove it from the car |
| 4" display | `bmw_i3_dashboard4_ota.bin` | The display must be on and connected, and shows the progress |
| 1.8" display | `bmw_i3_dashboard_ota.bin` | same as the 4" display |

All devices carry the same version number. Each [release](../../releases) says which devices really changed.

## Does it wake the car or drain the battery?

**No, polling never wakes the car.** The adapter only sends requests while the 12 V system is above 13.2 V. That is the case when the car charges its 12 V
battery itself: while driving, charging or preconditioning. Below that, the adapter waits 3 minutes and goes to sleep, with CAN and Wi-Fi off.

With a paired **K-CAN module** this changes: the main adapter stays on your home Wi-Fi in a low-power mode so that commands can reach the parked car.
Below 12.2 V it goes fully to sleep. A command does wake the car, of course.

**Standby current:** the main adapter in standby and the K-CAN module together draw about 15 mA (measured on a bench supply at 12.5 V, from 1.13.6). Long
parking periods in the car have not been tested yet. Keep an eye on the 12 V value (`Bordnetz_12V`) for the first few days.

**While charging,** the i3 only answers for 2 to 3 minutes about every 30 minutes. In between, the adapter estimates the state of charge from the charging
power and marks it as estimated. For current values in between, use **Live** or *Refresh now* on the status page.

**Live** on the status page reads the values every half second for up to 10 minutes and keeps the car awake meanwhile. If the car is asleep,
Live wakes it up (from 1.12.17). An awake i3 draws about 0.2 kW from the battery.

## Security

- **Read only:** the main adapter only sends read requests. It cannot change anything on the car.
- **Only in P:** the K-CAN module sends nothing unless the car is in P. Otherwise it only listens and cannot disturb the bus.
- **Signed radio:** messages between adapter and module are signed with HMAC-SHA256. Both agree on the key while pairing.
- **No stale commands:** a stored MQTT command is never carried out after a restart.
- **Default password:** as long as the hotspot still uses `i3dashboard`, the web interface only shows values there. Remote commands and settings then only work
  from your home Wi-Fi.
- **Your part:** with the K-CAN module, anyone with access to your MQTT broker or home network can unlock the car. Protect the broker with a user name and
  password, and set a password for the web interface.
- **No cloud:** your data stays with you. This project runs no server.

## Common questions

**The tires are gray or the values are old. Is something broken?**
No. The tire sensors only transmit while driving. After that, the last value stays visible.

**The motor shows "--".**
The motor temperature is only available while the car is awake, and it is not stored permanently. After a restart or update of the adapter it comes back on
your next drive.

**Why is there a "≈" in front of the state of charge?**
The i3 falls asleep now and then while charging. Meanwhile the adapter estimates the state of charge. As soon as the car answers, the real value replaces the
estimate.

**Why does the adapter show more range than the instrument cluster?**
The large number is the highest range of all driving modes, usually ECO PRO+. The value from the cluster is shown below it and in `Fahren/Reichweite_Tacho`.

**I cannot reach the adapter while the car is parked.**
Without the K-CAN module this is intended: it goes to sleep with the car. With the module it stays on your home Wi-Fi as long as the 12 V battery is above 12.2 V.

**Why are doors and lock missing from the car card?**
They come from the K-CAN module. If it cannot be reached, the card hides them instead of showing an old state.

**Does it work with the REx, the i3s or another battery?**
It was tested on a 2017 i3 94 Ah without REx. The firmware detects 60 Ah and 120 Ah by itself, but feedback is still missing. It does not read the fuel level or
petrol range of the REx yet.

**Can I change the language?**
Yes, English or German under *Settings*. The names in Home Assistant and the display follow automatically.

## How does it work?

At the OBD port, the i3 answers BMW diagnostic requests with *extended addressing*: the first data byte of each CAN frame is the address of the control unit. The
adapter's original firmware emulates an ELM327 and cannot do that. This firmware talks to the CAN controller directly, builds the requests itself and puts
multi-part answers back together.

1. **Car awake?** The adapter measures the 12 V voltage. It only sends requests above 13.2 V.
2. **Ask:** fast values such as voltage, current and state of charge every 10 seconds, slow ones such as capacity and range every 5 minutes.
3. **Convert and check:** nonsense answers, such as the placeholders of the tire sensors while parked, are discarded.
4. **Distribute:** via MQTT, in the web interface and to the display.

Protocol, MQTT and radio are tested automatically with every change, and GitHub rebuilds all firmwares. Source code layout, building with PlatformIO or the Arduino
IDE, and notes for custom adapters: **[Building and how it works](docs/en/building.md)**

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
- **Three-phase charging:** is the current on L3 correct at 11 kW? L1 and L2 have been verified on the car.
- **Remote functions:** we are still looking for the commands for the horn and for switching the climate off.
- **Your own adapter:** any ESP32 with built-in CAN and a transceiver should work, see [building.md](docs/en/building.md#your-own-adapter).

Bugs and ideas are welcome as an [issue](../../issues).

## Buy me a beer

I have put countless hours into this project: reading out the car, decoding values, building the web interface and the displays, and testing it all on my
own i3. The firmware is free and open source, and it stays that way. If it helps you, I would be very happy about a beer. 🍺

<p align="center"><a href="https://paypal.me/hanneshoerti"><img src="https://img.shields.io/badge/PayPal-Buy_me_a_beer-0070BA?style=for-the-badge&logo=paypal&logoColor=white" alt="Buy me a beer via PayPal"></a></p>

This is entirely voluntary. Feedback from your own car helps just as much.

## Thanks

- [MeatPi WiCAN](https://github.com/meatpiHQ/wican-fw): open hardware and firmware. The pin assignment comes from their source code, no code was copied.
- The app **electrified**, used as a reference for the values
- [OBDb](https://github.com/OBDb/BMW-i3) (CC-BY-SA-4.0) for some of the identifiers (see [protocol.md](docs/en/protocol.md))
- **AgentiMi** from the BMW i3 community for the groundwork behind the [remote functions](docs/en/remote-functions.md#thanks)
- [Barlow](https://github.com/jpt/barlow) font (SIL Open Font License) on the 4" display
- [LVGL](https://lvgl.io), [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org)

BMW and i3 are trademarks of BMW AG. This project is not affiliated with BMW or MeatPi Electronics. Licensed under [MIT](LICENSE).
