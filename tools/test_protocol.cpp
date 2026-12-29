/*
 * Test der Dekodierung gegen einen echten Mitschnitt (BMW i3 94 Ah, 2017)
 * ------------------------------------------------------------------------
 * Die Frames stammen aus einem Bluetooth-Mitschnitt der App "electrified"
 * (06.12.2026, ca. 15:05:50 - 15:06:02). Die erwarteten Werte zeigte die App
 * zur selben Zeit an.
 *
 * Dazu Beispielantworten anderer i3 aus OBDb (https://github.com/OBDb/BMW-i3, CC-BY-SA-4.0).
 *
 *   g++ -std=c++17 -I../firmware/BMW_i3_WiCAN test_protocol.cpp ../firmware/BMW_i3_WiCAN/i3_protocol.cpp -o t && ./t
 */
#include "i3_protocol.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct Case {
  const char *name;
  std::vector<std::string> frames;   // Daten der Frames vom Steuergeraet (je 8 Bytes, hex)
};

static std::vector<uint8_t> hex(const std::string &s) {
  std::vector<uint8_t> v;
  for (size_t i = 0; i + 1 < s.size();) {
    if (s[i] == ' ') { i++; continue; }
    v.push_back((uint8_t)strtol(s.substr(i, 2).c_str(), nullptr, 16));
    i += 2;
  }
  return v;
}

static float g_val[V_COUNT];
static bool g_have[V_COUNT];
static void sink(int id, float v, void *) { g_val[id] = v; g_have[id] = true; }

static int find_req(const char *name) {
  for (int i = 0; i < I3_REQ_COUNT; i++) if (!strcmp(I3_REQS[i].name, name)) return i;
  return -1;
}

int main() {
  const Case cases[] = {
    { "SOC",          { "F1 10 09 62 DD BC 03 DB", "F1 21 03 4F 00 6E FF FF" } },
    { "Spannung",     { "F1 03 7F 22 78 FF FF FF", "F1 05 62 DD 68 98 50 FF" } },
    { "Strom",        { "F1 10 07 62 DD 69 FF FF", "F1 21 FE 87 FF FF FF FF" } },
    { "SOC HV",       { "F1 06 62 DD C4 1F B8 01" } },
    { "Temperatur",   { "F1 10 09 62 DD C0 FE 0D", "F1 21 FE D5 FE 90 FF FF" } },
    { "Zellspannung", { "F1 10 07 62 DD BF 0F DB", "F1 21 0F DF FF FF FF FF" } },
    { "Kapazitaet",   { "F1 10 29 62 DF A0 21 9A", "F1 21 22 48 21 DB 9E 8D", "F1 22 9E B7 9E A3 FE 0D",
                        "F1 23 FE D5 FE 90 FF FF", "F1 24 FF FF 23 44 1F BB", "F1 25 20 6E 20 00 FF FF",
                        "F1 26 FF FF FF FF 23 44" } },
    { "SOH",          { "F1 10 07 62 63 35 00 00", "F1 21 00 56 FF FF FF FF" } },
    { "Reichweite",   { "F1 10 0B 62 42 0C 00 6C", "F1 21 00 66 00 66 00 A1" } },
    { "Aussentemp",   { "F1 05 62 D1 12 44 44 FF" } },
    // AC-Laden (06.12.2026 17:34, App: CHARGING, 230 V, 5,9 A, 1,4 kW, Ladeende 21:20)
    { "AC-Phasen",    { "F1 04 62 DF 25 01 FF FF" } },
    { "AC-Spannung",  { "F1 10 0F 62 DE 86 00 E6", "F1 21 10 68 0F 42 8B 8B", "F1 22 00 00 00 00 FF FF" } },
    { "AC-Strom",     { "F1 10 11 62 DE 87 00 3B", "F1 21 00 3C 08 20 00 A0", "F1 22 08 20 00 00 00 00" } },
    { "Restladezeit", { "F1 10 3D 62 DE 6E 01 00", "F1 21 00 00 BA 03 00 01", "F1 22 01 81 B0 00 A6 00",
                        "F1 23 02 02 13 00 07 00", "F1 24 00 00 00 00 19 0A", "F1 25 1F 32 14 0E 4B 1D",
                        "F1 26 BE 00 00 00 00 00", "F1 27 00 1E 50 00 E2 E6", "F1 28 06 00 00 5C D9 00",
                        "F1 29 05 9D 03 00 00 E2", "F1 2A 01 00 FF FF FF FF" } },
    // DE84 beim selben Ladevorgang (Antwort aus docs/protocol.md, in ISO-TP-Frames zerlegt)
    { "Netz",         { "F1 10 13 62 DE 84 C7 00", "F1 21 01 5E 64 00 00 00", "F1 22 00 02 00 00 00 00",
                        "F1 23 00 00 FF FF FF FF" } },
    // Beispielantworten anderer i3: Heckklappe offen + Code 1, Pilotsignal 40 A, 12 °C innen, 124948 km
    { "Pilotsignal",  { "F1 10 0A 62 DE F6 01 43", "F1 21 28 00 03 E8 57 FF" } },
    { "Innentemp",    { "F1 04 62 D8 5C 0C FF FF" } },
    { "Kilometerstand", { "F1 10 0B 62 D1 0D 00 01", "F1 21 E8 14 00 01 E8 14" } },
    { "Verbrauch",      { "F1 10 0F 62 D1 11 00 00", "F1 21 06 A4 04 88 FF FF", "F1 22 3C 6F 00 2B FF FF" } },
    { "Bordcomputer",   { "F1 10 0B 62 D1 29 00 96", "F1 21 0E 4C FF FD 03 D4" } },
    { "BC seit Reset",  { "F1 10 0D 62 D1 2A 00 9F", "F1 21 0D 7A 0D 2A FF 1F", "F1 22 27 0F FF FF FF FF" } },
    { "Reifen VL",      { "F1 10 20 62 DC 98 78 05", "F1 21 4F 36 00 4D 08 0A", "F1 22 D0 07 00 8C 49 00",
                          "F1 23 00 05 00 00 00 01", "F1 24 FF FF 19 03 00 FF", "F1 25 FF 00 00 FF FF FF" } },
    { "Ladeverbindung", { "F1 10 1C 62 DE 00 01 B2", "F1 21 10 00 00 01 01 00", "F1 22 58 0A 2D 07 D0 05",
                          "F1 23 D2 01 1D 00 0D 0E", "F1 24 14 01 0F 05 D0 FF" } },
    { "Ladekabel",      { "F1 05 62 DE F5 00 00 FF" } },
  };

  int errors = 0;
  for (const Case &c : cases) {
    int ri = find_req(c.name);
    if (ri < 0) { printf("FEHLT: %s\n", c.name); errors++; continue; }
    IsoTpRx rx;
    isotp_reset(rx);
    bool done = false, fc = false;
    for (const std::string &f : c.frames) {
      std::vector<uint8_t> d = hex(f);
      IsoTpResult r = isotp_feed(rx, d.data(), (int)d.size());
      if (r == ISOTP_FC_NEEDED) fc = true;
      if (r == ISOTP_ERROR) { printf("%s: ISO-TP-Fehler\n", c.name); errors++; }
      if (r == ISOTP_DONE) done = true;
    }
    if (!done) { printf("%s: Antwort nicht vollstaendig\n", c.name); errors++; continue; }
    if (c.frames.size() > 1 && !fc && c.frames[0].find("7F 22 78") == std::string::npos) {
      printf("%s: Flow Control nicht angefordert\n", c.name); errors++;
    }
    if (!i3_decode(ri, rx.buf, rx.len, sink, nullptr)) { printf("%s: Dekodierung abgelehnt\n", c.name); errors++; }
  }

  // Erwartete Werte laut App-Anzeige (gerundet wie dort)
  struct Exp { int id; float v; float tol; } exp[] = {
    { V_SOC, 98.7f, 0.05f },  { V_SOC_MAX, 84.7f, 0.05f }, { V_SOC_MIN, 11.0f, 0.05f },
    { V_VOLT, 390.0f, 0.5f }, { V_CURR, -3.77f, 0.005f },  { V_SOC_HV, 81.2f, 0.05f },
    { V_T_MIN, -5.0f, 0.05f }, { V_T_MAX, -3.0f, 0.05f },  { V_T_AVG, -3.7f, 0.05f },
    { V_C_MIN, 4.06f, 0.005f }, { V_C_MAX, 4.06f, 0.005f }, { V_C_AVG, 4.06f, 0.005f },
    { V_CAP, 86.7f, 0.05f },  { V_SOH, 86.0f, 0.01f },     { V_RANGE_KOMBI, 108.0f, 0.01f }, { V_RANGE_COMFORT, 102.0f, 0.01f },
    { V_RANGE_ECOPRO, 102.0f, 0.01f }, { V_RANGE_ECOPROPLUS, 161.0f, 0.01f }, { V_RANGE, 161.0f, 0.01f },
    { V_OUT_T, -6.0f, 0.01f },
    { V_AC_PHASES, 1.0f, 0.01f }, { V_CHG_KIND, 2.0f, 0.01f }, { V_CHG_STATE, 2.0f, 0.01f }, { V_AC_VOLT, 230.0f, 0.5f }, { V_AC_CURR, 5.9f, 0.01f },
    { V_CHG_REMAIN, 226.0f, 0.5f },   // 17:34 + 226 min = 21:20
    // Weitere Werte desselben Ladevorgangs (nicht in der App, aber plausibel: HV 390 V, ~1,3 kW am Akku)
    { V_CHG_HV_VOLT, 390.6f, 0.05f }, { V_CHG_HV_CURR, 3.3f, 0.05f },
    { V_AC_VOLT2, 0.0f, 0.01f }, { V_AC_VOLT3, 0.0f, 0.01f }, { V_AC_CURR2, 0.0f, 0.01f }, { V_AC_CURR3, 0.0f, 0.01f },
    { V_GRID_HZ, 49.75f, 0.01f }, { V_CHG_DERATE, 100.0f, 0.01f },
    // Beispielantworten anderer i3
    { V_PILOT_ON, 1.0f, 0.01f }, { V_PILOT_A, 40.0f, 0.01f },
    { V_IN_T, 12.0f, 0.01f }, { V_ODO, 124948.0f, 0.5f },
    { V_CONS_RANGE, 15.471f, 0.001f }, { V_AUX_KW, 0.43f, 0.001f },
    { V_BC_CONS, 15.0f, 0.01f }, { V_BC_SPEED, 36.6f, 0.01f }, { V_BC_CONS_R, 15.9f, 0.01f }, { V_BC_SPEED_R, 34.5f, 0.01f },
    { V_TP_FL, 2.125f, 0.001f }, { V_TPS_FL, 2.0f, 0.001f }, { V_TT_FL, 10.0f, 0.01f }, { V_TPB_FL, 5.0f, 0.01f },
    { V_CHG_CONN, 0.0f, 0.01f }, { V_READY, 1.0f, 0.01f }, { V_PLUG_ST, 0.0f, 0.01f }, { V_CABLE_A, 0.0f, 0.01f },
    // Eigener Mitschnitt DFA0: Zell-SOC passt zum SOC HV (81,2 %), Widerstand 0,903, Alterungsfaktor 90,3 %
    { V_CSOC_MIN, 81.23f, 0.005f }, { V_CSOC_MAX, 83.02f, 0.005f }, { V_CSOC_AVG, 81.92f, 0.005f },
    { V_RES_AVG, 0.9028f, 0.0001f }, { V_AGE, 90.28f, 0.01f },
  };
  for (const Exp &e : exp) {
    bool ok = g_have[e.id] && std::fabs(g_val[e.id] - e.v) <= e.tol;
    printf("%-16s %10.3f %s  (App: %.2f)\n", I3_VALS[e.id].key, g_have[e.id] ? g_val[e.id] : NAN, ok ? "OK " : "FALSCH", e.v);
    if (!ok) errors++;
  }
  float p = g_val[V_VOLT] * g_val[V_CURR] / 1000.0f;
  printf("%-16s %10.3f %s  (App: -1.47)\n", "leistung", p, std::fabs(p + 1.47f) < 0.01f ? "OK " : "FALSCH");
  if (std::fabs(p + 1.47f) >= 0.01f) errors++;

  float acp = g_val[V_AC_VOLT] * g_val[V_AC_CURR] / 1000.0f;
  printf("%-16s %10.3f %s  (App: 1.4)\n", "ac_leistung", acp, std::fabs(acp - 1.4f) < 0.05f ? "OK " : "FALSCH");
  if (std::fabs(acp - 1.4f) >= 0.05f) errors++;

  // Reifen ohne aktuellen Messwert (wie am eigenen Auto im Stand: 6,30 bar, 127 °C): nur der Solldruck zaehlt
  {
    IsoTpRx rx;
    isotp_reset(rx);
    for (const char *f : { "F1 10 20 62 DC 99 78 05", "F1 21 4F 36 00 9C 18 7F", "F1 22 A6 09 00 8C 49 00",
                           "F1 23 00 01 00 00 00 01", "F1 24 FF FF 19 03 00 FF", "F1 25 FF 00 00 FF FF FF" }) {
      auto d = hex(f);
      isotp_feed(rx, d.data(), (int)d.size());
    }
    i3_decode(find_req("Reifen VR"), rx.buf, rx.len, sink, nullptr);
    bool ok = !g_have[V_TP_FR] && !g_have[V_TT_FR] && !g_have[V_TPB_FR] && g_have[V_TPS_FR] && std::fabs(g_val[V_TPS_FR] - 2.47f) < 0.001f;
    printf("%-16s %s  (Platzhalter verworfen, Soll 2,47 bar)\n", "reifen_vr", ok ? "OK " : "FALSCH");
    if (!ok) errors++;
  }

  // Eigenes Auto, 29.12.2026: 11 kW AC (17:38), danach DC mit 20,9 kW (17:47)
  {
    auto dec = [&](const char *name, const char *raw) {
      std::vector<uint8_t> d = hex(raw);
      if (!i3_decode(find_req(name), d.data(), (int)d.size(), sink, nullptr)) { printf("%s: abgelehnt\n", name); errors++; }
    };
    auto is = [&](const char *what, float have, float want, float tol) {
      bool ok = std::fabs(have - want) <= tol;
      printf("%-28s %8.2f %s\n", what, have, ok ? "OK " : "FALSCH");
      if (!ok) errors++;
    };
    dec("AC-Phasen", "62 DF 25 03");
    dec("AC-Spannung", "62 DE 86 00 EC 10 68 0F 25 8E 8D 00 00 00 E9");   // aus den angezeigten Werten zusammengesetzt
    dec("AC-Strom", "62 DE 87 00 9E 00 9F 08 59 00 A0 08 5A 00 00 00 00");
    dec("Lader 2 Strom", "62 DF BB 00 00 00 98 08 59 00 A0 08 5A 00 98 00 00");   // Rohdaten vom Auto
    is("11 kW: L1", g_val[V_AC_CURR], 15.8f, 0.01f);
    is("11 kW: L2", g_val[V_AC_CURR2], 15.2f, 0.01f);
    is("11 kW: L2 Spannung wie L1", g_val[V_AC_VOLT2], 236, 0.5f);
    is("11 kW: L3 ohne Geraet 3", g_val[V_AC_CURR3], 0, 0.01f);
    is("11 kW: HV-Strom Geraet 1+2", g_val[V_CHG_HV_CURR], 18.0f, 0.05f);
    dec("Lader 3 Leistung", "62 DE 85 82 DC 84 D0 83 A4");                // angenommen: 3500 W DC, 3700 W AC
    is("11 kW: L3 mit Geraet 3", g_val[V_AC_CURR3], 3700 / 233.0f, 0.01f);
    float kw = (g_val[V_AC_VOLT] * g_val[V_AC_CURR] + g_val[V_AC_VOLT2] * g_val[V_AC_CURR2] + g_val[V_AC_VOLT3] * g_val[V_AC_CURR3]) / 1000;
    is("11 kW: Summe", kw, 11.0f, 0.1f);
    dec("Lader 3 Leistung", "62 DE 85 FF FF FF FF FF FF");                // nicht verfuegbar
    is("Geraet 3 nicht verfuegbar", g_val[V_AC_CURR3], 0, 0.01f);
    dec("Lader 3 Leistung", "62 DE 85 82 DC 84 D0 83 A4");
    // DC: Phasen 0, die Werte der Ladegeraete 2 und 3 muessen weg sein
    dec("AC-Phasen", "62 DF 25 00");
    dec("AC-Spannung", "62 DE 86 00 00 10 68 0F 71 8E 8D 00 00 00 00");
    dec("AC-Strom", "62 DE 87 00 00 00 9F 07 FF 00 A0 08 5A 00 00 00 00");
    is("DC: AC-Strom L1+L2+L3", g_val[V_AC_CURR] + g_val[V_AC_CURR2] + g_val[V_AC_CURR3], 0, 0.001f);
    is("DC: Lader HV-Strom", g_val[V_CHG_HV_CURR], 0, 0.001f);
    std::string s = "62 DE 6E 01 00 00 00 B1 03 00 01 01 81 B0 00 BA 00 09 02 13 00 07";   // Anfang vom Auto, Rest aufgefuellt
    for (int i = 22; i < 57; i++) s += " 00";
    s += " 00 3C 00 00";
    dec("Restladezeit", s.c_str());
    is("DC: Ladeverfahren", g_val[V_CHG_KIND], 9, 0.01f);
    is("DC: Ladestatus", g_val[V_CHG_STATE], 2, 0.01f);
    is("DC: Restladezeit", g_val[V_CHG_REMAIN], 60, 0.01f);
    is("DC erkannt", i3_dc_charging(9, 2, 53.2f, false), 1, 0);
    is("AC ist nicht DC", i3_dc_charging(2, 2, 25, false), 0, 0);
    is("Rekuperation ist nicht DC", i3_dc_charging(9, 2, 60, true), 0, 0);
    is("DC beendet", i3_dc_charging(9, 4, 60, false), 0, 0);
    is("DC ohne Strom", i3_dc_charging(9, 2, 0, false), 0, 0);
  }

  // FF FF = nicht verfuegbar: darf keinen Wert erzeugen (Ruhespannung im eigenen Mitschnitt)
  for (int id : { (int)V_OCV_MIN, (int)V_OCV_MAX, (int)V_OCV_AVG })
    if (g_have[id]) { printf("%s: FF FF haette ignoriert werden muessen\n", I3_VALS[id].key); errors++; }

  // Jeder Wert hat eine Gruppe, die Pruefstufe ist gueltig
  for (int i = 0; i < V_COUNT; i++)
    if (i3_val_group(i) < 0 || i3_val_group(i) >= G_COUNT || i3_val_check(i) < C_OPEN || i3_val_check(i) > C_CHECKED) {
      printf("%s: Gruppe/Pruefstufe ungueltig\n", I3_VALS[i].key); errors++;
    }

  // Alle Werte haben einen eindeutigen Schluessel
  for (int a = 0; a < V_COUNT; a++)
    for (int b = a + 1; b < V_COUNT; b++)
      if (!strcmp(I3_VALS[a].key, I3_VALS[b].key)) { printf("Schluessel doppelt: %s\n", I3_VALS[a].key); errors++; }

  // Sequenzfehler muss erkannt werden
  {
    IsoTpRx rx;
    isotp_reset(rx);
    auto a = hex("F1 10 09 62 DD BC 03 DB"), b = hex("F1 22 03 4F 00 6E FF FF");
    isotp_feed(rx, a.data(), 8);
    if (isotp_feed(rx, b.data(), 8) != ISOTP_ERROR) { printf("Sequenzfehler nicht erkannt\n"); errors++; }
  }

  printf(errors ? "\n%d FEHLER\n" : "\nAlle Tests bestanden.\n", errors);
  return errors ? 1 : 0;
}
