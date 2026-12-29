# Web interface

**English** · [Deutsch](../weboberflaeche.md) · [Back to the overview](../../README.md)

The main adapter comes with its own web interface. It runs in the browser on your phone and PC, in English or German, without an app and without
internet. On your home Wi-Fi it is at `http://bmw-i3.local` (or the adapter's IP address), on the hotspot at `http://192.168.4.1`.

Try it without a car: **[Live demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/)**

| Status | While charging | On the phone |
|---|---|---|
| <a href="../web_status_en.png"><img src="../web_top_en.png" width="330" alt="Status page"></a> | <a href="../web_status_charging_en.png"><img src="../web_top_charging_en.png" width="330" alt="Status page while charging"></a> | <img src="../web_mobile_en.png" width="170" alt="On the phone"> |

## The car

<img src="../web_car_en.gif" alt="Car card in motion: doors and lids open, the lock closes, the car charges" width="760">

The **Car** card shows tires, temperatures, doors, lids and the lock where they are on the car (from version 1.15.0).

### Tires, seen from above

- Pressure, target pressure and temperature are next to each wheel.
- If at least 0.2 bar are missing, the wheel and its pressure turn orange, from 0.4 bar red. It also says "low pressure".
- Below, you can see how long the tire sensor batteries will last at least.
- Gray wheels mean: no reading yet. The sensors only transmit while driving.

<img src="../web_car_tire_en.png" alt="Two tires with low pressure: front right red, rear left orange" width="760">

### Temperatures, seen from the side

- **Motor** at the rear, with both sensors. The higher one sets the color.
- **Battery** in the floor, the average of all sensors. The cells fill up with the state of charge: each of the eight stands for 12.5 % (from 1.15.1).
- **Cabin** behind the windows and **outside temperature** in front of the car.

Each temperature, including the tires, has a thermometer in front of it (from 1.15.3). Its color and level show the range:

| Color | Temperature |
|---|---|
| Blue | below 10 °C |
| Green | 10 to 40 °C |
| Orange | above 40 to 80 °C |
| Red | above 80 °C |
| Gray | no value yet |

### Doors, lids and lock

This part comes with the optional [K-CAN module](remote-functions.md).

- Each door, the front hood and the tailgate open in the picture when they open on the car. Open parts are yellow, and the top line says what is open.
- The side view shows the doors on the right, the top view shows all four.
- The lock opens and closes. The car in the picture blinks once when locking and twice when unlocking.
- When the car sleeps, a change shows up a little later: the module then only reports every few seconds.
- If the module cannot be reached, the card shows neither doors nor lock. An old state would be misleading.

| Everything open, motor hot | Driver door and tailgate open |
|---|---|
| <img src="../web_car_open_en.png" alt="All doors and lids open, motor red" width="420"> | <img src="../web_car_door_en.png" alt="Front left door and tailgate open" width="420"> |

### While charging

The car glows green and the charging cable is plugged in. The battery fills up with the state of charge, and the cell being charged pulses.

<img src="../web_car_charging_en.png" alt="Car while charging, glowing green with the charging cable" width="760">

### On the phone

On the phone, both views are stacked.

<img src="../web_car_mobile_en.png" alt="Car card on the phone" width="320">

## What else is on the status page

- **Connections:** car, CAN, Wi-Fi, MQTT, display and K-CAN module at a glance
- **Live and Refresh now:** *Live* reads every half second for up to 10 minutes and keeps the car awake. *Refresh now* reads everything once
- **State of charge and range:** with all driving modes and the value in the instrument cluster. While charging, with power and end of charging
- **Power:** consumption or regeneration as a bar from 50 to 125 kW
- **Remote functions:** climate, lock, unlock and flash lights (with the [K-CAN module](remote-functions.md))
- **AC charging:** power, voltage and current per phase, end of charging, wallbox current and grid frequency
- **DC charging:** power, voltage and current at the battery, end of charging (since 1.15.6)

<img src="../web_charge_dc_en.png" alt="DC charging card showing 20.92 kW" width="760">

- **Battery:** health, capacity, temperature, cell voltage, gross state of charge and aging
- **Consumption:** auxiliaries, average of this trip and since the reset
- **History:** state of charge and power of the last 2 hours, health and capacity over more than a year. Point or tap to read any value
- **System:** firmware of all devices, Wi-Fi, memory and uptime

## The other pages

| More values | Settings | Diagnostics |
|---|---|---|
| <img src="../web_more_en.png" width="270" alt="More values"> | <img src="../web_config_en.png" width="270" alt="Settings"> | <img src="../web_diagnose_en.png" width="270" alt="Diagnostics"> |
| All values by group. Values not yet confirmed on the car are marked as unverified | Wi-Fi, hotspot, MQTT, polling, power management, K-CAN module and language | Raw answers to all requests and the log |

Under **Update** you update the main adapter, the display and the K-CAN module.

*All pictures show sample data and were rendered on a PC.*
