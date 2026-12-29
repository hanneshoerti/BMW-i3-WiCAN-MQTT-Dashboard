# Messwerte und MQTT-Topics

[English](en/values.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Jeder Wert liegt auf einem eigenen Topic unter dem Präfix `bmw_i3` (einstellbar), zum Beispiel `bmw_i3/Akku/SOC` → `98.7`. In den Tabellen steht
das Topic ohne Präfix. Die Topics sind in beiden Sprachen gleich, nur die Anzeigenamen in Home Assistant folgen der eingestellten Sprache.

Aufbau (ab 1.13.0):

- Zusammengehöriges liegt in einem Ordner: `Akku`, `Fahren`, `Klima`, `Laden`, `Reifen`, `System`, `Tueren`. Einzelne Werte liegen direkt unter dem Präfix.
- **Geschaltet wird nur in `Ansteuern`**, alles andere ist nur Anzeige.
- Ja/Nein-Werte sind immer `true` oder `false`. ioBroker legt sie als Bool an.

## Messwerte

### Akku

| Wert | Topic | Einheit |
|---|---|---|
| Ladezustand (wie im Tacho) | `Akku/SOC` | % |
| Ladezustand der HV-Batterie (brutto) | `Akku/SOC_HV` | % |
| SOC-Fenster oben / unten | `Akku/SOC_Fenster_Oben`, `Akku/SOC_Fenster_Unten` | % |
| HV-Spannung | `Akku/Spannung` | V |
| HV-Strom (negativ = Entnahme) | `Akku/Strom` | A |
| HV-Leistung (negativ = Entnahme) | `Akku/Leistung` | kW |
| Batterietemperatur min / max / Mittel | `Akku/Temperatur_Min`, `Akku/Temperatur_Max`, `Akku/Temperatur` | °C |
| Zellspannung min / max / Mittel | `Akku/Zellspannung_Min`, `Akku/Zellspannung_Max`, `Akku/Zellspannung` | V |
| Kapazität Mittel, kleinste / größte Zelle | `Akku/Kapazitaet`, `Akku/Kapazitaet_Min`, `Akku/Kapazitaet_Max` | Ah |
| Batteriegesundheit | `Akku/SOH` | % |
| Alterungsfaktor | `Akku/Alterungsfaktor` | % |
| Innenwiderstand der Zellen (Faktor) | `Akku/Innenwiderstand` |  |
| Zell-SOC min / max / Mittel | `Akku/Zell_SOC_Min`, `Akku/Zell_SOC_Max`, `Akku/Zell_SOC` | % |
| Ruhespannung der Zellen min / max / Mittel | `Akku/Ruhespannung_Min`, `Akku/Ruhespannung_Max`, `Akku/Ruhespannung` | V |
| SOC ist hochgerechnet (beim Laden) | `Akku/SOC_geschaetzt` | true/false |

### Reichweite, Fahrt und Verbrauch

| Wert | Topic | Einheit |
|---|---|---|
| Reichweite maximal (ECO PRO+) | `Reichweite` | km |
| Reichweite wie im Tacho (aktueller Fahrmodus) | `Fahren/Reichweite_Tacho` | km |
| Reichweite Comfort / ECO PRO / ECO PRO+ ¹ | `Fahren/Reichweite_Comfort`, `Fahren/Reichweite_EcoPro`, `Fahren/Reichweite_EcoProPlus` | km |
| Verbrauch: Basis der Reichweite, Fahrt, seit Reset | `Fahren/Verbrauch_Reichweite`, `Fahren/Verbrauch_Fahrt`, `Fahren/Verbrauch_seit_Reset` | kWh/100 km |
| Ø-Geschwindigkeit Fahrt / seit Reset | `Fahren/Tempo_Fahrt`, `Fahren/Tempo_seit_Reset` | km/h |
| Nebenverbraucher (Heizung, Klima, 12 V) | `Fahren/Nebenverbraucher` | kW |
| Kilometerstand | `Kilometerstand` | km |
| Fahrbereit | `Fahrbereit` | true/false |
| Geschwindigkeit, Parkbremse ² | `Fahren/Geschwindigkeit`, `Fahren/Parkbremse` | km/h, true/false |

### Laden

| Wert | Topic | Einheit |
|---|---|---|
| Lädt (AC und DC) | `Laedt` | true/false |
| Ladeart | `Laden/Art` | `AC`, `DC` oder `none` |
| AC-Spannung Phase 1 / 2 ² / 3 ² | `Laden/Spannung_L1`, `Laden/Spannung_L2`, `Laden/Spannung_L3` | V |
| AC-Strom Phase 1 / 2 ² / 3 ² | `Laden/Strom_L1`, `Laden/Strom_L2`, `Laden/Strom_L3` | A |
| Ladeleistung: AC aus dem Netz (alle Phasen), DC am Akku | `Laden/Leistung` | kW |
| Anzahl der AC-Phasen (bei DC 0) | `Laden/AC_Phasen` |  |
| Restladezeit, Ladeende | `Laden/Restzeit`, `Laden/Ende` | min, Zeitpunkt |
| Wallbox verbunden, erlaubter Strom | `Laden/Wallbox_verbunden`, `Laden/Wallbox_Strom` | true/false, A |
| Ladekabel verbunden, belastbar bis ² | `Laden/Kabel_verbunden`, `Laden/Kabel_Strom` | true/false, A |
| Ladeverfahren, Ladestatus (2 = lädt), Ladestecker (Rohwerte) ⁴ | `Laden/Verfahren_roh`, `Laden/Status_roh`, `Laden/Stecker_roh` |  |
| Lader: HV-Spannung, HV-Strom, Netzfrequenz, Leistungsgrenze | `Laden/Lader_HV_Spannung`, `Laden/Lader_HV_Strom`, `Laden/Netzfrequenz`, `Laden/Lader_Grenze` | V, A, Hz, % |

### Reifen, Temperaturen, Klima

| Wert | Topic | Einheit |
|---|---|---|
| Reifendruck / Solldruck je Rad ³ | `Reifen/Druck_VL` …, `Reifen/Soll_VL` … | bar |
| Reifentemperatur je Rad ³ | `Reifen/Temperatur_VL` … | °C |
| Restlaufzeit der Sensorbatterie je Rad ³ | `Reifen/Sensorbatterie_VL` … | Monate |
| Außentemperatur, Innentemperatur | `Aussentemperatur`, `Innentemperatur` | °C |
| Motortemperatur 1 / 2 | `Fahren/Motortemperatur_1`, `Fahren/Motortemperatur_2` | °C |
| Klimakompressor, dessen Leistung, Klima aus ² | `Klima/Kompressor`, `Klima/Kompressor_Leistung`, `Klima/Klima_aus` |  |

### Adapter

| Wert | Topic | Einheit |
|---|---|---|
| 12-V-Bordnetz (Messung im WiCAN) | `Bordnetz_12V` | V |
| Auto wach | `Auto_wach` | true/false |
| Auto hat in den letzten 2 min geantwortet | `System/Auto_antwortet` | true/false |
| Display verbunden (fragt in den letzten 5 s ab) | `System/Display_verbunden` | true/false |
| Zustand des CAN-Chips | `System/CAN_Controller` | off / ok / error / bus_off |
| Letzte Antwort vom Auto | `System/Letzte_Abfrage` | Zeitpunkt |
| WLAN-Signal, IP-Adresse, Laufzeit | `System/WLAN_Signal`, `System/IP`, `System/Laufzeit` | dBm, –, s |

¹ Die Zuordnung von ECO PRO und ECO PRO+ ist vermutet.<br>
² Am eigenen Auto noch nicht geprüft. Die Seite *Mehr Werte* markiert solche Werte mit „ungeprüft“.<br>
³ Je Rad ein Topic: `_VL` vorne links, `_VR` vorne rechts, `_HL` hinten links, `_HR` hinten rechts.<br>
⁴ Bedeutung der Zahlen: [protocol.md](protocol.md#ac-oder-dc-ladeverfahren-und-ladestatus). Bis 1.15.5 stand in `Laden/Status_roh` die Zahl der AC-Phasen.

Woher die Werte kommen und wie sie umgerechnet werden, steht in [protocol.md](protocol.md).

## Topics des Adapters

| Topic | Inhalt |
|---|---|
| `bmw_i3/System/Adapter_Status` | `online`, `standby` (Auto schläft, Adapter für Fernbefehle erreichbar), `sleep` (Auto und Adapter schlafen) oder `offline` |
| `bmw_i3/…` | Messwerte aus den Tabellen oben |
| `homeassistant/…/config` | Home-Assistant-Discovery (abschaltbar) |

Alle Werte sind *retained*. Geänderte Werte werden höchstens alle 2 Sekunden gesendet, alle 10 Minuten kommt alles einmal komplett.

Mit dem K-CAN-Modul kommen Topics für Schloss, Türen und Befehle dazu, siehe [fernfunktionen.md](fernfunktionen.md#bedienen).

## Umstieg von 1.12.x

Mit 1.13.0 heißen alle Topics neu, die alten gibt es nicht mehr. Skripte, Visualisierungen und Aufzeichnungen einmal auf die neuen Namen umstellen.

- **ioBroker:** Erst die Firmware aktualisieren und warten, bis die neuen Ordner da sind. Danach die alten Ordner und `status` unter `mqtt.0.bmw_i3`
  löschen, sie kommen nicht wieder. (Vorher gelöscht, legt die alte Firmware sie neu an.)
- **Home Assistant** mit Discovery: Die Entitäten bleiben mit Namen und Verlauf erhalten, sie bekommen nur das neue Topic. Eigene Automationen, die direkt auf ein
  MQTT-Topic hören oder senden, müssen angepasst werden.
- Beim ersten Verbinden leert der Adapter die alten Topics im Broker, einmalig.
- `verriegelung/set` mit `LOCK`/`UNLOCK` ist entfallen, dafür gibt es `Ansteuern/Verriegeln` und `Ansteuern/Entriegeln`.

<details>
<summary>Alle alten und neuen Namen</summary>

| Bis 1.12.x | Ab 1.13.0 |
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

## Geändert in früheren Versionen

Mit den damaligen Namen:

- **1.12.0:** Türen, Klappen und Zentralverriegelung gibt es wieder, mit dem optionalen K-CAN-Modul und unter neuen Schlüsseln.
- **1.9.0:** `alterungsfaktor` ist in % (90,3 statt 0,903). Türen und Verriegelung über OBD sind entfallen, weil das Steuergerät am i3 nicht antwortet,
  ebenso `widerstand_min` und `widerstand_max`. Home Assistant entfernt die alten Sensoren selbst.
- **1.6.0:** `reichweite` ist die maximale Reichweite. Der Wert aus dem Tacho heißt `reichweite_kombi`.
