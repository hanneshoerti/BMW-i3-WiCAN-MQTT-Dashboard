# Fernfunktionen mit dem K-CAN-Modul

[English](en/remote-functions.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

Verriegeln, Entriegeln, Klimatisieren und Lichthupe über Weboberfläche, MQTT und Home Assistant, ohne BMW-Server und
ohne App. Dafür sitzt ein zweiter ESP32 fest am Innenraum-Bus. Er redet **nur** mit dem Haupt-Adapter am OBD-Stecker,
der bleibt die einzige Schnittstelle ins Netzwerk.

<p align="center"><img src="overview.svg" alt="Aufbau mit Haupt-Adapter und K-CAN-Modul" width="820"></p>

> [!WARNING]
> Das Modul **sendet** auf einem Fahrzeugbus. Nutzung auf eigene Gefahr. Befehle und Anschluss sind an einem i3 94 Ah
> (2017) durch Senden bestätigt, andere Baujahre können abweichen.

## Anschluss

Die Telematik-Einheit sitzt unter der Rücksitzbank. Dort liegt auch der CAN-Bus des Innenraums (K-CAN4).

<p align="center"><img src="wiring.svg" alt="Anschlussplan: Telematik-Stecker, Spannungswandler und WiCAN-USB" width="820"></p>

| WiCAN-USB | Telematik-Stecker (26-polig) | Farbe am Testfahrzeug |
|---|---|---|
| CANH | Pin 5 | grau |
| CANL | Pin 6 | schwarz |
| GND | Pin 14 oder Karosserie | |
| TR | **frei lassen** | (schaltet sonst einen Abschlusswiderstand zu) |

Das Original-Steuergerät bleibt eingesteckt, das Modul hängt parallel. Pins vor dem Anschließen im Schaltplan und mit
dem Multimeter prüfen (Auto wach: CAN-High etwas über, CAN-Low etwas unter 2,5 V).

**Versorgung:** Der WiCAN-USB braucht **5 V über USB, und zwar dauerhaft**, sonst gehen im Stand keine Befehle.
Eine USB-Buchse, die mit dem Auto abschaltet, reicht nicht, und viele Powerbanks schalten bei so wenig Strom ab. Für den festen
Einbau also ein Spannungswandler 12 V auf 5 V mit kleinem Eigenverbrauch an Dauerplus (Telematik-Stecker Pin 1), mit eigener
Sicherung (1 A) nahe am Abgriff. Diese Versorgung ist ein Vorschlag und im Dauerbetrieb noch nicht erprobt.

## Einrichten

1. **Haupt-Adapter** auf 1.12.0 oder neuer aktualisieren (*Update*, `bmw_i3_wican_ota.bin`).
2. Empfohlen: **eigenes Hotspot-Passwort** (*Einstellungen → Hotspot*, im Display dann auch). Das Standard-Passwort ist öffentlich bekannt.
   Solange es gilt, zeigt die Weboberfläche am Hotspot `BMW-i3` nur Werte an: Fernbefehle, Einstellungen und Update gehen dann nur aus dem
   Heim-WLAN. Notausgang ohne Heim-WLAN: Adapter kurz abziehen, dann ist am Hotspot 10 Minuten lang alles frei.
3. **K-CAN-Modul** flashen: `bmw_i3_kcan_full.bin` per USB an Adresse `0x0`, oder `bmw_i3_kcan_ota.bin` über die Update-Seite der
   Firmware, die gerade drauf ist. Die `_full.bin` löscht eine vorhandene Kopplung, danach neu koppeln (Schritt 4).
4. **Am besten vor dem Einbau koppeln:** Modul mit Strom versorgen, im Haupt-Adapter *Einstellungen → K-CAN-Modul → Koppeln*. Das Modul ist 10 Minuten
   nach dem Einschalten koppelbar.
   <img src="web_kcan.png" alt="Karte K-CAN-Modul in den Einstellungen" width="560">

5. Einbauen. Auf der Statusseite erscheint die Karte **Fernfunktionen**. Bei offener Tür muss sie dort stehen, dann stimmt der
   Anschluss.

## Bedienen

**Weboberfläche:** Karte *Fernfunktionen* auf der Statusseite. *Entriegeln* muss man zweimal antippen.

<img src="web_remote.png" alt="Karte Fernfunktionen auf der Statusseite" width="640">

Die Karte [*Auto*](weboberflaeche.md#das-auto) darunter zeigt offene Türen, Klappen und das Schloss im Bild (ab 1.15.0).

**MQTT** (Präfix wie eingestellt, Standard `bmw_i3`):

| Topic | Wert |
|---|---|
| `bmw_i3/Ansteuern/Verriegeln`, `Entriegeln`, `Klimatisieren`, `Lichthupe` | Taster: `true` löst aus (auch `1`, `ON`, `PRESS`), danach springt der Wert auf `false` zurück. `false` löst nie etwas aus |
| `bmw_i3/Verriegelt` | `true` = verriegelt, `false` = offen (auch wenn nur die Fahrertür entriegelt ist) |
| `bmw_i3/Tueren/Vorne_Links_offen`, `Vorne_Rechts_offen`, `Hinten_Links_offen`, `Hinten_Rechts_offen`, `Fronthaube_offen`, `Heckklappe_offen` | `true` = offen |
| `bmw_i3/Klima/Standklimatisierung` | `true` = läuft |
| `bmw_i3/Fahrlicht` | `true` = Stand- oder Abblendlicht an. Nur bei wachem Auto |
| `bmw_i3/System/KCAN_Modul_verbunden` | `true` = Modul erreichbar |
| `bmw_i3/System/Letzter_Fernbefehl` | letzter Befehl mit Ergebnis, z. B. `Verriegeln: erledigt` |

Home Assistant legt Schloss, Knöpfe und Sensoren per Discovery an. Weil ein Schloss dort nur ein Befehls-Topic haben kann, sperrt es mit dem Wort
`UNLOCK` an `Ansteuern/Verriegeln` auf. Im ioBroker heißen die Datenpunkte z. B. `mqtt.0.bmw_i3.Ansteuern.Klimatisieren`: auf `true` setzen.

**Ergebnis:** *erledigt* heißt, die Wirkung war am Bus zu sehen (Schloss, Licht, Klimatisierung). *gesendet, Wirkung nicht erkannt*
heißt, ein Steuergerät hat den Befehl quittiert, aber es kam keine passende Rückmeldung.

Alle vier Befehle sind am i3 94 Ah (2017) über das Dashboard getestet. Noch nicht bekannt sind Hupe, Klimatisierung aus und „alle Türen entriegeln“ (der Befehl öffnet die Fahrertür).
Die Lichthupe wirkt bisher nur bei eingeschalteter Zündung oder Fahrbereitschaft, beim geparkten Auto nicht (auch nicht nach dem
Aufsperren). Was die Telematik dafür zusätzlich sendet, ist noch nicht bekannt.

## Im Stand erreichbar

Ohne Modul schläft der Haupt-Adapter bei geparktem Auto ganz (WLAN aus). Mit Modul geht er stattdessen in **Bereitschaft**: Hotspot
und CAN aus, Heim-WLAN sparsam an, MQTT-Status `standby`. Das Modul wacht regelmäßig kurz auf und fragt nach, standardmäßig alle
2 Sekunden. Ein Befehl braucht so einige Sekunden.

- Bis 1.13.5 blieb das Funkteil des Haupt-Adapters in der Bereitschaft durch einen Fehler dauernd an (gemessen 24 mA bei 12 V). Ab 1.13.6 schläft
  es zwischen den WLAN-Signalen des Routers.
- Unter 12,2 V (einstellbar) schläft der Adapter wieder ganz, um die 12-V-Batterie zu schonen. Ebenso nach 30 Minuten ohne Heim-WLAN.
  Befehle gehen dann erst wieder, wenn das Auto einmal wach war. Den Grund meldet er vorher per MQTT (`bmw_i3/System/Schlafgrund`,
  bei verlorenem WLAN geht das nicht) und nach dem Aufwachen im Protokoll („Tiefschlaf ab 19:52, 12.1 V, nach 3:12 h: …“). Ab 1.12.20 steht das auch auf der Statusseite unter
  System („Letzter Tiefschlaf“) und per MQTT in `bmw_i3/System/Letzter_Tiefschlaf`.
- Ist das WLAN laut Adapter verbunden, der MQTT-Server aber 3 Minuten nicht erreichbar, verbindet er das WLAN neu (höchstens alle
  10 Minuten). Das hilft, wenn der Router den Adapter im Stromsparmodus stillschweigend abgemeldet hat. Ab 1.12.19.
- Ruhestrom: Haupt-Adapter in Bereitschaft und Modul ziehen zusammen rund 15 mA (gemessen am Labornetzteil bei 12,5 V, ab 1.13.6). Über lange
  Standzeiten im Auto ist das noch nicht erprobt, bitte die ersten Tage `Bordnetz_12V` im Blick behalten.
- *Einstellungen → Fernfunktionen → Reaktionszeit im Stand:* 2, 5 oder 10 Sekunden. Je länger, desto weniger Strom braucht das Modul.
  Schläft das Auto schon eine Stunde, fragt das Modul nur noch alle 30 Sekunden (nie seltener), ein Befehl braucht dann bis zu 30 Sekunden.
  Ab 1.13.3.
  Ein Befehl kommt dafür entsprechend später an.
- Abschaltbar unter *Einstellungen → Fernfunktionen → Im Schlaf erreichbar*.

## Sicherheit

- Jede Nachricht ist mit HMAC-SHA256 unterschrieben. Ein Befehl gilt nur für die eine Anfrage des Moduls, auf die er antwortet: Mitschneiden
  und später noch einmal senden wirkt nicht. Den Schlüssel handeln beide beim Koppeln aus (Curve25519).
- Alte MQTT-Befehle werden nie nachgeholt (Retain, ioBroker nach einem Neustart).
- Ist die Fahrstufe nicht P, sendet das Modul nichts.
- Außer für einen Befehl hört das Modul nur mit (Listen-Only) und kann den Bus nicht stören.
- Wer Zugriff auf den MQTT-Server oder das Heimnetz hat, kann das Auto entriegeln: MQTT-Server mit Benutzer und Passwort schützen und ein Passwort
  für die Weboberfläche setzen.

## Wenn etwas nicht geht

| Anzeige | Bedeutung |
|---|---|
| Modul nicht erreichbar | Kein Strom, oder der Haupt-Adapter schläft ganz |
| Auto reagiert nicht | Niemand am Bus quittiert: Kontakt an CANH/CANL prüfen |
| Bus nicht lesbar | Verkehr, aber keine gültigen Nachrichten: Anschluss prüfen |
| gesperrt, Fahrstufe nicht P | Befehle gehen nur in P |

**LEDs:** Ab 1.13.5 bleiben die von der Firmware geschalteten LEDs an Modul und Haupt-Adapter immer aus. Ob das Modul läuft, steht in der
Weboberfläche unter *Einstellungen → K-CAN-Modul*.

**Ruhestrom:** Von 1.12.8 bis 1.13.4 blieb das Modul durch einen Fehler auch bei schlafendem Auto fast ständig wach (gemessen 24 bis 30 mA
bei 12 V). Bitte auf 1.13.5 oder neuer aktualisieren.

**Update des Moduls ohne Ausbau:** In der Weboberfläche des Haupt-Adapters unter *Update → K-CAN-Modul aktualisieren* die Datei
`bmw_i3_kcan_ota.bin` auswählen. Der Haupt-Adapter schickt sie per Funk ans Modul, das dauert ein bis zwei Minuten und geht auch bei geparktem
Auto. Jedes Stück ist mit dem Kopplungsschlüssel unterschrieben. Das Modul übernimmt die neue Firmware erst, wenn sie vollständig ist, die
Prüfsumme stimmt und sie als Firmware für das K-CAN-Modul gekennzeichnet ist. Sonst bleibt die alte.

- Das geht ab Modul-Firmware 1.12.5. Ältere Module einmal per USB mit `bmw_i3_kcan_full.bin` an Adresse `0x0` flashen (Abschnitt unten)
  und danach neu koppeln.
- Notweg: *Einstellungen → K-CAN-Modul → Wartungs-WLAN öffnen*. Das Modul öffnet dann für 10 Minuten ein eigenes WLAN, das Passwort steht
  daneben. Das klappt erst ab Modul-Firmware 1.12.7, davor ging dieses WLAN nicht auf.

**Modul per USB flashen:** Der WiCAN-USB hat am USB-C einen eigenen USB-Seriell-Chip (WCH CH343). Der
[Espressif Web-Flasher](https://espressif.github.io/esptool-js/) startet das Modul darüber selbst in den Download-Modus, auch wenn es gerade
schläft. `bmw_i3_kcan_full.bin` an Adresse `0x0` schreiben, danach das Modul kurz abstecken (der Web-Flasher startet es nicht neu) und
**neu koppeln**, denn die `_full.bin` löscht die Kopplung. Unter Linux heißt die Schnittstelle meist `/dev/ttyACM0`, der Benutzer braucht
Zugriff darauf (Gruppe `dialout`). Kommt trotzdem keine Verbindung zustande: Die Kontakte kurzschließen, die MeatPi in der
[Update-Anleitung](https://meatpihq.github.io/wican-fw/config/firmware-update) für den WiCAN-USB zeigt, und dabei USB einstecken.
- Erreicht eine neue Firmware den Haupt-Adapter 15 Minuten lang nicht, kehrt das Modul von selbst zur vorherigen zurück.
- Während der Übertragung antwortet die Weboberfläche nicht, und das Display zeigt kurz „Warte auf WiCAN“.

**Haupt-Adapter getauscht oder komplett neu geflasht:** Modul kurz vom Strom trennen. 30 Sekunden nach dem Einschalten ist es für
einige Minuten neu koppelbar.

**Uhrzeit vom Auto (ab 1.12.12):** Das Modul liest die Uhrzeit mit, die das Auto am K-CAN verschickt (Nachricht 0x2F8, die Uhr im
iDrive), und meldet sie dem Haupt-Adapter. Der stellt damit seine Uhr, und damit auch Display, Verläufe und MQTT. Die Uhr des Autos hat
Vorrang: Sobald sie da ist, schaltet der Adapter NTP bis zum nächsten Start ab. Geht die Uhr im iDrive falsch, gehen also auch Display und
Zeitstempel falsch. NTP (Heim-WLAN) gilt nur, solange noch keine Zeit vom Auto kam, etwa ohne Modul. Unter *Einstellungen → K-CAN-Modul*
stehen die Uhr des Autos (entschlüsselt und roh) und die Uhr des Adapters mit ihrer Quelle. Braucht Haupt-Adapter und Modul ab 1.12.11.

**Am PC:** Serieller Monitor (115200 Baud) am USB-C des Moduls. Ab Modul-Firmware 1.12.8 erscheint dort das Protokoll (vorher war es über
diesen Anschluss nicht zu sehen). Befehle: `status` (auch mit der Uhrzeit aus 0x2F8), `log` (die letzten 40 Einträge) und `entkoppeln`. Ab 1.13.5 weckt eine
Eingabe das schlafende Modul nicht mehr: kurz vom Strom trennen, dann ist es mindestens 1 Minute wach. `status` und `log` halten es weitere 2 Minuten wach. Beim Öffnen des Monitors kann das Modul neu starten.

## Mitschnitt

Um neue Befehle zu finden (z. B. was die Telematik für die Lichthupe beim geparkten Auto sendet), kann das Modul den K-CAN
aufzeichnen, ohne dass man an das Modul heran muss. In den Einstellungen unter K-CAN-Modul: **Mitschnitt starten**.

- Das Modul bleibt bis zu 10 Minuten wach und zeichnet auf: jede ID beim ersten Auftauchen, Änderungen im Inhalt (bis 20 je ID,
  bei 0x5E0–0x5FF, 0x3A3 und 0x2A2 alle) und alle Frames der letzten Sekunden.
- Es hört 3 Sekunden, nachdem das Außenlicht angeht (0x21A) oder 0x5E1 mit `60 F1` kommt, von selbst auf und schickt die Aufnahme
  per Funk an den Haupt-Adapter. Dann steht im Abschnitt „Alle Frames“, was kurz davor auf dem Bus war. **Beenden und holen** geht
  jederzeit.
- **Mitschnitt herunterladen** liefert eine Textdatei. Sie bleibt im Haupt-Adapter gespeichert, bis der nächste Mitschnitt kommt.
- Braucht Haupt-Adapter und Modul ab 1.12.15 (Modul per Funk aktualisieren, siehe oben).

Ablauf für die Lichthupe: Auto absperren und einschlafen lassen, Mitschnitt starten, in der BMW-App die Lichthupe auslösen und
warten (die App braucht oft ein bis zwei Minuten), dann die Datei herunterladen.

## Danke

An **AgentiMi** aus der BMW-i3-Community: Er hat die Fernbefehle am K-CAN4 als Erster entschlüsselt und seine Erkenntnisse geteilt (Befehle für
Verriegeln, Entriegeln und Klimatisieren, Bedeutung der Statusmeldungen, Steckerbelegung).
