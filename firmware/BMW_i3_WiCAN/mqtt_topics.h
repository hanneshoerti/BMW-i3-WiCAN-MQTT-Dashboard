#pragma once
/*
 * mqtt_topics.h - Aufbau des MQTT-Baums (ab 1.13.0)
 * ------------------------------------------------------------------------
 * Links der interne Schluessel (JSON-API, Home-Assistant-Kennung, bis 1.12.x auch das Topic),
 * rechts das Topic unter dem Praefix. Regeln:
 *   - Zusammengehoeriges liegt in einem Ordner, einzelne Werte direkt unter dem Praefix.
 *   - Geschaltet wird nur in "Ansteuern", alles andere ist nur Anzeige.
 *   - Ja/Nein-Werte sind immer "true"/"false" (ioBroker macht daraus einen echten Bool).
 * Ohne Arduino, am PC pruefbar (tools/test_mqtt.sh).
 */
#include <string.h>

struct TopicDef { const char *key; const char *topic; };

static const TopicDef MQTT_TOPICS[] = {
  // einzelne Werte
  { "reichweite",               "Reichweite" },
  { "kilometerstand",           "Kilometerstand" },
  { "aussentemp",               "Aussentemperatur" },
  { "innentemp",                "Innentemperatur" },
  { "bordnetz",                 "Bordnetz_12V" },
  { "auto_wach",                "Auto_wach" },
  { "fahrbereit",               "Fahrbereit" },
  { "laden",                    "Laedt" },
  { "fahrlicht",                "Fahrlicht" },
  { "verriegelung",             "Verriegelt" },
  // Akku
  { "soc",                      "Akku/SOC" },
  { "soc_geschaetzt",           "Akku/SOC_geschaetzt" },
  { "soc_hv",                   "Akku/SOC_HV" },
  { "soc_max",                  "Akku/SOC_Fenster_Oben" },
  { "soc_min",                  "Akku/SOC_Fenster_Unten" },
  { "soh",                      "Akku/SOH" },
  { "spannung",                 "Akku/Spannung" },
  { "strom",                    "Akku/Strom" },
  { "leistung",                 "Akku/Leistung" },
  { "temp_avg",                 "Akku/Temperatur" },
  { "temp_min",                 "Akku/Temperatur_Min" },
  { "temp_max",                 "Akku/Temperatur_Max" },
  { "zelle_avg",                "Akku/Zellspannung" },
  { "zelle_min",                "Akku/Zellspannung_Min" },
  { "zelle_max",                "Akku/Zellspannung_Max" },
  { "zell_soc",                 "Akku/Zell_SOC" },
  { "zell_soc_min",             "Akku/Zell_SOC_Min" },
  { "zell_soc_max",             "Akku/Zell_SOC_Max" },
  { "kapazitaet",               "Akku/Kapazitaet" },
  { "kapazitaet_min",           "Akku/Kapazitaet_Min" },
  { "kapazitaet_max",           "Akku/Kapazitaet_Max" },
  { "ruhespannung",             "Akku/Ruhespannung" },
  { "ruhespannung_min",         "Akku/Ruhespannung_Min" },
  { "ruhespannung_max",         "Akku/Ruhespannung_Max" },
  { "widerstand",               "Akku/Innenwiderstand" },
  { "alterungsfaktor",          "Akku/Alterungsfaktor" },
  // Fahren
  { "geschwindigkeit",          "Fahren/Geschwindigkeit" },
  { "parkbremse",               "Fahren/Parkbremse" },
  { "motortemp_1",              "Fahren/Motortemperatur_1" },
  { "motortemp_2",              "Fahren/Motortemperatur_2" },
  { "nebenverbraucher",         "Fahren/Nebenverbraucher" },
  { "reichweite_kombi",         "Fahren/Reichweite_Tacho" },
  { "reichweite_comfort",       "Fahren/Reichweite_Comfort" },
  { "reichweite_ecopro",        "Fahren/Reichweite_EcoPro" },
  { "reichweite_ecoproplus",    "Fahren/Reichweite_EcoProPlus" },
  { "tempo_fahrt",              "Fahren/Tempo_Fahrt" },
  { "tempo_reset",              "Fahren/Tempo_seit_Reset" },
  { "verbrauch_fahrt",          "Fahren/Verbrauch_Fahrt" },
  { "verbrauch_reset",          "Fahren/Verbrauch_seit_Reset" },
  { "verbrauch_reichweite",     "Fahren/Verbrauch_Reichweite" },
  // Laden
  { "ac_leistung",              "Laden/Leistung" },
  { "ac_spannung",              "Laden/Spannung_L1" },
  { "ac_spannung_2",            "Laden/Spannung_L2" },
  { "ac_spannung_3",            "Laden/Spannung_L3" },
  { "ac_strom",                 "Laden/Strom_L1" },
  { "ac_strom_2",               "Laden/Strom_L2" },
  { "ac_strom_3",               "Laden/Strom_L3" },
  { "restladezeit",             "Laden/Restzeit" },
  { "ladeende",                 "Laden/Ende" },
  { "ladeart",                  "Laden/Art" },
  { "ac_phasen",                "Laden/AC_Phasen" },
  { "ladeverfahren",            "Laden/Verfahren_roh" },
  { "ladestatus",               "Laden/Status_roh" },
  { "ladestecker",              "Laden/Stecker_roh" },
  { "ladekabel",                "Laden/Kabel_verbunden" },
  { "ladekabel_strom",          "Laden/Kabel_Strom" },
  { "wallbox",                  "Laden/Wallbox_verbunden" },
  { "wallbox_strom",            "Laden/Wallbox_Strom" },
  { "netzfrequenz",             "Laden/Netzfrequenz" },
  { "lader_hv_spannung",        "Laden/Lader_HV_Spannung" },
  { "lader_hv_strom",           "Laden/Lader_HV_Strom" },
  { "lader_leistungsgrenze",    "Laden/Lader_Grenze" },
  // Klima
  { "klimatisierung",           "Klima/Standklimatisierung" },
  { "klimakompressor",          "Klima/Kompressor" },
  { "klimakompressor_leistung", "Klima/Kompressor_Leistung" },
  { "klima_aus",                "Klima/Klima_aus" },
  // Reifen
  { "reifen_vl",                "Reifen/Druck_VL" },
  { "reifen_vr",                "Reifen/Druck_VR" },
  { "reifen_hl",                "Reifen/Druck_HL" },
  { "reifen_hr",                "Reifen/Druck_HR" },
  { "reifen_soll_vl",           "Reifen/Soll_VL" },
  { "reifen_soll_vr",           "Reifen/Soll_VR" },
  { "reifen_soll_hl",           "Reifen/Soll_HL" },
  { "reifen_soll_hr",           "Reifen/Soll_HR" },
  { "reifentemp_vl",            "Reifen/Temperatur_VL" },
  { "reifentemp_vr",            "Reifen/Temperatur_VR" },
  { "reifentemp_hl",            "Reifen/Temperatur_HL" },
  { "reifentemp_hr",            "Reifen/Temperatur_HR" },
  { "reifensensor_vl",          "Reifen/Sensorbatterie_VL" },
  { "reifensensor_vr",          "Reifen/Sensorbatterie_VR" },
  { "reifensensor_hl",          "Reifen/Sensorbatterie_HL" },
  { "reifensensor_hr",          "Reifen/Sensorbatterie_HR" },
  // Tueren und Klappen (K-CAN-Modul), true = offen
  { "tuer_vl",                  "Tueren/Vorne_Links_offen" },
  { "tuer_vr",                  "Tueren/Vorne_Rechts_offen" },
  { "tuer_hl",                  "Tueren/Hinten_Links_offen" },
  { "tuer_hr",                  "Tueren/Hinten_Rechts_offen" },
  { "klappe_vorn",              "Tueren/Fronthaube_offen" },
  { "klappe_hinten",            "Tueren/Heckklappe_offen" },
  // Adapter
  { "status",                   "System/Adapter_Status" },
  { "can_aktiv",                "System/Auto_antwortet" },
  { "can_bus",                  "System/CAN_Controller" },
  { "display",                  "System/Display_verbunden" },
  { "kcan_modul",               "System/KCAN_Modul_verbunden" },
  { "zuletzt",                  "System/Letzte_Abfrage" },
  { "fernbefehl",               "System/Letzter_Fernbefehl" },
  { "letzter_tiefschlaf",       "System/Letzter_Tiefschlaf" },
  { "schlafgrund",              "System/Schlafgrund" },
  { "rssi",                     "System/WLAN_Signal" },
  { "ip",                       "System/IP" },
  { "uptime",                   "System/Laufzeit" },
  // Befehle (Taster: true = ausloesen, springt auf false zurueck)
  { "entriegeln",               "Ansteuern/Entriegeln" },
  { "verriegeln",               "Ansteuern/Verriegeln" },
  { "klimatisieren",            "Ansteuern/Klimatisieren" },
  { "lichthupe",                "Ansteuern/Lichthupe" },
};
static const int MQTT_TOPIC_COUNT = sizeof(MQTT_TOPICS) / sizeof(MQTT_TOPICS[0]);

// Unbekannter Schluessel: unveraendert (faellt im Test auf)
static inline const char *mqtt_topic(const char *key) {
  for (int i = 0; i < MQTT_TOPIC_COUNT; i++)
    if (!strcmp(MQTT_TOPICS[i].key, key)) return MQTT_TOPICS[i].topic;
  return key;
}
