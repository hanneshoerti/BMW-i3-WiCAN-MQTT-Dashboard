# BMW i3 (I01): diagnostic identifiers

**English** · [Deutsch](../protocol.md) · [Back to the overview](../../README.md)

Taken from a Bluetooth recording of the Android app **electrified** (2017 BMW i3 94 Ah, vLinker BM+) and compared with its display value by value. Then checked again on a
WiCAN-OBD with raw CAN frames. The test `tools/test_protocol.cpp` runs the real responses through the firmware's decoder.

Some identifiers come from [OBDb](https://github.com/OBDb/BMW-i3). The details taken from there are licensed under
[CC-BY-SA-4.0](https://creativecommons.org/licenses/by-sa/4.0/). What has been verified on the test car is stated in each case, everything else is marked as *unverified*.

The *Diagnostics* page of the web interface shows the raw responses of your own car:

<img src="../web_diagnose_en.png" alt="Diagnostics page with the raw responses" width="640">

## Basics

| | |
|---|---|
| Bus | CAN 500 kbit/s, 11-bit IDs, on the OBD port |
| Addressing | BMW-style "extended": the first data byte is the target address |
| Request | CAN ID `0x6F1`, data `[ECU, 03, 22, DID-hi, DID-lo, 00, 00, 00]` |
| Response | CAN ID `0x600 + ECU`, first byte `F1` (tester address), then ISO-TP |
| Flow control | after the first frame: `[ECU, 30, 00, 00, 00, 00, 00, 00]` to `0x6F1` |
| Please wait | `F1 03 7F 22 78`: the control unit needs more time, the response follows |

Example: state of charge

```
→ 6F1  07 03 22 DD BC 00 00 00          request to ECU 07, DID DDBC
← 607  F1 10 09 62 DD BC 03 DB          first frame, 9 bytes, positive response 62
→ 6F1  07 30 00 00 00 00 00 00          flow control
← 607  F1 21 03 4F 00 6E FF FF          consecutive frame
   → 62 DD BC 03 DB 03 4F 00 6E  =  98.7 % / window 84.7 / 11.0
```

Byte index below: `0` = `62`, `1–2` = DID, data starts at `3`. `u16[i]` = two bytes from `i`, big endian.

## Battery control unit (SME), address `07`, response `0x607`

| DID | Value | Conversion | Example → display |
|---|---|---|---|
| `DDBC` | State of charge (displayed), SOC window top / bottom | `u16[3]/10`, `u16[5]/10`, `u16[7]/10` % | `03 DB 03 4F 00 6E` → 98.7 / 84.7 / 11.0 |
| `DD68` | HV voltage | `u16[3]/100` V | `98 50` → 389.9 V |
| `DD69` | HV current (negative = discharging) | `s32[3]/100` A | `FF FF FE 87` → −3.77 A |
| `DDC4` | SOC HV (gross) | `u16[3]/100` % | `1F B8` → 81.2 % |
| `DDC0` | Temperature min / max / average | `s16[3]`, `s16[5]`, `s16[7]` `/100` °C | `FE 0D FE D5 FE 90` → −5.0 / −3.0 / −3.7 |
| `DDBF` | Cell voltage min / max | `u16[3]`, `u16[5]` `/1000` V | `0F DB 0F DF` → 4.059 / 4.063 |
| `DFA0` | Capacity min / max / average, cell voltage min / max / average, … | capacity `u16[3,5,7]/100` Ah, cell `u16[9,11,13]/10000` V | `21 DB` → 86.7 Ah |
| `6335` | SOH | `s32[3]` % | `00 00 00 56` → 86 % |

Power = voltage × current (electrified calculates it the same way: 390 V × −3.77 A = −1.47 kW).

## Instrument cluster, address `60`, response `0x660`

Probably only answers with the ignition on.

| DID | Value | Conversion | Example |
|---|---|---|---|
| `420C` | Range | `u16[3]` = shown in the cluster (current drive mode, confirmed), `u16[5]` Comfort, `u16[7]` ECO PRO, `u16[9]` ECO PRO+ (which of the two is which is an assumption). Firmware: `reichweite` = highest of the three values (= ECO PRO+) | Preconditioning: 108 / 102 / 102 / 162 km, charging: 145 / 133 / 145 / 145 km |
| `D112` | Outside temperature | `u8[3] / 2 − 40` °C | `44` → −6.0 °C |
| `D10D` | Odometer | `u32[3]` km (the same value twice), verified on the car | `00 01 E8 14` → 124,948 km |
| `D107` | Speed (unverified) | `u16[3] / 10` km/h | `00 00` while parked |

## Charger, address `15`, response `0x615`

Compared with one recording during AC charging (single phase, app: *CHARGING, 230 V, 5.9 A, 1.4 kW, finish 21:20*) and one without a charging cable.

| DID | Value | Conversion | Charging | No cable |
|---|---|---|---|---|
| `DF25` | Number of AC phases used for charging | `u8[3]`: 0 = no AC charging (also during DC), 1 or 3 | `01` | `00` |
| `DE86` | AC voltage phase 1 | `u16[3]` V | `00 E6` → 230 V | `00 00` |
| | HV voltage at the charger ¹ | `u16[7] / 10` V | `0F 42` → 390.6 V | `0F 43` → 390.7 V |
| | 12 V at the charger ¹ (not published) | `u8[9] / 10` V | `8B` → 13.9 V | `8D` → 14.1 V |
| | AC voltage phase 2 / 3 ¹ | `u16[11]`, `u16[13]` V | `00 00` (single phase) | `00 00` |
| `DE87` | AC current phase 1 | `u16[3]/10` A | `00 3B` → 5.9 A | `00 00` |
| | HV current at the charger ¹ | `u16[7] / 10 − 204.7` A | `08 20` → 3.3 A | `07 FF` → 0.0 A |
| | AC current phase 2 / 3 ¹ | `u16[13]/10`, `u16[15]/10` A | `00 00` (single phase) | `00 00` |
| `DE84` | Grid frequency ¹ | `u8[3] / 4` Hz | `C7` → 49.75 Hz | `00` |
| | Charger power limit ¹ | `u8[7]` % | `64` → 100 % | `64` |

¹ Checked against these recordings (plausible: HV voltage matches the battery, 390 V × 3.3 A ≈ 1.3 kW at 1.36 kW AC).

`DE87` also holds the highest AC current in `u16[5]/10`, the HV current limit in `u16[9]/10` and the highest HV current in `u16[11]/10 − 204.7`.

### Three-phase charging: up to three chargers (since 1.15.6)

At 11 kW, three chargers share the phases. `DE86`/`DE87` only show the first one.

| Charger | Identifier | Layout | On the car at 11 kW |
|---|---|---|---|
| 1 (charging electronics `15`) | `DE86`, `DE87` | see above | L1: 236 V, 15.8 A |
| 2 (charging electronics `15`) | `DFBA` voltage, `DFBB` current | same as `DE86` and `DE87` | L2: 15.2 A |
| 3 (drive electronics `1A`) | `DE85` | `u16[3] − 30000` W DC, `u16[7] − 30000` W AC | L3: not verified yet |

AC power = sum of voltage × current over all phases (single phase: 230 V × 5.9 A = 1.36 kW, app: 1.4 kW). Chargers 2 and 3 are only
polled during AC charging. Layout taken from the ECU descriptions in the
[OVMS](https://github.com/openvehicles/Open-Vehicle-Monitoring-System-3) project (`vehicle_bmwi3`).

### AC or DC: charging method and state

Part of `DE6E` (address `1A`, the same response as the remaining charge time):

| Byte | Value | Meaning |
|---|---|---|
| `u8[17]` | Charging method | 0 none, 1 AC type 1, 2 AC type 2, 3 DC CHAdeMO, 4 DC type 1 combo, 5 AC China, 6 / 7 AC via type 1 / type 2 combo, 8 / 9 DC via type 2 combo (CCS), 10 DC China |
| `u8[18]` | Charging state | 0 not charging, 1 initializing, 2 charging, 3 paused, 4 finished, 5 error |

Verified on the car: AC single phase `02 02`, DC at a fast charger `09 02` (20.9 kW).

```
Charging     DE84  62 DE 84 C7 00 01 5E 64 00 00 00 00 02 00 00 00 00 00 00
             DE86  62 DE 86 00 E6 10 68 0F 42 8B 8B 00 00 00 00
             DE87  62 DE 87 00 3B 00 3C 08 20 00 A0 08 20 00 00 00 00
             DFBB  62 DF BB 00 00 00 04 07 FF 00 A0 07 FF 00 00 00 00
No cable     DE84  62 DE 84 00 00 01 5E 64 00 00 00 00 01 00 00 00 00 00 00
             DE86  62 DE 86 00 00 10 68 0F 43 8D 8D 00 00 00 00
             DE87  62 DE 87 00 00 00 00 07 FF 00 A0 07 FF 00 00 00 00
11 kW        DFBB  62 DF BB 00 00 00 98 08 59 00 A0 08 5A 00 98 00 00
DC, 20.9 kW  DE84  62 DE 84 00 00 01 5E 64 00 00 00 00 01 00 00 00 00 00 00
             DE86  62 DE 86 00 00 10 68 0F 71 8E 8D 00 00 00 00
             DE6E  62 DE 6E 01 00 00 00 B1 03 00 01 01 81 B0 00 BA 00 09 02 13 00 07 ...
```

## Instrument cluster: more identifiers

Consumption, auxiliary consumers and trip computer were verified on the test car (Dec. 2026), speed has not been yet.

| DID | Value | Conversion | Example |
|---|---|---|---|
| `D111` | Consumption (range basis), auxiliary consumers | `u16[11] / 1000` kWh/100 km, `u16[13] / 100` kW (`u16[3..9]`: ranges, not used) | `3C 6F 00 2B` → 15.471 kWh/100 km, 0.43 kW |
| `D129` | Trip computer, average consumption and speed (trip) | `u16[3] / 10` kWh/100 km, `u16[5] / 100` km/h | `00 96 0E 4C` → 15.0 / 36.6 |
| `D12A` | the same since reset | like `D129` | `00 9F 0D 7A` → 15.9 / 34.5 |
| `D107` | Speed | `u16[3] / 10` km/h | |

## Battery: more values from `DFA0`

Checked against our recording and on the test car (Dec. 2026; `FF FF` = not available, ignored):

| Byte | Value | Conversion | Our recording |
|---|---|---|---|
| `u16[21]`, `[23]`, `[25]` | Internal resistance (factor) min / max / average | `/ 10000` (min/max never arrive on the i3, only the average is published) | `FF FF`, `FF FF`, `23 44` → 0.903 |
| `u16[27]`, `[29]`, `[31]` | Cell SOC min / max / average | `/ 100` % | 81.23 / 83.02 / 81.92 % (SOC HV 81.2 %) |
| `u16[33]`, `[35]`, `[37]` | Open-circuit voltage min / max / average | `/ 10000` V | `FF FF` (later also 3.889 V) |
| `u16[39]` | Aging factor | `/ 100` % (since 1.9.0, before that a factor `/ 10000`) | `23 44` → 90.3 % |

Internal resistance and aging factor have always shown the same value so far (0.903 and 0.910). Their exact meaning is not documented, but the values are stable and plausible.

## Tires, address `29`, response `0x629`

Compared with the iDrive display on the test car after a drive: pressure, target pressure and temperature match. While parked without a current reading, placeholders arrive (6.30 bar,
127 °C), which are discarded.

`DC98` / `DC99` / `DC9A` / `DC9B` = front left / front right / rear left / rear right, 32 bytes each. **Note: pressure and target pressure are little endian.**

| Byte | Value | Conversion | Example |
|---|---|---|---|
| `u8[7]` | Sensor position | | `00` |
| `[8-9]` (LE) | Tire pressure | `/ 1000` bar | `4D 08` → 2.125 bar |
| `s8[10]` | Tire temperature | °C | `0A` → 10 °C |
| `[11-12]` (LE) | Target pressure | `/ 1000` bar | `D0 07` → 2.0 bar |
| `u8[15]` | Reception | % | `49` → 73 % |
| `[18-19]` (LE) | Remaining sensor battery life | months | `05 00` → 5 |

## More identifiers (*More values* page, unverified except motor temperature and ready to drive)

| Address | DID | Value | Conversion |
|---|---|---|---|
| `40` | `D130` | Parking brake | `u8[3]` 0/1 |
| `40` | `D906` | A/C compressor state / power | `u8[4]`, `u8[5]` % |
| `78` | `D92C` | Climate off | `u8[3]` 0/1 |
| `1A` | `DE00` | Charger connected, ready to drive (ready to drive verified; also SOC, min. SOC) | `u8[6]`, `u8[8]` |
| `1A` | `DEA6` | Motor temperature 1 / 2 (verified, plausible after a drive) | `s16[3]`, `s16[5]` × 39 / 2500 °C |
| `14` | `DEF5` | Charging plug state, cable rating | `u8[3]`, `u8[4]` A (`FF` = no cable) |

## Charging socket, address `14`, response `0x614` (verified on single-phase)

| DID | Value | Conversion | Example |
|---|---|---|---|
| `DEF6` | Pilot signal active, duty cycle, current allowed by the charging station | `u8[3]` 0/1, `u8[4]` %, `u8[5]` A | `01 43 28` → on, 67 %, 40 A |

## Body, address `56` (removed)

`DCDD` (doors, lids, central locking, format from another i3) never returns a value on the test car. The identifier has not been polled since 1.9.0.

## Climate control, address `78`, response `0x678`

| DID | Value | Conversion | Example |
|---|---|---|---|
| `D85C` | Cabin temperature (verified) | `s8[3]` °C | `0C` → 12 °C |

## Charging interface, address `1A`, response `0x61A`

Address `1A` is probably the drive electronics (EME). Among other things it returns the remaining charging time.

| DID | Value | Conversion | Example |
|---|---|---|---|
| `DE6E` | Remaining charging time | `u16[57]` min, `FF FD` = not charging | `00 E2` → 226 min (17:34 + 3:46 = **21:20**) |

The response is 61 bytes long and contains more values: `u16[42]/100` is the SOC HV (`1E 50` → 77.6 %), `u16[44]` is also 226, `u8[46]` = `E6` (230), `u8[47]` = `06`. Their exact meaning is
still open.

## Other

- Address `40`, DID `F190`: vehicle identification number (ASCII)

## Making your own recording (Android)

1. Developer options → set **Bluetooth HCI snoop log** to **Enabled** (not "Filtered"), turn Bluetooth off and on.
2. Connect electrified with an ELM327 adapter (e.g. vLinker BM+), leave each tab open for a minute and take screenshots.
3. Run `adb bugreport bugreport.zip` and find `btsnoop_hci.log` in it (`unzip -l bugreport.zip | grep btsnoop`).
4. The ELM327 commands are in the log as text (e.g. `22 DD BC`, `ATCEA07`).
