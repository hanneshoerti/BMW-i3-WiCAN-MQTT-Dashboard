# Selbst bauen und Technik

[English](en/building.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

## PlatformIO

```
pip install platformio
pio run -e wican                 # Haupt-Adapter
pio run -e wican -t upload       # per USB flashen
pio run -e kcan                  # K-CAN-Modul (Fernfunktionen)

./tools/fetch_display_libs.sh    # einmalig: Bibliotheken für die Displays
pio run -e dashboard             # Display 1,8 Zoll
pio run -e dashboard4            # Display 4 Zoll

./tools/make_bins.sh             # fertige Dateien nach bin/
```

GitHub Actions baut bei jedem Pull Request und jedem Push auf `main` alle Firmwares und führt die Tests aus. Bei einem Release hängt es die fertigen
Dateien an.

## Arduino-IDE

| | Haupt-Adapter | K-CAN-Modul |
|---|---|---|
| Sketch-Ordner | `firmware/BMW_i3_WiCAN` | `firmware/BMW_i3_KCAN` |
| Board | ESP32C3 Dev Module | ESP32C3 Dev Module |
| USB CDC On Boot | Enabled | Enabled |
| Flash Size | 4 MB | 4 MB |
| Bibliotheken | PubSubClient | keine |

Boardpaket *esp32* von Espressif, 3.1 oder neuer. Die `partitions.csv` im Sketch-Ordner wird automatisch verwendet.

### Displays

Sketch-Ordner [`dashboard/BMW_i3_Dashboard`](../dashboard/BMW_i3_Dashboard) (1,8 Zoll):

1. Bibliotheken **lvgl 8.4.0** (nicht 9.x), **ArduinoJson 7** und **XPowersLib**, außerdem *GFX Library for Arduino*, *Arduino_DriveBus*, *Adafruit
   XCA9554* und *Adafruit BusIO* aus dem [Waveshare-Paket](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8)
   (`examples/arduino/libraries`).
2. Aus demselben Ordner die `lv_conf.h` nach `Arduino/libraries/` kopieren.
3. Board *ESP32S3 Dev Module*, Flash 16 MB, PSRAM *OPI PSRAM*, USB Mode *Hardware CDC and JTAG*.
4. In `dashboard_config.h` Hotspot-Name und -Passwort prüfen, hochladen.

Das 4-Zoll-Display am besten mit PlatformIO bauen.

## Eigener Adapter

Die Firmware ist für den MeatPi WiCAN-OBD gemacht, hängt aber nicht an ihm. Ein ESP32-C3 mit einem CAN-Transceiver (3,3 V, z. B. SN65HVD230) sollte genügen.
**Das hat noch niemand ausprobiert**, Rückmeldungen sind willkommen.

- OBD Pin 6 = CAN High, Pin 14 = CAN Low, Pin 4/5 = Masse, Pin 16 = 12 V Dauerplus (über einen Spannungswandler)
- Pins in [`hw_wican.h`](../firmware/BMW_i3_WiCAN/hw_wican.h) anpassen
- 12-V-Messung: ein Spannungsteiler an einem ADC-Pin, dazu `VBAT_DIVIDER` und `VBAT_OFFSET_V` anpassen. Ohne sie weiß der Adapter nicht, ob das Auto wach ist,
  und fragt nichts ab.
- Andere ESP32 mit eingebautem CAN (z. B. ESP32-S3) brauchen zusätzlich eine eigene PlatformIO-Umgebung.

## Wie funktioniert das?

Der i3 beantwortet an der OBD-Buchse BMW-Diagnoseanfragen mit *erweiterter Adressierung*: Das erste Datenbyte jedes CAN-Frames ist die Adresse des
Steuergeräts. Die Original-Firmware des C3 bildet einen ELM327 nach und kann diese Adressierung nicht. Diese Firmware spricht den CAN-Controller direkt an,
baut die Anfragen selbst und setzt mehrteilige Antworten (ISO-TP) zusammen. Die Kennungen stehen in [protocol.md](protocol.md).

```
firmware/BMW_i3_WiCAN/              Haupt-Adapter am OBD-Stecker
  i3_protocol.*   Kennungen, Umrechnungen, ISO-TP (ohne Arduino, am PC testbar)
  i3_can.*        CAN-Treiber, Abfrage-Zeitplan, Messwertspeicher
  power.*         12-V-Messung, Auto wach/schläft, Schlafmodus, Bereitschaft
  net.*           Hotspot, Heim-WLAN, Einrichtungsseite, mDNS, Uhrzeit
  mqtt_link.*     MQTT, Home-Assistant-Discovery, Befehle
  web_ui.*        Weboberfläche und JSON-API
  kcan_link.*     Funk zum K-CAN-Modul
  kcan_proto.*    Funkprotokoll (gleich in beiden Firmwares)
firmware/BMW_i3_KCAN/               K-CAN-Modul unter der Rücksitzbank
  kcan_bus.*      CAN-Treiber, normalerweise nur mithören
  kcan_car.*      Bedeutung der Nachrichten, Befehle
  kcan_exec.*     Ablauf eines Befehls: prüfen, senden, Wirkung abwarten
  kcan_radio.*    Funk zum Haupt-Adapter, Koppeln
  maint.*         Wartungs-Hotspot für Updates
dashboard/BMW_i3_Dashboard/         Display 1,8 Zoll
dashboard/BMW_i3_Dashboard_4Zoll/   Display 4 Zoll
```

## Tests und Werkzeuge

| Datei in `tools/` | Zweck |
|---|---|
| `test_protocol.cpp` | prüft ISO-TP und Umrechnungen gegen einen echten Mitschnitt |
| `test_mqtt.sh` | prüft Topics, true/false und Befehle des Haupt-Adapters gegen einen Broker im Speicher |
| `test_kcan.sh` | prüft Funkprotokoll und Befehlsablauf des K-CAN-Moduls |
| `web_preview.py` | Weboberfläche mit Beispieldaten am PC (`--shots` für Screenshots, `--en`, `--charging`) |
| `build_demo.py` | baut die Online-Demo mit Weboberfläche und 4-Zoll-Display (`--no-display4`: nur die Weboberfläche, ohne Emscripten) |
| `build_display4_web.sh`, `demo_display4/` | übersetzt die Oberfläche des 4-Zoll-Displays für den Browser (braucht `emscripten` und `fetch_display_libs.sh`) |
| `make_diagrams.py` | zeichnet Übersicht und Anschlussplan in beiden Sprachen |
| `render_dashboard.sh`, `render_dashboard4.sh` | rendern die Displays am PC |
| `make_fonts4.py` | erzeugt Schriften, Symbole und Autobild für das 4-Zoll-Display (nur bei Änderungen daran nötig) |
| `meta_dump.cpp` | Beschreibung aller Werte für Vorschau und Demo |
| `fetch_display_libs.sh` | holt die Bibliotheken für die Displays |
| `make_bins.sh` | erzeugt die fertigen Dateien in `bin/` |
| `check_versions.sh` | prüft, dass alle Firmwares dieselbe Versionsnummer tragen (`version.h` in beiden Firmware-Ordnern, `DISP_FW_VERSION` in `wifi_link_wican.h`); läuft in der CI, beim Release auch gegen den Tag |
