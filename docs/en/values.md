# Values and MQTT topics

**English** · [Deutsch](../messwerte.md) · [Back to the overview](../../README.md)

Every value has a key and is published on the topic `bmw_i3/<key>/state`, for example `bmw_i3/soc/state` → `98.7`. The prefix `bmw_i3` can be changed.
The keys are German and the same in both languages. Only the display names in Home Assistant follow the language setting.

## Values

### Battery

| Value | Key | Unit |
|---|---|---|
| State of charge (as in the cluster) | `soc` | % |
| HV battery state of charge (gross) | `soc_hv` | % |
| SOC window, top / bottom | `soc_max`, `soc_min` | % |
| HV voltage | `spannung` | V |
| HV current (negative = discharging) | `strom` | A |
| HV power (negative = discharging) | `leistung` | kW |
| Battery temperature min / max / average | `temp_min`, `temp_max`, `temp_avg` | °C |
| Cell voltage min / max / average | `zelle_min`, `zelle_max`, `zelle_avg` | V |
| Capacity average, smallest / largest cell | `kapazitaet`, `kapazitaet_min`, `kapazitaet_max` | Ah |
| State of health | `soh` | % |
| Aging factor | `alterungsfaktor` | % |
| Cell resistance (factor) | `widerstand` |  |
| Cell SOC min / max / average | `zell_soc_min`, `zell_soc_max`, `zell_soc` | % |
| Cell open-circuit voltage min / max / average | `ruhespannung_min`, `ruhespannung_max`, `ruhespannung` | V |
| SOC is estimated (while charging) | `soc_geschaetzt` | ON/OFF |

### Range, trip and consumption

| Value | Key | Unit |
|---|---|---|
| Maximum range (ECO PRO+) | `reichweite` | km |
| Range as in the cluster (current drive mode) | `reichweite_kombi` | km |
| Range Comfort / ECO PRO / ECO PRO+ ¹ | `reichweite_comfort`, `reichweite_ecopro`, `reichweite_ecoproplus` | km |
| Consumption: range basis, trip, since reset | `verbrauch_reichweite`, `verbrauch_fahrt`, `verbrauch_reset` | kWh/100 km |
| Average speed, trip / since reset | `tempo_fahrt`, `tempo_reset` | km/h |
| Auxiliary consumers (heating, A/C, 12 V) | `nebenverbraucher` | kW |
| Odometer | `kilometerstand` | km |
| Ready to drive | `fahrbereit` | 1/0 |
| Speed, parking brake ² | `geschwindigkeit`, `parkbremse` | km/h, 1/0 |

### Charging

| Value | Key | Unit |
|---|---|---|
| Charging | `laden` | ON/OFF |
| AC voltage, phase 1 / 2 ² / 3 ² | `ac_spannung`, `ac_spannung_2`, `ac_spannung_3` | V |
| AC current, phase 1 / 2 ² / 3 ² | `ac_strom`, `ac_strom_2`, `ac_strom_3` | A |
| AC charging power, all phases | `ac_leistung` | kW |
| Time remaining, finish time | `restladezeit`, `ladeende` | min, timestamp |
| Charging station connected, allowed current ² | `wallbox`, `wallbox_strom` | 1/0, A |
| Charging cable connected, rating ² | `ladekabel`, `ladekabel_strom` | 1/0, A |
| Charging state and plug (raw values) ² | `ladestatus`, `ladestecker` |  |
| Charger: HV voltage, HV current, grid frequency, power limit | `lader_hv_spannung`, `lader_hv_strom`, `netzfrequenz`, `lader_leistungsgrenze` | V, A, Hz, % |

### Tires, temperatures, climate

| Value | Key | Unit |
|---|---|---|
| Tire pressure / target pressure per wheel ³ | `reifen_vl` …, `reifen_soll_vl` … | bar |
| Tire temperature per wheel ³ | `reifentemp_vl` … | °C |
| Remaining sensor battery life per wheel ³ | `reifensensor_vl` … | months |
| Outside temperature, cabin temperature | `aussentemp`, `innentemp` | °C |
| Motor temperature 1 / 2 | `motortemp_1`, `motortemp_2` | °C |
| A/C compressor, its power, climate off ² | `klimakompressor`, `klimakompressor_leistung`, `klima_aus` |  |

### Adapter

| Value | Key | Unit |
|---|---|---|
| 12 V system (measured in the WiCAN) | `bordnetz` | V |
| Car awake | `auto_wach` | ON/OFF |
| Car has answered in the last 2 min | `can_aktiv` | ON/OFF |
| Display connected (polled in the last 5 s) | `display` | ON/OFF |
| State of the CAN chip | `can_bus` | off / ok / error / bus_off |
| Last answer from the car | `zuletzt` | timestamp |
| Wi-Fi signal, IP address, uptime | `rssi`, `ip`, `uptime` | dBm, –, s |

¹ Which value is ECO PRO and which is ECO PRO+ is an assumption.<br>
² Not yet verified on the car. The *More values* page marks these values as "unverified".<br>
³ One key per wheel: `_vl` front left, `_vr` front right, `_hl` rear left, `_hr` rear right.

Where the values come from and how they are converted is described in [protocol.md](protocol.md).

## Adapter topics

| Topic | Content |
|---|---|
| `bmw_i3/status` | `online`, `standby` (car asleep, adapter reachable for remote commands), `sleep` (car and adapter asleep) or `offline` |
| `bmw_i3/<key>/state` | Values from the tables above |
| `homeassistant/…/config` | Home Assistant discovery (can be turned off) |

All values are *retained*. Changed values are sent at most every 2 seconds, and everything is sent once every 10 minutes.

The K-CAN module adds topics for the lock, the doors and the commands, see [remote-functions.md](remote-functions.md#using-it).

## Changes in earlier versions

- **1.12.0:** doors, lids and central locking are back, with the optional K-CAN module and under new keys.
- **1.9.0:** `alterungsfaktor` is now in % (90.3 instead of 0.903). Doors and locking over OBD were removed because the control unit does not answer on the i3, and so
  were `widerstand_min` and `widerstand_max`. Home Assistant removes the old sensors by itself.
- **1.6.0:** `reichweite` is the maximum range. The value from the cluster is now `reichweite_kombi`.
