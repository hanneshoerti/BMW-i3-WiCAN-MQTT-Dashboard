# BMW i3 · WiCAN · MQTT & Dashboard

[English](README.md) · **Deutsch**

[![Release](https://img.shields.io/github/v/release/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard)](../../releases/latest)
[![Build](../../actions/workflows/build.yml/badge.svg)](../../actions/workflows/build.yml)
[![Lizenz: MIT](https://img.shields.io/badge/Lizenz-MIT-blue)](LICENSE)
[![Mit PayPal spenden](https://img.shields.io/badge/PayPal-Bier_ausgeben-0070BA?logo=paypal&logoColor=white)](https://paypal.me/hanneshoerti)

**Open-Source-Firmware, die den BMW i3 ins Smart Home bringt.** Sie läuft auf einem kleinen ESP32-Adapter an der OBD-Buchse, liest Akku, Laden,
Reifen und Verbrauch direkt aus dem Auto und schickt alles per MQTT an **Home Assistant** oder **ioBroker**. Ohne BMW-Server,
ohne App, ohne Abo.

Mit einem zweiten ESP32 (optional) kannst du das Auto auch **verriegeln, entriegeln, klimatisieren und die Lichthupe auslösen**.

**[Live-Demo ausprobieren](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/)** mit Beispieldaten, ohne Adapter und ohne Auto. Auch das
**[4-Zoll-Display](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/display4.html)** läuft dort im Browser.

🍺 **In diesem Projekt stecken unzählige Stunden meiner Freizeit.** Wenn es dir weiterhilft, freue ich mich sehr über [ein Bier per PayPal](https://paypal.me/hanneshoerti).

<p align="center"><a href="docs/web_status_charging.png"><img src="docs/web_top_charging.png" alt="Weboberfläche beim Laden: Ladezustand, Reichweite, Leistung und Fernfunktionen" width="820"></a></p>

## Inhalt

1. [Was du bekommst](#was-du-bekommst)
2. [So spielt alles zusammen](#so-spielt-alles-zusammen)
3. [Weboberfläche](#weboberfläche)
4. [Fernfunktionen](#fernfunktionen)
5. [Display im Auto](#display-im-auto)
6. [Alle Messwerte](#alle-messwerte)
7. [Home Assistant](#home-assistant)
8. [ioBroker und MQTT](#iobroker-und-mqtt)
9. [Was du brauchst](#was-du-brauchst)
10. [Installation](#installation)
11. [Einrichtung](#einrichtung)
12. [Aktualisieren](#aktualisieren)
13. [Weckt das Auto oder entlädt es die Batterie?](#weckt-das-auto-oder-entlädt-es-die-batterie)
14. [Sicherheit](#sicherheit)
15. [Häufige Fragen](#häufige-fragen)
16. [Wie funktioniert das?](#wie-funktioniert-das)
17. [Zurück zur Original-Firmware](#zurück-zur-original-firmware)
18. [Dokumentation](#dokumentation), [Mitmachen](#mitmachen), [Ein Bier ausgeben](#ein-bier-ausgeben) und [Danke](#danke)

## Was du bekommst

- **Live-Werte:** Ladezustand, Reichweite je Fahrmodus, Leistung, Temperaturen, Verbrauch, Reifendruck, Kilometerstand
- **Akku-Gesundheit:** SOH, Kapazität, Zellspannungen, Alterung, mit täglichem Verlauf, der zeigt, wie der Akku über die Jahre altert
- **Laden:** AC ein- und dreiphasig und DC, Spannung, Strom, Leistung, Restzeit, Ladeende
- **Home Assistant:** alle Sensoren erscheinen von selbst (MQTT-Discovery). ioBroker und jeder andere MQTT-Client gehen auch
- **[Weboberfläche](#weboberfläche)** für Handy und PC, auf Deutsch und Englisch. Das Auto im Bild zeigt Ladestand, Reifendruck, Temperaturen, offene Türen und das Schloss
- **[Fernfunktionen](#fernfunktionen) (optional):** Verriegeln, Entriegeln, Klimatisieren, Lichthupe, dazu der Zustand von Schloss, Türen und Klappen
- **[Display im Auto](#display-im-auto) (optional):** AMOLED 1,8" oder Touch 4"
- **Schont die 12-V-Batterie:** Der Adapter fragt nur ab, wenn das Auto wach ist, und schläft mit ihm ein
- **Updates ohne Kabel:** Adapter, Display und K-CAN-Modul werden alle über dieselbe Weboberfläche aktualisiert

> [!WARNING]
> **Nutzung auf eigene Gefahr.** Dies ist ein privates Hobbyprojekt, nicht von BMW oder MeatPi. Das Flashen fremder Firmware kann den Adapter
> unbrauchbar machen, Eingriffe am Datenbus des Autos können Fehlermeldungen auslösen oder die 12-V-Batterie entladen. Es gibt **keine
> Gewährleistung und keine Haftung** für Schäden (siehe [Lizenz](LICENSE)). Der OBD-Adapter sendet nur **lesende** Diagnose-Anfragen. Nur das
> optionale [K-CAN-Modul](docs/fernfunktionen.md) löst etwas am Auto aus.

> [!NOTE]
> **Status: Beta.** Entwickelt und getestet an einem Auto, einem i3 94 Ah von 2017 (BEV, EU). Rückmeldungen zu anderen Baujahren, zum 60-Ah- und
> 120-Ah-Akku, zum i3s und zum REx sind als [Issue](../../issues) sehr willkommen.

## So spielt alles zusammen

<p align="center"><img src="docs/overview.svg" alt="Aufbau: Haupt-Adapter, optionales K-CAN-Modul, Smart Home, Browser und Display" width="860"></p>

Der **Haupt-Adapter** steckt an der OBD-Buchse und ist die einzige Verbindung ins Netzwerk. Er liest das Auto aus, zeigt die Weboberfläche und
schickt die Werte per MQTT weiter. Das **K-CAN-Modul** und das **Display** sind Zusätze und reden nur mit ihm.

| Funktion | Haupt-Adapter allein | mit K-CAN-Modul | mit Display |
|---|:---:|:---:|:---:|
| Alle Messwerte, Verläufe, Weboberfläche | ✓ | ✓ | ✓ |
| Home Assistant, ioBroker, MQTT | ✓ | ✓ | ✓ |
| Türen, Klappen und Schloss sehen | | ✓ | |
| Verriegeln, Entriegeln, Klimatisieren, Lichthupe | | ✓ | |
| Bei geparktem Auto über das Heim-WLAN erreichbar | | ✓ | |
| Uhrzeit direkt vom Auto | | ✓ | |
| Werte live im Auto, ohne Handy | | | ✓ |
| Tag und Nacht automatisch nach dem Fahrlicht | | ✓ | ✓ (beides zusammen) |

## Weboberfläche

Die Weboberfläche läuft auf dem Adapter selbst, ohne App und ohne Internet. Du erreichst sie im Heim-WLAN unter `http://bmw-i3.local` und am Hotspot des
Adapters unter `http://192.168.4.1`. **[In der Live-Demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/)** kannst du alles ausprobieren.

### Das Auto

<p align="center"><a href="docs/weboberflaeche.md#das-auto"><img src="docs/web_car.gif" alt="Auto-Karte in Bewegung: Türen und Klappen gehen auf, das Schloss schließt, das Auto lädt" width="820"></a></p>

- **Reifen:** Druck, Solldruck und Temperatur an jedem Rad. Orange heißt mindestens 0,2 bar zu wenig, Rot mindestens 0,4 bar. Dazu, wie lange die
  Batterien der Reifensensoren noch halten.
- **Akku:** Die acht Zellen im Boden füllen sich mit dem Ladezustand. Ihre Farbe zeigt die Temperatur.
- **Temperaturen:** Motor, Akku, Innenraum und außen. Je ein Thermometer davor, auch bei den Reifen: Blau unter 10 °C, Grün bis 40 °C, Orange bis 80 °C, darüber Rot.
- **Türen, Fronthaube, Heckklappe und Schloss** bewegen sich im Bild mit (mit [K-CAN-Modul](#fernfunktionen)). Offene Teile sind gelb. Beim Verriegeln
  blinkt das Auto einmal, beim Entriegeln zweimal.
- **Beim Laden** leuchtet das Auto grün, das Kabel steckt, und die Zelle, die gerade geladen wird, pulsiert.

| Zu wenig Reifendruck | Fahrertür und Heckklappe offen |
|---|---|
| <img src="docs/web_car_tire.png" width="410" alt="Vorne rechts rot, hinten links orange"> | <img src="docs/web_car_door.png" width="410" alt="Fahrertür und Heckklappe offen"> |
| **Alles offen, Motor heiß** | **Beim Laden** |
| <img src="docs/web_car_open.png" width="410" alt="Alle Türen und Klappen offen, Motor rot"> | <img src="docs/web_car_charging.png" width="410" alt="Auto beim Laden, grün leuchtend"> |

### Statusseite

<p align="center"><img src="docs/web_status.png" alt="Ganze Statusseite" width="760"></p>

- **Verbindungen** ganz oben: Auto, CAN, WLAN, MQTT, Display und K-CAN-Modul auf einen Blick.
- **Ladezustand und Reichweite:** für Comfort, ECO PRO und ECO PRO+, dazu der Wert, den der Tacho zeigt.
- **Leistung:** nach rechts Verbrauch bis 125 kW, nach links Rekuperation und Laden bis 50 kW.
- **Akku:** Gesundheit (SOH), Kapazität im Vergleich zum Neuzustand, Temperaturbereich, Zellspannungen und ihre Streuung, Alterungsfaktor.
- **Verbrauch:** Nebenverbraucher wie die Heizung, der Durchschnitt dieser Fahrt und seit dem Reset.
- **Verlauf:** Ladezustand und Leistung der letzten 2 Stunden. Mit Maus oder Finger liest du jeden Punkt ab.
- **Akku-Verlauf:** Gesundheit und Kapazität mit einem Punkt pro Tag, bis zu 400 Punkte. Er bleibt auch nach einem Neustart erhalten.
- **Live:** Ein Tipp liest bis zu 10 Minuten lang jede halbe Sekunde, praktisch beim Fahren. *Jetzt abfragen* liest alles einmal neu.

Die letzten bekannten Werte bleiben auch dann stehen, wenn das Auto schläft oder der Adapter neu startet.

### Laden

<p align="center"><img src="docs/web_top_charging.png" alt="Statusseite beim Laden: Ladezustand, Ladeleistung, Ladeende" width="820"></p>

- **Oben:** Ladezustand, Leistung im Akku und wann der Akku voll ist.
- **Karte AC-Laden:** Leistung, Spannung und Strom je Phase, erlaubter Strom der Wallbox und Netzfrequenz.
- **Karte DC-Laden:** Leistung, Spannung und Strom am Akku und das Ladeende.
- **Zwischen zwei Antworten:** Der i3 schläft beim Laden zwischendurch ein. Der Adapter rechnet den Ladezustand dann hoch und markiert ihn mit „≈“.

### Mehr Werte, Einstellungen, Diagnose und Handy

| Mehr Werte | Einstellungen |
|---|---|
| <img src="docs/web_more.png" width="410" alt="Mehr Werte"> | <img src="docs/web_config.png" width="410" alt="Einstellungen"> |
| Alle Werte nach Gruppen. Was am Auto noch nicht bestätigt ist, trägt „ungeprüft“. | WLAN, Hotspot, MQTT, Abfragezeiten, Energie, K-CAN-Modul und Sprache. |
| **Diagnose** | **Am Handy** |
| <img src="docs/web_diagnose.png" width="410" alt="Diagnose"> | <img src="docs/web_mobile.png" width="200" alt="Statusseite am Handy"> <img src="docs/web_car_mobile.png" width="185" alt="Auto-Karte am Handy"> |
| Rohantworten aller Anfragen und das Protokoll, falls etwas nicht klappt. | Alles auf einer Seite zum Scrollen, ohne App. |

Alle Einzelheiten: **[Weboberfläche](docs/weboberflaeche.md)**

## Fernfunktionen

<p align="center"><img src="docs/web_remote.png" alt="Karte Fernfunktionen: Zustand von Schloss und Türen, Knöpfe für Klimatisieren, Verriegeln, Entriegeln und Lichthupe" width="760"></p>

Der Haupt-Adapter an der OBD-Buchse liest nur. Für Befehle braucht es einen zweiten ESP32 (MeatPi **WiCAN-USB**) am CAN-Bus des Innenraums, angeschlossen
am Telematik-Stecker unter der Rücksitzbank. Das Original-Steuergerät bleibt dabei eingesteckt.

| Befehl | Was passiert | Stand |
|---|---|---|
| **Klimatisieren** | startet die Standklimatisierung | am i3 94 Ah (2017) getestet |
| **Verriegeln** | sperrt das Auto zu | getestet |
| **Entriegeln** | entriegelt die Fahrertür. In der Weboberfläche zweimal antippen | getestet |
| **Lichthupe** | blinkt kurz auf | auch geparkt, bestätigt nach dem Entriegeln |

Dazu meldet das Modul, was am Auto los ist: Schloss, alle vier Türen, Fronthaube, Heckklappe, Standklimatisierung und Fahrlicht.

- **Bedienung:** über die Weboberfläche, MQTT, Home Assistant oder ioBroker, auch bei geparktem Auto.
- **Rückmeldung:** *erledigt* heißt, dass die Wirkung am Bus zu sehen war. Du weißt also, ob das Auto wirklich zu ist.
- **Tempo:** Ein Befehl braucht einige Sekunden, auch wenn das Auto schon lange steht (Reaktionszeit einstellbar: 2, 5 oder 10 Sekunden).
- **Funk:** Jede Nachricht ist unterschrieben und gilt nur einmal. Mitschneiden und später noch einmal senden wirkt nicht.

<p align="center"><img src="docs/wiring.svg" alt="Anschlussplan: Telematik-Stecker, Spannungswandler und WiCAN-USB" width="820"></p>

**[Anschluss, Einrichtung, Topics und Sicherheit](docs/fernfunktionen.md)**

## Display im Auto

Ein kleines Display zeigt die Werte live beim Fahren. Es holt sie über den Hotspot des Adapters und braucht sonst kein WLAN.

### 4 Zoll (Waveshare ESP32-S3-Touch-LCD-4)

**[Display im Browser ausprobieren](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/display4.html)**: Das ist die echte Oberfläche der Firmware mit Beispieldaten. Du kannst wischen,
Tag und Nacht umschalten, die Einstellungen öffnen und Fahrt, Laden, offene Tür oder zu wenig Reifendruck durchspielen.

<p align="center"><a href="https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/display4.html"><img src="docs/demo_display4.png" alt="Live-Demo des 4-Zoll-Displays im Browser" width="820"></a></p>

| Fahren | Laden | Fahrt |
|---|---|---|
| <img src="docs/display4_drive.png" width="270" alt="Fahren"> | <img src="docs/display4_charging.png" width="270" alt="Laden"> | <img src="docs/display4_trip.png" width="270" alt="Fahrt"> |
| Leistung mit Nadel und Linien bis zu den Höchstwerten der Fahrt, Temperaturen, Ladezustand, Reichweite | Ladezustand, Ladeleistung und die Uhrzeit, zu der der Akku voll ist | Leistung der letzten 3 Minuten, Verbrauch und Nebenverbrauch |
| **Akku** | **Reifen** | **Einstellungen** |
| <img src="docs/display4_battery.png" width="270" alt="Akku"> | <img src="docs/display4_tires.png" width="270" alt="Reifen"> | <img src="docs/display4_settings.png" width="270" alt="Einstellungen"> |
| Gesundheit, Kapazität, Temperaturbereich und Zellspannungen | Druck, Solldruck und Temperatur, mit Warnung bei zu wenig Druck | Helligkeit für Tag und Nacht, Verbindung, PIN und Drehung |
| **Rekuperation** | **Tür offen** | **Zu wenig Druck** |
| <img src="docs/display4_regen.png" width="270" alt="Rekuperation"> | <img src="docs/display4_door.png" width="270" alt="Tür offen"> | <img src="docs/display4_tires_red.png" width="270" alt="Zu wenig Druck"> |
| Nadel und Skala werden grün, wenn Energie in den Akku geht | Zeigt mit dem K-CAN-Modul, welche Tür oder Klappe offen ist | Der betroffene Reifen wird gelb oder rot und unten genannt |

- **Wischen** wechselt die Seite, die große Uhr bleibt immer oben rechts.
- **Tag und Nacht** schaltet mit dem K-CAN-Modul automatisch um, sobald das Fahrlicht angeht.
- **Beim Laden** wird das Display nach 10 Minuten fast dunkel. Antippen macht es wieder hell.

### 1,8 Zoll (Waveshare ESP32-S3-Touch-AMOLED-1.8)

| Standheizung | Fahrt | Laden | Details |
|---|---|---|---|
| <img src="docs/display_parked.png" width="195" alt="Standheizung"> | <img src="docs/display_drive.png" width="195" alt="Fahrt"> | <img src="docs/display_charging.png" width="195" alt="Laden"> | <img src="docs/display_details.png" width="195" alt="Details"> |

Leistung, Ladezustand, Reichweite und Temperaturen auf einer Seite, dazu eine Detailseite mit Akku-Gesundheit, Kapazität und Zellen.

**[Welche Version passt, Flashen, Stromversorgung und Bedienung](docs/display.md)**

*Alle Bilder zeigen Beispieldaten und wurden am PC erzeugt.*

## Alle Messwerte

Jeder Wert liegt auf einem eigenen MQTT-Topic unter dem Präfix `bmw_i3` (einstellbar).

| Bereich | Werte | Topics (Auswahl) |
|---|---|---|
| **Akku** | Ladezustand wie im Tacho und brutto, Spannung, Strom, Leistung, Temperatur (min, max, Mittel) | `Akku/SOC`, `Akku/Spannung`, `Akku/Leistung`, `Akku/Temperatur` |
| **Akku-Gesundheit** | SOH, Kapazität, Alterungsfaktor, Innenwiderstand, Zellspannung, Zell-SOC und Ruhespannung (jeweils min, max, Mittel) | `Akku/SOH`, `Akku/Kapazitaet`, `Akku/Zellspannung_Min` |
| **Reichweite** | maximal, wie im Tacho, Comfort, ECO PRO, ECO PRO+ | `Reichweite`, `Fahren/Reichweite_Tacho` |
| **Fahren** | Verbrauch und Durchschnittstempo dieser Fahrt und seit dem Reset, Nebenverbraucher, Motortemperaturen, Kilometerstand | `Fahren/Verbrauch_Fahrt`, `Fahren/Nebenverbraucher`, `Kilometerstand` |
| **Laden** | lädt oder nicht, Spannung und Strom je Phase, Leistung, Restzeit, Ladeende, Wallbox und Kabel, Netzfrequenz | `Laedt`, `Laden/Art`, `Laden/Leistung`, `Laden/Ende` |
| **Reifen** | Druck, Solldruck, Temperatur und Restlaufzeit der Sensorbatterie, für jedes Rad | `Reifen/Druck_VL`, `Reifen/Temperatur_VL` |
| **Klima** | Außen- und Innentemperatur, Klimakompressor | `Aussentemperatur`, `Innentemperatur` |
| **Türen und Schloss** ¹ | vier Türen, Fronthaube, Heckklappe, Verriegelung, Standklimatisierung, Fahrlicht | `Verriegelt`, `Tueren/Vorne_Links_offen` |
| **Adapter** | 12-V-Bordnetz, Auto wach, WLAN-Signal, Laufzeit, Status | `Bordnetz_12V`, `Auto_wach`, `System/Adapter_Status` |

¹ nur mit K-CAN-Modul

Die vollständige Liste mit allen Topics und Einheiten: **[Messwerte und MQTT-Topics](docs/messwerte.md)**. Woher jeder Wert kommt und wie er umgerechnet
wird, steht in **[protocol.md](docs/protocol.md)**.

## Home Assistant

1. In Home Assistant die MQTT-Integration mit einem Broker einrichten, zum Beispiel dem Add-on „Mosquitto broker“.
2. In der Weboberfläche des Adapters unter *Einstellungen → MQTT* den Broker eintragen und speichern.
3. Unter *Einstellungen → Geräte & Dienste → MQTT* erscheint das Gerät **BMW i3** mit allen Sensoren, mit K-CAN-Modul auch mit Schloss und Knöpfen.

Schläft das Auto, bleibt der letzte Ladezustand stehen, statt „nicht verfügbar“ zu zeigen.

**Beispiel: Nachricht bei 80 %**

```yaml
alias: i3 bei 80 %
triggers:
  - trigger: numeric_state
    entity_id: sensor.bmw_i3_ladezustand
    above: 80
conditions:
  - condition: state
    entity_id: binary_sensor.bmw_i3_ladt
    state: "on"
actions:
  - action: notify.notify
    data:
      message: "BMW i3 hat 80 % erreicht"
```

**Beispiel: an kalten Werktagen vorheizen** (mit K-CAN-Modul)

```yaml
alias: i3 vorheizen
triggers:
  - trigger: time
    at: "06:45:00"
conditions:
  - condition: time
    weekday: [mon, tue, wed, thu, fri]
  - condition: numeric_state
    entity_id: sensor.bmw_i3_aussentemperatur
    below: 5
actions:
  - action: button.press
    target:
      entity_id: button.bmw_i3_klimatisieren
```

Eine fertige Karte fürs Dashboard und mehr: **[Smart-Home-Anleitung](docs/smarthome.md)**

## ioBroker und MQTT

Im ioBroker genügt der Adapter **MQTT Broker/Client** (`mqtt.0`). Die Objekte entstehen von selbst, sauber nach Ordnern sortiert:

```
mqtt.0.bmw_i3
├── Akku          SOC, SOH, Spannung, Strom, Leistung, Temperatur, Zellen …
├── Ansteuern     Verriegeln, Entriegeln, Klimatisieren, Lichthupe
├── Fahren        Reichweiten, Verbrauch, Motortemperatur …
├── Klima         Standklimatisierung, Kompressor
├── Laden         Phasen, Leistung, Restzeit, Ladeende …
├── Reifen        Druck, Soll, Temperatur, Sensorbatterie je Rad
├── System        Adapter_Status, WLAN_Signal, Laufzeit …
├── Tueren        Türen, Fronthaube, Heckklappe
└── Reichweite, Kilometerstand, Aussentemperatur, Innentemperatur, Bordnetz_12V,
    Auto_wach, Fahrbereit, Laedt, Fahrlicht, Verriegelt
```

- **Geschaltet wird nur in `Ansteuern`:** Auf `true` setzen löst aus, danach springt der Wert von selbst auf `false`.
- **Ja/Nein-Werte** sind immer `true` oder `false`, ioBroker legt sie als Bool an.
- **Alle Werte sind *retained*.** Änderungen kommen höchstens alle 2 Sekunden, alle 10 Minuten kommt alles einmal komplett.

Jeder andere MQTT-Client funktioniert genauso, zum Beispiel Node-RED oder openHAB: einfach `bmw_i3/#` abonnieren.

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

## Aktualisieren

Alles läuft über die Weboberfläche des Haupt-Adapters unter **Update**. Einstellungen, Kopplung und Verläufe bleiben erhalten.

| Gerät | Datei | Was dabei passiert |
|---|---|---|
| Haupt-Adapter | `bmw_i3_wican_ota.bin` | Er startet neu. Stürzt die neue Firmware in den ersten 60 Sekunden ab, läuft danach wieder die alte |
| K-CAN-Modul | `bmw_i3_kcan_ota.bin` | Kommt per Funk ans Modul, dauert ein bis zwei Minuten. Ausbauen ist nicht nötig |
| Display 4" | `bmw_i3_dashboard4_ota.bin` | Das Display muss an und verbunden sein und zeigt den Fortschritt |
| Display 1,8" | `bmw_i3_dashboard_ota.bin` | wie beim 4"-Display |

Alle Geräte tragen dieselbe Versionsnummer. Welche Geräte sich bei einer Version wirklich geändert haben, steht im jeweiligen
[Release](../../releases).

## Weckt das Auto oder entlädt es die Batterie?

**Nein, das Abfragen weckt das Auto nie.** Der Adapter sendet nur, wenn das Bordnetz über 13,2 V liegt. Das ist der Fall, wenn das Auto seine
12-V-Batterie selbst lädt: beim Fahren, Laden oder Klimatisieren. Darunter wartet der Adapter 3 Minuten und schläft dann ein, CAN und WLAN sind aus.

Mit gekoppeltem **K-CAN-Modul** ist das anders: Der Haupt-Adapter bleibt dann sparsam im Heim-WLAN, damit Befehle beim geparkten Auto ankommen. Unter
12,2 V schläft er ganz. Ein Befehl weckt das Auto natürlich auf.

**Ruhestrom:** Haupt-Adapter in Bereitschaft und K-CAN-Modul ziehen zusammen rund 15 mA (gemessen am Labornetzteil bei 12,5 V, ab 1.13.6). Über lange
Standzeiten im Auto ist das noch nicht erprobt. Behalte die 12-V-Spannung (`Bordnetz_12V`) die ersten Tage im Blick.

**Beim Laden** antwortet der i3 nur etwa alle 30 Minuten für 2 bis 3 Minuten. Dazwischen rechnet der Adapter den Ladezustand aus der Ladeleistung hoch und
kennzeichnet ihn als hochgerechnet. Aktuelle Werte zwischendurch gibt es mit **Live** oder *Jetzt abfragen* auf der Statusseite.

**Live** auf der Statusseite liest die Werte bis zu 10 Minuten lang jede halbe Sekunde und hält das Auto dabei wach. Schläft das Auto,
weckt Live es auf (ab 1.12.17). Ein waches i3 nimmt etwa 0,2 kW aus dem Akku.

## Sicherheit

- **Nur lesen:** Der Haupt-Adapter sendet ausschließlich lesende Diagnose-Anfragen. Er kann am Auto nichts verstellen.
- **Nur in P:** Das K-CAN-Modul sendet nichts, wenn die Fahrstufe nicht P ist. Sonst hört es nur mit und kann den Bus nicht stören.
- **Signierter Funk:** Nachrichten zwischen Adapter und Modul sind mit HMAC-SHA256 unterschrieben, den Schlüssel handeln beide beim Koppeln aus.
- **Keine alten Befehle:** Ein gespeicherter MQTT-Befehl wird nach einem Neustart nie nachgeholt.
- **Standard-Passwort:** Solange der Hotspot noch `i3dashboard` verwendet, zeigt die Weboberfläche dort nur Werte an. Fernbefehle und Einstellungen gehen dann
  nur aus dem Heim-WLAN.
- **Deine Aufgabe:** Wer Zugriff auf deinen MQTT-Server oder dein Heimnetz hat, kann mit K-CAN-Modul das Auto entriegeln. Schütze den MQTT-Server mit Benutzer
  und Passwort und setze ein Passwort für die Weboberfläche.
- **Keine Cloud:** Die Daten bleiben bei dir. Es gibt keinen Server von diesem Projekt.

## Häufige Fragen

**Die Reifen sind grau oder die Werte alt. Ist etwas kaputt?**
Nein. Die Reifensensoren senden nur beim Fahren. Danach bleibt der letzte Wert stehen.

**Der Motor zeigt „--“.**
Die Motortemperatur gibt es nur bei wachem Auto, und sie wird nicht dauerhaft gespeichert. Nach einem Neustart oder Update des Adapters erscheint sie
bei der nächsten Fahrt wieder.

**Warum steht vor dem Ladezustand ein „≈“?**
Der i3 schläft beim Laden zwischendurch ein. So lange rechnet der Adapter den Ladezustand hoch. Sobald das Auto antwortet, ersetzt der echte Wert die
Schätzung.

**Warum zeigt der Adapter mehr Reichweite als der Tacho?**
Groß steht die höchste Reichweite aller Fahrmodi, meist ECO PRO+. Der Wert aus dem Tacho steht darunter und in `Fahren/Reichweite_Tacho`.

**Der Adapter ist nicht erreichbar, wenn das Auto parkt.**
Ohne K-CAN-Modul ist das Absicht: Er schläft mit dem Auto ein. Mit Modul bleibt er im Heim-WLAN, solange die 12-V-Batterie über 12,2 V hat.

**Warum fehlen Türen und Schloss in der Auto-Karte?**
Sie kommen vom K-CAN-Modul. Ist es nicht erreichbar, blendet die Karte sie aus, statt einen alten Stand zu zeigen.

**Geht es mit dem REx, dem i3s oder einem anderen Akku?**
Getestet ist ein i3 94 Ah von 2017 ohne REx. 60 Ah und 120 Ah erkennt die Firmware selbst, Rückmeldungen dazu fehlen aber noch. Tank und Benzinreichweite
des REx liest sie noch nicht aus.

**Kann ich eine andere Sprache einstellen?**
Ja, Deutsch oder Englisch unter *Einstellungen*. Die Namen in Home Assistant und das Display folgen automatisch.

## Wie funktioniert das?

Der i3 beantwortet an der OBD-Buchse BMW-Diagnoseanfragen mit *erweiterter Adressierung*: Das erste Datenbyte jedes CAN-Frames ist die Adresse des
Steuergeräts. Die Original-Firmware des Adapters bildet einen ELM327 nach und kann das nicht. Diese Firmware spricht den CAN-Controller direkt an, baut die
Anfragen selbst und setzt mehrteilige Antworten zusammen.

1. **Auto wach?** Der Adapter misst die 12-V-Spannung. Nur über 13,2 V fragt er ab.
2. **Fragen:** Schnelle Werte wie Spannung, Strom und Ladezustand kommen alle 10 Sekunden, seltene wie Kapazität und Reichweite alle 5 Minuten.
3. **Umrechnen und prüfen:** Unsinnige Antworten, etwa die Platzhalter der Reifensensoren im Stand, werden verworfen.
4. **Verteilen:** per MQTT, in der Weboberfläche und ans Display.

Protokoll, MQTT und Funk werden bei jeder Änderung automatisch getestet, und GitHub baut alle Firmwares neu. Aufbau des Quellcodes, Bauen mit PlatformIO oder
der Arduino-IDE und Hinweise für eigene Adapter: **[Selbst bauen und Technik](docs/bauen.md)**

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
- **Dreiphasig laden:** Stimmt bei 11 kW der Strom auf L3? L1 und L2 sind am Auto geprüft.
- **Fernfunktionen:** Wir suchen noch die Befehle für die Hupe und zum Ausschalten der Klimatisierung.
- **Eigener Adapter:** Jeder ESP32 mit eingebautem CAN und einem Transceiver sollte gehen, siehe [bauen.md](docs/bauen.md#eigener-adapter).

Fehler und Ideen gerne als [Issue](../../issues).

## Ein Bier ausgeben

In dieses Projekt habe ich unzählige Stunden gesteckt: Auto auslesen, Werte entschlüsseln, Weboberfläche und Displays bauen und alles am eigenen i3
testen. Die Firmware ist kostenlos und quelloffen, und das bleibt auch so. Wenn sie dir weiterhilft, würde ich mich sehr über ein Bier freuen. 🍺

<p align="center"><a href="https://paypal.me/hanneshoerti"><img src="https://img.shields.io/badge/PayPal-Ein_Bier_ausgeben-0070BA?style=for-the-badge&logo=paypal&logoColor=white" alt="Ein Bier per PayPal ausgeben"></a></p>

Das ist völlig freiwillig. Genauso hilft eine Rückmeldung, wie es an deinem Auto läuft.

## Danke

- [MeatPi WiCAN](https://github.com/meatpiHQ/wican-fw): offene Hardware und Firmware. Die Pinbelegung stammt aus deren Quellcode, Code wurde nicht übernommen.
- Die App **electrified** als Referenz für die Werte
- [OBDb](https://github.com/OBDb/BMW-i3) (CC-BY-SA-4.0) für einen Teil der Kennungen (siehe [protocol.md](docs/protocol.md))
- **AgentiMi** aus der BMW-i3-Community für die Grundlagen der [Fernfunktionen](docs/fernfunktionen.md#danke)
- Schrift [Barlow](https://github.com/jpt/barlow) (SIL Open Font License) auf dem 4-Zoll-Display
- [LVGL](https://lvgl.io), [Waveshare](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8),
  [PubSubClient](https://github.com/knolleary/pubsubclient), [ArduinoJson](https://arduinojson.org)

BMW und i3 sind Marken der BMW AG. Dieses Projekt steht in keiner Verbindung zu BMW oder MeatPi Electronics. Lizenz: [MIT](LICENSE).
