# Values and MQTT topics

**English** · [Deutsch](../messwerte.md) · [Back to the overview](../../README.md)

Every value has its own topic under the prefix `bmw_i3` (adjustable), for example `bmw_i3/Akku/SOC` → `98.7`. The tables show the topic without the prefix.
The topics are German and the same in both languages. Only the display names in Home Assistant follow the language setting.

Structure (from 1.13.0):

- Related values share a folder: `Akku` (battery), `Fahren` (driving), `Klima` (climate), `Laden` (charging), `Reifen` (tires), `System`, `Tueren` (doors). Single values
  sit directly under the prefix.
- **Only `Ansteuern` (control) contains commands**, everything else is read-only.
- Yes/no values are always `true` or `false`. ioBroker creates them as booleans.

## Values

### Battery

| Value | Topic | Unit |
|---|---|---|
| State of charge (as in the cluster) | `Akku/SOC` | % |
| HV battery state of charge (gross) | `Akku/SOC_HV` | % |
| SOC window, top / bottom | `Akku/SOC_Fenster_Oben`, `Akku/SOC_Fenster_Unten` | % |
| HV voltage | `Akku/Spannung` | V |
| HV current (negative = discharging) | `Akku/Strom` | A |
| HV power (negative = discharging) | `Akku/Leistung` | kW |
| Battery temperature min / max / average | `Akku/Temperatur_Min`, `Akku/Temperatur_Max`, `Akku/Temperatur` | °C |
| Cell voltage min / max / average | `Akku/Zellspannung_Min`, `Akku/Zellspannung_Max`, `Akku/Zellspannung` | V |
| Capacity average, smallest / largest cell | `Akku/Kapazitaet`, `Akku/Kapazitaet_Min`, `Akku/Kapazitaet_Max` | Ah |
| State of health | `Akku/SOH` | % |
| Aging factor | `Akku/Alterungsfaktor` | % |
| Cell resistance (factor) | `Akku/Innenwiderstand` |  |
| Cell SOC min / max / average | `Akku/Zell_SOC_Min`, `Akku/Zell_SOC_Max`, `Akku/Zell_SOC` | % |
| Cell open-circuit voltage min / max / average | `Akku/Ruhespannung_Min`, `Akku/Ruhespannung_Max`, `Akku/Ruhespannung` | V |
| SOC is estimated (while charging) | `Akku/SOC_geschaetzt` | true/false |

### Range, trip and consumption

| Value | Topic | Unit |
|---|---|---|
| Maximum range (ECO PRO+) | `Reichweite` | km |
| Range as in the cluster (current drive mode) | `Fahren/Reichweite_Tacho` | km |
| Range Comfort / ECO PRO / ECO PRO+ ¹ | `Fahren/Reichweite_Comfort`, `Fahren/Reichweite_EcoPro`, `Fahren/Reichweite_EcoProPlus` | km |
| Consumption: range basis, trip, since reset | `Fahren/Verbrauch_Reichweite`, `Fahren/Verbrauch_Fahrt`, `Fahren/Verbrauch_seit_Reset` | kWh/100 km |
| Average speed, trip / since reset | `Fahren/Tempo_Fahrt`, `Fahren/Tempo_seit_Reset` | km/h |
| Auxiliary consumers (heating, A/C, 12 V) | `Fahren/Nebenverbraucher` | kW |
| Odometer | `Kilometerstand` | km |
| Ready to drive | `Fahrbereit` | true/false |
| Speed, parking brake ² | `Fahren/Geschwindigkeit`, `Fahren/Parkbremse` | km/h, true/false |

### Charging

| Value | Topic | Unit |
|---|---|---|
| Charging (AC and DC) | `Laedt` | true/false |
| Charging type | `Laden/Art` | `AC`, `DC` or `none` |
| AC voltage, phase 1 / 2 ² / 3 ² | `Laden/Spannung_L1`, `Laden/Spannung_L2`, `Laden/Spannung_L3` | V |
| AC current, phase 1 / 2 ² / 3 ² | `Laden/Strom_L1`, `Laden/Strom_L2`, `Laden/Strom_L3` | A |
| Charging power: AC from the grid (all phases), DC at the battery | `Laden/Leistung` | kW |
| Number of AC phases (0 during DC) | `Laden/AC_Phasen` |  |
| Time remaining, finish time | `Laden/Restzeit`, `Laden/Ende` | min, timestamp |
| Charging station connected, allowed current | `Laden/Wallbox_verbunden`, `Laden/Wallbox_Strom` | true/false, A |
| Charging cable connected, rating ² | `Laden/Kabel_verbunden`, `Laden/Kabel_Strom` | true/false, A |
| Charging method, charging state (2 = active), plug (raw values) ⁴ | `Laden/Verfahren_roh`, `Laden/Status_roh`, `Laden/Stecker_roh` |  |
| Charger: HV voltage, HV current, grid frequency, power limit | `Laden/Lader_HV_Spannung`, `Laden/Lader_HV_Strom`, `Laden/Netzfrequenz`, `Laden/Lader_Grenze` | V, A, Hz, % |

### Tires, temperatures, climate

| Value | Topic | Unit |
|---|---|---|
| Tire pressure / target pressure per wheel ³ | `Reifen/Druck_VL` …, `Reifen/Soll_VL` … | bar |
| Tire temperature per wheel ³ | `Reifen/Temperatur_VL` … | °C |
| Remaining sensor battery life per wheel ³ | `Reifen/Sensorbatterie_VL` … | months |
| Outside temperature, cabin temperature | `Aussentemperatur`, `Innentemperatur` | °C |
| Motor temperature 1 / 2 | `Fahren/Motortemperatur_1`, `Fahren/Motortemperatur_2` | °C |
| A/C compressor, its power, climate off ² | `Klima/Kompressor`, `Klima/Kompressor_Leistung`, `Klima/Klima_aus` |  |

### Adapter

| Value | Topic | Unit |
|---|---|---|
| 12 V system (measured in the WiCAN) | `Bordnetz_12V` | V |
| Car awake | `Auto_wach` | true/false |
| Car has answered in the last 2 min | `System/Auto_antwortet` | true/false |
| Display connected (polled in the last 5 s) | `System/Display_verbunden` | true/false |
| State of the CAN chip | `System/CAN_Controller` | off / ok / error / bus_off |
| Last answer from the car | `System/Letzte_Abfrage` | timestamp |
| Wi-Fi signal, IP address, uptime | `System/WLAN_Signal`, `System/IP`, `System/Laufzeit` | dBm, –, s |

¹ Which value is ECO PRO and which is ECO PRO+ is an assumption.<br>
² Not yet verified on the car. The *More values* page marks these values as "unverified".<br>
³ One topic per wheel: `_VL` front left, `_VR` front right, `_HL` rear left, `_HR` rear right.<br>
⁴ Meaning of the numbers: [protocol.md](protocol.md#ac-or-dc-charging-method-and-state). Up to 1.15.5, `Laden/Status_roh` held the number of AC phases.

Where the values come from and how they are converted is described in [protocol.md](protocol.md).

## Adapter topics

| Topic | Content |
|---|---|
| `bmw_i3/System/Adapter_Status` | `online`, `standby` (car asleep, adapter reachable for remote commands), `sleep` (car and adapter asleep) or `offline` |
| `bmw_i3/…` | Values from the tables above |
| `homeassistant/…/config` | Home Assistant discovery (can be turned off) |

All values are *retained*. Changed values are sent at most every 2 seconds, and everything is sent once every 10 minutes.

The K-CAN module adds topics for the lock, the doors and the commands, see [remote-functions.md](remote-functions.md#using-it).

## Moving from 1.12.x

All topics have new names in 1.13.0, the old ones are gone. Point your scripts, dashboards and recordings to the new names once.

- **ioBroker:** update the firmware first and wait until the new folders are there. Then delete the old folders and `status` under `mqtt.0.bmw_i3`, they do not
  come back. (If you delete them before, the old firmware creates them again.)
- **Home Assistant** with discovery: the entities keep their names and history, they only get the new topic. Automations of your own that listen or publish directly to an
  MQTT topic have to be changed.
- On the first connection the adapter clears the old topics in the broker, once.
- `verriegelung/set` with `LOCK`/`UNLOCK` is gone. Use `Ansteuern/Verriegeln` (lock) and `Ansteuern/Entriegeln` (unlock) instead.

<details>
<summary>All old and new names</summary>

| Up to 1.12.x | From 1.13.0 |
|---|---|
| `reichweite/state` | `Reichweite` |
| `kilometerstand/state` | `Kilometerstand` |
| `aussentemp/state` | `Aussentemperatur` |
| `innentemp/state` | `Innentemperatur` |
| `bordnetz/state` | `Bordnetz_12V` |
| `auto_wach/state` | `Auto_wach` |
| `fahrbereit/state` | `Fahrbereit` |
| `laden/state` | `Laedt` |
| `fahrlicht/state` | `Fahrlicht` |
| `verriegelung/state` | `Verriegelt` |
| `soc/state` | `Akku/SOC` |
| `soc_geschaetzt/state` | `Akku/SOC_geschaetzt` |
| `soc_hv/state` | `Akku/SOC_HV` |
| `soc_max/state` | `Akku/SOC_Fenster_Oben` |
| `soc_min/state` | `Akku/SOC_Fenster_Unten` |
| `soh/state` | `Akku/SOH` |
| `spannung/state` | `Akku/Spannung` |
| `strom/state` | `Akku/Strom` |
| `leistung/state` | `Akku/Leistung` |
| `temp_avg/state` | `Akku/Temperatur` |
| `temp_min/state` | `Akku/Temperatur_Min` |
| `temp_max/state` | `Akku/Temperatur_Max` |
| `zelle_avg/state` | `Akku/Zellspannung` |
| `zelle_min/state` | `Akku/Zellspannung_Min` |
| `zelle_max/state` | `Akku/Zellspannung_Max` |
| `zell_soc/state` | `Akku/Zell_SOC` |
| `zell_soc_min/state` | `Akku/Zell_SOC_Min` |
| `zell_soc_max/state` | `Akku/Zell_SOC_Max` |
| `kapazitaet/state` | `Akku/Kapazitaet` |
| `kapazitaet_min/state` | `Akku/Kapazitaet_Min` |
| `kapazitaet_max/state` | `Akku/Kapazitaet_Max` |
| `ruhespannung/state` | `Akku/Ruhespannung` |
| `ruhespannung_min/state` | `Akku/Ruhespannung_Min` |
| `ruhespannung_max/state` | `Akku/Ruhespannung_Max` |
| `widerstand/state` | `Akku/Innenwiderstand` |
| `alterungsfaktor/state` | `Akku/Alterungsfaktor` |
| `geschwindigkeit/state` | `Fahren/Geschwindigkeit` |
| `parkbremse/state` | `Fahren/Parkbremse` |
| `motortemp_1/state` | `Fahren/Motortemperatur_1` |
| `motortemp_2/state` | `Fahren/Motortemperatur_2` |
| `nebenverbraucher/state` | `Fahren/Nebenverbraucher` |
| `reichweite_kombi/state` | `Fahren/Reichweite_Tacho` |
| `reichweite_comfort/state` | `Fahren/Reichweite_Comfort` |
| `reichweite_ecopro/state` | `Fahren/Reichweite_EcoPro` |
| `reichweite_ecoproplus/state` | `Fahren/Reichweite_EcoProPlus` |
| `tempo_fahrt/state` | `Fahren/Tempo_Fahrt` |
| `tempo_reset/state` | `Fahren/Tempo_seit_Reset` |
| `verbrauch_fahrt/state` | `Fahren/Verbrauch_Fahrt` |
| `verbrauch_reset/state` | `Fahren/Verbrauch_seit_Reset` |
| `verbrauch_reichweite/state` | `Fahren/Verbrauch_Reichweite` |
| `ac_leistung/state` | `Laden/Leistung` |
| `ac_spannung/state` | `Laden/Spannung_L1` |
| `ac_spannung_2/state` | `Laden/Spannung_L2` |
| `ac_spannung_3/state` | `Laden/Spannung_L3` |
| `ac_strom/state` | `Laden/Strom_L1` |
| `ac_strom_2/state` | `Laden/Strom_L2` |
| `ac_strom_3/state` | `Laden/Strom_L3` |
| `restladezeit/state` | `Laden/Restzeit` |
| `ladeende/state` | `Laden/Ende` |
| `ladestatus/state` | `Laden/Status_roh` |
| `ladestecker/state` | `Laden/Stecker_roh` |
| `ladekabel/state` | `Laden/Kabel_verbunden` |
| `ladekabel_strom/state` | `Laden/Kabel_Strom` |
| `wallbox/state` | `Laden/Wallbox_verbunden` |
| `wallbox_strom/state` | `Laden/Wallbox_Strom` |
| `netzfrequenz/state` | `Laden/Netzfrequenz` |
| `lader_hv_spannung/state` | `Laden/Lader_HV_Spannung` |
| `lader_hv_strom/state` | `Laden/Lader_HV_Strom` |
| `lader_leistungsgrenze/state` | `Laden/Lader_Grenze` |
| `klimatisierung/state` | `Klima/Standklimatisierung` |
| `klimakompressor/state` | `Klima/Kompressor` |
| `klimakompressor_leistung/state` | `Klima/Kompressor_Leistung` |
| `klima_aus/state` | `Klima/Klima_aus` |
| `reifen_vl/state` | `Reifen/Druck_VL` |
| `reifen_vr/state` | `Reifen/Druck_VR` |
| `reifen_hl/state` | `Reifen/Druck_HL` |
| `reifen_hr/state` | `Reifen/Druck_HR` |
| `reifen_soll_vl/state` | `Reifen/Soll_VL` |
| `reifen_soll_vr/state` | `Reifen/Soll_VR` |
| `reifen_soll_hl/state` | `Reifen/Soll_HL` |
| `reifen_soll_hr/state` | `Reifen/Soll_HR` |
| `reifentemp_vl/state` | `Reifen/Temperatur_VL` |
| `reifentemp_vr/state` | `Reifen/Temperatur_VR` |
| `reifentemp_hl/state` | `Reifen/Temperatur_HL` |
| `reifentemp_hr/state` | `Reifen/Temperatur_HR` |
| `reifensensor_vl/state` | `Reifen/Sensorbatterie_VL` |
| `reifensensor_vr/state` | `Reifen/Sensorbatterie_VR` |
| `reifensensor_hl/state` | `Reifen/Sensorbatterie_HL` |
| `reifensensor_hr/state` | `Reifen/Sensorbatterie_HR` |
| `tuer_vl/state` | `Tueren/Vorne_Links_offen` |
| `tuer_vr/state` | `Tueren/Vorne_Rechts_offen` |
| `tuer_hl/state` | `Tueren/Hinten_Links_offen` |
| `tuer_hr/state` | `Tueren/Hinten_Rechts_offen` |
| `klappe_vorn/state` | `Tueren/Fronthaube_offen` |
| `klappe_hinten/state` | `Tueren/Heckklappe_offen` |
| `can_aktiv/state` | `System/Auto_antwortet` |
| `can_bus/state` | `System/CAN_Controller` |
| `display/state` | `System/Display_verbunden` |
| `kcan_modul/state` | `System/KCAN_Modul_verbunden` |
| `zuletzt/state` | `System/Letzte_Abfrage` |
| `fernbefehl/state` | `System/Letzter_Fernbefehl` |
| `letzter_tiefschlaf/state` | `System/Letzter_Tiefschlaf` |
| `schlafgrund/state` | `System/Schlafgrund` |
| `rssi/state` | `System/WLAN_Signal` |
| `ip/state` | `System/IP` |
| `uptime/state` | `System/Laufzeit` |
| `entriegeln/set` | `Ansteuern/Entriegeln` |
| `verriegeln/set` | `Ansteuern/Verriegeln` |
| `klimatisieren/set` | `Ansteuern/Klimatisieren` |
| `lichthupe/set` | `Ansteuern/Lichthupe` |
| `status` | `System/Adapter_Status` |

</details>

## Changes in earlier versions

With the names used back then:

- **1.12.0:** doors, lids and central locking are back, with the optional K-CAN module and under new keys.
- **1.9.0:** `alterungsfaktor` is now in % (90.3 instead of 0.903). Doors and locking over OBD were removed because the control unit does not answer on the i3, and so
  were `widerstand_min` and `widerstand_max`. Home Assistant removes the old sensors by itself.
- **1.6.0:** `reichweite` is the maximum range. The value from the cluster is now `reichweite_kombi`.
