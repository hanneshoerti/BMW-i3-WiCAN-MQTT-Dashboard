# In-car display

**English** · [Deutsch](../display.md) · [Back to the overview](../../README.md)

A small display shows the values live in the car. It joins the WiCAN's hotspot and needs no other Wi-Fi. It takes over the language setting from the
WiCAN.

| | 1.8 inch | 4 inch |
|---|---|---|
| Device | Waveshare **ESP32-S3-Touch-AMOLED-1.8**, original revision with SH8601 (not the V2) | Waveshare **ESP32-S3-Touch-LCD-4**, V3 or V4 |
| Resolution | 368 × 448 | 480 × 480 |
| File (USB) | `bmw_i3_dashboard_full.bin` | `bmw_i3_dashboard4_full.bin` |
| File (update over Wi-Fi) | `bmw_i3_dashboard_ota.bin` | `bmw_i3_dashboard4_ota.bin` |

With a display connected, the WiCAN reads voltage and current every 250 ms. It only does so while the car is in use (ready to drive,
charging, unlocked or a door open; without the K-CAN module the first 5 minutes after the car wakes up). With the car parked and locked
it polls slowly, otherwise the car never goes to sleep. This matters if the display runs from a switched supply that stays on while the
car is awake (e.g. terminal 30B). From 1.12.16.

While charging, a display on terminal 30B stays on. The 4 inch display therefore turns down to 5 % brightness after 10 minutes of charging
without being touched. Tapping it or pressing the BOOT button brings back normal brightness, after 10 minutes it dims again. From 1.12.17.

## Flashing

Download the file from the [latest release](../../../../releases/latest) and write it to address `0x0` with the
[Espressif web flasher](https://espressif.github.io/esptool-js/) in Chrome or Edge.

> [!WARNING]
> Over USB, **always use the `_full.bin`**. The `_ota.bin` has no bootloader: written to `0x0`, the display keeps restarting. It is not broken, just flash
> the `_full.bin` again. If the flasher cannot connect, hold the BOOT button while plugging in the USB cable.
> The `_full.bin` resets brightness and PIN. An update through the WiCAN web interface keeps them.

The ready-made files expect the hotspot `BMW-i3` with the password `i3dashboard`. If you changed the name or the password, enter both in
[`dashboard_config.h`](../../dashboard/BMW_i3_Dashboard/dashboard_config.h) (used by both displays) and build the display yourself, see
[building.md](building.md#displays).

If you set an **API PIN** in the web interface, enter the same PIN on the display.

## Updating

From version 1.12.4 on, no USB is needed: in the WiCAN web interface, go to *Update → Update the display* and choose the display's `_ota.bin` file.
The WiCAN passes it straight on to the display, which shows the progress and restarts afterwards.

- The display has to be switched on and connected to the WiCAN, so the car has to be awake. This also works from the home Wi-Fi.
- The display only accepts a file that is meant for it. If the file is wrong or incomplete, the old firmware stays.
- Flash displays with older firmware once over USB (see above). After that, updates work over Wi-Fi.
- If you build the display yourself, use `.pio/build/dashboard4/firmware.bin` or `.pio/build/dashboard/firmware.bin`.

## 4 inch

Try it without the device: **[live demo of the 4 inch display](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/display4.html)**. It runs the real user interface of the firmware in your browser.

| Driving | Regeneration | Door open |
|---|---|---|
| <img src="../display4_drive_en.png" width="240" alt="Driving"> | <img src="../display4_regen_en.png" width="240" alt="Regeneration"> | <img src="../display4_door_en.png" width="240" alt="Door open"> |
| **Charging** | **Trip** | **Battery** |
| <img src="../display4_charging_en.png" width="240" alt="Charging"> | <img src="../display4_trip_en.png" width="240" alt="Trip"> | <img src="../display4_battery_en.png" width="240" alt="Battery"> |
| **Tires** | **Low pressure** | **Settings** |
| <img src="../display4_tires_en.png" width="240" alt="Tires"> | <img src="../display4_tires_red_en.png" width="240" alt="Low pressure"> | <img src="../display4_settings_en.png" width="240" alt="Settings"> |

- **Swipe** to change the page. While charging, the first page shows the state of charge, charging power, time remaining and the
  time when charging will be done.
- **Clock:** large in the top right of every page once the WiCAN knows the time (from the home Wi-Fi). The display corrects it with every update and keeps it
  running in between. Without a time it shows "BMW i3", and on the other pages the page name sits next to the clock.
- **First page:** top left battery and below it motor temperature (the higher of the two sensors), top right outside and below it cabin temperature.
  At the bottom next to the scale, the 12 V system voltage on the left (orange below 11.8 V) and the average consumption since reset in kWh/100 km on the
  right (trip computer).
- **Header:** the Wi-Fi icon shows the connection to the WiCAN (green = connected, red = disconnected). With a paired [K-CAN module](remote-functions.md) a car icon appears to its right (gear and sun/moon sit on the far left): green = the module
  reports in, red = it does not, gray = no data from the WiCAN right now. Needs the WiCAN on version 1.12.3 or later.
- **Needle:** floats on the ring, transparent on the inside and glowing towards the tip. Red while consuming, green while regenerating, white while
  charging (from 1.16.0). At a DC fast charger it says "DC charging" (from 1.15.6).
- **Scale:** consumption on the right (blue), regeneration on the left (green), brighter towards the needle. The range up to 25 kW has a finer
  resolution.
- **Peaks of this trip:** on the outside of the ring, a red line runs from zero to the highest consumption and a green one to the highest
  regeneration (from 3 kW), each ending in a fine cross mark. Both start at 0 again when the car sleeps or charges or the display restarts.
- **Open doors and lids:** with the [K-CAN module](remote-functions.md), a car seen from above appears at the bottom center of the first page while
  something is open. The open part is yellow: any of the four doors, the hood or the trunk. It takes the place of volts and amps and disappears
  once everything is closed. Needs the main adapter and the display on 1.16.0 or later.
- **Status messages** such as "Car asleep" or "Waiting for WiCAN" appear inside the ring on the first page, otherwise next to the clock.
- **Tires:** large pressure in bar next to each wheel, with temperature and target pressure below. Yellow from 0.2 bar, red from 0.4 bar below the
  target pressure, and the bar at the bottom names the tire. The thermometer is blue below 10 °C, green up to 40 °C, orange up to 80 °C and red above.
- **Sun/moon** switches between day and night brightness, the **gear** opens the settings. At the very bottom they show the board version (V3 or V4)
  and the firmware of the display, the WiCAN and the K-CAN module.
- **Day/night from the headlights:** With the [K-CAN module](remote-functions.md) the display switches to night as soon as the parking lights or low
  beams are on, and back to day when they go off (3 second delay, so flashing the lights does not switch it). Sun/moon applies until the lights change
  again. Turn it off in the settings under brightness ("Night with headlights"). Needs all firmwares from 1.12.13.
- **BOOT button:** short press = next page, long press = day/night.
- The display only turns off when the WiCAN has reported for 5 minutes that the car is asleep (no current from or into the battery, 12 V below
  the wake threshold). Tap to turn it back on. While driving, while charging and as long as no data comes from the WiCAN, it stays on.

The firmware detects the version (V3 or V4) at startup. **The V4 is the better choice:**

| | V3 | V4 |
|---|---|---|
| Brightness | Backlight only on or off, the picture itself is darkened | Dimmable backlight |
| Power | **USB 5 V.** According to Waveshare, touch fails on the 7–36 V input without a battery | USB 5 V or screw terminal |

## 1.8 inch

| Preconditioning | Driving | Charging | Details |
|---|---|---|---|
| <img src="../display_parked_en.png" width="180" alt="Preconditioning"> | <img src="../display_drive_en.png" width="180" alt="Driving"> | <img src="../display_charging_en.png" width="180" alt="Charging"> | <img src="../display_details_en.png" width="180" alt="Details"> |

- Power with a bar (red = drawing power, green = charging and regeneration), 4 times per second
- State of charge, range, battery temperature with a traffic-light color, outside temperature, 12 V system
- While charging: time remaining and charging power
- **BOOT button:** details page with SOH, capacity, cells, Wi-Fi, API PIN, brightness and power-off delay
- **Power-off delay:** when USB power goes away, the display turns itself off after 0 to 5 minutes

*All pictures were rendered on a PC with sample values.*
