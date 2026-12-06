# BMW i3 (I01): Diagnose-Kennungen

Ermittelt aus einem Bluetooth-Mitschnitt der Android-App **electrified** (BMW i3 94 Ah, Baujahr 2017, vLinker BM+)
und Wert für Wert mit deren Anzeige abgeglichen. Danach auf einem WiCAN-OBD mit rohen CAN-Frames nachgeprüft.
Der Test `tools/test_protocol.cpp` spielt die echten Antworten durch die Firmware-Dekodierung.

*English: diagnostic identifiers (UDS ReadDataByIdentifier, service 0x22) of the BMW i3 high-voltage battery,
instrument cluster and charger, verified against the electrified app.*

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
| `420C` | Reichweite | `u16[3]` = Anzeige im Tacho (aktueller Fahrmodus, bestätigt), `u16[5]` Comfort, `u16[7]` ECO PRO, `u16[9]` ECO PRO+ (Zuordnung der drei vermutet) | Standheizung an: 108 / 102 / 102 / 162 km, beim Laden: 145 / 133 / 145 / 145 km |
| `D112` | Außentemperatur | `u8[3] / 2 − 40` °C | `44` → −6,0 °C |
| `D107` | vermutlich Geschwindigkeit | offen (`00 00` im Stand) | |

## Ladeelektronik, Adresse `15`, Antwort `0x615`

Abgeglichen mit einem Mitschnitt beim AC-Laden (einphasig, 06.12.2026 17:34, App: *CHARGING, 230 V, 5,9 A,
1,4 kW, Ladeende 21:20*) und einem ohne Ladekabel.

| DID | Wert | Umrechnung | Laden | Ohne Kabel |
|---|---|---|---|---|
| `DF25` | Ladestatus | `u8[3]`: 1 = CHARGING, 0 = NOCHARGING | `01` | `00` |
| `DE86` | AC-Spannung Phase 1 | `u16[3]` V | `00 E6` → 230 V | `00 00` |
| `DE87` | AC-Strom Phase 1 | `u16[3]/10` A | `00 3B` → 5,9 A | `00 00` |

AC-Leistung = Spannung × Strom (230 V × 5,9 A = 1,36 kW, App: 1,4 kW).

Noch offen: in `DE87` folgt `u16[5]` = `00 3C` (6,0 A, vermutlich Sollstrom) und `00 A0` (16,0 A, vermutlich
Maximalstrom). `DE84` und `DFBB` ändern sich beim Laden nur in einzelnen Bytes. Werte für Phase 2/3 brauchen einen
Mitschnitt an einer dreiphasigen Wallbox.

```
Laden        DE84  62 DE 84 C7 00 01 5E 64 00 00 00 00 02 00 00 00 00 00 00
             DE86  62 DE 86 00 E6 10 68 0F 42 8B 8B 00 00 00 00
             DE87  62 DE 87 00 3B 00 3C 08 20 00 A0 08 20 00 00 00 00
             DFBB  62 DF BB 00 00 00 04 07 FF 00 A0 07 FF 00 00 00 00
Ohne Kabel   DE84  62 DE 84 00 00 01 5E 64 00 00 00 00 01 00 00 00 00 00 00
             DE86  62 DE 86 00 00 10 68 0F 43 8D 8D 00 00 00 00
             DE87  62 DE 87 00 00 00 00 07 FF 00 A0 07 FF 00 00 00 00
```

## Ladeschnittstelle, Adresse `1A`, Antwort `0x61A`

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
