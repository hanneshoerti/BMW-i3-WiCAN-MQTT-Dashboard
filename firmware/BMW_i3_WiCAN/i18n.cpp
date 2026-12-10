/*
 * i18n.cpp - Texte der Weboberflaeche (siehe i18n.h)
 */
#include "i18n.h"

struct TrEntry {
  const char *key;
  const char *de;
  const char *en;
};

static const TrEntry TR[] = {
  // allgemein
  { "lang",         "de",                         "en" },
  { "dec",          ",",                          "." },
  { "foot",         "Open Source. Nutzung auf eigene Gefahr.", "Open source. Use at your own risk." },
  { "connecting",   "verbinde...",                "connecting..." },
  { "never",        "noch nie",                   "never" },
  { "just_now",     "gerade eben",                "just now" },
  { "ago",          "vor %s",                     "%s ago" },
  { "error",        "Fehler",                     "Error" },

  // Status
  { "soc",          "Ladezustand",                "State of charge" },
  { "power",        "Leistung",                   "Power" },
  { "range",        "Reichweite",                 "Range" },
  { "hv_volt",      "HV-Spannung",                "HV voltage" },
  { "hv_curr",      "HV-Strom",                   "HV current" },
  { "batt_temp",    "Batterietemperatur",         "Battery temperature" },
  { "cell_v",       "Zellspannung",               "Cell voltage" },
  { "capacity",     "Kapazität",                  "Capacity" },
  { "soh_long",     "Batteriegesundheit",         "Battery health" },
  { "soc_hv",       "SOC HV (brutto)",            "SOC HV (gross)" },
  { "v12",          "12-V-Bordnetz",              "12 V battery" },
  { "system",       "System",                     "System" },
  { "home_wifi",    "Heim-WLAN",                  "Home Wi-Fi" },
  { "last_resp",    "Letzte Antwort vom Auto",    "Last response from car" },
  { "energy",       "Energie",                    "Power management" },
  { "free_mem",     "Freier Speicher",            "Free memory" },
  { "uptime",       "Laufzeit",                   "Uptime" },
  { "car",          "Auto",                       "Car" },
  { "can_ok",       "CAN antwortet",              "CAN responding" },
  { "can_off",      "CAN aus",                    "CAN off" },
  { "can_quiet",    "CAN still",                  "CAN silent" },
  { "wifi",         "WLAN",                       "Wi-Fi" },
  { "wifi_disc",    "WLAN getrennt",              "Wi-Fi disconnected" },
  { "disp_conn",    "Display verbunden",          "Display connected" },
  { "charging",     "Lädt",                       "Charging" },
  { "charging_with","Lädt mit %s",                "Charging at %s" },
  { "done_at",      "fertig um %s",               "done at %s" },
  { "car_sleeps",   "Auto schläft, letzte Werte", "Car asleep, last known values" },
  { "zone_charge",  "Laden / Rekuperation",       "Charging / regen" },
  { "zone_drive",   "Antrieb",                    "Drive" },
  { "soh_good",     "gut, wie erwartet für das Alter", "good, as expected for its age" },
  { "soh_mid",      "spürbar gealtert",           "noticeably aged" },
  { "soh_low",      "stark gealtert",             "heavily aged" },
  { "cap_of",       "%p % von %n Ah (neu, brutto)", "%p % of %n Ah (new, gross)" },
  { "cold",         "kalt, weniger Leistung",     "cold, reduced power" },
  { "cell_spread",  "Streuung",                   "spread" },
  { "spread",       "Streuung",                   "spread" },
  { "usable",       "nutzbarer Bereich",          "usable window" },
  { "history",      "Verlauf (2 Stunden)",        "History (2 hours)" },
  { "hist_empty",   "Noch kein Verlauf. Er beginnt, sobald das Auto wach ist, und zeigt die letzten 2 Stunden.",
                    "No history yet. It starts once the car is awake and covers the last 2 hours." },
  { "ac_charging",  "AC-Laden",                   "AC charging" },
  { "ac_volt",      "Spannung",                   "Voltage" },
  { "ac_curr",      "Strom",                      "Current" },
  { "phase1",       "Phase 1",                    "phase 1" },
  { "chg_end",      "Ladeende",                   "Charging end" },
  { "left",         "noch %s",                    "%s left" },
  { "until",        "bis",                        "until" },
  { "p_in",         "fließt in den Akku",         "flowing into the battery" },
  { "p_out",        "Entnahme aus dem Akku",      "drawn from the battery" },
  { "p_none",       "keine Leistung",             "no power" },
  { "outside",      "Außen",                      "Outside" },
  { "refresh",      "Jetzt abfragen",             "Refresh now" },
  { "refreshing",   "Frage das Auto ab…",         "Asking the car…" },
  { "no_answer",    "Auto antwortet nicht (schläft tief?)", "Car not answering (deep sleep?)" },
  { "installed",    "Installiert",                "Installed" },
  { "newest_on_gh", "Neueste Version auf GitHub", "Latest version on GitHub" },
  { "soc_est",      "SOC hochgerechnet",          "SOC estimated" },
  { "temps",        "Temperatur",                 "Temperature" },
  { "battery_s",    "Akku",                       "Battery" },
  { "range_max",    "Reichweite (max.)",          "Range (max.)" },
  { "wallbox",      "Wallbox erlaubt",            "Station allows" },
  { "grid",         "Netz",                       "Grid" },
  { "lock",         "Zentralverriegelung",        "Central locking" },
  { "locked",       "verriegelt",                 "locked" },
  { "unlocked",     "entriegelt",                 "unlocked" },
  { "doors",        "Türen und Klappen",          "Doors and lids" },
  { "all_closed",   "alle zu",                    "all closed" },
  { "open_",        "offen: %s",                  "open: %s" },
  { "d_fa",         "Fahrer",                     "driver" },
  { "d_bf",         "Beifahrer",                  "passenger" },
  { "d_fah",        "hinten Fahrer",              "rear driver" },
  { "d_bfh",        "hinten Beifahrer",           "rear passenger" },
  { "d_front",      "Frontklappe",                "front lid" },
  { "d_trunk",      "Heckklappe",                 "tailgate" },
  { "inside",       "Innenraum",                  "Cabin" },
  { "odometer",     "Kilometerstand",             "Odometer" },
  { "tires",        "Reifen",                     "Tires" },
  { "t_fl",         "Vorne links",                "Front left" },
  { "t_fr",         "Vorne rechts",               "Front right" },
  { "t_rl",         "Hinten links",               "Rear left" },
  { "t_rr",         "Hinten rechts",              "Rear right" },
  { "t_set",        "Soll",                       "target" },
  { "t_nodata",     "Kein aktueller Messwert: die Reifensensoren senden nur beim Fahren.", "No current reading: the tire sensors only transmit while driving." },
  { "t_bat",        "Sensorbatterien: noch mindestens %s Monate", "Sensor batteries: at least %s months left" },
  { "aging",        "Akku-Alterung (Faktor)",     "Battery aging (factor)" },
  { "resist",       "Innenwiderstand",            "Resistance" },
  { "cell_soc",     "Zell-SOC",                   "Cell SOC" },
  { "pts",          "Punkte",                     "points" },
  { "aux",          "Nebenverbraucher",           "Auxiliary load" },
  { "cons_trip",    "Ø-Verbrauch Fahrt",          "Avg. consumption trip" },
  { "cons_reset",   "Ø seit Reset",               "Avg. since reset" },
  { "cons_range",   "Basis Reichweite",           "Range basis" },
  { "more",         "Mehr Werte",                 "More values" },
  { "more_info",    "Alle Werte, die der Adapter liest, nach Gruppen. Viele sind am Auto noch nicht geprüft. Rohantworten unter <a href='/dp'>Diagnose</a>.",
                    "All values the adapter reads, by group. Many are not yet verified on the car. Raw responses under <a href='/dp'>Diagnostics</a>." },
  { "chk2",         "geprüft",                    "verified" },
  { "chk2_l",       "mit der App electrified abgeglichen", "matched against the electrified app" },
  { "chk1",         "plausibel",                  "plausible" },
  { "chk1_l",       "passt zu unseren Mitschnitten", "fits our own captures" },
  { "chk0",         "ungeprüft",                  "unverified" },
  { "chk0_l",       "bitte am Auto prüfen",       "please check on the car" },
  { "soh_hist",     "Akku-Verlauf (SOH und Kapazität)", "Battery history (SOH and capacity)" },
  { "cap_pct",      "Kapazität in % von %n Ah",   "Capacity in % of %n Ah" },
  { "soh_empty",    "Noch kein Verlauf. Einmal am Tag kommt ein Punkt dazu, sobald das Auto wach ist und der Adapter die Uhrzeit kennt (Heim-WLAN mit Internet).",
                    "No history yet. One point is added per day once the car is awake and the adapter knows the time (home Wi-Fi with internet)." },
  { "yes",          "ja",                         "yes" },
  { "no",           "nein",                       "no" },
  { "in_cluster",   "Im Tacho: %s km",            "In the cluster: %s km" },
  { "chg_short",    "Laden",                      "Charging" },
  { "dis_short",    "Entladen",                   "Discharging" },
  { "cells",        "Zellen",                     "Cells" },
  { "window",       "Fenster",                    "Window" },
  { "awake_from",   "wach ab",                    "awake above" },
  { "not_set",      "nicht eingerichtet",         "not configured" },
  { "disconnected", "getrennt",                   "disconnected" },
  { "devices",      "Gerät(e)",                   "device(s)" },
  { "v12_short",    "Bordnetz",                   "12 V" },
  { "sleep_in",     "Schlafmodus in %s s",        "sleep in %s s" },
  { "sleep_on",     "Schlafmodus an",             "sleep mode on" },
  { "sleep_off",    "Schlafmodus aus",            "sleep mode off" },
  { "welcome",      "<b>Willkommen!</b> Noch kein Heim-WLAN eingerichtet. Unter <a href='/config'>Einstellungen</a> "
                    "WLAN und MQTT eintragen. Das Dashboard funktioniert auch ohne.",
                    "<b>Welcome!</b> No home Wi-Fi configured yet. Enter Wi-Fi and MQTT under "
                    "<a href='/config'>Settings</a>. The dashboard also works without." },

  // Diagnose
  { "diag_info",    "Rohantworten aller Anfragen. Byte 0 ist <span class='mono'>62</span> (positive Antwort), dann die "
                    "Kennung (DID), dann die Daten. Noch offen sind einzelne Bytes der Lader-Kennungen (DE84, DFBB) und "
                    "Phase 2/3 beim dreiphasigen Laden: Mitschnitte helfen weiter (Issue auf GitHub).",
                    "Raw responses of all requests. Byte 0 is <span class='mono'>62</span> (positive response), then the "
                    "identifier (DID), then the data. Still open: some bytes of the charger identifiers (DE84, DFBB) and "
                    "phases 2/3 when charging on three phases: logs help (issue on GitHub)." },
  { "requests",     "Anfragen",                   "Requests" },
  { "value",        "Wert",                       "Value" },
  { "ecu",          "SG",                         "ECU" },
  { "last_answer",  "Letzte Antwort",             "Last response" },
  { "ok_fail",      "OK / Fehler",                "OK / failed" },
  { "events",       "Ereignisse",                 "Events" },
  { "restart_q",    "Adapter neu starten?",       "Restart the adapter?" },
  { "restart",      "Neu starten",                "Restart" },

  // Update
  { "upd_warn",     "<b>Auf eigene Gefahr.</b> Ein Firmware-Update kann bei Stromausfall oder falscher Datei den Adapter "
                    "unbrauchbar machen. Nur Dateien für den <b>WiCAN-OBD (ESP32-C3)</b> verwenden. Die Autoren "
                    "übernehmen keine Haftung.",
                    "<b>At your own risk.</b> A firmware update can brick the adapter if power fails or the file is "
                    "wrong. Only use files for the <b>WiCAN-OBD (ESP32-C3)</b>. The authors accept no liability." },
  { "upd_title",    "Firmware einspielen",        "Install firmware" },
  { "upd_text",     "Neue Version dieser Firmware (<span class='mono'>bmw_i3_wican_ota.bin</span>) oder die "
                    "<b>Original-WiCAN-Firmware</b> (Datei für <i>OBD</i>, nicht Pro, nicht USB, von "
                    "<a href='https://github.com/meatpiHQ/wican-fw/releases' target='_blank'>github.com/meatpiHQ/wican-fw/releases</a>) "
                    "auswählen.",
                    "Choose a new version of this firmware (<span class='mono'>bmw_i3_wican_ota.bin</span>) or the "
                    "<b>stock WiCAN firmware</b> (file for <i>OBD</i>, not Pro, not USB, from "
                    "<a href='https://github.com/meatpiHQ/wican-fw/releases' target='_blank'>github.com/meatpiHQ/wican-fw/releases</a>)." },
  { "upload",       "Hochladen",                  "Upload" },
  { "upd_safety",   "Sicherheitsnetz: Nach einem Update über die Original-Firmware bestätigt sich diese Firmware erst "
                    "nach 60 s stabilem Betrieb. Startet sie vorher neu, kehrt der WiCAN automatisch zur vorherigen "
                    "Firmware zurück.",
                    "Safety net: after an update from the stock firmware, this firmware only confirms itself after 60 s "
                    "of stable operation. If it restarts before that, the WiCAN automatically returns to the previous "
                    "firmware." },
  { "choose_file",  "Bitte Datei wählen",         "Please choose a file" },
  { "upd_confirm",  "Firmware \"%s\" einspielen? Auf eigene Gefahr.", "Install firmware \"%s\"? At your own risk." },
  { "upd_done",     "Fertig – Adapter startet neu ...", "Done – adapter is restarting ..." },
  { "upd_abort",    "Übertragung abgebrochen",    "Upload aborted" },

  // Einstellungen: Netzwerk-Scan
  { "searching",    "Suche ...",                  "Searching ..." },
  { "search_again", "Neu suchen",                 "Search again" },
  { "nothing_found","Nichts gefunden – nochmal",  "Nothing found – retry" },
  { "error_again",  "Fehler – nochmal",           "Error – retry" },
};

static const char *lookup(const char *key, size_t len) {
  for (const TrEntry &e : TR) {
    if (strlen(e.key) == len && strncmp(e.key, key, len) == 0) return cfg.lang == 1 ? e.en : e.de;
  }
  return nullptr;
}

String i18n_apply(const String &in) {
  String out;
  out.reserve(in.length() + 1024);
  const char *s = in.c_str();
  size_t n = in.length(), i = 0;
  while (i < n) {
    const char *a = strstr(s + i, "{{");
    if (!a) {
      out += (s + i);
      break;
    }
    size_t ai = a - s;
    const char *b = strstr(a + 2, "}}");
    size_t klen = b ? (size_t)(b - a - 2) : 0;
    const char *t = (b && klen > 0 && klen < 24) ? lookup(a + 2, klen) : nullptr;
    out.concat(s + i, ai - i);
    if (t) {
      out += t;
      i = (b - s) + 2;
    } else {
      out += "{{";
      i = ai + 2;
    }
  }
  return out;
}
