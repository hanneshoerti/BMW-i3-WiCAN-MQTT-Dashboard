# Messwerte und MQTT-Topics

[English](en/values.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Jeder Wert hat einen Schlüssel und liegt auf dem Topic `bmw_i3/<schlüssel>/state`, zum Beispiel `bmw_i3/soc/state` → `98.7`. Das Präfix `bmw_i3` ist
einstellbar. Die Schlüssel sind in beiden Sprachen gleich, nur die Anzeigenamen in Home Assistant folgen der eingestellten Sprache.

## Messwerte

### Akku

| Wert | Schlüssel | Einheit |
|---|---|---|
| Ladezustand (wie im Tacho) | `soc` | % |
| Ladezustand der HV-Batterie (brutto) | `soc_hv` | % |
| SOC-Fenster oben / unten | `soc_max`, `soc_min` | % |
| HV-Spannung | `spannung` | V |
| HV-Strom (negativ = Entnahme) | `strom` | A |
| HV-Leistung (negativ = Entnahme) | `leistung` | kW |
| Batterietemperatur min / max / Mittel | `temp_min`, `temp_max`, `temp_avg` | °C |
| Zellspannung min / max / Mittel | `zelle_min`, `zelle_max`, `zelle_avg` | V |
| Kapazität Mittel, kleinste / größte Zelle | `kapazitaet`, `kapazitaet_min`, `kapazitaet_max` | Ah |
| Batteriegesundheit | `soh` | % |
| Alterungsfaktor | `alterungsfaktor` | % |
| Innenwiderstand der Zellen (Faktor) | `widerstand` |  |
| Zell-SOC min / max / Mittel | `zell_soc_min`, `zell_soc_max`, `zell_soc` | % |
| Ruhespannung der Zellen min / max / Mittel | `ruhespannung_min`, `ruhespannung_max`, `ruhespannung` | V |
| SOC ist hochgerechnet (beim Laden) | `soc_geschaetzt` | ON/OFF |

### Reichweite, Fahrt und Verbrauch

| Wert | Schlüssel | Einheit |
|---|---|---|
| Reichweite maximal (ECO PRO+) | `reichweite` | km |
| Reichweite wie im Tacho (aktueller Fahrmodus) | `reichweite_kombi` | km |
| Reichweite Comfort / ECO PRO / ECO PRO+ ¹ | `reichweite_comfort`, `reichweite_ecopro`, `reichweite_ecoproplus` | km |
| Verbrauch: Basis der Reichweite, Fahrt, seit Reset | `verbrauch_reichweite`, `verbrauch_fahrt`, `verbrauch_reset` | kWh/100 km |
| Ø-Geschwindigkeit Fahrt / seit Reset | `tempo_fahrt`, `tempo_reset` | km/h |
| Nebenverbraucher (Heizung, Klima, 12 V) | `nebenverbraucher` | kW |
| Kilometerstand | `kilometerstand` | km |
| Fahrbereit | `fahrbereit` | 1/0 |
| Geschwindigkeit, Parkbremse ² | `geschwindigkeit`, `parkbremse` | km/h, 1/0 |

### Laden

| Wert | Schlüssel | Einheit |
|---|---|---|
| Lädt | `laden` | ON/OFF |
| AC-Spannung Phase 1 / 2 ² / 3 ² | `ac_spannung`, `ac_spannung_2`, `ac_spannung_3` | V |
| AC-Strom Phase 1 / 2 ² / 3 ² | `ac_strom`, `ac_strom_2`, `ac_strom_3` | A |
| AC-Ladeleistung, alle Phasen | `ac_leistung` | kW |
| Restladezeit, Ladeende | `restladezeit`, `ladeende` | min, Zeitpunkt |
| Wallbox verbunden, erlaubter Strom ² | `wallbox`, `wallbox_strom` | 1/0, A |
| Ladekabel verbunden, belastbar bis ² | `ladekabel`, `ladekabel_strom` | 1/0, A |
| Ladestatus und Ladestecker (Rohwerte) ² | `ladestatus`, `ladestecker` |  |
| Lader: HV-Spannung, HV-Strom, Netzfrequenz, Leistungsgrenze | `lader_hv_spannung`, `lader_hv_strom`, `netzfrequenz`, `lader_leistungsgrenze` | V, A, Hz, % |

### Reifen, Temperaturen, Klima

| Wert | Schlüssel | Einheit |
|---|---|---|
| Reifendruck / Solldruck je Rad ³ | `reifen_vl` …, `reifen_soll_vl` … | bar |
| Reifentemperatur je Rad ³ | `reifentemp_vl` … | °C |
| Restlaufzeit der Sensorbatterie je Rad ³ | `reifensensor_vl` … | Monate |
| Außentemperatur, Innentemperatur | `aussentemp`, `innentemp` | °C |
| Motortemperatur 1 / 2 | `motortemp_1`, `motortemp_2` | °C |
| Klimakompressor, dessen Leistung, Klima aus ² | `klimakompressor`, `klimakompressor_leistung`, `klima_aus` |  |

### Adapter

| Wert | Schlüssel | Einheit |
|---|---|---|
| 12-V-Bordnetz (Messung im WiCAN) | `bordnetz` | V |
| Auto wach | `auto_wach` | ON/OFF |
| Auto hat in den letzten 2 min geantwortet | `can_aktiv` | ON/OFF |
| Display verbunden (fragt in den letzten 5 s ab) | `display` | ON/OFF |
| Zustand des CAN-Chips | `can_bus` | off / ok / error / bus_off |
| Letzte Antwort vom Auto | `zuletzt` | Zeitpunkt |
| WLAN-Signal, IP-Adresse, Laufzeit | `rssi`, `ip`, `uptime` | dBm, –, s |

¹ Die Zuordnung von ECO PRO und ECO PRO+ ist vermutet.<br>
² Am eigenen Auto noch nicht geprüft. Die Seite *Mehr Werte* markiert solche Werte mit „ungeprüft“.<br>
³ Je Rad ein Schlüssel: `_vl` vorne links, `_vr` vorne rechts, `_hl` hinten links, `_hr` hinten rechts.

Woher die Werte kommen und wie sie umgerechnet werden, steht in [protocol.md](protocol.md).

## Topics des Adapters

| Topic | Inhalt |
|---|---|
| `bmw_i3/status` | `online`, `standby` (Auto schläft, Adapter für Fernbefehle erreichbar), `sleep` (Auto und Adapter schlafen) oder `offline` |
| `bmw_i3/<schlüssel>/state` | Messwerte aus den Tabellen oben |
| `homeassistant/…/config` | Home-Assistant-Discovery (abschaltbar) |

Alle Werte sind *retained*. Geänderte Werte werden höchstens alle 2 Sekunden gesendet, alle 10 Minuten kommt alles einmal komplett.

Mit dem K-CAN-Modul kommen Topics für Schloss, Türen und Befehle dazu, siehe [fernfunktionen.md](fernfunktionen.md#bedienen).

## Geändert in früheren Versionen

- **1.12.0:** Türen, Klappen und Zentralverriegelung gibt es wieder, mit dem optionalen K-CAN-Modul und unter neuen Schlüsseln.
- **1.9.0:** `alterungsfaktor` ist in % (90,3 statt 0,903). Türen und Verriegelung über OBD sind entfallen, weil das Steuergerät am i3 nicht antwortet,
  ebenso `widerstand_min` und `widerstand_max`. Home Assistant entfernt die alten Sensoren selbst.
- **1.6.0:** `reichweite` ist die maximale Reichweite. Der Wert aus dem Tacho heißt `reichweite_kombi`.
