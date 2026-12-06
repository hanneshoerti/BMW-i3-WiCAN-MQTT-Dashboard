/*
 * i3_protocol.cpp - siehe i3_protocol.h
 *
 * Alle Umrechnungen sind gegen einen Mitschnitt der App "electrified" und
 * deren Anzeige geprueft (BMW i3 94 Ah, Baujahr 2017). Beispielwerte stehen
 * jeweils im Kommentar.
 */
#include "i3_protocol.h"
#include <string.h>

const ValDef I3_VALS[V_COUNT] = {
  // key              Deutsch                             English                       Einheit  device_class   Icon                          Nk  Diag
  { "soc",            "Ladezustand",                      "State of charge",            "%",   "battery",     nullptr,                      1, false },
  { "soc_hv",         "Ladezustand HV-Batterie (brutto)", "HV battery SOC (gross)",     "%",   "battery",     nullptr,                      1, false },
  { "soc_max",        "SOC-Fenster oben",                 "SOC window max",             "%",   nullptr,       "mdi:arrow-collapse-up",      1, true  },
  { "soc_min",        "SOC-Fenster unten",                "SOC window min",             "%",   nullptr,       "mdi:arrow-collapse-down",    1, true  },
  { "spannung",       "HV-Spannung",                      "HV voltage",                 "V",   "voltage",     nullptr,                      1, false },
  { "strom",          "HV-Strom",                         "HV current",                 "A",   "current",     nullptr,                      2, false },
  { "leistung",       "HV-Leistung",                      "HV power",                   "kW",  "power",       nullptr,                      2, false },
  { "temp_min",       "Batterietemperatur min",           "Battery temperature min",    "°C",  "temperature", nullptr,                      1, true  },
  { "temp_max",       "Batterietemperatur max",           "Battery temperature max",    "°C",  "temperature", nullptr,                      1, true  },
  { "temp_avg",       "Batterietemperatur",               "Battery temperature",        "°C",  "temperature", nullptr,                      1, false },
  { "zelle_min",      "Zellspannung min",                 "Cell voltage min",           "V",   "voltage",     nullptr,                      3, true  },
  { "zelle_max",      "Zellspannung max",                 "Cell voltage max",           "V",   "voltage",     nullptr,                      3, true  },
  { "zelle_avg",      "Zellspannung",                     "Cell voltage",               "V",   "voltage",     nullptr,                      3, false },
  { "kapazitaet",     "Kapazität",                        "Capacity",                   "Ah",  nullptr,       "mdi:battery-high",           2, false },
  { "kapazitaet_min", "Kapazität min (Zelle)",            "Capacity min (cell)",        "Ah",  nullptr,       "mdi:battery-low",            2, true  },
  { "kapazitaet_max", "Kapazität max (Zelle)",            "Capacity max (cell)",        "Ah",  nullptr,       "mdi:battery-high",           2, true  },
  { "soh",            "Batteriegesundheit (SOH)",         "State of health",            "%",   nullptr,       "mdi:battery-heart-variant",  0, false },
  { "reichweite",     "Reichweite",                       "Range",                      "km",  "distance",    nullptr,                      0, false },
  { "aussentemp",     "Außentemperatur",                  "Outside temperature",        "°C",  "temperature", nullptr,                      1, false },
  { "ac_spannung",    "AC-Spannung (Phase 1)",            "AC voltage (phase 1)",       "V",   "voltage",     nullptr,                      0, false },
  { "ac_strom",       "AC-Ladestrom (Phase 1)",           "AC current (phase 1)",       "A",   "current",     nullptr,                      1, false },
  { "ac_leistung",    "AC-Ladeleistung",                  "AC charging power",          "kW",  "power",       nullptr,                      2, false },
  { "restladezeit",   "Restladezeit",                     "Remaining charge time",      "min", "duration",    nullptr,                      0, false },
  { "ladestatus",     "Ladestatus (roh)",                 "Charging state (raw)",       nullptr, nullptr,     "mdi:ev-station",             0, true  },
  { "reichweite_comfort",   "Reichweite Comfort",         "Range Comfort",              "km",  "distance",    nullptr,                      0, false },
  { "reichweite_ecopro",    "Reichweite ECO PRO",         "Range ECO PRO",              "km",  "distance",    nullptr,                      0, false },
  { "reichweite_ecoproplus","Reichweite ECO PRO+",        "Range ECO PRO+",             "km",  "distance",    nullptr,                      0, false },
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
  { "Ladestatus",      ECU_LADER, 0xDF25, K_CHG,  false },
  { "AC-Spannung",     ECU_LADER, 0xDE86, K_CHG,  false },
  { "AC-Strom",        ECU_LADER, 0xDE87, K_CHG,  false },
  { "Restladezeit",    ECU_LIM,   0xDE6E, K_CHG,  false },
  { "Kombi D107",      ECU_KOMBI, 0xD107, K_RAW,  false },
  { "Lader DE84",      ECU_LADER, 0xDE84, K_RAW,  false },
  { "Lader DFBB",      ECU_LADER, 0xDFBB, K_RAW,  false },
};
const int I3_REQ_COUNT = sizeof(I3_REQS) / sizeof(I3_REQS[0]);

static inline uint16_t u16(const uint8_t *p, int i) { return (uint16_t)((p[i] << 8) | p[i + 1]); }
static inline int16_t s16(const uint8_t *p, int i) { return (int16_t)u16(p, i); }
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
    case 0xDFA0:  // 41 Bytes: Kapazitaet min/max/Mittel (/100 Ah), Zellspannung min/max/Mittel (/10000 V), ...
      if (!need(15)) return false;
      out(V_CAP_MIN, u16(p, 3) / 100.0f);
      out(V_CAP_MAX, u16(p, 5) / 100.0f);
      out(V_CAP, u16(p, 7) / 100.0f);
      out(V_C_AVG, u16(p, 13) / 10000.0f);
      return true;
    case 0x6335:  // 62 63 35 00 00 00 56 -> 86 %
      if (!need(7)) return false;
      out(V_SOH, (float)s32(p, 3));
      return true;
    case 0x420C:  // 62 42 0C 00 91 00 85 00 91 00 91 -> Kombi 145, Comfort 133, ECO PRO 145, ECO PRO+ 145
      // Wert 1 = Anzeige im Kombi (aktueller Fahrmodus, vom Besitzer bestaetigt),
      // Werte 2-4 = Comfort / ECO PRO / ECO PRO+ (Zuordnung vermutet)
      if (!need(11)) return false;
      out(V_RANGE, (float)u16(p, 3));
      out(V_RANGE_COMFORT, (float)u16(p, 5));
      out(V_RANGE_ECOPRO, (float)u16(p, 7));
      out(V_RANGE_ECOPROPLUS, (float)u16(p, 9));
      return true;
    case 0xD112:  // 62 D1 12 44 44 -> 0x44 / 2 - 40 = -6,0 °C
      if (!need(4)) return false;
      out(V_OUT_T, p[3] / 2.0f - 40.0f);
      return true;
    case 0xDF25:  // 62 DF 25 01 -> 1 = laedt ("CHARGING"), 0 = laedt nicht ("NOCHARGING")
      if (!need(4)) return false;
      out(V_CHG_STATE, (float)p[3]);
      return true;
    case 0xDE86:  // 62 DE 86 00 E6 ... -> 230 V an Phase 1 (0 ohne Ladekabel)
      if (!need(5)) return false;
      out(V_AC_VOLT, (float)u16(p, 3));
      return true;
    case 0xDE87:  // 62 DE 87 00 3B ... -> 5,9 A an Phase 1
      if (!need(5)) return false;
      out(V_AC_CURR, u16(p, 3) / 10.0f);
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
