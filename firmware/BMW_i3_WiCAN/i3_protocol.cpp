/*
 * i3_protocol.cpp - siehe i3_protocol.h
 *
 * Die Umrechnungen sind gegen einen Mitschnitt der App "electrified" und
 * deren Anzeige geprueft (BMW i3 94 Ah, Baujahr 2017). Beispielwerte stehen
 * jeweils im Kommentar.
 *
 * Quellen und Pruefstand der einzelnen Kennungen: docs/protocol.md.
 */
#include "i3_protocol.h"
#include <string.h>

const ValDef I3_VALS[V_COUNT] = {
  // key              Deutsch                             English                       Einheit  device_class   Icon                          Nk  Diag   Binaer
  { "soc",            "Ladezustand",                      "State of charge",            "%",   "battery",     nullptr,                      1, false, false },
  { "soc_hv",         "Ladezustand HV-Batterie (brutto)", "HV battery SOC (gross)",     "%",   "battery",     nullptr,                      1, false, false },
  { "soc_max",        "SOC-Fenster oben",                 "SOC window max",             "%",   nullptr,       "mdi:arrow-collapse-up",      1, true,  false },
  { "soc_min",        "SOC-Fenster unten",                "SOC window min",             "%",   nullptr,       "mdi:arrow-collapse-down",    1, true,  false },
  { "spannung",       "HV-Spannung",                      "HV voltage",                 "V",   "voltage",     nullptr,                      1, false, false },
  { "strom",          "HV-Strom",                         "HV current",                 "A",   "current",     nullptr,                      2, false, false },
  { "leistung",       "HV-Leistung",                      "HV power",                   "kW",  "power",       nullptr,                      2, false, false },
  { "temp_min",       "Batterietemperatur min",           "Battery temperature min",    "°C",  "temperature", nullptr,                      1, true,  false },
  { "temp_max",       "Batterietemperatur max",           "Battery temperature max",    "°C",  "temperature", nullptr,                      1, true,  false },
  { "temp_avg",       "Batterietemperatur",               "Battery temperature",        "°C",  "temperature", nullptr,                      1, false, false },
  { "zelle_min",      "Zellspannung min",                 "Cell voltage min",           "V",   "voltage",     nullptr,                      3, true,  false },
  { "zelle_max",      "Zellspannung max",                 "Cell voltage max",           "V",   "voltage",     nullptr,                      3, true,  false },
  { "zelle_avg",      "Zellspannung",                     "Cell voltage",               "V",   "voltage",     nullptr,                      3, false, false },
  { "kapazitaet",     "Kapazität",                        "Capacity",                   "Ah",  nullptr,       "mdi:battery-high",           2, false, false },
  { "kapazitaet_min", "Kapazität min (Zelle)",            "Capacity min (cell)",        "Ah",  nullptr,       "mdi:battery-low",            2, true,  false },
  { "kapazitaet_max", "Kapazität max (Zelle)",            "Capacity max (cell)",        "Ah",  nullptr,       "mdi:battery-high",           2, true,  false },
  { "soh",            "Batteriegesundheit (SOH)",         "State of health",            "%",   nullptr,       "mdi:battery-heart-variant",  0, false, false },
  { "reichweite",     "Reichweite (max., ECO PRO+)",      "Range (max., ECO PRO+)",     "km",  "distance",    nullptr,                      0, false, false },
  { "aussentemp",     "Außentemperatur",                  "Outside temperature",        "°C",  "temperature", nullptr,                      1, false, false },
  { "ac_spannung",    "AC-Spannung (Phase 1)",            "AC voltage (phase 1)",       "V",   "voltage",     nullptr,                      0, false, false },
  { "ac_strom",       "AC-Ladestrom (Phase 1)",           "AC current (phase 1)",       "A",   "current",     nullptr,                      1, false, false },
  { "ac_leistung",    "AC-Ladeleistung",                  "AC charging power",          "kW",  "power",       nullptr,                      2, false, false },
  { "restladezeit",   "Restladezeit",                     "Remaining charge time",      "min", "duration",    nullptr,                      0, false, false },
  { "ladestatus",     "Ladestatus (roh)",                 "Charging state (raw)",       nullptr, nullptr,     "mdi:ev-station",             0, true,  false },
  { "reichweite_kombi",     "Reichweite im Tacho",        "Range in cluster",           "km",  "distance",    nullptr,                      0, false, false },
  { "reichweite_comfort",   "Reichweite Comfort",         "Range Comfort",              "km",  "distance",    nullptr,                      0, false, false },
  { "reichweite_ecopro",    "Reichweite ECO PRO",         "Range ECO PRO",              "km",  "distance",    nullptr,                      0, false, false },
  { "reichweite_ecoproplus","Reichweite ECO PRO+",        "Range ECO PRO+",             "km",  "distance",    nullptr,                      0, false, false },
  // Laden: Phase 2/3, Hochvoltseite des Laders, Netz, Wallbox
  { "ac_spannung_2",  "AC-Spannung (Phase 2)",            "AC voltage (phase 2)",       "V",   "voltage",     nullptr,                      0, false, false },
  { "ac_spannung_3",  "AC-Spannung (Phase 3)",            "AC voltage (phase 3)",       "V",   "voltage",     nullptr,                      0, false, false },
  { "ac_strom_2",     "AC-Ladestrom (Phase 2)",           "AC current (phase 2)",       "A",   "current",     nullptr,                      1, false, false },
  { "ac_strom_3",     "AC-Ladestrom (Phase 3)",           "AC current (phase 3)",       "A",   "current",     nullptr,                      1, false, false },
  { "lader_hv_spannung", "Lader HV-Spannung",             "Charger HV voltage",         "V",   "voltage",     nullptr,                      1, true,  false },
  { "lader_hv_strom", "Lader HV-Strom",                   "Charger HV current",         "A",   "current",     nullptr,                      1, true,  false },
  { "netzfrequenz",   "Netzfrequenz",                     "Grid frequency",             "Hz",  "frequency",   nullptr,                      2, true,  false },
  { "lader_leistungsgrenze", "Lader Leistungsgrenze",     "Charger power limit",        "%",   nullptr,       "mdi:speedometer-medium",     0, true,  false },
  { "wallbox",        "Wallbox verbunden",                "Charging station connected", nullptr, "plug",      nullptr,                      0, false, true },
  { "wallbox_strom",  "Wallbox erlaubt",                  "Charging station allows",    "A",   "current",     nullptr,                      0, false, false },
  // Karosserie und Innenraum (1 = offen; "entriegelt" 1 = entriegelt, wie in Home Assistant)
  { "tuer_fahrer",    "Tür Fahrer",                       "Driver door",                nullptr, "door",      nullptr,                      0, false, true },
  { "tuer_beifahrer", "Tür Beifahrer",                    "Passenger door",             nullptr, "door",      nullptr,                      0, false, true },
  { "tuer_fahrer_hinten",    "Tür hinten Fahrerseite",    "Rear door driver side",      nullptr, "door",      nullptr,                      0, false, true },
  { "tuer_beifahrer_hinten", "Tür hinten Beifahrerseite", "Rear door passenger side",   nullptr, "door",      nullptr,                      0, false, true },
  { "frontklappe",    "Frontklappe",                      "Front lid",                  nullptr, "opening",   "mdi:car-select",             0, false, true },
  { "heckklappe",     "Heckklappe",                       "Tailgate",                   nullptr, "opening",   "mdi:car-back",               0, false, true },
  { "entriegelt",     "Zentralverriegelung",              "Central locking",            nullptr, "lock",      nullptr,                      0, false, true },
  { "verriegelung_code", "Zentralverriegelung (Code)",    "Central locking (code)",     nullptr, nullptr,     "mdi:lock-question",          0, true,  false },
  { "innentemp",      "Innentemperatur",                  "Cabin temperature",          "°C",  "temperature", nullptr,                      0, false, false },
  { "kilometerstand", "Kilometerstand",                   "Odometer",                   "km",  "distance",    "mdi:counter",                0, false, false },
  // Reifen (Steuergeraet 29; VL VR HL HR)
  { "reifen_vl",               "Reifendruck vorne links",         "Tire pressure front left",        "bar",       "pressure",        nullptr,                     2, false, false },
  { "reifen_vr",               "Reifendruck vorne rechts",        "Tire pressure front right",       "bar",       "pressure",        nullptr,                     2, false, false },
  { "reifen_hl",               "Reifendruck hinten links",        "Tire pressure rear left",         "bar",       "pressure",        nullptr,                     2, false, false },
  { "reifen_hr",               "Reifendruck hinten rechts",       "Tire pressure rear right",        "bar",       "pressure",        nullptr,                     2, false, false },
  { "reifen_soll_vl",          "Solldruck vorne links",           "Target pressure front left",      "bar",       "pressure",        nullptr,                     2, true,  false },
  { "reifen_soll_vr",          "Solldruck vorne rechts",          "Target pressure front right",     "bar",       "pressure",        nullptr,                     2, true,  false },
  { "reifen_soll_hl",          "Solldruck hinten links",          "Target pressure rear left",       "bar",       "pressure",        nullptr,                     2, true,  false },
  { "reifen_soll_hr",          "Solldruck hinten rechts",         "Target pressure rear right",      "bar",       "pressure",        nullptr,                     2, true,  false },
  { "reifentemp_vl",           "Reifentemperatur vorne links",    "Tire temperature front left",     "°C",        "temperature",     nullptr,                     0, true,  false },
  { "reifentemp_vr",           "Reifentemperatur vorne rechts",   "Tire temperature front right",    "°C",        "temperature",     nullptr,                     0, true,  false },
  { "reifentemp_hl",           "Reifentemperatur hinten links",   "Tire temperature rear left",      "°C",        "temperature",     nullptr,                     0, true,  false },
  { "reifentemp_hr",           "Reifentemperatur hinten rechts",  "Tire temperature rear right",     "°C",        "temperature",     nullptr,                     0, true,  false },
  { "reifensensor_vl",         "Sensorbatterie vorne links",      "Sensor battery front left",       "Monate",    nullptr,           "mdi:battery-clock",         0, true,  false },
  { "reifensensor_vr",         "Sensorbatterie vorne rechts",     "Sensor battery front right",      "Monate",    nullptr,           "mdi:battery-clock",         0, true,  false },
  { "reifensensor_hl",         "Sensorbatterie hinten links",     "Sensor battery rear left",        "Monate",    nullptr,           "mdi:battery-clock",         0, true,  false },
  { "reifensensor_hr",         "Sensorbatterie hinten rechts",    "Sensor battery rear right",       "Monate",    nullptr,           "mdi:battery-clock",         0, true,  false },
  // Verbrauch (Kombi)
  { "nebenverbraucher",        "Nebenverbraucher",                "Auxiliary consumers",             "kW",        "power",           nullptr,                     2, false, false },
  { "verbrauch_reichweite",    "Verbrauch (Basis Reichweite)",    "Consumption (range basis)",       "kWh/100km", "energy_distance", nullptr,                     1, false, false },
  { "verbrauch_fahrt",         "Ø-Verbrauch (Fahrt)",             "Avg. consumption (trip)",         "kWh/100km", "energy_distance", nullptr,                     1, false, false },
  { "tempo_fahrt",             "Ø-Geschwindigkeit (Fahrt)",       "Avg. speed (trip)",               "km/h",      "speed",           nullptr,                     1, true,  false },
  { "verbrauch_reset",         "Ø-Verbrauch (seit Reset)",        "Avg. consumption (since reset)",  "kWh/100km", "energy_distance", nullptr,                     1, false, false },
  { "tempo_reset",             "Ø-Geschwindigkeit (seit Reset)",  "Avg. speed (since reset)",        "km/h",      "speed",           nullptr,                     1, true,  false },
  // Akku-Alterung (aus DFA0)
  { "widerstand_min",          "Zell-Innenwiderstand min (Faktor)", "Cell resistance min (factor)",    nullptr,     nullptr,           "mdi:omega",                 3, true,  false },
  { "widerstand_max",          "Zell-Innenwiderstand max (Faktor)", "Cell resistance max (factor)",    nullptr,     nullptr,           "mdi:omega",                 3, true,  false },
  { "widerstand",              "Zell-Innenwiderstand (Faktor)",   "Cell resistance (factor)",        nullptr,     nullptr,           "mdi:omega",                 3, false, false },
  { "alterungsfaktor",         "Alterungsfaktor",                 "Aging factor",                    nullptr,     nullptr,           "mdi:battery-clock-outline", 3, false, false },
  { "zell_soc_min",            "Zell-SOC min",                    "Cell SOC min",                    "%",         nullptr,           "mdi:battery-low",           1, true,  false },
  { "zell_soc_max",            "Zell-SOC max",                    "Cell SOC max",                    "%",         nullptr,           "mdi:battery-high",          1, true,  false },
  { "zell_soc",                "Zell-SOC Mittel",                 "Cell SOC avg",                    "%",         nullptr,           "mdi:battery-medium",        1, true,  false },
  { "ruhespannung_min",        "Ruhespannung min (Zelle)",        "Open-circuit voltage min (cell)", "V",         "voltage",         nullptr,                     3, true,  false },
  { "ruhespannung_max",        "Ruhespannung max (Zelle)",        "Open-circuit voltage max (cell)", "V",         "voltage",         nullptr,                     3, true,  false },
  { "ruhespannung",            "Ruhespannung (Zelle)",            "Open-circuit voltage (cell)",     "V",         "voltage",         nullptr,                     3, true,  false },
  // Weitere, noch ungepruefte Werte (Seite "Mehr Werte")
  { "geschwindigkeit",         "Geschwindigkeit",                 "Speed",                           "km/h",      "speed",           nullptr,                     1, true,  false },
  { "parkbremse",              "Parkbremse",                      "Parking brake",                   nullptr,     nullptr,           "mdi:car-brake-parking",     0, true,  true },
  { "klimakompressor",         "Klimakompressor (Status)",        "A/C compressor (state)",          nullptr,     nullptr,           "mdi:air-conditioner",       0, true,  false },
  { "klimakompressor_leistung", "Klimakompressor Leistung",        "A/C compressor power",            "%",         nullptr,           "mdi:air-conditioner",       0, true,  false },
  { "klima_aus",               "Klima aus",                       "Climate off",                     nullptr,     nullptr,           "mdi:fan-off",               0, true,  true },
  { "ladekabel",               "Ladekabel verbunden",             "Charging cable connected",        nullptr,     "plug",            nullptr,                     0, true,  true },
  { "fahrbereit",              "Fahrbereit",                      "Ready to drive",                  nullptr,     "running",         nullptr,                     0, true,  true },
  { "ladekabel_strom",         "Ladekabel belastbar bis",         "Charging cable rating",           "A",         "current",         nullptr,                     0, true,  false },
  { "ladestecker",             "Ladestecker (Status)",            "Charging plug (state)",           nullptr,     nullptr,           "mdi:ev-plug-type2",         0, true,  false },
  { "motortemp_1",             "Motortemperatur 1",               "Motor temperature 1",             "°C",        "temperature",     nullptr,                     0, true,  false },
  { "motortemp_2",             "Motortemperatur 2",               "Motor temperature 2",             "°C",        "temperature",     nullptr,                     0, true,  false },
};

const ReqDef I3_REQS[] = {
  // Name              Steuergeraet DID     Art     primaer
  { "SOC",             ECU_SME,   0xDDBC, K_FAST, true  },
  { "Spannung",        ECU_SME,   0xDD68, K_LIVE, false },
  { "Strom",           ECU_SME,   0xDD69, K_LIVE, false },
  { "SOC HV",          ECU_SME,   0xDDC4, K_FAST, false },
  { "Temperatur",      ECU_SME,   0xDDC0, K_FAST, false },
  { "Zellspannung",    ECU_SME,   0xDDBF, K_FAST, false },
  { "Kapazitaet",      ECU_SME,   0xDFA0, K_SLOW, false },
  { "SOH",             ECU_SME,   0x6335, K_SLOW, false },
  { "Reichweite",      ECU_KOMBI, 0x420C, K_SLOW, false },
  { "Aussentemp",      ECU_KOMBI, 0xD112, K_SLOW, false },
  { "Kilometerstand",  ECU_KOMBI, 0xD10D, K_SLOW, false },
  { "Tueren",          ECU_KAROS, 0xDCDD, K_FAST, false },
  { "Innentemp",       ECU_KLIMA, 0xD85C, K_SLOW, false },
  { "Ladestatus",      ECU_LADER, 0xDF25, K_CHG,  false },
  { "AC-Spannung",     ECU_LADER, 0xDE86, K_CHG,  false },
  { "AC-Strom",        ECU_LADER, 0xDE87, K_CHG,  false },
  { "Netz",            ECU_LADER, 0xDE84, K_CHG,  false },
  { "Pilotsignal",     ECU_BUCHSE, 0xDEF6, K_CHG, false },
  { "Restladezeit",    ECU_LIM,   0xDE6E, K_CHG,  false },
  { "Verbrauch",       ECU_KOMBI, 0xD111, K_SLOW, false },
  { "Bordcomputer",    ECU_KOMBI, 0xD129, K_SLOW, false },
  { "BC seit Reset",   ECU_KOMBI, 0xD12A, K_SLOW, false },
  { "Geschwindigkeit", ECU_KOMBI, 0xD107, K_SLOW, false },
  { "Reifen VL",       ECU_DSC,   0xDC98, K_SLOW, false },
  { "Reifen VR",       ECU_DSC,   0xDC99, K_SLOW, false },
  { "Reifen HL",       ECU_DSC,   0xDC9A, K_SLOW, false },
  { "Reifen HR",       ECU_DSC,   0xDC9B, K_SLOW, false },
  { "Parkbremse",      ECU_BDC,   0xD130, K_SLOW, false },
  { "Klimakompressor", ECU_BDC,   0xD906, K_SLOW, false },
  { "Klima aus",       ECU_KLIMA, 0xD92C, K_SLOW, false },
  { "Motortemperatur", ECU_LIM,   0xDEA6, K_SLOW, false },
  { "Ladeverbindung",  ECU_LIM,   0xDE00, K_CHG,  false },
  { "Ladekabel",       ECU_BUCHSE, 0xDEF5, K_CHG, false },
  { "Lader DFBB",      ECU_LADER, 0xDFBB, K_RAW,  false },
};
const int I3_REQ_COUNT = sizeof(I3_REQS) / sizeof(I3_REQS[0]);
static_assert(sizeof(I3_REQS) / sizeof(I3_REQS[0]) <= I3_MAX_REQS, "I3_MAX_REQS erhoehen");

static inline uint16_t u16(const uint8_t *p, int i) { return (uint16_t)((p[i] << 8) | p[i + 1]); }
static inline int16_t s16(const uint8_t *p, int i) { return (int16_t)u16(p, i); }
static inline uint16_t u16le(const uint8_t *p, int i) { return (uint16_t)(p[i] | (p[i + 1] << 8)); }   // Reifendruck: Little Endian
static inline int32_t s32(const uint8_t *p, int i) {
  return (int32_t)(((uint32_t)p[i] << 24) | ((uint32_t)p[i + 1] << 16) | ((uint32_t)p[i + 2] << 8) | p[i + 3]);
}

bool i3_decode(int req_index, const uint8_t *p, int len, i3_value_sink_t sink, void *ctx) {
  if (req_index < 0 || req_index >= I3_REQ_COUNT || !p || len < 3) return false;
  const ReqDef &r = I3_REQS[req_index];
  if (p[0] != 0x62 || p[1] != (r.did >> 8) || p[2] != (r.did & 0xFF)) return false;

  auto need = [&](int n) { return len >= n; };
  auto out = [&](int id, float v) { if (sink) sink(id, v, ctx); };

  switch (r.did) {
    case 0xDDBC:  // 62 DD BC 03 DB 03 4F 00 6E -> 98,7 % / 84,7 / 11,0
      if (!need(9)) return false;
      out(V_SOC, u16(p, 3) / 10.0f);
      out(V_SOC_MAX, u16(p, 5) / 10.0f);
      out(V_SOC_MIN, u16(p, 7) / 10.0f);
      return true;
    case 0xDD68:  // 62 DD 68 98 50 -> 389,92 V
      if (!need(5)) return false;
      out(V_VOLT, u16(p, 3) / 100.0f);
      return true;
    case 0xDD69:  // 62 DD 69 FF FF FE 87 -> -3,77 A (negativ = Entladung)
      if (!need(7)) return false;
      out(V_CURR, s32(p, 3) / 100.0f);
      return true;
    case 0xDDC4:  // 62 DD C4 1F B8 01 -> 81,2 %
      if (!need(5)) return false;
      out(V_SOC_HV, u16(p, 3) / 100.0f);
      return true;
    case 0xDDC0:  // 62 DD C0 FE 0D FE D5 FE 90 -> min -5,0 / max -3,0 / Mittel -3,7 °C
      if (!need(9)) return false;
      out(V_T_MIN, s16(p, 3) / 100.0f);
      out(V_T_MAX, s16(p, 5) / 100.0f);
      out(V_T_AVG, s16(p, 7) / 100.0f);
      return true;
    case 0xDDBF:  // 62 DD BF 0F DB 0F DF -> 4,059 / 4,063 V
      if (!need(7)) return false;
      out(V_C_MIN, u16(p, 3) / 1000.0f);
      out(V_C_MAX, u16(p, 5) / 1000.0f);
      return true;
    case 0xDFA0: {  // 41 Bytes: Kapazitaet min/max/Mittel (/100 Ah), Zellspannung min/max/Mittel (/10000 V), ...
      if (!need(15)) return false;
      out(V_CAP_MIN, u16(p, 3) / 100.0f);
      out(V_CAP_MAX, u16(p, 5) / 100.0f);
      out(V_CAP, u16(p, 7) / 100.0f);
      out(V_C_AVG, u16(p, 13) / 10000.0f);
      // Ab Byte 21 Innenwiderstand (Faktor) min/max/Mittel, Zell-SOC min/max/Mittel (/100 %),
      // Ruhespannung min/max/Mittel (/10000 V), ab Byte 39 Alterungsfaktor. FF FF = nicht verfuegbar.
      // Eigener Mitschnitt: Widerstand FF FF / FF FF / 23 44 (0,903), Zell-SOC 81,2 / 83,0 / 81,9 % (SOC HV 81,2),
      // Ruhespannung FF FF, Alterungsfaktor 23 44 (0,903)
      if (!need(41)) return true;
      auto opt = [&](int id, int i, float div) { if (u16(p, i) != 0xFFFF) out(id, u16(p, i) / div); };
      opt(V_RES_MIN, 21, 10000.0f);  opt(V_RES_MAX, 23, 10000.0f);  opt(V_RES_AVG, 25, 10000.0f);
      opt(V_CSOC_MIN, 27, 100.0f);   opt(V_CSOC_MAX, 29, 100.0f);   opt(V_CSOC_AVG, 31, 100.0f);
      opt(V_OCV_MIN, 33, 10000.0f);  opt(V_OCV_MAX, 35, 10000.0f);  opt(V_OCV_AVG, 37, 10000.0f);
      opt(V_AGE, 39, 10000.0f);
      return true;
    }
    case 0x6335:  // 62 63 35 00 00 00 56 -> 86 %
      if (!need(7)) return false;
      out(V_SOH, (float)s32(p, 3));
      return true;
    case 0x420C: {  // 62 42 0C 00 91 00 85 00 91 00 91 -> Kombi 145, Comfort 133, ECO PRO 145, ECO PRO+ 145
      // Wert 1 = Anzeige im Kombi (aktueller Fahrmodus, vom Besitzer bestaetigt),
      // Wert 2 = Comfort, Werte 3-4 = ECO PRO / ECO PRO+ (vermutet).
      // Hauptreichweite "reichweite" = hoechster Wert der Fahrmodi (= ECO PRO+), stimmt auch,
      // falls die Zuordnung von ECO PRO / ECO PRO+ anders sein sollte
      if (!need(11)) return false;
      out(V_RANGE_KOMBI, (float)u16(p, 3));
      out(V_RANGE_COMFORT, (float)u16(p, 5));
      out(V_RANGE_ECOPRO, (float)u16(p, 7));
      out(V_RANGE_ECOPROPLUS, (float)u16(p, 9));
      int mx = -1;
      for (int i = 5; i <= 9; i += 2)
        if (u16(p, i) < 1000 && u16(p, i) > mx) mx = u16(p, i);   // Platzhalter wie FF FF ignorieren
      if (mx >= 0) out(V_RANGE, (float)mx);
      return true;
    }
    case 0xD10D:  // 62 D1 0D 00 01 E8 14 ... -> 124948 km (zweimal derselbe Wert)
      if (!need(7)) return false;
      out(V_ODO, (float)(uint32_t)s32(p, 3));
      return true;
    case 0xDCDD: {  // 62 DC DD 00 00 00 00 00 00 02 02 ... (alles zu, verriegelt?)
      // u8[3..8]: Tuer Fahrer, Beifahrer, hinten Fahrer, hinten Beifahrer, Frontklappe, Heckklappe (0 zu, 1 offen)
      // u8[9]: Heckscheibe (beim i3 immer 2, nicht ausgewertet), u8[10]: Zentralverriegelung
      if (!need(11)) return false;
      static const int ids[] = { V_DOOR_FA, V_DOOR_BF, V_DOOR_FA_R, V_DOOR_BF_R, V_HOOD, V_TRUNK };
      for (int k = 0; k < 6; k++)
        if (p[3 + k] <= 1) out(ids[k], (float)p[3 + k]);   // andere Werte = ungueltig
      // Code 1 oder 2; 1 kam mit offener Heckklappe -> 1 = entriegelt,
      // 2 = verriegelt (vorlaeufig, am eigenen Auto noch zu pruefen)
      out(V_LOCK_CODE, (float)p[10]);
      if (p[10] == 1) out(V_UNLOCKED, 1.0f);
      else if (p[10] == 2) out(V_UNLOCKED, 0.0f);
      return true;
    }
    case 0xD111:  // 62 D1 11 00 00 06 A4 04 88 FF FF 3C 6F 00 2B -> Verbrauch 15,471 kWh/100 km, Nebenverbraucher 0,43 kW
      // u16[3..9]: Reichweiten (el. aktuell/max, Kraftstoff; nicht ausgewertet, Reichweite kommt aus 420C)
      if (!need(15)) return false;
      if (u16(p, 11) != 0xFFFF) out(V_CONS_RANGE, u16(p, 11) / 1000.0f);
      if (u16(p, 13) != 0xFFFF) out(V_AUX_KW, u16(p, 13) / 100.0f);
      return true;
    case 0xD129:  // 62 D1 29 00 96 0E 4C ... -> 15,0 kWh/100 km, 36,6 km/h
    case 0xD12A:  // 62 D1 2A 00 96 0E 4C ... -> seit Reset (gleiches Format)
      if (!need(7)) return false;
      if (u16(p, 3) != 0xFFFF) out(r.did == 0xD129 ? V_BC_CONS : V_BC_CONS_R, u16(p, 3) / 10.0f);
      if (u16(p, 5) != 0xFFFF) out(r.did == 0xD129 ? V_BC_SPEED : V_BC_SPEED_R, u16(p, 5) / 100.0f);
      return true;
    case 0xD107:  // 62 D1 07 00 00 -> 0 km/h
      if (!need(5)) return false;
      out(V_SPEED, u16(p, 3) / 10.0f);
      return true;
    case 0xDC98: case 0xDC99: case 0xDC9A: case 0xDC9B: {
      // 32 Bytes, z. B. 62 DC 98 78 05 4F 36 00 4D 08 0A D0 07 ... 05 00 -> 2,125 bar, 10 °C, Soll 2,0 bar, Batterie 5 Monate
      // Druck und Solldruck sind Little Endian (Byte 8-9, 11-12, /1000 bar), Temperatur Byte 10, Batterie Byte 18-19.
      // Die Sensoren senden nur beim Fahren. Ohne aktuellen Messwert kommen Platzhalter (am eigenen Auto
      // im Stand: 6,30 bar und 127 °C an allen Raedern) -> dann nur den Solldruck ausgeben.
      if (!need(20)) return false;
      int w = r.did - 0xDC98;   // 0 VL, 1 VR, 2 HL, 3 HR
      float tp = (int16_t)u16le(p, 8) / 1000.0f, ts = (int16_t)u16le(p, 11) / 1000.0f;
      float tt = (float)(int8_t)p[10];
      if (i3_val_plausible(V_TPS_FL + w, ts)) out(V_TPS_FL + w, ts);
      if (i3_val_plausible(V_TP_FL + w, tp)) {
        out(V_TP_FL + w, tp);
        if (p[10] != 0x7F && i3_val_plausible(V_TT_FL + w, tt)) out(V_TT_FL + w, tt);
        if (u16le(p, 18) != 0xFFFF) out(V_TPB_FL + w, (float)u16le(p, 18));
      }
      return true;
    }
    case 0xD130:  // Parkbremse
      if (!need(4)) return false;
      out(V_PARKBRAKE, p[3] ? 1.0f : 0.0f);
      return true;
    case 0xD906:  // Klimakompressor: u8[4] Status, u8[5] Leistung %
      if (!need(6)) return false;
      out(V_ACC_STAT, (float)p[4]);
      out(V_ACC_PWM, (float)p[5]);
      return true;
    case 0xD92C:  // Klima aus
      if (!need(4)) return false;
      out(V_HVAC_OFF, p[3] ? 1.0f : 0.0f);
      return true;
    case 0xDEA6:  // Motortemperatur 1 / 2: s16 x 39 / 2500 °C
      if (!need(7)) return false;
      out(V_EM_T1, s16(p, 3) * 39.0f / 2500.0f);
      out(V_EM_T2, s16(p, 5) * 39.0f / 2500.0f);
      return true;
    case 0xDE00:  // 62 DE 00 01 87 10 00 00 01 ... -> u8[6] Lader verbunden, u8[8] fahrbereit
      if (!need(9)) return false;
      out(V_CHG_CONN, p[6] ? 1.0f : 0.0f);
      out(V_READY, p[8] ? 1.0f : 0.0f);
      return true;
    case 0xDEF5:  // 62 DE F5 00 00 -> Stecker-Status, Kabel belastbar bis (A, FF = kein Kabel)
      if (!need(5)) return false;
      out(V_PLUG_ST, (float)p[3]);
      if (p[4] != 0xFF) out(V_CABLE_A, (float)p[4]);
      return true;
    case 0xD85C:  // 62 D8 5C 0C -> 12 °C
      if (!need(4)) return false;
      out(V_IN_T, (float)(int8_t)p[3]);
      return true;
    case 0xD112:  // 62 D1 12 44 44 -> 0x44 / 2 - 40 = -6,0 °C
      if (!need(4)) return false;
      out(V_OUT_T, p[3] / 2.0f - 40.0f);
      return true;
    case 0xDF25:  // 62 DF 25 01 -> 1 = laedt ("CHARGING"), 0 = laedt nicht ("NOCHARGING")
      if (!need(4)) return false;
      out(V_CHG_STATE, (float)p[3]);
      return true;
    case 0xDE86:  // 62 DE 86 00 E6 10 68 0F 42 8B 8B 00 00 00 00
      // u16[3] AC-Spannung Phase 1 (230 V, 0 ohne Ladekabel), u16[7]/10 HV-Spannung am Lader (390,6 V),
      // u8[9]/10 12 V des Laders (13,9 V, nicht ausgegeben: das misst der WiCAN selbst),
      // u16[11] / u16[13] Phase 2 / 3
      if (!need(5)) return false;
      out(V_AC_VOLT, (float)u16(p, 3));
      if (need(9)) out(V_CHG_HV_VOLT, u16(p, 7) / 10.0f);
      if (need(15)) {
        out(V_AC_VOLT2, (float)u16(p, 11));
        out(V_AC_VOLT3, (float)u16(p, 13));
      }
      return true;
    case 0xDE87:  // 62 DE 87 00 3B 00 3C 08 20 00 A0 08 20 00 00 00 00
      // u16[3]/10 AC-Strom Phase 1 (5,9 A), u16[7]/10 - 204,7 HV-Strom am Lader (3,3 A; 07 FF = 0),
      // u16[13]/10 / u16[15]/10 Phase 2 / 3. Offen: u16[5] (6,0 A, Sollstrom?), u16[9] (16,0 A, Maximum?)
      if (!need(5)) return false;
      out(V_AC_CURR, u16(p, 3) / 10.0f);
      if (need(9)) out(V_CHG_HV_CURR, u16(p, 7) / 10.0f - 204.7f);
      if (need(17)) {
        out(V_AC_CURR2, u16(p, 13) / 10.0f);
        out(V_AC_CURR3, u16(p, 15) / 10.0f);
      }
      return true;
    case 0xDE84:  // 62 DE 84 C7 00 01 5E 64 ... -> 49,75 Hz, Leistungsgrenze 100 % (ohne Kabel 00 = 0 Hz)
      if (!need(8)) return false;
      out(V_GRID_HZ, p[3] / 4.0f);
      out(V_CHG_DERATE, (float)p[7]);
      return true;
    case 0xDEF6:  // 62 DE F6 01 43 28 00 ... -> Pilotsignal an, 67 % Tastverhaeltnis, Wallbox erlaubt 40 A
      if (!need(6)) return false;
      out(V_PILOT_ON, p[3] ? 1.0f : 0.0f);
      out(V_PILOT_A, (float)p[5]);
      return true;
    case 0xDE6E: {  // 61 Bytes, Bytes 57-58: Restladezeit in min (00 E2 = 226 min), FF FD = keine Ladung
      if (!need(59)) return false;
      uint16_t m = u16(p, 57);
      out(V_CHG_REMAIN, m >= 0xFFF0 ? 0.0f : (float)m);
      return true;
    }
    default:
      return true;  // nur Rohdaten (K_RAW)
  }
}

int i3_val_group(int id) {
  if (id <= V_SOH || (id >= V_RES_MIN && id <= V_OCV_AVG)) return G_BATT;
  switch (id) {
    case V_RANGE: case V_RANGE_KOMBI: case V_RANGE_COMFORT: case V_RANGE_ECOPRO: case V_RANGE_ECOPROPLUS:
    case V_OUT_T: case V_ODO:
      return G_RANGE;
    case V_AUX_KW: case V_CONS_RANGE: case V_BC_CONS: case V_BC_SPEED: case V_BC_CONS_R: case V_BC_SPEED_R:
      return G_RANGE;
    case V_DOOR_FA: case V_DOOR_BF: case V_DOOR_FA_R: case V_DOOR_BF_R: case V_HOOD: case V_TRUNK:
    case V_UNLOCKED: case V_LOCK_CODE: case V_IN_T: case V_ACC_STAT: case V_ACC_PWM: case V_HVAC_OFF:
      return G_BODY;
    case V_SPEED: case V_PARKBRAKE: case V_READY: case V_EM_T1: case V_EM_T2:
      return G_DRIVE;
    default:
      break;
  }
  if (id >= V_TP_FL && id <= V_TPB_RR) return G_TIRES;
  return G_CHARGE;
}

bool i3_val_plausible(int id, float v) {
  if (id >= V_TP_FL && id <= V_TPS_RR) return v >= 0.5f && v <= 4.5f;   // Druck und Solldruck in bar
  if (id >= V_TT_FL && id <= V_TT_RR) return v >= -40.0f && v <= 120.0f && v != 127.0f;
  return true;
}

int i3_val_check(int id) {
  switch (id) {
    // mit electrified abgeglichen bzw. vom Besitzer bestaetigt
    case V_SOC: case V_SOC_HV: case V_SOC_MAX: case V_SOC_MIN: case V_VOLT: case V_CURR: case V_POWER:
    case V_T_MIN: case V_T_MAX: case V_T_AVG: case V_C_MIN: case V_C_MAX: case V_C_AVG:
    case V_CAP: case V_CAP_MIN: case V_CAP_MAX: case V_SOH: case V_OUT_T: case V_RANGE_KOMBI:
    case V_AC_VOLT: case V_AC_CURR: case V_AC_POWER: case V_CHG_REMAIN: case V_CHG_STATE:
      return C_CHECKED;
    // Umrechnung vermutet, passt zu unseren Mitschnitten
    case V_RANGE: case V_RANGE_COMFORT: case V_RANGE_ECOPRO: case V_RANGE_ECOPROPLUS:
    case V_CHG_HV_VOLT: case V_CHG_HV_CURR: case V_GRID_HZ: case V_CHG_DERATE:
    case V_CSOC_MIN: case V_CSOC_MAX: case V_CSOC_AVG:
      return C_PLAUSIBLE;
    default:
      return C_OPEN;
  }
}

void isotp_reset(IsoTpRx &s) {
  s.len = 0;
  s.got = 0;
  s.sn = 0;
  s.multi = false;
}

IsoTpResult isotp_feed(IsoTpRx &s, const uint8_t *d, int dlc) {
  if (dlc < 2 || d[0] != I3_TESTER_ADDR) return ISOTP_NONE;
  uint8_t type = d[1] >> 4;

  if (type == 0) {  // Single Frame
    int n = d[1] & 0x0F;
    if (n < 1 || n > dlc - 2) return ISOTP_NONE;
    if (n >= 3 && d[2] == 0x7F && d[4] == 0x78) return ISOTP_PENDING;  // response pending
    memcpy(s.buf, d + 2, n);
    s.len = s.got = n;
    s.multi = false;
    return ISOTP_DONE;
  }
  if (type == 1) {  // First Frame
    if (dlc < 8) return ISOTP_NONE;
    int n = ((d[1] & 0x0F) << 8) | d[2];
    if (n < 7 || n > ISOTP_MAX) return ISOTP_ERROR;
    memcpy(s.buf, d + 3, 5);
    s.len = n;
    s.got = 5;
    s.sn = 1;
    s.multi = true;
    return ISOTP_FC_NEEDED;
  }
  if (type == 2) {  // Consecutive Frame
    if (!s.multi) return ISOTP_NONE;
    if ((d[1] & 0x0F) != s.sn) return ISOTP_ERROR;
    int n = s.len - s.got;
    if (n > 6) n = 6;
    if (n > dlc - 2) n = dlc - 2;
    memcpy(s.buf + s.got, d + 2, n);
    s.got += n;
    s.sn = (s.sn + 1) & 0x0F;
    if (s.got >= s.len) {
      s.multi = false;
      return ISOTP_DONE;
    }
    return ISOTP_NONE;
  }
  return ISOTP_NONE;  // Flow Control vom Steuergeraet o. ae.
}
