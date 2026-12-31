# Display im Auto

[English](en/display.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Ein kleines Display zeigt die Werte live im Auto. Es verbindet sich mit dem Hotspot des WiCAN und braucht sonst kein WLAN. Die Sprache übernimmt es vom
WiCAN.

| | 1,8 Zoll | 4 Zoll |
|---|---|---|
| Gerät | Waveshare **ESP32-S3-Touch-AMOLED-1.8**, Original-Revision mit SH8601 (nicht die V2) | Waveshare **ESP32-S3-Touch-LCD-4**, V3 oder V4 |
| Auflösung | 368 × 448 | 480 × 480 |
| Datei (USB) | `bmw_i3_dashboard_full.bin` | `bmw_i3_dashboard4_full.bin` |
| Datei (Update über WLAN) | `bmw_i3_dashboard_ota.bin` | `bmw_i3_dashboard4_ota.bin` |

Mit verbundenem Display fragt der WiCAN Spannung und Strom alle 250 ms ab. Das passiert nur, solange das Auto gebraucht wird
(fahrbereit, lädt, entriegelt oder eine Tür offen; ohne K-CAN-Modul die ersten 5 Minuten nach dem Aufwachen). Beim abgestellten,
verriegelten Auto fragt er langsam ab, sonst schläft das Auto nie ein. Das ist wichtig, wenn das Display an einem geschalteten Plus
hängt, das an bleibt, solange das Auto wach ist (z. B. Klemme 30B). Ab 1.12.16.

Beim Laden bleibt ein Display an Klemme 30B an. Das 4-Zoll-Display regelt deshalb nach 10 Minuten Laden ohne Bedienung auf 5 %
Helligkeit herunter. Antippen oder die BOOT-Taste macht es wieder normal hell, nach 10 Minuten wird es wieder dunkel. Ab 1.12.17.

## Flashen

Die Datei aus dem neuesten [Release](../../../releases/latest) laden und in Chrome oder Edge mit dem
[Espressif Web-Flasher](https://espressif.github.io/esptool-js/) an Adresse `0x0` schreiben.

> [!WARNING]
> Per USB **immer die `_full.bin`**. Die `_ota.bin` enthält keinen Bootloader: An `0x0` geschrieben, startet das Display in einer Schleife neu.
> Kaputt ist es dann nicht, einfach die `_full.bin` nachflashen. Kommt keine Verbindung zustande, beim Einstecken die BOOT-Taste gedrückt halten.
> Die `_full.bin` setzt Helligkeit und PIN zurück. Ein Update über die Weboberfläche des WiCAN behält sie.

Die fertigen Dateien erwarten den Hotspot `BMW-i3` mit dem Passwort `i3dashboard`. Wer Name oder Passwort geändert hat, trägt beides in
[`dashboard_config.h`](../dashboard/BMW_i3_Dashboard/dashboard_config.h) ein (gilt für beide Displays) und baut das Display selbst, siehe
[bauen.md](bauen.md#displays).

Wer in der Weboberfläche eine **API-PIN** setzt, trägt dieselbe PIN am Display ein.

## Aktualisieren

Ab Version 1.12.4 geht das ohne USB: In der Weboberfläche des WiCAN unter *Update → Display aktualisieren* die `_ota.bin`-Datei des Displays
auswählen. Der WiCAN reicht sie direkt ans Display weiter, das Display zeigt den Fortschritt und startet danach neu.

- Das Display muss eingeschaltet und mit dem WiCAN verbunden sein, also bei wachem Auto. Das geht auch aus dem Heim-WLAN.
- Das Display nimmt nur eine Datei an, die zu ihm passt. Bei falscher oder unvollständiger Datei bleibt die alte Firmware.
- Displays mit älterer Firmware einmal per USB flashen (siehe oben), danach geht es über WLAN.
- Wer das Display selbst baut, nimmt `.pio/build/dashboard4/firmware.bin` bzw. `.pio/build/dashboard/firmware.bin`.

## 4 Zoll

Ohne Gerät ausprobieren: **[Live-Demo des 4-Zoll-Displays](https://hanneshoerti.github.io/BMW-i3-WiCAN-MQTT-Dashboard/display4.html)**. Dort läuft die echte Oberfläche der Firmware im Browser.

| Fahren | Rekuperation | Tür offen |
|---|---|---|
| <img src="display4_drive.png" width="240" alt="Fahren"> | <img src="display4_regen.png" width="240" alt="Rekuperation"> | <img src="display4_door.png" width="240" alt="Tür offen"> |
| **Laden** | **Fahrt** | **Akku** |
| <img src="display4_charging.png" width="240" alt="Laden"> | <img src="display4_trip.png" width="240" alt="Fahrt"> | <img src="display4_battery.png" width="240" alt="Akku"> |
| **Reifen** | **Zu wenig Druck** | **Einstellungen** |
| <img src="display4_tires.png" width="240" alt="Reifen"> | <img src="display4_tires_red.png" width="240" alt="Zu wenig Druck"> | <img src="display4_settings.png" width="240" alt="Einstellungen"> |

- **Wischen** wechselt die Seite. Beim Laden zeigt die erste Seite Ladezustand, Ladeleistung, Restzeit und die
  Uhrzeit, zu der das Laden fertig ist.
- **Uhr:** groß rechts oben auf jeder Seite, sobald der WiCAN die Uhrzeit kennt (über das Heim-WLAN). Das Display stellt sie bei jedem Abruf nach und
  lässt sie dazwischen selbst weiterlaufen. Ohne Uhrzeit steht dort „BMW i3“, auf den anderen Seiten der Seitenname neben der Uhr.
- **Erste Seite:** links oben Akku- und darunter Motortemperatur (der höhere der beiden Messpunkte), rechts oben Außen- und darunter
  Innentemperatur. Unten neben der Skala links die 12-V-Bordnetzspannung (orange unter 11,8 V), rechts der Durchschnittsverbrauch seit Reset
  in kWh/100 km (Bordcomputer).
- **Kopfzeile:** Das WLAN-Symbol zeigt die Verbindung zum WiCAN (grün = verbunden, rot = getrennt). Mit gekoppeltem [K-CAN-Modul](fernfunktionen.md) steht rechts daneben ein Auto (Zahnrad und Sonne/Mond sitzen ganz links):
  grün = Modul meldet sich, rot = meldet sich nicht, grau = gerade keine Daten vom WiCAN. Braucht den WiCAN ab Version 1.12.3.
- **Nadel:** schwebt am Ring, innen durchsichtig, zur Spitze hin leuchtend. Rot bei Verbrauch, grün bei Rekuperation, weiß beim Laden (ab 1.16.0). An der Schnellladesäule steht „Lädt DC“ (ab 1.15.6).
- **Skala:** rechts Verbrauch (blau), links Rekuperation (grün), zum Zeiger hin heller. Der Bereich bis 25 kW hat mehr Auflösung.
- **Höchstwerte dieser Fahrt:** Außen am Ring läuft vom Nullpunkt eine rote Linie bis zum höchsten Verbrauch und eine grüne bis zur höchsten
  Rekuperation (ab 3 kW). Am Ende steht ein feiner Querstrich. Schläft oder lädt das Auto oder startet das Display neu, beginnen beide wieder bei 0.
- **Offene Türen und Klappen:** Mit [K-CAN-Modul](fernfunktionen.md) erscheint auf der ersten Seite unten in der Mitte ein Auto von oben, solange etwas offen ist.
  Das offene Teil ist gelb: jede der vier Türen, die Motorhaube und der Kofferraum. Volt und Ampere machen so lange Platz. Ist alles zu,
  verschwindet das Auto. Braucht Haupt-Adapter und Display ab 1.16.0.
- **Statusmeldungen** wie „Auto schläft“ oder „Warte auf WiCAN“ stehen auf der ersten Seite im Ring, sonst neben der Uhr.
- **Reifen:** Druck in bar groß neben jedem Rad, darunter Temperatur und Solldruck. Gelb ab 0,2 bar, rot ab 0,4 bar unter dem Solldruck, der Balken
  unten nennt den Reifen. Das Thermometer ist unter 10 °C blau, bis 40 °C grün, bis 80 °C orange, darüber rot.
- **Sonne/Mond** schaltet zwischen Tag- und Nachthelligkeit um, das **Zahnrad** öffnet die Einstellungen. Ganz unten stehen dort Board-Version
  (V3 oder V4) und die Firmware von Display, WiCAN und K-CAN-Modul.
- **Tag/Nacht nach dem Fahrlicht:** Mit [K-CAN-Modul](fernfunktionen.md) schaltet das Display auf Nacht, sobald Stand- oder Abblendlicht
  leuchtet, und zurück auf Tag, wenn es ausgeht (3 Sekunden Verzögerung, damit die Lichthupe nichts umschaltet). Sonne/Mond gilt bis zur
  nächsten Änderung am Licht. Abschalten in den Einstellungen unter Helligkeit („Nacht bei Fahrlicht“). Braucht alle Firmwares ab 1.12.13.
- **BOOT-Taster:** kurz = nächste Seite, lang = Tag/Nacht.
- Das Display geht nur aus, wenn der WiCAN 5 Minuten lang meldet, dass das Auto schläft (kein Strom aus dem oder in den Akku, 12 V unter
  der Wach-Schwelle). Antippen schaltet es wieder ein. Beim Fahren, beim Laden und solange keine Daten vom WiCAN kommen, bleibt es an.

Die Version (V3 oder V4) erkennt die Firmware beim Start. **Die V4 ist die bessere Wahl:**

| | V3 | V4 |
|---|---|---|
| Helligkeit | Backlight nur an/aus, gedimmt wird der Bildinhalt | Backlight dimmbar |
| Versorgung | **USB 5 V.** Am 7–36-V-Eingang fällt laut Waveshare ohne Akku der Touch aus | USB 5 V oder Schraubklemme |

## 1,8 Zoll

| Standheizung | Fahrt | Laden | Details |
|---|---|---|---|
| <img src="display_parked.png" width="180" alt="Standheizung"> | <img src="display_drive.png" width="180" alt="Fahrt"> | <img src="display_charging.png" width="180" alt="Laden"> | <img src="display_details.png" width="180" alt="Details"> |

- Leistung mit Balken (rot = Entnahme, grün = Laden und Rekuperation), 4× pro Sekunde
- Ladezustand, Reichweite, Batterietemperatur mit Ampel, Außentemperatur, 12-V-Bordnetz
- Beim Laden: Restzeit und Ladeleistung
- **BOOT-Taster:** Detailseite mit SOH, Kapazität, Zellen, WLAN, API-PIN, Helligkeit und Nachlaufzeit
- **Nachlaufzeit:** Fällt die USB-Versorgung weg, schaltet sich das Display nach 0 bis 5 Minuten ab

*Alle Bilder wurden am PC mit Beispielwerten erzeugt.*
