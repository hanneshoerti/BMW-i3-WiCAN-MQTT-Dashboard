# BMW i3 (I01): Diagnose-Kennungen

[English](en/protocol.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Ermittelt aus einem Bluetooth-Mitschnitt der Android-App **electrified** (BMW i3 94 Ah, Baujahr 2017, vLinker BM+)
und Wert für Wert mit deren Anzeige abgeglichen. Danach auf einem WiCAN-OBD mit rohen CAN-Frames nachgeprüft.
Der Test `tools/test_protocol.cpp` spielt die echten Antworten durch die Firmware-Dekodierung.

Einige Kennungen stammen aus [OBDb](https://github.com/OBDb/BMW-i3); die daraus übernommenen Angaben stehen unter
[CC-BY-SA-4.0](https://creativecommons.org/licenses/by-sa/4.0/). Was am eigenen Auto geprüft ist, steht jeweils dabei,
alles andere ist als *ungeprüft* markiert.

Die Rohantworten des eigenen Autos zeigt die Seite *Diagnose* der Weboberfläche:

<img src="web_diagnose.png" alt="Seite Diagnose mit den Rohantworten" width="640">

## Grundlagen

| | |
|---|---|
| Bus | CAN 500 kbit/s, 11-Bit-IDs, an der OBD-Buchse |
| Adressierung | BMW-typisch „erweitert“: das erste Datenbyte ist die Zieladresse |
| Anfrage | CAN-ID `0x6F1`, Daten `[SG, 03, 22, DID-hi, DID-lo, 00, 00, 00]` |
| Antwort | CAN-ID `0x600 + SG`, erstes Byte `F1` (Tester-Adresse), dann ISO-TP |
| Flow Control | nach dem First Frame: `[SG, 30, 00, 00, 00, 00, 00, 00]` an `0x6F1` |
| Bitte warten | `F1 03 7F 22 78`: Steuergerät braucht länger, die Antwort folgt |

Beispiel: Ladezustand

```
→ 6F1  07 03 22 DD BC 00 00 00          Anfrage an SG 07, DID DDBC
← 607  F1 10 09 62 DD BC 03 DB          First Frame, 9 Bytes, positive Antwort 62
→ 6F1  07 30 00 00 00 00 00 00          Flow Control
← 607  F1 21 03 4F 00 6E FF FF          Consecutive Frame
   → 62 DD BC 03 DB 03 4F 00 6E  =  98,7 % / Fenster 84,7 / 11,0
```

Byte-Index unten: `0` = `62`, `1–2` = DID, ab `3` die Daten. `u16[i]` = zwei Bytes ab `i`, Big Endian.

## Batteriesteuergerät (SME), Adresse `07`, Antwort `0x607`

| DID | Wert | Umrechnung | Beispiel → Anzeige |
|---|---|---|---|
| `DDBC` | Ladezustand (Anzeige), SOC-Fenster oben / unten | `u16[3]/10`, `u16[5]/10`, `u16[7]/10` % | `03 DB 03 4F 00 6E` → 98,7 / 84,7 / 11,0 |
| `DD68` | HV-Spannung | `u16[3]/100` V | `98 50` → 389,9 V |
| `DD69` | HV-Strom (negativ = Entladung) | `s32[3]/100` A | `FF FF FE 87` → −3,77 A |
| `DDC4` | SOC HV (brutto) | `u16[3]/100` % | `1F B8` → 81,2 % |
| `DDC0` | Temperatur min / max / Mittel | `s16[3]`, `s16[5]`, `s16[7]` `/100` °C | `FE 0D FE D5 FE 90` → −5,0 / −3,0 / −3,7 |
| `DDBF` | Zellspannung min / max | `u16[3]`, `u16[5]` `/1000` V | `0F DB 0F DF` → 4,059 / 4,063 |
| `DFA0` | Kapazität min / max / Mittel, Zellspannung min / max / Mittel, … | Kapazität `u16[3,5,7]/100` Ah, Zelle `u16[9,11,13]/10000` V | `21 DB` → 86,7 Ah |
| `6335` | SOH | `s32[3]` % | `00 00 00 56` → 86 % |

Leistung = Spannung × Strom (so rechnet es auch electrified: 390 V × −3,77 A = −1,47 kW).

## Kombiinstrument, Adresse `60`, Antwort `0x660`

Antwortet vermutlich nur bei eingeschalteter Zündung.

| DID | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `420C` | Reichweite | `u16[3]` = Anzeige im Tacho (aktueller Fahrmodus, bestätigt), `u16[5]` Comfort, `u16[7]` ECO PRO, `u16[9]` ECO PRO+ (Zuordnung der beiden vermutet). Firmware: `reichweite` = höchster der drei Werte (= ECO PRO+) | Standheizung an: 108 / 102 / 102 / 162 km, beim Laden: 145 / 133 / 145 / 145 km |
| `D112` | Außentemperatur | `u8[3] / 2 − 40` °C | `44` → −6,0 °C |
| `D10D` | Kilometerstand | `u32[3]` km (zweimal derselbe Wert), am Auto geprüft | `00 01 E8 14` → 124 948 km |
| `D107` | Geschwindigkeit (ungeprüft) | `u16[3] / 10` km/h, noch nicht ausgewertet | `00 00` im Stand |

## Ladeelektronik, Adresse `15`, Antwort `0x615`

Abgeglichen mit einem Mitschnitt beim AC-Laden (einphasig, 06.12.2026 17:34, App: *CHARGING, 230 V, 5,9 A,
1,4 kW, Ladeende 21:20*) und einem ohne Ladekabel.

| DID | Wert | Umrechnung | Laden | Ohne Kabel |
|---|---|---|---|---|
| `DF25` | Anzahl der AC-Phasen, mit denen geladen wird | `u8[3]`: 0 = kein AC-Laden (auch bei DC), 1 oder 3 | `01` | `00` |
| `DE86` | AC-Spannung Phase 1 | `u16[3]` V | `00 E6` → 230 V | `00 00` |
| | HV-Spannung am Lader ¹ | `u16[7] / 10` V | `0F 42` → 390,6 V | `0F 43` → 390,7 V |
| | 12 V am Lader ¹ (nicht ausgegeben) | `u8[9] / 10` V | `8B` → 13,9 V | `8D` → 14,1 V |
| | AC-Spannung Phase 2 / 3 ¹ | `u16[11]`, `u16[13]` V | `00 00` (einphasig) | `00 00` |
| `DE87` | AC-Strom Phase 1 | `u16[3]/10` A | `00 3B` → 5,9 A | `00 00` |
| | HV-Strom am Lader ¹ | `u16[7] / 10 − 204,7` A | `08 20` → 3,3 A | `07 FF` → 0,0 A |
| | AC-Strom Phase 2 / 3 ¹ | `u16[13]/10`, `u16[15]/10` A | `00 00` (einphasig) | `00 00` |
| `DE84` | Netzfrequenz ¹ | `u8[3] / 4` Hz | `C7` → 49,75 Hz | `00` |
| | Leistungsgrenze des Laders ¹ | `u8[7]` % | `64` → 100 % | `64` |

¹ An diesen Mitschnitten geprüft (plausible Werte: HV-Spannung wie am Akku, 390 V × 3,3 A ≈
1,3 kW bei 1,36 kW AC).

In `DE87` sind außerdem `u16[5]/10` der höchste AC-Strom, `u16[9]/10` die HV-Stromgrenze und `u16[11]/10 − 204,7` der höchste HV-Strom.

### Dreiphasig laden: bis zu drei Ladegeräte (ab 1.15.6)

Bei 11 kW teilen sich drei Ladegeräte die Phasen. `DE86`/`DE87` zeigen nur das erste.

| Ladegerät | Kennung | Aufbau | Am Auto bei 11 kW |
|---|---|---|---|
| 1 (Ladeelektronik `15`) | `DE86`, `DE87` | siehe oben | L1: 236 V, 15,8 A |
| 2 (Ladeelektronik `15`) | `DFBA` Spannung, `DFBB` Strom | wie `DE86` und `DE87` | L2: 15,2 A |
| 3 (Antriebselektronik `1A`) | `DE85` | `u16[3] − 30000` W DC, `u16[7] − 30000` W AC | L3: noch nicht geprüft |

AC-Leistung = Summe aus Spannung × Strom aller Phasen (einphasig: 230 V × 5,9 A = 1,36 kW, App: 1,4 kW). Die Ladegeräte 2 und 3
werden nur beim AC-Laden abgefragt. Aufbau aus den Steuergeräte-Beschreibungen im Projekt
[OVMS](https://github.com/openvehicles/Open-Vehicle-Monitoring-System-3) (`vehicle_bmwi3`).

### AC oder DC: Ladeverfahren und Ladestatus

Stehen in `DE6E` (Adresse `1A`, dieselbe Antwort wie die Restladezeit):

| Byte | Wert | Bedeutung |
|---|---|---|
| `u8[17]` | Ladeverfahren | 0 keins, 1 AC Typ 1, 2 AC Typ 2, 3 DC CHAdeMO, 4 DC Typ-1-Combo, 5 AC China, 6 / 7 AC über Typ-1- / Typ-2-Combo, 8 / 9 DC über Typ-2-Combo (CCS), 10 DC China |
| `u8[18]` | Ladestatus | 0 kein Laden, 1 Initialisierung, 2 Laden aktiv, 3 Pause, 4 beendet, 5 Fehler |

Am Auto geprüft: AC einphasig `02 02`, DC an der Säule `09 02` (20,9 kW).

```
Laden        DE84  62 DE 84 C7 00 01 5E 64 00 00 00 00 02 00 00 00 00 00 00
             DE86  62 DE 86 00 E6 10 68 0F 42 8B 8B 00 00 00 00
             DE87  62 DE 87 00 3B 00 3C 08 20 00 A0 08 20 00 00 00 00
             DFBB  62 DF BB 00 00 00 04 07 FF 00 A0 07 FF 00 00 00 00
Ohne Kabel   DE84  62 DE 84 00 00 01 5E 64 00 00 00 00 01 00 00 00 00 00 00
             DE86  62 DE 86 00 00 10 68 0F 43 8D 8D 00 00 00 00
             DE87  62 DE 87 00 00 00 00 07 FF 00 A0 07 FF 00 00 00 00
11 kW        DFBB  62 DF BB 00 00 00 98 08 59 00 A0 08 5A 00 98 00 00
DC, 20,9 kW  DE84  62 DE 84 00 00 01 5E 64 00 00 00 00 01 00 00 00 00 00 00
             DE86  62 DE 86 00 00 10 68 0F 71 8E 8D 00 00 00 00
             DE6E  62 DE 6E 01 00 00 00 B1 03 00 01 01 81 B0 00 BA 00 09 02 13 00 07 ...
```

## Kombiinstrument: weitere Kennungen

Verbrauch, Nebenverbraucher und Bordcomputer am Testfahrzeug geprüft (Dez. 2026), Geschwindigkeit noch nicht.

| DID | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `D111` | Verbrauch (Basis der Reichweite), Nebenverbraucher | `u16[11] / 1000` kWh/100 km, `u16[13] / 100` kW (`u16[3..9]`: Reichweiten, nicht genutzt) | `3C 6F 00 2B` → 15,471 kWh/100 km, 0,43 kW |
| `D129` | Bordcomputer Ø-Verbrauch, Ø-Geschwindigkeit (Fahrt) | `u16[3] / 10` kWh/100 km, `u16[5] / 100` km/h | `00 96 0E 4C` → 15,0 / 36,6 |
| `D12A` | dasselbe seit Reset | wie `D129` | `00 9F 0D 7A` → 15,9 / 34,5 |
| `D107` | Geschwindigkeit | `u16[3] / 10` km/h | |

## Akku: weitere Werte aus `DFA0`

An unserem Mitschnitt und am Testfahrzeug geprüft (Dez. 2026; `FF FF` = nicht verfügbar, wird ignoriert):

| Byte | Wert | Umrechnung | Eigener Mitschnitt |
|---|---|---|---|
| `u16[21]`, `[23]`, `[25]` | Innenwiderstand (Faktor) min / max / Mittel | `/ 10000` (min/max kommen beim i3 nie, nur Mittel ausgegeben) | `FF FF`, `FF FF`, `23 44` → 0,903 |
| `u16[27]`, `[29]`, `[31]` | Zell-SOC min / max / Mittel | `/ 100` % | 81,23 / 83,02 / 81,92 % (SOC HV 81,2 %) |
| `u16[33]`, `[35]`, `[37]` | Ruhespannung min / max / Mittel | `/ 10000` V | `FF FF` (später auch 3,889 V) |
| `u16[39]` | Alterungsfaktor | `/ 100` % (ab 1.9.0, vorher Faktor `/ 10000`) | `23 44` → 90,3 % |

Innenwiderstand und Alterungsfaktor zeigen bisher immer denselben Wert (0,903 bzw. 0,910). Ihre genaue Bedeutung ist
nicht belegt, die Werte sind aber stabil und plausibel.

## Reifen, Adresse `29`, Antwort `0x629`

Am Testfahrzeug nach einer Fahrt mit der iDrive-Anzeige verglichen: Druck, Solldruck und Temperatur stimmen.
Im Stand ohne aktuellen Messwert kommen Platzhalter (6,30 bar, 127 °C), die verworfen werden.

`DC98` / `DC99` / `DC9A` / `DC9B` = vorne links / vorne rechts / hinten links / hinten rechts, je 32 Bytes.
**Achtung: Druck und Solldruck sind Little Endian.**

| Byte | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `u8[7]` | Position des Sensors | | `00` |
| `[8-9]` (LE) | Reifendruck | `/ 1000` bar | `4D 08` → 2,125 bar |
| `s8[10]` | Reifentemperatur | °C | `0A` → 10 °C |
| `[11-12]` (LE) | Solldruck | `/ 1000` bar | `D0 07` → 2,0 bar |
| `u8[15]` | Empfang | % | `49` → 73 % |
| `[18-19]` (LE) | Restlaufzeit der Sensorbatterie | Monate | `05 00` → 5 |

## Weitere Kennungen (Seite „Mehr Werte“, ungeprüft außer Motortemperatur und fahrbereit)

| Adresse | DID | Wert | Umrechnung |
|---|---|---|---|
| `40` | `D130` | Parkbremse | `u8[3]` 0/1 |
| `40` | `D906` | Klimakompressor Status / Leistung | `u8[4]`, `u8[5]` % |
| `78` | `D92C` | Klima aus | `u8[3]` 0/1 |
| `1A` | `DE00` | Lader verbunden, fahrbereit (fahrbereit geprüft; auch SOC, Min-SOC) | `u8[6]`, `u8[8]` |
| `1A` | `DEA6` | Motortemperatur 1 / 2 (geprüft, plausibel nach der Fahrt) | `s16[3]`, `s16[5]` × 39 / 2500 °C |
| `14` | `DEF5` | Ladestecker-Status, Kabel belastbar bis | `u8[3]`, `u8[4]` A (`FF` = kein Kabel) |

## Ladebuchse, Adresse `14`, Antwort `0x614` (einphasig geprüft)

| DID | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `DEF6` | Pilotsignal aktiv, Tastverhältnis, von der Wallbox erlaubter Strom | `u8[3]` 0/1, `u8[4]` %, `u8[5]` A | `01 43 28` → an, 67 %, 40 A |

## Karosserie, Adresse `56` (entfernt)

`DCDD` (Türen, Klappen, Zentralverriegelung, Format aus einem anderen i3) liefert am Testfahrzeug nie einen Wert.
Seit 1.9.0 wird die Kennung nicht mehr abgefragt.

## Klimaautomatik, Adresse `78`, Antwort `0x678`

| DID | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `D85C` | Innentemperatur (geprüft) | `s8[3]` °C | `0C` → 12 °C |

## Ladeschnittstelle, Adresse `1A`, Antwort `0x61A`

Adresse `1A` ist vermutlich die Antriebselektronik (EME); sie liefert u. a. die Restladezeit.

| DID | Wert | Umrechnung | Beispiel |
|---|---|---|---|
| `DE6E` | Restladezeit | `u16[57]` min, `FF FD` = keine Ladung | `00 E2` → 226 min (17:34 + 3:46 = **21:20**) |

Die 61 Bytes lange Antwort enthält weitere Werte: `u16[42]/100` ist der SOC HV (`1E 50` → 77,6 %),
`u16[44]` ebenfalls 226, `u8[46]` = `E6` (230), `u8[47]` = `06`. Bedeutung im Einzelnen noch offen.

## Sonstiges

- Adresse `40`, DID `F190`: Fahrgestellnummer (ASCII)

## Mitschnitt selbst machen (Android)

1. Entwickleroptionen → **Bluetooth-HCI-Snoop-Log** auf **Aktiviert** (nicht „Gefiltert“), Bluetooth aus und an.
2. electrified mit einem ELM327-Adapter (z. B. vLinker BM+) verbinden, jeden Tab eine Minute offen lassen,
   Screenshots machen.
3. `adb bugreport bugreport.zip`, darin `btsnoop_hci.log` suchen (`unzip -l bugreport.zip | grep btsnoop`).
4. Die ELM327-Befehle stehen als Text im Log (z. B. `22 DD BC`, `ATCEA07`).
