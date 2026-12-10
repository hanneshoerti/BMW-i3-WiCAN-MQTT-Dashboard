/*
 * Gibt die Beschreibung aller Werte als JSON aus, genau wie /api/meta in der Firmware
 * (fuer tools/web_preview.py, Seite "Mehr Werte").
 *
 *   g++ -std=c++17 -Ifirmware/BMW_i3_WiCAN tools/meta_dump.cpp firmware/BMW_i3_WiCAN/i3_protocol.cpp -o meta && ./meta [en]
 */
#include "i3_protocol.h"
#include <cstdio>
#include <cstring>

int main(int argc, char **argv) {
  bool en = argc > 1 && !strcmp(argv[1], "en");
  static const char *const GDE[G_COUNT] = { "Akku", "Reichweite und Verbrauch", "Laden", "Reifen", "Karosserie und Innenraum", "Antrieb" };
  static const char *const GEN[G_COUNT] = { "Battery", "Range and consumption", "Charging", "Tires", "Body and cabin", "Drivetrain" };
  printf("{\"g\":[");
  for (int g = 0; g < G_COUNT; g++) printf("%s\"%s\"", g ? "," : "", en ? GEN[g] : GDE[g]);
  printf("],\"v\":[");
  for (int i = 0; i < V_COUNT; i++) {
    const ValDef &d = I3_VALS[i];
    printf("%s[\"%s\",\"%s\",\"%s\",%d,%d,%d,%d]", i ? "," : "", d.key, en ? d.name_en : d.name_de, d.unit ? d.unit : "",
           d.decimals, i3_val_group(i), i3_val_check(i), d.binary ? 1 : 0);
  }
  printf("]}\n");
  return 0;
}
