# BMW i3 · WiCAN · MQTT & Dashboard

**Eigene Firmware für den [MeatPi WiCAN-OBD](https://www.crowdsupply.com/meatpi-electronics/wican) (ESP32-C3),
die den BMW i3 ins Smart Home bringt.** Einstecken, einrichten, fertig: Ladezustand, Reichweite, Leistung,
Batteriegesundheit (SOH), Temperaturen und Zellspannungen landen per MQTT in **Home Assistant** (automatisch per
Discovery) oder **ioBroker**. Dazu gibt es eine Weboberfläche mit Live-Dashboard und optional ein Display (AMOLED 1,8" oder Touch 4")
als Zusatzinstrument im Auto. **Deutsch und Englisch**, umschaltbar in den Einstellungen.

**[Live-Demo der Weboberfläche](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/)** mit Beispieldaten:
Standheizung, Fahrt, Laden ein- und dreiphasig, ohne Adapter und ohne Auto.

*English: Custom firmware for the MeatPi WiCAN-OBD (ESP32-C3, not Pro) that reads the BMW i3 (I01) high-voltage
battery and publishes SOC, range, power, SOH, temperatures and cell voltages via MQTT with Home Assistant
auto-discovery (works with ioBroker too). Includes a live web dashboard and an optional in-car display (1.8" AMOLED or 4" touch).
**German and English**, switchable in the settings.
[Live demo of the web interface](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/en/) with sample data.
[English summary below](#english).*

<p align="center"><img src="docs/overview.svg" alt="Übersicht" width="860"></p>

> [!WARNING]
> **Nutzung auf eigene Gefahr.** Dies ist ein privates Hobbyprojekt, nicht von BMW oder MeatPi.
> Das Flashen fremder Firmware kann den Adapter unbrauchbar machen („bricken“), Eingriffe über die
> Diagnosebuchse können Fehlermeldungen im Fahrzeug auslösen oder die 12-V-Batterie belasten.
> Es gibt **keine Gewährleistung und keine Haftung** für Schäden an Adapter, Fahrzeug, Batterie oder sonstigem
> (siehe [Lizenz](LICENSE)). Die Firmware am OBD-Stecker sendet ausschließlich **lesende** Diagnose-Anfragen (Service `0x22`)
> und nur, wenn das Auto ohnehin wach ist. Nur das optionale [K-CAN-Modul](docs/fernfunktionen.md) löst etwas am Auto aus.

> [!NOTE]
> **Status: Beta.** Alle Anfragen und Umrechnungen sind am echten Auto geprüft (BMW i3 94 Ah, 2017) und gegen die
> App *electrified* abgeglichen. Diese Firmware selbst ist neu: Rückmeldungen und Fehlerberichte gerne als
> [Issue](../../issues).

## Inhalt

- [Bilder](#bilder)
- [Was wird ausgelesen?](#was-wird-ausgelesen)
- [Hardware](#hardware)
- [Installation](#installation)
- [Einrichtung](#einrichtung)
- [Home Assistant & ioBroker](#home-assistant--iobroker)
- [MQTT-Topics](#mqtt-topics)
- [Energie: weckt das Auto nie](#energie-weckt-das-auto-nie)
- [Fernfunktionen (optional)](#fernfunktionen-optional)
- [Display im Auto (optional)](#display-im-auto-optional)
- [Zurück zur Original-Firmware](#zurück-zur-original-firmware)
- [Selbst bauen](#selbst-bauen)
- [Wie funktioniert das?](#wie-funktioniert-das)
- [Mitmachen](#mitmachen)
- [English](#english)

## Bilder

**Weboberfläche** (`http://bmw-i3.local`): Ladezustand mit Segment-Akku, Reichweite je Fahrmodus, Leistungsbalken
wie im Tacho (links Laden/Rekuperation, rechts Antrieb), Batteriegesundheit mit Balken für SOH, Kapazität
(Bezug 60, 94 oder 120 Ah neu, automatisch erkannt), Temperaturbereich und Zellstreuung, Akku-Alterung, Verbrauch und
Nebenverbraucher, Reifendruck mit Solldruck und Temperatur, Innenraum- und Motortemperatur, Verlauf der letzten 2 Stunden (mit Band, wann der CAN-Bus aktiv war) und Akku-Verlauf
(SOH und Kapazität, ein Punkt pro Tag, dauerhaft gespeichert; braucht die Uhrzeit über das Heim-WLAN). Mit der Maus
(oder dem Finger) über einem Diagramm zeigt ein Fadenkreuz die Werte an dieser Stelle. Beim Laden wird alles grün,
der Akku pulsiert wie der Ring an der Ladebuchse, dazu Ladeleistung, Spannung, Strom und Ladeende. Live-Werte alle 2 Sekunden; der Knopf **Live** fragt das Auto 10 Minuten lang deutlich öfter ab
(z. B. beim Fahren: Leistung jede halbe Sekunde, Reichweite, Reifen und Motortemperatur alle 10 s) und endet von selbst,
auch sobald die Seite nicht mehr angezeigt wird. Die letzten
bekannten Werte bleiben auch nach Neustart und Schlafmodus stehen. Die Seite **Mehr Werte** zeigt alle Werte nach Gruppen
und markiert die wenigen, die am Auto noch nicht geprüft sind.

<p align="center"><img src="docs/web_status_charging.png" alt="Weboberfläche beim Laden" width="760"></p>

| Einstellungen | Diagnose | Mehr Werte | Handy |
|---|---|---|---|
| <img src="docs/web_config.png" width="230"> | <img src="docs/web_diagnose.png" width="230"> | <img src="docs/web_more.png" width="230"> | <img src="docs/web_mobile.png" width="120"> |

**Display im Auto** (Waveshare ESP32-S3-Touch-AMOLED-1.8): Standheizung, Fahrt, AC-Laden, Detailseite.

| Standheizung | Fahrt | Laden | Details |
|---|---|---|---|
| <img src="docs/display_parked.png" width="190"> | <img src="docs/display_drive.png" width="190"> | <img src="docs/display_charging.png" width="190"> | <img src="docs/display_details.png" width="190"> |

*Display-Bilder: am PC mit LVGL 8.4 gerendert (368 × 448 wie das echte Display), Weboberfläche mit Beispieldaten.*

## Was wird ausgelesen?

| Wert | MQTT-Schlüssel | Einheit | Quelle |
|---|---|---|---|
| Ladezustand (wie im Kombi) | `soc` | % | Batteriesteuergerät |
| Ladezustand HV-Batterie (brutto) | `soc_hv` | % | Batteriesteuergerät |
| SOC-Fenster oben / unten | `soc_max`, `soc_min` | % | Batteriesteuergerät |
| HV-Spannung | `spannung` | V | Batteriesteuergerät |
| HV-Strom (negativ = Entnahme) | `strom` | A | Batteriesteuergerät |
| HV-Leistung (negativ = Entnahme) | `leistung` | kW | Spannung × Strom |
| Batterietemperatur min / max / Mittel | `temp_min`, `temp_max`, `temp_avg` | °C | Batteriesteuergerät |
| Zellspannung min / max / Mittel | `zelle_min`, `zelle_max`, `zelle_avg` | V | Batteriesteuergerät |
| Kapazität (Mittel, min/max der Zellen) | `kapazitaet`, `kapazitaet_min`, `kapazitaet_max` | Ah | Batteriesteuergerät |
| Batteriegesundheit | `soh` | % | Batteriesteuergerät |
| Reichweite maximal (ECO PRO+, Hauptreichweite) | `reichweite` | km | Kombiinstrument, höchster Wert der Fahrmodi |
| Reichweite wie im Tacho (aktueller Fahrmodus) | `reichweite_kombi` | km | Kombiinstrument |
| Reichweite Comfort / ECO PRO / ECO PRO+ | `reichweite_comfort`, `reichweite_ecopro`, `reichweite_ecoproplus` | km | Kombiinstrument (Zuordnung ECO PRO / ECO PRO+ vermutet) |
| Außentemperatur | `aussentemp` | °C | Kombiinstrument |
| 12-V-Bordnetz | `bordnetz` | V | Messung im WiCAN |
| Auto wach | `auto_wach` | ON/OFF | Bordnetzspannung |
| CAN-Bus aktiv | `can_aktiv` | ON/OFF | Auto hat in den letzten 2 min geantwortet |
| CAN-Controller | `can_bus` | off/ok/error/bus_off | Zustand des CAN-Chips im Adapter |
| Lädt | `laden` | ON/OFF | Ladeelektronik (sonst: Strom > 0,5 A für 60 s) |
| AC-Spannung / -Ladestrom (Phase 1) | `ac_spannung`, `ac_strom` | V, A | Ladeelektronik |
| AC-Spannung / -Ladestrom (Phase 2, 3) | `ac_spannung_2`, `ac_spannung_3`, `ac_strom_2`, `ac_strom_3` | V, A | Ladeelektronik |
| AC-Ladeleistung | `ac_leistung` | kW | Spannung × Strom, alle Phasen |
| Wallbox verbunden / erlaubter Ladestrom | `wallbox`, `wallbox_strom` | 1/0, A | Ladebuchse (Pilotsignal) |
| Lader: HV-Spannung / -Strom, Netzfrequenz, Leistungsgrenze | `lader_hv_spannung`, `lader_hv_strom`, `netzfrequenz`, `lader_leistungsgrenze` | V, A, Hz, % | Ladeelektronik (Diagnose) |
| Restladezeit | `restladezeit` | min | Ladeschnittstelle |
| Ladeende | `ladeende` | Zeitpunkt | jetzt + Restladezeit |
| Innentemperatur | `innentemp` | °C | Klimaautomatik |
| Kilometerstand | `kilometerstand` | km | Kombiinstrument |
| Reifendruck / Solldruck je Rad | `reifen_vl`, `_vr`, `_hl`, `_hr`, `reifen_soll_vl` … | bar | Fahrdynamik (SG 29) |
| Reifentemperatur, Restlaufzeit der Sensorbatterie je Rad | `reifentemp_vl` …, `reifensensor_vl` … | °C, Monate | Fahrdynamik (SG 29) |
| Nebenverbraucher (Heizung, Klima, 12 V) | `nebenverbraucher` | kW | Kombiinstrument |
| Verbrauch: Basis der Reichweite, Ø Fahrt, Ø seit Reset | `verbrauch_reichweite`, `verbrauch_fahrt`, `verbrauch_reset` | kWh/100 km | Kombiinstrument |
| Akku-Alterung: Alterungsfaktor, Innenwiderstand (Faktor), Zell-SOC, Ruhespannung | `alterungsfaktor` (%), `widerstand`, `zell_soc_min` …, `ruhespannung` … | | Batteriesteuergerät (`DFA0`) |
| Motortemperatur 1 / 2 | `motortemp_1`, `motortemp_2` | °C | Antriebselektronik |
| Weitere (nur auf *Mehr Werte*): Geschwindigkeit, Parkbremse, Klimakompressor, Klima aus, Ladekabel, fahrbereit | `geschwindigkeit`, `parkbremse`, `klimakompressor`, … | | verschiedene, großteils ungeprüft (fahrbereit geprüft) |

Die Kennungen und Umrechnungen stehen in [docs/protocol.md](docs/protocol.md).
Die Lader-Werte passen zu unseren eigenen Mitschnitten. Dreiphasiges Laden und einige Werte auf *Mehr Werte* sind
am eigenen Auto noch nicht geprüft, siehe [Mitmachen](#mitmachen).
In Home Assistant erscheinen Wallbox, Ladekabel, Parkbremse und ähnliche Ja/Nein-Werte als `binary_sensor`.

**Seit 1.9.0** gibt es keine Werte für Türen, Klappen und Zentralverriegelung mehr (das Karosserie-Steuergerät
antwortet am i3 nicht). Die Entitäten werden in Home Assistant automatisch entfernt. `alterungsfaktor` ist jetzt in %
(90,3 statt 0,903), `widerstand_min`/`widerstand_max` sind entfallen (kamen nie).

**Seit 1.6.0** ist `reichweite` die maximale Reichweite (ECO PRO+, wie groß in der Weboberfläche und im Display).
Bis 1.5.1 war es der Tachowert; der heißt jetzt `reichweite_kombi`.

## Hardware

- **MeatPi WiCAN-OBD** (ESP32-C3, Hardware 3.x), **nicht** die Pro- oder USB-Version.
  Für die Pro-Version gibt es in der Original-Firmware ein fertiges i3-Profil, für den C3 nicht. Genau dafür ist
  dieses Projekt da.
- BMW i3 / i3s (I01) mit 60 Ah (2013–2016), 94 Ah (2016–2018) oder 120 Ah (2018–2022). Getestet: i3 94 Ah,
  Baujahr 2017. Die Akkugröße erkennt die Firmware selbst (gemessene Kapazität und SOH), unter *Einstellungen → Akku*
  lässt sie sich auch fest einstellen. Rückmeldungen zu 60 Ah und 120 Ah sind sehr willkommen.
- Optional ein Display im Auto:
  - **Waveshare ESP32-S3-Touch-AMOLED-1.8**, Original-Revision mit SH8601 (nicht die V2), oder
  - **Waveshare ESP32-S3-Touch-LCD-4** (4 Zoll, 480 × 480), V3 oder V4. Die V4 ist die bessere Wahl, ihr Backlight ist
    dimmbar ([Vergleich](#display-4-zoll-480--480)).

## Installation

Fertige Dateien hängen am neuesten [Release](../../releases/latest):

| Datei | Wofür |
|---|---|
| `bmw_i3_wican_ota.bin` | Update über eine Weboberfläche (Original-Firmware oder diese) |
| `bmw_i3_wican_full.bin` | Komplett-Image für USB, an Adresse `0x0` |
| `bmw_i3_kcan_ota.bin`, `bmw_i3_kcan_full.bin` | [K-CAN-Modul](docs/fernfunktionen.md) für Fernfunktionen (optional, ab 1.12.0) |
| `bmw_i3_dashboard_full.bin` | Display 1,8 Zoll (optional), Komplett-Image für USB, an Adresse `0x0` |
| `bmw_i3_dashboard4_full.bin` | Display 4 Zoll (optional, ab 1.11.0), Komplett-Image für USB, an Adresse `0x0` |

Die Dateien baut GitHub bei jedem Release automatisch neu und hängt sie an (siehe *Releases* rechts).

### Variante A: über die Weboberfläche der Original-Firmware (empfohlen)

1. Mit dem WiCAN verbinden (Hotspot oder Heim-WLAN) und seine Weboberfläche öffnen.
2. Dort das Firmware-Update aufrufen und `bmw_i3_wican_ota.bin` hochladen.
3. Der WiCAN startet neu und öffnet den Hotspot **`BMW-i3`**, weiter mit [Einrichtung](#einrichtung).

**Sicherheitsnetz:** Der Bootloader der Original-Firmware hat einen Rollback. Diese Firmware meldet sich erst
nach 60 Sekunden stabilem Betrieb als „gut“. Stürzt sie vorher ab oder startet neu, kommt beim nächsten Start
automatisch die Original-Firmware zurück.

### Variante B: per USB

USB-C-Kabel an den WiCAN, dann entweder

- im Browser (Chrome/Edge) mit dem offiziellen [Espressif Web-Flasher](https://espressif.github.io/esptool-js/):
  `bmw_i3_wican_full.bin` an Adresse `0x0` schreiben, oder
- mit esptool:
  ```
  esptool.py --chip esp32c3 write_flash 0x0 bin/bmw_i3_wican_full.bin
  ```

## Einrichtung

1. Mit dem WLAN **`BMW-i3`** verbinden, Passwort **`i3dashboard`**.
2. Die Einrichtungsseite öffnet sich von selbst (sonst `http://192.168.4.1`).
3. Heim-WLAN wählen (*Suchen*), MQTT-Server eintragen, **Speichern & neu starten**.
4. Ab jetzt erreichbar unter `http://bmw-i3.local` oder der IP aus dem Router.

Empfohlen: unter *Einstellungen* das **Hotspot-Passwort ändern** und ein **Passwort für die Weboberfläche**
setzen. Wer das Display nutzt, trägt das neue Hotspot-Passwort auch in `dashboard_config.h` ein.

| Einstellung | Standard | Bedeutung |
|---|---|---|
| Batteriewerte alle | 10 s | Mit verbundenem Display: Spannung/Strom 4× pro Sekunde (Leistungsbalken) |
| Seltene Werte alle | 300 s | SOH, Kapazität, Reichweite, Außentemperatur |
| Auto wach ab | 13,2 V | Darunter wird nicht gesendet |
| Schlafmodus nach | 3 min | unter der Schwelle, frühestens 5 min nach dem Start |
| Topic-Präfix | `bmw_i3` | |
| Sprache / Language | Deutsch | Weboberfläche, Ereignisse, Namen in Home Assistant und Display |

**Beim Laden** antwortet der i3 nur etwa alle 30 Minuten für 2–3 Minuten, dazwischen schläft der Diagnosezugang.
Der Adapter erkennt das Aufwachen sofort am CAN-Verkehr und liest dann alles neu. Dazwischen bleiben die letzten
Werte stehen, „Lädt“ bleibt an (solange das Bordnetz hoch ist), und das Ladeende wird weiter korrekt angezeigt.
Dazwischen rechnet der Adapter den SOC aus der Ladeleistung hoch (gekennzeichnet, MQTT `soc_geschaetzt`).
Wer beim Laden durchgehend echte Werte will, schaltet *Einstellungen → Beim Laden aktuell halten* ein: Dann fragt
der Adapter alle 15 s nach und hält den Diagnosezugang wach, aber nur solange die Ladeelektronik „lädt“ meldet.

## Home Assistant & ioBroker

- **Home Assistant:** MQTT-Integration einrichten, Discovery ist an. Das Gerät **BMW i3** erscheint mit allen
  Sensoren von selbst.
- **ioBroker:** MQTT-Adapter als Broker oder Client, die Objekte entstehen automatisch
  (`mqtt.0.bmw_i3.soc.state` usw.).

Beispiel-Karte, Automation und Details: [docs/smarthome.md](docs/smarthome.md).

## MQTT-Topics

| Topic | Inhalt |
|---|---|
| `bmw_i3/status` | `online`, `standby` (Auto schläft, Adapter für Fernbefehle erreichbar), `sleep` (Auto schläft, Adapter im Schlafmodus) oder `offline` (Last Will) |
| `bmw_i3/<schlüssel>/state` | Messwerte aus der Tabelle oben, z. B. `bmw_i3/soc/state` → `98.7` |
| `bmw_i3/auto_wach/state` | `ON` / `OFF` |
| `bmw_i3/can_aktiv/state` | `ON` / `OFF` |
| `bmw_i3/can_bus/state` | `off` / `ok` / `error` / `bus_off` |
| `bmw_i3/laden/state` | `ON` / `OFF` |
| `bmw_i3/bordnetz/state` | 12-V-Spannung |
| `bmw_i3/zuletzt/state` | Zeitpunkt der letzten Antwort vom Auto (ISO 8601) |
| `bmw_i3/rssi/state`, `ip/state`, `uptime/state` | Adapter-Diagnose |
| `homeassistant/…/config` | Discovery (abschaltbar) |

Alle Werte sind *retained*. Geänderte Werte werden höchstens alle 2 s gesendet, alle 10 min kommt alles einmal komplett.

## Energie: weckt das Auto nie

Die wichtigste Regel der Firmware: **Es wird nur gesendet, wenn das Bordnetz über der Wach-Schwelle liegt.**
Das ist der Fall, wenn der DC/DC-Wandler läuft, also beim Fahren, Laden oder Klimatisieren. Ein schlafendes
Auto wird dadurch nie geweckt.

- Fällt das Bordnetz unter die Schwelle (Standard 13,2 V), wartet der Adapter 3 Minuten und geht dann in den
  Schlafmodus: CAN und WLAN aus, alle 2 Sekunden eine Spannungsmessung. Das ist dasselbe Verfahren wie bei der
  Original-Firmware. Den Ruhestrom habe ich noch nicht selbst gemessen.
- Steigt die Spannung wieder (Auto entriegelt, Laden beginnt), startet der Adapter neu und verbindet sich.
- Ohne messbare Bordnetzspannung (USB am Schreibtisch) wird ebenfalls nichts gesendet.
- `0 V` als Schwelle schaltet die Prüfung ab (nur zum Testen).

Tipp: Die 12-V-Spannung (`bordnetz`) in Home Assistant oder ioBroker aufzeichnen und die ersten Tage im Blick behalten.

## Fernfunktionen (optional)

Ein zweiter ESP32 (MeatPi **WiCAN-USB**) fest am Innenraum-Bus unter der Rücksitzbank bringt **Verriegeln, Entriegeln,
Klimatisieren und Lichthupe** sowie den Zustand von Schloss, Türen und Klappen. Er redet nur per signiertem Funk mit dem Adapter am OBD-Stecker. Bedient wird
alles wie gewohnt über dessen Weboberfläche, MQTT und Home Assistant, auch bei geparktem Auto.

Anschluss, Einrichtung, Topics und Sicherheit: **[docs/fernfunktionen.md](docs/fernfunktionen.md)**

## Display im Auto (optional)

Ein **Waveshare ESP32-S3-Touch-AMOLED-1.8** zeigt die Werte live. Es verbindet sich mit dem Hotspot des WiCAN,
im Auto braucht es also kein anderes WLAN. Optik wie bei meinen anderen Dashboards: alle Messwerte weiß,
Farbe nur in Balken und Symbolen.

- Leistung mit Balken (rot = Entnahme, grün = Laden/Rekuperation), Spannung und Strom 4× pro Sekunde
- Ladezustand groß mit Akku-Symbol, SOC HV und Zellspannungs-Differenz
- Reichweite, Batterietemperatur mit Ampel, Außentemperatur, 12-V-Bordnetz
- Beim Laden: Restladezeit unten links, Details zu AC-Spannung, -Strom und -Leistung
- Statussymbole: CAN (Auto antwortet), MQTT, Heim-WLAN des WiCAN, Verbindung zum WiCAN
- **Sprache:** kommt automatisch vom WiCAN (Einstellung „Sprache / Language“)
- **BOOT-Taster:** Detailseite mit SOH, Kapazität, Zellen, SOC-Fenster, WLAN, API-PIN, Helligkeit, Display-Akku, Nachlaufzeit
- **Nachlaufzeit:** schaltet sich nach dem Abstellen selbst ab, wenn die USB-Versorgung wegfällt (0–5 min)

**Fertig flashen:** `bin/bmw_i3_dashboard_full.bin` mit dem [Espressif Web-Flasher](https://espressif.github.io/esptool-js/)
an Adresse `0x0` schreiben. Das geht, solange der Hotspot des WiCAN `BMW-i3` mit Passwort `i3dashboard` heißt.
Wer ihn umbenennt, baut das Display selbst.

**Selbst bauen** mit PlatformIO: `./tools/fetch_display_libs.sh`, dann `pio run -e dashboard`.
Oder mit der Arduino-IDE, Sketch-Ordner [`dashboard/BMW_i3_Dashboard`](dashboard/BMW_i3_Dashboard):

1. Boardpaket *esp32* von Espressif (3.1 oder neuer).
2. Bibliotheken: **lvgl 8.4.0** (nicht 9.x), **ArduinoJson 7**, **XPowersLib**, außerdem *GFX Library for Arduino*,
   *Arduino_DriveBus*, *Adafruit XCA9554* und *Adafruit BusIO* aus dem
   [Waveshare-Paket](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8) (`examples/arduino/libraries`).
3. Aus demselben Ordner die `lv_conf.h` nach `Arduino/libraries/` kopieren.
4. Board *ESP32S3 Dev Module*, Flash 16 MB, PSRAM *OPI PSRAM*, USB Mode *Hardware CDC and JTAG*.
5. In `dashboard_config.h` Hotspot-Name und -Passwort prüfen, hochladen.

Optional: In der WiCAN-Weboberfläche eine **API-PIN** setzen und dieselbe auf der Detailseite des Displays eintragen.

### Display 4 Zoll (480 × 480)

| Fahren | Laden | Fahrt | Akku | Reifen |
|---|---|---|---|---|
| <img src="docs/display4_drive.png" width="150"> | <img src="docs/display4_charging.png" width="150"> | <img src="docs/display4_trip.png" width="150"> | <img src="docs/display4_battery.png" width="150"> | <img src="docs/display4_tires.png" width="150"> |

*Am PC mit LVGL gerendert, Beispielwerte.*

Für den **Waveshare ESP32-S3-Touch-LCD-4**, Version **V3 und V4** (wird beim Start automatisch erkannt). Verbindung zum
WiCAN wie beim 1,8-Zoll-Display, der CAN-Anschluss am Display bleibt frei.

- **Wischen** wechselt die Seite: Fahren, Fahrt, Akku, Reifen. Beim Laden zeigt die erste Seite Ladezustand,
  Ladeleistung und Restzeit.
- **Skala:** rechts Verbrauch (blau bis 50 kW, gelb bis 75 kW, darüber rot), links Rekuperation (grün). Sie ist nicht
  linear, der Bereich bis 25 kW hat mehr Auflösung.
- **Reifen:** gelb ab 0,2 bar, rot ab 0,4 bar unter dem Solldruck.
- **Sonne/Mond** schaltet zwischen Tag- und Nachthelligkeit um, das **Zahnrad** öffnet die Einstellungen.
- **BOOT-Taster:** kurz = nächste Seite, lang = Tag/Nacht (geht auch ohne Touch).
- Schläft das Auto oder fehlt der WiCAN, geht das Backlight nach 5 Minuten aus. Antippen schaltet es wieder ein.

| | V3 | V4 |
|---|---|---|
| Helligkeit | Backlight nur an/aus, gedimmt wird der Bildinhalt | Backlight per PWM dimmbar |
| Versorgung | **USB 5 V.** Am 7–36-V-Eingang fallen laut Waveshare ohne Akku die I²C-Geräte aus (Touch) | USB 5 V oder Schraubklemme |

**Fertig flashen:** `bmw_i3_dashboard4_full.bin` mit dem [Espressif Web-Flasher](https://espressif.github.io/esptool-js/)
an Adresse `0x0` schreiben. Das passt, solange der Hotspot `BMW-i3` mit dem Passwort `i3dashboard` heißt.

**Selbst bauen** mit PlatformIO: `./tools/fetch_display_libs.sh`, dann `pio run -e dashboard4 -t upload`. Hotspot-Name und
-Passwort stehen in [`dashboard_config.h`](dashboard/BMW_i3_Dashboard/dashboard_config.h) (gilt für beide Displays).

> [!NOTE]
> Das 4-Zoll-Display ist noch nicht auf echter Hardware getestet.

## Zurück zur Original-Firmware

Die Partitionstabelle ist dieselbe wie bei der Original-Firmware, deshalb geht es in beide Richtungen über die
Weboberfläche:

1. Original-Firmware von [github.com/meatpiHQ/wican-fw/releases](https://github.com/meatpiHQ/wican-fw/releases)
   laden: die Datei für **OBD** (nicht Pro, nicht USB).
2. In dieser Firmware unter **Update** hochladen.

Notfalls per USB mit den Werkzeugen und Anleitungen von MeatPi.

## Selbst bauen

```
pip install platformio
pio run -e wican                 # WiCAN-Firmware
pio run -e wican -t upload       # per USB flashen
./tools/fetch_display_libs.sh    # einmalig: Bibliotheken für das Display
pio run -e kcan                  # K-CAN-Modul (Fernfunktionen)
pio run -e dashboard             # Display-Firmware 1,8 Zoll
pio run -e dashboard4            # Display-Firmware 4 Zoll
./tools/make_bins.sh             # fertige Dateien nach bin/
```

**GitHub Actions** baut bei jedem Push beide Firmwares und prüft das Protokoll. Beim Veröffentlichen eines Releases
hängt es die fertigen Dateien automatisch an.

Arduino-IDE: Sketch-Ordner `firmware/BMW_i3_WiCAN`, Board *ESP32C3 Dev Module*, *USB CDC On Boot: Enabled*,
Flash 4 MB, Bibliothek *PubSubClient*. Die `partitions.csv` im Ordner wird automatisch verwendet.

Tests und Werkzeuge in [`tools/`](tools):

| Datei | Zweck |
|---|---|
| `test_protocol.cpp` | prüft ISO-TP und Umrechnungen gegen den echten Mitschnitt |
| `test_kcan.sh` | prüft Funkprotokoll und Befehlsablauf des K-CAN-Moduls |
| `web_preview.py` | Weboberfläche mit Beispieldaten am PC (`--shots` für Screenshots) |
| `build_demo.py` | baut die Online-Demo (statische Seiten, GitHub Pages über `.github/workflows/pages.yml`) |
| `meta_dump.cpp` | Beschreibung aller Werte wie `/api/meta` (für Vorschau und Demo) |
| `render_dashboard.sh` | rendert die Display-Ansichten mit LVGL am PC |
| `render_dashboard4.sh` | dasselbe für das 4-Zoll-Display |
| `fetch_display_libs.sh` | holt die Display-Bibliotheken (Waveshare-Paket, ArduinoJson) |
| `make_bins.sh` | erzeugt die Dateien in `bin/` aus den Builds |

## Wie funktioniert das?

Der i3 beantwortet an der OBD-Buchse BMW-Diagnoseanfragen mit *erweiterter Adressierung*: Das erste Datenbyte
jedes CAN-Frames ist die Adresse des Steuergeräts. Die Original-Firmware des C3 bildet einen ELM327 nach und kann
diese Adressierung nicht. Deshalb funktioniert das i3-Profil dort nur auf dem Pro. Diese Firmware spricht den
CAN-Controller des ESP32-C3 direkt an, baut die Anfragen selbst und setzt mehrteilige Antworten (ISO-TP) inklusive
Flow Control in Mikrosekunden zusammen.

```
firmware/BMW_i3_WiCAN/
  i3_protocol.*   Kennungen, Umrechnungen, ISO-TP (ohne Arduino, am PC testbar)
  i3_can.*        CAN-Treiber, Abfrage-Zeitplan, Messwertspeicher (eigener Task)
  power.*         12-V-Messung, Auto wach/schläft, Schlafmodus, Rollback-Schutz
  net.*           Hotspot + Heim-WLAN, Captive Portal, mDNS, NTP
  mqtt_link.*     MQTT, Home-Assistant-Discovery
  web_ui.*        Weboberfläche und JSON-API (/api, /api/data)
  kcan_link.*     Funk zum K-CAN-Modul (kcan_proto.*: gemeinsames Protokoll)
firmware/BMW_i3_KCAN/               K-CAN-Modul unter der Rücksitzbank (Fernfunktionen)
dashboard/BMW_i3_Dashboard/         Display 1,8 Zoll (LVGL 8, Aufbau wie das Surron-Combi-Dashboard)
dashboard/BMW_i3_Dashboard_4Zoll/   Display 4 Zoll (nutzt WLAN-Anbindung und Sprache des 1,8-Zoll-Displays mit)
```

## Mitmachen

- **Dreiphasig laden:** Stimmen Spannung und Strom an Phase 2/3 an einer 11-kW-Wallbox? Die Seite *Diagnose*
  zeigt die Rohantworten von `DE86`/`DE87`, bitte mit Screenshot der App-Anzeige.
- **Andere Baujahre / i3s / REx:** Rückmeldung, ob alle Werte stimmen. Die Seite *Diagnose* zeigt die Rohantworten.
- Fehler und Wünsche als [Issue](../../issues).

## Danke

- [MeatPi WiCAN](https://github.com/meatpiHQ/wican-fw): offene Hardware und Firmware. Die Pinbelegung stammt
  aus deren Quellcode, Code wurde nicht übernommen.
- Die App **electrified** als Referenz für die Werte
- [OBDb](https://github.com/OBDb/BMW-i3) (CC-BY-SA-4.0) für einen Teil der Kennungen (Quellenangabe in
  [docs/protocol.md](docs/protocol.md))
- **AgentiMi** aus der BMW-i3-Community für die Grundlagen der [Fernfunktionen](docs/fernfunktionen.md#danke)
- Schrift [Barlow](https://github.com/jpt/barlow) (SIL Open Font License) auf dem 4-Zoll-Display
- [LVGL](https://lvgl.io), [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org)

BMW und i3 sind Marken der BMW AG. Dieses Projekt steht in keiner Verbindung zu BMW oder MeatPi Electronics.

---

## English

**What it is:** a replacement firmware for the MeatPi **WiCAN-OBD (ESP32-C3)** that reads the BMW i3 (I01) via the
OBD port and publishes the data via MQTT with Home Assistant auto-discovery. ioBroker and any other MQTT client
work as well. The stock C3 firmware emulates an ELM327 and cannot do BMW's extended addressing, which is why the
official i3 profile only works on the WiCAN Pro. This firmware drives the CAN controller directly.

**Values:** SOC (dashboard and gross), SOC window, HV voltage/current/power, battery temperature min/max/avg,
cell voltage min/max/avg, capacity (Ah), SOH, range (maximum = ECO PRO+, plus cluster/Comfort/ECO PRO), outside and
cabin and motor temperature, odometer, tire pressures and temperatures, consumption and auxiliary load,
battery aging (DFA0), 12 V battery, car awake, charging. The 2-hour history shows when the CAN bus was active;
hovering a chart shows the values under the cursor. The page *More values* lists everything by group and
marks the few that are not yet verified on the car. The **Live** button polls the car much more often for
10 minutes (e.g. while driving) and ends by itself, also when the page is no longer shown.
Works with the 60 Ah, 94 Ah and 120 Ah battery (detected automatically, or set under *Settings → Battery*); tested on a 2017 i3 94 Ah.
While AC charging: charging state, AC voltage/current per phase, power, charging station limit, grid frequency,
remaining time and charging end. Since 1.6.0 `reichweite` is the maximum range (ECO PRO+); the cluster value
is now `reichweite_kombi`.

**Install:** upload `bin/bmw_i3_wican_ota.bin` through the stock WiCAN web interface (a bootloader rollback brings
the stock firmware back if this one fails to start), or flash `bin/bmw_i3_wican_full.bin` at `0x0` via USB.
Then join Wi-Fi **`BMW-i3`** (password **`i3dashboard`**). The setup page opens automatically: enter your Wi-Fi and
MQTT broker.

**Language:** choose *English* under *Einstellungen → Sprache / Language*. This switches the web interface, the event
log, the Home Assistant entity names and the display (it picks up the language from the WiCAN automatically).

<p align="center"><img src="docs/web_status_en.png" alt="Web interface (English)" width="640"></p>

| Display (English) | Details |
|---|---|
| <img src="docs/display_drive_en.png" width="230"> | <img src="docs/display_details_en.png" width="230"> |

**4" touch display (since 1.11.0):** firmware for the Waveshare **ESP32-S3-Touch-LCD-4** (480 × 480), V3 and V4, detected at
startup. Swipe between driving, trip, battery and tires; the first page turns into a charging view while charging.
Flash `bmw_i3_dashboard4_full.bin` at `0x0`. The V3 backlight can only be switched on or off, and the V3 should be powered
via USB. Not yet tested on real hardware.

<p align="center"><img src="docs/display4_drive_en.png" alt="4 inch display (English)" width="300"></p>

**Remote functions (optional, since 1.12.0):** a second ESP32 (MeatPi WiCAN-USB, `bmw_i3_kcan_full.bin`) wired to the interior
K-CAN4 bus adds lock, unlock, climate and light flash plus door and lock status. It only talks to the main adapter over signed ESP-NOW
messages; you control everything through the main adapter's web interface, MQTT and Home Assistant, also while parked.
Details (German): [docs/fernfunktionen.md](docs/fernfunktionen.md).

**Battery safety:** the adapter only transmits when the 12 V system is above the wake threshold (default 13.2 V,
i.e. DC/DC converter running), so it never wakes the car. Below the threshold it goes to sleep after 3 minutes.

**Going back:** upload the stock WiCAN *OBD* firmware from the MeatPi releases page via *Update*.

**Disclaimer:** use at your own risk. No warranty, no liability for any damage to the adapter, vehicle or battery.
Not affiliated with BMW or MeatPi Electronics. Licensed under MIT.
