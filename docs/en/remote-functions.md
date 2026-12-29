# Remote functions with the K-CAN module

**English** · [Deutsch](../fernfunktionen.md) · [Back to the overview](../../README.md)

Lock, unlock, precondition and flash the lights from the web interface, MQTT and Home Assistant, without BMW's servers and without the app. This needs a second
ESP32, permanently connected to the interior bus. It talks **only** to the main adapter on the OBD port, which stays the single interface to your
network.

<p align="center"><img src="../overview_en.svg" alt="Overview with the main adapter and the K-CAN module" width="820"></p>

> [!WARNING]
> The module **sends** on a vehicle bus. Use it at your own risk. The commands and the wiring were confirmed on a 2017 i3 94 Ah by actually sending
> them. Other model years may differ.

## Wiring

The telematics unit sits under the rear seat. The interior CAN bus (K-CAN4) is available there too.

<p align="center"><img src="../wiring_en.svg" alt="Wiring diagram: telematics plug, buck converter and WiCAN-USB" width="820"></p>

| WiCAN-USB | Telematics plug (26 pins) | Wire color on the test car |
|---|---|---|
| CANH | Pin 5 | grey |
| CANL | Pin 6 | black |
| GND | Pin 14 or body ground | |
| TR | **leave open** | (would add a termination resistor) |

The original control unit stays plugged in, the module is connected in parallel. Check the pins in the wiring diagram and with a multimeter before connecting
anything (car awake: CAN high slightly above 2.5 V, CAN low slightly below).

**Power:** the WiCAN-USB needs **5 V over USB, permanently**, otherwise commands do not work while the car is parked. A USB socket that turns off with the car is
not enough, and many power banks switch off at such a low current. For a permanent installation, use a 12 V to 5 V converter with a low idle current on permanent
12 V (telematics plug pin 1), with its own fuse (1 A) close to the tap. This supply is a suggestion and has not been tested in long-term use yet.

## Setup

1. Update the **main adapter** to 1.12.2 or newer (*Update*, `bmw_i3_wican_ota.bin`).
2. Recommended: set **your own hotspot password** (*Settings → Hotspot*, and on the display too). The default password is public. As long as it is in use, the web
   interface only shows values on the `BMW-i3` hotspot. Remote commands, settings and updates then only work from your home Wi-Fi. Way out without home Wi-Fi:
   briefly unplug the adapter, then everything is available on the hotspot for 10 minutes.
3. Flash the **K-CAN module**: `bmw_i3_kcan_full.bin` over USB at address `0x0`, or `bmw_i3_kcan_ota.bin` through the update page of the firmware that is currently
   on it. The `_full.bin` erases an existing pairing, so pair it again afterwards (step 4).
4. **Best paired before installing it:** power the module, then choose *Settings → K-CAN module → Pair* on the main adapter. The module can be paired for
   10 minutes after it is switched on.

   <img src="../web_kcan_en.png" alt="K-CAN module card in the settings" width="560">

5. Install it. The status page now shows the **Remote functions** card. Open a door: if it shows up there, the wiring is correct.

## Using it

**Web interface:** the *Remote functions* card on the status page. *Unlock* has to be tapped twice.

<img src="../web_remote_en.png" alt="Remote functions card on the status page" width="640">

The [*Car*](web-interface.md#the-car) card below it shows open doors, lids and the lock in the picture (from 1.15.0).

**MQTT** (prefix as configured, default `bmw_i3`). The topic names are German in both languages:

| Topic | Meaning | Value |
|---|---|---|
| `bmw_i3/Ansteuern/Verriegeln` | Lock | Button: `true` triggers it (also `1`, `ON`, `PRESS`), then the value goes back to `false`. `false` never triggers anything |
| `bmw_i3/Ansteuern/Entriegeln` | Unlock | same |
| `bmw_i3/Ansteuern/Klimatisieren` | Start climate | same |
| `bmw_i3/Ansteuern/Lichthupe` | Flash lights | same |
| `bmw_i3/Verriegelt` | Locked | `true` = locked, `false` = unlocked (also if only the driver door is unlocked) |
| `bmw_i3/Tueren/Vorne_Links_offen`, `Vorne_Rechts_offen`, `Hinten_Links_offen`, `Hinten_Rechts_offen` | Doors: front left, front right, rear left, rear right | `true` = open |
| `bmw_i3/Tueren/Fronthaube_offen`, `Heckklappe_offen` | Front hood, tailgate | `true` = open |
| `bmw_i3/Klima/Standklimatisierung` | Preconditioning | `true` = running |
| `bmw_i3/Fahrlicht` | Headlights | `true` = parking lights or low beams on. Only while the car is awake |
| `bmw_i3/System/KCAN_Modul_verbunden` | Module | `true` = reachable |
| `bmw_i3/System/Letzter_Fernbefehl` | Last command and its result | e.g. `Lock: done` |

Home Assistant creates the lock, the buttons and the sensors through discovery. A lock can only have one command topic there, so it unlocks with the word `UNLOCK` on
`Ansteuern/Verriegeln`. In ioBroker, set for example `mqtt.0.bmw_i3.Ansteuern.Klimatisieren` to `true`.

**Result:** *done* means the effect was seen on the bus (lock, lights, climate). *sent, effect not seen* means a control unit acknowledged the command, but no
matching feedback came.

All four commands were tested on a 2017 i3 94 Ah through the dashboard. Still unknown: the horn, switching the climate off, and unlocking all doors (the command
unlocks the driver door).
Flashing the lights also works with the car parked after unlocking it (confirmed on 29 December 2026 after the car had been standing for days). It has not been
tested yet as the very first command after a long rest.

## Reachable while parked

Without the module, the main adapter goes fully to sleep when the car is parked (Wi-Fi off). With the module it goes into **standby** instead: hotspot and CAN off, home
Wi-Fi on in a low-power mode, MQTT status `standby`. The module wakes up briefly at regular intervals and asks for commands, every 2 seconds by default, so a
command takes a few seconds.

- Below 12.2 V (adjustable) the adapter goes fully to sleep to protect the 12 V battery. The same happens after 30 minutes without home Wi-Fi. Commands then only
  work again after the car has been awake once. It reports the reason beforehand via MQTT (`bmw_i3/System/Schlafgrund`, not possible when
  Wi-Fi is lost) and in the log after waking up ("Deep sleep from 19:52, 12.1 V, after 3:12 h: …"). From 1.12.20 it also appears on the status page
  under System ("Last deep sleep") and via MQTT in `bmw_i3/System/Letzter_Tiefschlaf`.
- If the adapter thinks Wi-Fi is connected but the MQTT server cannot be reached for 3 minutes, it reconnects Wi-Fi (at most every
  10 minutes). This helps when the router has silently dropped the adapter while it was in power-save mode. From 1.12.19.
- Up to 1.13.5 a bug kept the main adapter's radio on all the time in standby (24 mA measured at 12 V). From 1.13.6 it sleeps between the router's
  Wi-Fi beacons.
- Standby current: the main adapter in standby and the module together draw about 15 mA (measured on a bench supply at 12.5 V, from 1.13.6). Long
  parking periods in the car have not been tested yet, so please keep an eye on `Bordnetz_12V` (12 V) for the first few days.
- *Settings → Remote functions → Response time while parked:* 2, 5 or 10 seconds. The longer, the less power the module uses, but a command takes that much
  longer to arrive.
  Once the car has been asleep for an hour, the module asks only every 30 seconds (never less often), so a command then takes up to 30 seconds.
  From 1.13.3.
- You can turn this off under *Settings → Remote functions → Reachable while asleep*.

## Security

- Every message is signed with HMAC-SHA256. A command is only valid for the one request from the module that it answers, so recording it and sending it again later
  does nothing. The two devices agree on the key while pairing (Curve25519).
- Old MQTT commands are never carried out later (retained messages, ioBroker after a restart).
- The module sends nothing unless the car is in P.
- Except for a command, the module only listens and cannot disturb the bus.
- Anyone with access to your MQTT broker or home network can unlock the car. Protect the broker with a user and password, and set a password for the web
  interface.

## Troubleshooting

| Message | Meaning |
|---|---|
| Module not reachable | No power, or the main adapter is fully asleep |
| no reaction from the car | Nobody on the bus acknowledges: check the contact on CANH and CANL |
| bus not readable | Traffic, but no valid messages: check the wiring |
| blocked, not in P | Commands only work in P |

**LEDs:** from 1.13.5 the LEDs controlled by the firmware stay off on both the module and the main adapter. The web interface shows whether the
module is running under *Settings → K-CAN module*.

**Standby current:** from 1.12.8 to 1.13.4 a bug kept the module awake almost all the time even while the car was asleep (24 to 30 mA measured at
12 V). Please update to 1.13.5 or newer.

**Updating the module without removing it:** in the main adapter's web interface, go to *Update → Update the K-CAN module* and choose `bmw_i3_kcan_ota.bin`. The
main adapter sends it to the module by radio. This takes one to two minutes and also works while the car is parked. Every piece is signed with the pairing key. The
module only switches to the new firmware once it is complete, the checksum is right and it is marked as firmware for the K-CAN module. Otherwise the old one stays.

- This works from module firmware 1.12.5. Flash older modules once over USB with `bmw_i3_kcan_full.bin` at address `0x0` (see below) and pair them
  again afterwards.
- Fallback: *Settings → K-CAN module → Open maintenance Wi-Fi*. The module then opens its own Wi-Fi for 10 minutes, the password is shown next to it. This
  only works from module firmware 1.12.7, before that the Wi-Fi never came up.

**Flashing the module over USB:** the WiCAN-USB has its own USB-to-serial chip (WCH CH343) on the USB-C port. Through it, the
[Espressif web flasher](https://espressif.github.io/esptool-js/) puts the module into download mode by itself, even while it is asleep. Write
`bmw_i3_kcan_full.bin` to address `0x0`, then briefly unplug the module (the web flasher does not restart it) and **pair it again**, because the `_full.bin`
erases the pairing. On Linux the port is usually `/dev/ttyACM0`, and your user needs access to it (group `dialout`). If the flasher still cannot connect: short
the contacts that MeatPi shows for the WiCAN-USB in its [update guide](https://meatpihq.github.io/wican-fw/config/firmware-update) while plugging in the USB cable.
- If new firmware cannot reach the main adapter for 15 minutes, the module goes back to the previous version by itself.
- While the transfer runs, the web interface does not respond and the display briefly shows "Waiting for WiCAN".

**Main adapter replaced or completely reflashed:** briefly disconnect the module from power. 30 seconds after switching it on, it can be paired again for a few
minutes.

**Time from the car (from 1.12.12):** the module reads the time the car sends on the K-CAN (message 0x2F8, the iDrive clock) and reports it
to the main adapter. The adapter sets its clock from it, and so do the display, the history and MQTT. The car clock takes priority: as soon as
it arrives, the adapter switches NTP off until the next start. If the iDrive clock is wrong, the display and timestamps are wrong too. NTP
(home Wi-Fi) only applies until the first time from the car arrives, for example without a module. *Settings → K-CAN module* shows the car
clock (decoded and raw) and the adapter clock with its source. Needs main adapter and module 1.12.11 or newer.

**On a PC:** serial monitor (115200 baud) on the module's USB-C port. From module firmware 1.12.8 the log shows up there (before, it was not visible through
this port). Commands: `status` (including the time from 0x2F8), `log` (the last 40 entries) and `entkoppeln` (unpair). From 1.13.5 input no longer wakes a sleeping
module: briefly disconnect it from power, it then stays awake for at least 1 minute. `status` and `log` keep it awake for another 2 minutes. Opening the monitor may restart the module.

## Capture

To find new commands (for example what the telematics unit sends to flash the lights while the car is parked), the module can record
the K-CAN without anyone having to reach the module. In the settings under K-CAN module: **Start capture**.

- The module stays awake for up to 10 minutes and records every ID when it first appears, changes in content (up to 20 per ID,
  all of them for 0x5E0–0x5FF, 0x3A3 and 0x2A2) and all frames of the last few seconds.
- It stops by itself 3 seconds after the exterior lights come on (0x21A) or 0x5E1 with `60 F1` appears, and sends the recording to the
  main adapter by radio. The section "All frames" then shows what was on the bus just before. **Stop and fetch** works at any time.
- **Download capture** returns a text file. It stays stored in the main adapter until the next capture arrives.
- Needs the main adapter and the module from 1.12.15 (update the module by radio, see above).

To capture the flash command: lock the car and let it fall asleep, start the capture, flash the lights from the BMW app and wait (the
app often takes one or two minutes), then download the file.

## Thanks

To **AgentiMi** from the BMW i3 community, who was the first to decode the remote commands on K-CAN4 and shared what he found: the commands for lock, unlock and climate,
the meaning of the status messages and the plug pinout.
