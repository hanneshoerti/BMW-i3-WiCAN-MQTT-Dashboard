# Home Assistant and ioBroker

**English** · [Deutsch](../smarthome.md) · [Back to the overview](../../README.md)

## Home Assistant

You need the MQTT integration with a broker, for example the "Mosquitto broker" add-on.

1. In the WiCAN web interface, enter the broker under **Settings → MQTT**, leave **Home Assistant discovery** checked (default) and save. The sensor names follow the
   setting **Sprache / Language**.
2. In Home Assistant, the device **BMW i3** appears under *Settings → Devices & services → MQTT* with all sensors. Values such as min/max, SOC window and Wi-Fi signal are
   listed under "Diagnostic".

The values are *retained* and have no availability topic on purpose: while the car is asleep, the last state of charge stays visible instead of "unavailable". Whether the
adapter itself is reachable is shown by the *Adapter online* sensor.

### Sample card

Home Assistant derives the entity IDs from the names, so with English names it is for example `sensor.bmw_i3_state_of_charge`. Please check them under
*Devices → BMW i3* and adjust if necessary.

```yaml
type: vertical-stack
cards:
  - type: gauge
    entity: sensor.bmw_i3_state_of_charge
    name: BMW i3
    min: 0
    max: 100
    severity: { green: 50, yellow: 20, red: 0 }
  - type: entities
    entities:
      - entity: sensor.bmw_i3_range_max_eco_pro
      - entity: binary_sensor.bmw_i3_charging
      - entity: sensor.bmw_i3_ac_charging_power
      - entity: sensor.bmw_i3_charging_end
      - entity: sensor.bmw_i3_hv_power
      - entity: sensor.bmw_i3_battery_temperature
      - entity: sensor.bmw_i3_state_of_health
```

### Sample automation: notification at 80 %

```yaml
alias: i3 at 80 %
triggers:
  - trigger: numeric_state
    entity_id: sensor.bmw_i3_state_of_charge
    above: 80
conditions:
  - condition: state
    entity_id: binary_sensor.bmw_i3_charging
    state: "on"
actions:
  - action: notify.notify
    data:
      message: "BMW i3 has reached 80 %"
```

### Sample automation: preheat in the morning

Needs the [K-CAN module](remote-functions.md).

```yaml
alias: Preheat i3
triggers:
  - trigger: time
    at: "06:45:00"
conditions:
  - condition: time
    weekday: [mon, tue, wed, thu, fri]
  - condition: numeric_state
    entity_id: sensor.bmw_i3_outside_temperature
    below: 5
actions:
  - action: button.press
    target:
      entity_id: button.bmw_i3_start_climate
```

The outside temperature is the last value from the car. After a long time parked, your own outdoor sensor is more accurate.

## ioBroker

1. Install the **MQTT Broker/Client** adapter (`mqtt.0`):
   - as a **server/broker** (port 1883): enter the IP address of ioBroker in the WiCAN web interface, or
   - as a **client** if you already run a broker (Mosquitto): subscribe to `bmw_i3/#`.
2. **Home Assistant discovery** can be turned off in the WiCAN web interface, ioBroker does not need it.
3. The objects are created automatically, for example:

| Object | Value |
|---|---|
| `mqtt.0.bmw_i3.Akku.SOC` | State of charge in % |
| `mqtt.0.bmw_i3.Akku.Leistung` | HV power in kW (negative = discharging) |
| `mqtt.0.bmw_i3.Reichweite` | Range in km |
| `mqtt.0.bmw_i3.Laedt` | `true` = charging |
| `mqtt.0.bmw_i3.Auto_wach` | `true` = car awake |
| `mqtt.0.bmw_i3.System.Auto_antwortet` | `true` = car answers requests |
| `mqtt.0.bmw_i3.System.Display_verbunden` | `true` = display connected; shows when it has power |
| `mqtt.0.bmw_i3.System.Adapter_Status` | `online` / `standby` / `sleep` / `offline` |
| `mqtt.0.bmw_i3.Ansteuern.Klimatisieren` | set to `true` = start climate, goes back to `false` (only with the [K-CAN module](remote-functions.md)) |

Only the folder `Ansteuern` (control) contains commands, everything else is read-only. ioBroker still shows every object as writable.

All topics and moving from 1.12.x: see [values.md](values.md).
