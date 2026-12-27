# BMW i3 · WiCAN · MQTT & Dashboard

[English](README.md) · **Deutsch**

[![Release](https://img.shields.io/github/v/release/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard)](../../releases/latest)
[![Build](../../actions/workflows/build.yml/badge.svg)](../../actions/workflows/build.yml)
[![Lizenz: MIT](https://img.shields.io/badge/Lizenz-MIT-blue)](LICENSE)

**Open-Source-Firmware, die den BMW i3 ins Smart Home bringt.** Sie läuft auf einem kleinen ESP32-Adapter an der OBD-Buchse, liest Akku, Laden,
Reifen und Verbrauch direkt aus dem Auto und schickt alles per MQTT an **Home Assistant** oder **ioBroker**. Ohne BMW-Server,
ohne App, ohne Abo.

Mit einem zweiten ESP32 (optional) kannst du das Auto auch **verriegeln, entriegeln, klimatisieren und die Lichthupe auslösen**.

**[Live-Demo ausprobieren](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/)** mit Beispieldaten, ohne Adapter und ohne Auto.

<p align="center"><a href="docs/web_status_charging.png"><img src="docs/web_top_charging.png" alt="Weboberfläche beim Laden: Ladezustand, Reichweite, Leistung und Fernfunktionen" width="820"></a></p>

## Was du bekommst

- **Live-Werte:** Ladezustand, Reichweite je Fahrmodus, Leistung, Temperaturen, Verbrauch, Reifendruck, Kilometerstand
- **Akku-Gesundheit:** SOH, Kapazität, Zellspannungen, Alterung, mit täglichem Verlauf, der zeigt, wie der Akku über die Jahre altert
- **Laden:** AC ein- und dreiphasig, Spannung, Strom, Leistung, Restzeit, Ladeende
- **Home Assistant:** alle Sensoren erscheinen von selbst (MQTT-Discovery). ioBroker und jeder andere MQTT-Client gehen auch
- **[Weboberfläche](docs/weboberflaeche.md)** für Handy und PC, auf Deutsch und Englisch. Das Auto im Bild zeigt Reifendruck, Temperaturen, offene Türen und das Schloss
- **Fernfunktionen (optional):** Verriegeln, Entriegeln, Klimatisieren, Lichthupe, dazu der Zustand von Schloss, Türen und Klappen
- **Display im Auto (optional):** AMOLED 1,8" oder Touch 4"
- **Schont die 12-V-Batterie:** Der Adapter fragt nur ab, wenn das Auto wach ist, und schläft mit ihm ein

<p align="center"><img src="docs/overview.svg" alt="Aufbau: Haupt-Adapter, optionales K-CAN-Modul, Smart Home, Browser und Display" width="860"></p>

> [!WARNING]
> **Nutzung auf eigene Gefahr.** Dies ist ein privates Hobbyprojekt, nicht von BMW oder MeatPi. Das Flashen fremder Firmware kann den Adapter
> unbrauchbar machen, Eingriffe am Datenbus des Autos können Fehlermeldungen auslösen oder die 12-V-Batterie entladen. Es gibt **keine
> Gewährleistung und keine Haftung** für Schäden (siehe [Lizenz](LICENSE)). Der OBD-Adapter sendet nur **lesende** Diagnose-Anfragen. Nur das
> optionale [K-CAN-Modul](docs/fernfunktionen.md) löst etwas am Auto aus.

> [!NOTE]
> **Status: Beta.** Entwickelt und getestet an einem Auto, einem i3 94 Ah von 2017 (BEV, EU). Rückmeldungen zu anderen Baujahren, zum 60-Ah- und
> 120-Ah-Akku, zum i3s und zum REx sind als [Issue](../../issues) sehr willkommen.

## Was du brauchst

| Teil | Wofür | Nötig? |
|---|---|---|
| **MeatPi WiCAN-OBD** (ESP32-C3) | Haupt-Adapter an der OBD-Buchse. **Nicht** die Pro- und nicht die USB-Version | ja |
| **MeatPi WiCAN-USB** (ESP32-C3) | [Fernfunktionen](docs/fernfunktionen.md), eingebaut unter der Rücksitzbank | nein |
| **Waveshare ESP32-S3-Touch-AMOLED-1.8** oder **-Touch-LCD-4** | [Display im Auto](docs/display.md) | nein |

Auto: BMW i3 / i3s (I01) mit 60, 94 oder 120 Ah. Die Akkugröße erkennt die Firmware selbst.

Warum nicht der WiCAN Pro? Für den Pro hat die Original-Firmware von MeatPi schon ein i3-Profil, für die günstigere C3-Version nicht. Genau dafür ist
dieses Projekt da.

## Installation

Die Dateien hängen am neuesten [Release](../../releases/latest):

| Datei | Wofür |
|---|---|
| `bmw_i3_wican_ota.bin` | Haupt-Adapter, Update über eine Weboberfläche (die von MeatPi oder diese) |
| `bmw_i3_wican_full.bin` | Haupt-Adapter, Komplett-Image für USB |
| `bmw_i3_kcan_ota.bin`, `bmw_i3_kcan_full.bin` | K-CAN-Modul für die Fernfunktionen |
| `bmw_i3_dashboard_full.bin`, `bmw_i3_dashboard_ota.bin` | Display 1,8": USB, spätere Updates über die Weboberfläche des WiCAN |
| `bmw_i3_dashboard4_full.bin`, `bmw_i3_dashboard4_ota.bin` | Display 4": USB, spätere Updates über die Weboberfläche des WiCAN |

Faustregel: **`_full.bin` per USB, `_ota.bin` über eine Weboberfläche.** Eine `_ota.bin` per USB lässt das Gerät neu starten, bis die `_full.bin`
nachgeflasht ist.

> [!WARNING]
> Eine `_full.bin` löscht alle Einstellungen des Geräts: beim Haupt-Adapter WLAN, MQTT, Passwörter und die Kopplung mit dem K-CAN-Modul, beim
> K-CAN-Modul die Kopplung (danach neu koppeln), beim Display Helligkeit und PIN. Ein Update über die Weboberfläche behält alles.

### Variante A: über die Weboberfläche (empfohlen)

1. Mit dem WiCAN verbinden und seine Weboberfläche öffnen.
2. Das Firmware-Update aufrufen und `bmw_i3_wican_ota.bin` hochladen.
3. Der WiCAN startet neu und öffnet den Hotspot **`BMW-i3`**. Weiter mit der [Einrichtung](#einrichtung).

**Sicherheitsnetz:** Die neue Firmware gilt erst nach 60 Sekunden Betrieb als gut. Stürzt sie vorher ab, startet der Adapter beim nächsten Mal
wieder mit der vorherigen Firmware.

### Variante B: per USB

Den WiCAN mit einem USB-C-Kabel verbinden und `bmw_i3_wican_full.bin` an Adresse `0x0` schreiben, entweder in Chrome oder Edge mit dem
[Espressif Web-Flasher](https://espressif.github.io/esptool-js/) oder mit esptool:

```
esptool.py --chip esp32c3 write_flash 0x0 bmw_i3_wican_full.bin
```

## Einrichtung

1. Mit dem WLAN **`BMW-i3`** verbinden, Passwort **`i3dashboard`**.
2. Die Einrichtungsseite öffnet sich von selbst (sonst `http://192.168.4.1`).
3. Heim-WLAN wählen, MQTT-Server eintragen, **Speichern & neu starten**.
4. Ab jetzt ist der Adapter unter `http://bmw-i3.local` erreichbar oder unter der IP-Adresse aus dem Router.

**Empfohlen:** Unter *Einstellungen* das **Hotspot-Passwort ändern** und ein **Passwort für die Weboberfläche** setzen. Das Standard-Passwort ist
öffentlich bekannt. Wer das Display nutzt, trägt das neue Hotspot-Passwort auch dort ein.

| Einstellung | Standard | Bedeutung |
|---|---|---|
| Batteriewerte alle | 10 s | Mit verbundenem Display werden Spannung und Strom 4× pro Sekunde gelesen |
| Seltene Werte alle | 300 s | SOH, Kapazität, Reichweite, Außentemperatur |
| Auto wach ab | 13,2 V | Darunter wird nichts ans Auto gesendet |
| Schlafen nach | 3 min | unter der Schwelle, frühestens 5 min nach dem Start |
| Topic-Präfix | `bmw_i3` | |

**Home Assistant:** MQTT-Integration einrichten, dann erscheint das Gerät **BMW i3** mit allen Sensoren. **ioBroker:** Die Objekte entstehen
automatisch (`mqtt.0.bmw_i3.Akku.SOC` usw.). Beispiel-Karte, Automation und Details: [Smart-Home-Anleitung](docs/smarthome.md).

## Bilder

<p align="center"><a href="docs/weboberflaeche.md#das-auto"><img src="docs/web_car.gif" alt="Auto-Karte in Bewegung: Türen und Klappen gehen auf, das Schloss schließt, das Auto lädt" width="760"></a></p>

| Fahren und Parken | Mehr Werte | Einstellungen | Handy |
|---|---|---|---|
| <a href="docs/web_status.png"><img src="docs/web_top.png" width="230" alt="Statusseite"></a> | <img src="docs/web_more.png" width="230" alt="Mehr Werte"> | <img src="docs/web_config.png" width="230" alt="Einstellungen"> | <img src="docs/web_mobile.png" width="120" alt="Am Handy"> |

**Display 4":** Fahren, Laden, Fahrt, Akku, Reifen

<p><img src="docs/display4_drive.png" width="155" alt="Fahren"> <img src="docs/display4_charging.png" width="155" alt="Laden"> <img src="docs/display4_trip.png" width="155" alt="Fahrt"> <img src="docs/display4_battery.png" width="155" alt="Akku"> <img src="docs/display4_tires.png" width="155" alt="Reifen"></p>

**Display 1,8":** Standheizung, Fahrt, Laden, Details

<p><img src="docs/display_parked.png" width="155" alt="Standheizung"> <img src="docs/display_drive.png" width="155" alt="Fahrt"> <img src="docs/display_charging.png" width="155" alt="Laden"> <img src="docs/display_details.png" width="155" alt="Details"></p>

*Alle Bilder zeigen Beispieldaten und wurden am PC erzeugt.*

## Fernfunktionen (optional)

<p align="center"><img src="docs/web_remote.png" alt="Karte Fernfunktionen: Zustand von Schloss und Türen, Knöpfe für Klimatisieren, Verriegeln, Entriegeln und Lichthupe" width="720"></p>

Der Haupt-Adapter an der OBD-Buchse liest nur. Für Befehle braucht es einen zweiten ESP32 (MeatPi **WiCAN-USB**) am CAN-Bus des Innenraums, angeschlossen am
Telematik-Stecker unter der Rücksitzbank. Er redet nur mit dem Haupt-Adapter, über eine signierte Funkverbindung. Bedient wird er über dieselbe
Weboberfläche, MQTT und Home Assistant, auch bei geparktem Auto.

**[Anschluss, Einrichtung, Topics und Sicherheit](docs/fernfunktionen.md)**

## Weckt das Auto oder entlädt es die Batterie?

**Nein, das Abfragen weckt das Auto nie.** Der Adapter sendet nur, wenn das Bordnetz über 13,2 V liegt. Das ist der Fall, wenn das Auto seine
12-V-Batterie selbst lädt: beim Fahren, Laden oder Klimatisieren. Darunter wartet der Adapter 3 Minuten und schläft dann ein, CAN und WLAN sind aus.

Mit gekoppeltem **K-CAN-Modul** ist das anders: Der Haupt-Adapter bleibt dann sparsam im Heim-WLAN, damit Befehle beim geparkten Auto ankommen. Unter
12,2 V schläft er ganz. Ein Befehl weckt das Auto natürlich auf.

Der Ruhestrom ist noch nicht gemessen. Behalte die 12-V-Spannung (`Bordnetz_12V`) die ersten Tage im Blick.

**Beim Laden** antwortet der i3 nur etwa alle 30 Minuten für 2 bis 3 Minuten. Dazwischen rechnet der Adapter den Ladezustand aus der Ladeleistung hoch und
kennzeichnet ihn als hochgerechnet. Aktuelle Werte zwischendurch gibt es mit **Live** oder *Jetzt abfragen* auf der Statusseite.

**Live** auf der Statusseite liest die Werte bis zu 10 Minuten lang jede halbe Sekunde und hält das Auto dabei wach. Schläft das Auto,
weckt Live es auf (ab 1.12.17). Ein waches i3 nimmt etwa 0,2 kW aus dem Akku.

## Zurück zur Original-Firmware

Die Datei für **OBD** (nicht Pro, nicht USB) von den [MeatPi-Releases](https://github.com/meatpiHQ/wican-fw/releases) laden und unter **Update**
hochladen. Die Partitionen sind gleich, deshalb geht es in beide Richtungen.

## Dokumentation

| | Deutsch | English |
|---|---|---|
| Weboberfläche | [weboberflaeche.md](docs/weboberflaeche.md) | [web-interface.md](docs/en/web-interface.md) |
| Alle Messwerte und MQTT-Topics | [messwerte.md](docs/messwerte.md) | [values.md](docs/en/values.md) |
| Home Assistant und ioBroker | [smarthome.md](docs/smarthome.md) | [smart-home.md](docs/en/smart-home.md) |
| Fernfunktionen (K-CAN-Modul) | [fernfunktionen.md](docs/fernfunktionen.md) | [remote-functions.md](docs/en/remote-functions.md) |
| Display im Auto | [display.md](docs/display.md) | [display.md](docs/en/display.md) |
| Selbst bauen und Technik | [bauen.md](docs/bauen.md) | [building.md](docs/en/building.md) |
| Diagnose-Kennungen des i3 | [protocol.md](docs/protocol.md) | [protocol.md](docs/en/protocol.md) |

## Mitmachen

- **Andere Autos** (60 Ah, 120 Ah, i3s, REx): Stimmen alle Werte? Die Seite *Diagnose* zeigt die Rohantworten.
- **Dreiphasig laden:** Stimmen Spannung und Strom an Phase 2 und 3 an einer 11-kW-Wallbox?
- **Fernfunktionen:** Wir suchen noch die Befehle für die Hupe und zum Ausschalten der Klimatisierung.
- **Eigener Adapter:** Jeder ESP32 mit eingebautem CAN und einem Transceiver sollte gehen, siehe [bauen.md](docs/bauen.md#eigener-adapter).

Fehler und Ideen gerne als [Issue](../../issues).

## Danke

- [MeatPi WiCAN](https://github.com/meatpiHQ/wican-fw): offene Hardware und Firmware. Die Pinbelegung stammt aus deren Quellcode, Code wurde nicht übernommen.
- Die App **electrified** als Referenz für die Werte
- [OBDb](https://github.com/OBDb/BMW-i3) (CC-BY-SA-4.0) für einen Teil der Kennungen (siehe [protocol.md](docs/protocol.md))
- **AgentiMi** aus der BMW-i3-Community für die Grundlagen der [Fernfunktionen](docs/fernfunktionen.md#danke)
- Schrift [Barlow](https://github.com/jpt/barlow) (SIL Open Font License) auf dem 4-Zoll-Display
- [LVGL](https://lvgl.io), [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org)

BMW und i3 sind Marken der BMW AG. Dieses Projekt steht in keiner Verbindung zu BMW oder MeatPi Electronics. Lizenz: [MIT](LICENSE).
