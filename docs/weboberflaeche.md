# Weboberfläche

[English](en/web-interface.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Der Haupt-Adapter bringt seine eigene Weboberfläche mit. Sie läuft im Browser am Handy und am PC, auf Deutsch oder Englisch, ohne App und ohne
Internet. Im Heim-WLAN heißt sie `http://bmw-i3.local` (oder die IP-Adresse des Adapters), am Hotspot `http://192.168.4.1`.

Zum Ausprobieren ohne Auto: **[Live-Demo](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/)**

| Status | Beim Laden | Am Handy |
|---|---|---|
| <a href="web_status.png"><img src="web_top.png" width="330" alt="Statusseite"></a> | <a href="web_status_charging.png"><img src="web_top_charging.png" width="330" alt="Statusseite beim Laden"></a> | <img src="web_mobile.png" width="170" alt="Am Handy"> |

## Das Auto

<img src="web_car.gif" alt="Auto-Karte in Bewegung: Türen und Klappen gehen auf, das Schloss schließt, das Auto lädt" width="760">

Die Karte **Auto** zeigt Reifen, Temperaturen, Türen, Klappen und Schloss dort, wo sie am Auto sitzen (ab Version 1.15.0).

### Reifen, von oben gesehen

- Druck, Solldruck und Temperatur stehen neben jedem Rad.
- Fehlen mindestens 0,2 bar, werden Rad und Druck orange, ab 0,4 bar rot. Dazu steht „zu wenig Druck“.
- Darunter steht, wie lange die Batterien der Reifensensoren mindestens noch halten.
- Graue Räder heißen: noch kein Messwert. Die Sensoren senden nur beim Fahren.

<img src="web_car_tire.png" alt="Zwei Reifen mit zu wenig Druck: vorne rechts rot, hinten links orange" width="760">

### Temperaturen, von der Seite gesehen

- **Motor** hinten, mit beiden Messpunkten. Für die Farbe zählt der höhere.
- **Akku** im Boden, der Mittelwert aller Messstellen. Wie weit die Zellen gefüllt sind, zeigt den Ladezustand: Jede der acht steht für 12,5 % (ab 1.15.1).
- **Innenraum** hinter den Scheiben und **Außentemperatur** vor dem Auto.

Vor jeder Temperatur, auch bei den Reifen, steht ein Thermometer (ab 1.15.3). Farbe und Füllstand zeigen den Bereich:

| Farbe | Temperatur |
|---|---|
| Blau | unter 10 °C |
| Grün | 10 bis 40 °C |
| Orange | über 40 bis 80 °C |
| Rot | über 80 °C |
| Grau | noch kein Wert |

### Türen, Klappen und Schloss

Diesen Teil gibt es mit dem optionalen [K-CAN-Modul](fernfunktionen.md).

- Jede Tür, die Fronthaube und die Heckklappe gehen im Bild auf, wenn sie am Auto aufgehen. Offene Teile sind gelb, oben steht, was offen ist.
- Von der Seite sind die rechten Türen zu sehen, von oben alle vier.
- Das Schloss geht auf und zu. Beim Verriegeln blinkt das Auto im Bild einmal, beim Entriegeln zweimal.
- Schläft das Auto, kommt die Änderung etwas später: Das Modul meldet sich dann nur alle paar Sekunden.
- Ist das Modul nicht erreichbar, zeigt die Karte weder Türen noch Schloss. Ein alter Stand wäre irreführend.

| Alles offen, Motor heiß | Fahrertür und Heckklappe offen |
|---|---|
| <img src="web_car_open.png" alt="Alle Türen und Klappen offen, Motor rot" width="420"> | <img src="web_car_door.png" alt="Fahrertür und Heckklappe offen" width="420"> |

### Beim Laden

Das Auto leuchtet grün und das Ladekabel steckt. Der Akku füllt sich mit dem Ladezustand, und die Zelle, die gerade geladen wird, pulsiert.

<img src="web_car_charging.png" alt="Auto beim Laden, grün leuchtend mit Ladekabel" width="760">

### Am Handy

Am Handy stehen beide Ansichten untereinander.

<img src="web_car_mobile.png" alt="Auto-Karte am Handy" width="320">

## Was es sonst noch auf der Statusseite gibt

- **Verbindungen:** Auto, CAN, WLAN, MQTT, Display und K-CAN-Modul auf einen Blick
- **Live und Jetzt abfragen:** *Live* liest bis zu 10 Minuten lang jede halbe Sekunde und hält das Auto dabei wach. *Jetzt abfragen* liest alles einmal neu
- **Ladezustand und Reichweite:** mit allen Fahrmodi und dem Wert im Tacho. Beim Laden stehen Leistung und Ladeende dabei
- **Leistung:** Entnahme oder Rekuperation als Balken von 50 bis 125 kW
- **Fernfunktionen:** Klimatisieren, Verriegeln, Entriegeln und Lichthupe (mit [K-CAN-Modul](fernfunktionen.md))
- **AC-Laden:** Leistung, Spannung und Strom je Phase, Ladeende, Strom der Wallbox und Netzfrequenz
- **DC-Laden:** Leistung, Spannung und Strom am Akku, Ladeende (ab 1.15.6)

<img src="web_charge_dc.png" alt="Karte DC-Laden mit 20,92 kW" width="760">

- **Akku:** Gesundheit, Kapazität, Temperatur, Zellspannung, Ladezustand brutto und Alterung
- **Verbrauch:** Nebenverbraucher, Durchschnitt dieser Fahrt und seit dem Reset
- **Verlauf:** Ladezustand und Leistung der letzten 2 Stunden, Gesundheit und Kapazität über mehr als ein Jahr. Mit Maus oder Finger lässt sich jeder Punkt ablesen
- **System:** Firmware aller Geräte, WLAN, Speicher und Laufzeit

## Die anderen Seiten

| Mehr Werte | Einstellungen | Diagnose |
|---|---|---|
| <img src="web_more.png" width="270" alt="Mehr Werte"> | <img src="web_config.png" width="270" alt="Einstellungen"> | <img src="web_diagnose.png" width="270" alt="Diagnose"> |
| Alle Werte nach Gruppen. Was am Auto noch nicht bestätigt ist, trägt „ungeprüft“ | WLAN, Hotspot, MQTT, Abfrage, Energie, K-CAN-Modul und Sprache | Rohantworten aller Anfragen und das Protokoll |

Unter **Update** aktualisierst du den Haupt-Adapter, das Display und das K-CAN-Modul.

*Alle Bilder zeigen Beispieldaten und wurden am PC erzeugt.*
