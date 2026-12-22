# Home Assistant und ioBroker

[English](en/smart-home.md) · **Deutsch** · [Zurück zur Übersicht](../README.de.md)

## Home Assistant

Voraussetzung: MQTT-Integration mit einem Broker (z. B. das Add-on „Mosquitto broker“).

1. In der WiCAN-Weboberfläche unter **Einstellungen → MQTT** den Broker eintragen,
   **Home-Assistant-Discovery** anhaken (Standard), speichern.
   Die Namen der Sensoren folgen der Einstellung **Sprache / Language** (Deutsch oder English).
2. In Home Assistant erscheint unter *Einstellungen → Geräte & Dienste → MQTT* das Gerät **BMW i3**
   mit allen Sensoren. Werte wie Min/Max, SOC-Fenster, WLAN-Signal stehen unter „Diagnose“.

Die Messwerte sind *retained* und haben bewusst kein Verfügbarkeits-Topic: Schläft das Auto, bleibt der letzte
Ladezustand stehen, statt „nicht verfügbar“ zu zeigen. Ob der Adapter selbst erreichbar ist, zeigt
`binary_sensor.bmw_i3_adapter_online`.

### Beispiel-Karte

Die Entitäts-IDs leitet Home Assistant aus den Namen ab. Bei deutschen Namen z. B. `sensor.bmw_i3_ladezustand`.
Bitte unter *Geräte → BMW i3* nachsehen und ggf. anpassen.

```yaml
type: vertical-stack
cards:
  - type: gauge
    entity: sensor.bmw_i3_ladezustand
    name: BMW i3
    min: 0
    max: 100
    severity: { green: 50, yellow: 20, red: 0 }
  - type: entities
    entities:
      - entity: sensor.bmw_i3_reichweite_max_eco_pro
      - entity: binary_sensor.bmw_i3_ladt
      - entity: sensor.bmw_i3_ac_ladeleistung
      - entity: sensor.bmw_i3_ladeende
      - entity: sensor.bmw_i3_hv_leistung
      - entity: sensor.bmw_i3_batterietemperatur
      - entity: sensor.bmw_i3_batteriegesundheit_soh
      - entity: sensor.bmw_i3_12_v_bordnetz
      - entity: sensor.bmw_i3_letzte_abfrage
```

### Beispiel-Automation: Benachrichtigung bei 80 %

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

### Beispiel-Automation: morgens vorheizen

Braucht das [K-CAN-Modul](fernfunktionen.md).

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

Die Außentemperatur ist der letzte Wert vom Auto. Nach einer langen Standzeit ist ein eigener Außensensor genauer.

## ioBroker

1. Adapter **MQTT Broker/Client** (`mqtt.0`) installieren:
   - als **Server/Broker** (Port 1883): in der WiCAN-Weboberfläche die IP des ioBroker eintragen, oder
   - als **Client**, wenn schon ein Broker läuft (Mosquitto): Abo auf `bmw_i3/#`.
2. **Home-Assistant-Discovery** kann in der WiCAN-Weboberfläche abgeschaltet werden, ioBroker braucht sie nicht.
3. Die Objekte entstehen automatisch, z. B.:

| Objekt | Wert |
|---|---|
| `mqtt.0.bmw_i3.Akku.SOC` | Ladezustand in % |
| `mqtt.0.bmw_i3.Akku.Leistung` | HV-Leistung in kW (negativ = Entnahme) |
| `mqtt.0.bmw_i3.Reichweite` | Reichweite in km |
| `mqtt.0.bmw_i3.Laedt` | `true` = lädt |
| `mqtt.0.bmw_i3.Auto_wach` | `true` = wach |
| `mqtt.0.bmw_i3.System.Auto_antwortet` | `true` = Auto antwortet auf Abfragen |
| `mqtt.0.bmw_i3.System.Display_verbunden` | `true` = Display verbunden; zeigt, wann es Strom hat |
| `mqtt.0.bmw_i3.System.Adapter_Status` | `online` / `standby` / `sleep` / `offline` |
| `mqtt.0.bmw_i3.Ansteuern.Klimatisieren` | auf `true` setzen = Klimatisieren, springt auf `false` zurück (nur mit K-CAN-Modul, siehe [fernfunktionen.md](fernfunktionen.md)) |

Geschaltet wird nur im Ordner `Ansteuern`, alles andere ist nur Anzeige. ioBroker zeigt trotzdem jeden Datenpunkt als beschreibbar an.

Alle Topics und der Umstieg von 1.12.x: siehe [messwerte.md](messwerte.md).
