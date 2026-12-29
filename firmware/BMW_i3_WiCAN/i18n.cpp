/*
 * i18n.cpp - Texte der Weboberflaeche (siehe i18n.h)
 */
#include "i18n.h"
#include "version.h"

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
  { "last_sleep",   "Letzter Tiefschlaf",         "Last deep sleep" },
  { "car",          "Auto",                       "Car" },
  { "can_ok",       "CAN antwortet",              "CAN responding" },
  { "can_off",      "CAN aus",                    "CAN off" },
  { "can_quiet",    "CAN still",                  "CAN silent" },
  { "wifi",         "WLAN",                       "Wi-Fi" },
  { "wifi_disc",    "WLAN getrennt",              "Wi-Fi disconnected" },
  { "disp_conn",    "Display verbunden",          "Display connected" },
  { "kc_chip_on",   "K-CAN verbunden",            "K-CAN connected" },
  { "kc_chip_off",  "K-CAN getrennt",             "K-CAN offline" },
  { "sys_disp",     "Display-Firmware",           "Display firmware" },
  { "sys_disp_old", "älter als 1.12.4",           "older than 1.12.4" },
  { "sys_kcan",     "K-CAN-Modul",                "K-CAN module" },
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
  { "hist_empty",   "Noch kein Verlauf. Er zeigt die letzten 2 Stunden, ein Punkt alle 30 Sekunden.",
                    "No history yet. It shows the last 2 hours, one point every 30 seconds." },
  { "can_act",      "CAN-Bus aktiv",              "CAN bus active" },
  { "can_on",       "CAN aktiv",                  "CAN active" },
  { "can_idle",     "CAN still",                  "CAN quiet" },
  { "ac_charging",  "AC-Laden",                   "AC charging" },
  { "dc_charging",  "DC-Laden",                   "DC charging" },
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
  { "live_btn",     "Live",                       "Live" },
  { "live_tip",     "10 Minuten lang alles viel öfter abfragen (z. B. beim Fahren). Endet von selbst, auch wenn die Seite nicht mehr angezeigt wird.",
                    "Poll everything much more often for 10 minutes (e.g. while driving). Ends by itself, also when the page is no longer shown." },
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
  { "inside",       "Innenraum",                  "Cabin" },
  { "motor_t",      "Motor",                      "Motor" },
  { "odometer",     "Kilometerstand",             "Odometer" },
  { "tl_1",         "unter 10°",                  "below 10°" },
  { "tl_2",         "bis 40°",                    "to 40°" },
  { "tl_3",         "bis 80°",                    "to 80°" },
  { "tl_4",         "darüber",                    "above" },
  { "tb_ok",        "im guten Bereich",           "in the good range" },
  { "tb_warm",      "warm",                       "warm" },
  { "tb_hot",       "heiß",                       "hot" },
  { "t_low",        "zu wenig Druck",             "low pressure" },
  { "c_open",       "offen:",                     "open:" },
  { "cd_fl",        "Fahrertür",                  "front left door" },
  { "cd_fr",        "Beifahrertür",               "front right door" },
  { "cd_rl",        "Tür hinten links",           "rear left door" },
  { "cd_rr",        "Tür hinten rechts",          "rear right door" },
  { "t_fl",         "Vorne links",                "Front left" },
  { "t_fr",         "Vorne rechts",               "Front right" },
  { "t_rl",         "Hinten links",               "Rear left" },
  { "t_rr",         "Hinten rechts",              "Rear right" },
  { "t_set",        "Soll",                       "target" },
  { "t_nodata",     "Kein aktueller Messwert: die Reifensensoren senden nur beim Fahren.", "No current reading: the tire sensors only transmit while driving." },
  { "t_bat",        "Sensorbatterien: noch mindestens %s Monate", "Sensor batteries: at least %s months left" },
  { "aging",        "Alterungsfaktor",            "Aging factor" },
  { "resist",       "Innenwiderstand",            "Resistance" },
  { "cell_soc",     "Zell-SOC",                   "Cell SOC" },
  { "pts",          "Punkte",                     "points" },
  { "aux",          "Nebenverbraucher",           "Auxiliary load" },
  { "cons_trip",    "Ø-Verbrauch Fahrt",          "Avg. consumption trip" },
  { "cons_reset",   "Ø seit Reset",               "Avg. since reset" },
  { "cons_range",   "Basis Reichweite",           "Range basis" },
  { "more",         "Mehr Werte",                 "More values" },
  { "more_info",    "Alle Werte, die der Adapter liest, nach Gruppen. Werte mit „ungeprüft“ sind am Auto noch nicht bestätigt. Rohantworten unter <a href='/dp'>Diagnose</a>.",
                    "All values the adapter reads, by group. Values marked “unverified” are not yet confirmed on the car. Raw responses under <a href='/dp'>Diagnostics</a>." },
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
                    "Kennung (DID), dann die Daten. Noch offen ist das dritte Ladegerät bei 11 kW "
                    "(Lader 3 Leistung): Mitschnitte helfen weiter (Issue auf GitHub). Lader 2 und 3 werden nur beim AC-Laden abgefragt.",
                    "Raw responses of all requests. Byte 0 is <span class='mono'>62</span> (positive response), then the "
                    "identifier (DID), then the data. Still open: the third charger at 11 kW (Lader 3 Leistung): "
                    "logs help (issue on GitHub). Chargers 2 and 3 are only polled during AC charging." },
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
  { "ku_title",     "K-CAN-Modul aktualisieren",  "Update the K-CAN module" },
  { "ku_text",      "Datei <span class='mono'>bmw_i3_kcan_ota.bin</span>. Der Adapter schickt sie per Funk ans Modul, das dauert etwa "
                    "eine bis zwei Minuten und geht auch bei geparktem Auto. Das Modul übernimmt die neue Firmware erst, wenn sie vollständig "
                    "und geprüft ist. Geht ab Modul-Firmware 1.12.5, ältere Module einmal per USB mit bmw_i3_kcan_full.bin.",
                    "File <span class='mono'>bmw_i3_kcan_ota.bin</span>. The adapter sends it to the module by radio. This takes one to two "
                    "minutes and also works while the car is parked. The module only switches to the new firmware once it is complete and "
                    "checked. Works from module firmware 1.12.5, flash older modules once over USB with bmw_i3_kcan_full.bin." },
  { "ku_btn",       "Auf das Modul übertragen",   "Send to the module" },
  { "ku_conn",      "Modul erreichbar, Firmware", "Module reachable, firmware" },
  { "ku_off",       "Modul meldet sich gerade nicht", "Module is not reporting right now" },
  { "ku_old",       "Die Firmware des Moduls ist älter als 1.12.5. Einmal per USB mit bmw_i3_kcan_full.bin flashen (Adresse 0x0) "
                    "und neu koppeln, danach geht es hier.",
                    "The module firmware is older than 1.12.5. Flash it once over USB with bmw_i3_kcan_full.bin (address 0x0) "
                    "and pair it again, after that it works here." },
  { "ku_confirm",   "\"%s\" per Funk auf das K-CAN-Modul übertragen? Auf eigene Gefahr.", "Send \"%s\" to the K-CAN module by radio? At your own risk." },
  { "ku_wait",      "Warte auf das Modul (bis zu 10 s im Stand) ...", "Waiting for the module (up to 10 s while parked) ..." },
  { "ku_send",      "Übertrage per Funk:",        "Sending by radio:" },
  { "ku_done",      "Fertig – Modul prüft die Datei und startet neu ...", "Done – the module checked the file and is restarting ..." },
  { "du_title",     "Display aktualisieren",      "Update the display" },
  { "du_text",      "Für das 4-Zoll-Display <span class='mono'>bmw_i3_dashboard4_ota.bin</span>, für das 1,8-Zoll-Display "
                    "<span class='mono'>bmw_i3_dashboard_ota.bin</span>. Der Adapter reicht die Datei direkt ans Display weiter, "
                    "das Display muss also eingeschaltet und verbunden sein. Geht ab Display-Firmware 1.12.4, davor einmal per USB.",
                    "For the 4 inch display <span class='mono'>bmw_i3_dashboard4_ota.bin</span>, for the 1.8 inch display "
                    "<span class='mono'>bmw_i3_dashboard_ota.bin</span>. The adapter passes the file straight on to the display, "
                    "so the display has to be switched on and connected. Works from display firmware 1.12.4, before that once over USB." },
  { "du_btn",       "Auf das Display übertragen", "Send to the display" },
  { "du_conn",      "Display verbunden, Firmware", "Display connected, firmware" },
  { "du_old",       "Display verbunden, aber seine Firmware ist älter als 1.12.4. Einmal per USB flashen, danach geht es hier.",
                    "Display connected, but its firmware is older than 1.12.4. Flash it once over USB, after that it works here." },
  { "du_noconn",    "Kein Display verbunden",     "No display connected" },
  { "du_confirm",   "\"%s\" auf das Display übertragen? Auf eigene Gefahr.", "Send \"%s\" to the display? At your own risk." },
  { "du_wait",      "Warte auf das Display ...",  "Waiting for the display ..." },
  { "du_noack",     "Das Display antwortet nicht. Läuft darauf schon Firmware 1.12.4 oder neuer? Sonst einmal per USB flashen.",
                    "The display does not answer. Is it running firmware 1.12.4 or newer? If not, flash it once over USB." },
  { "du_done",      "Fertig – Display startet neu ...", "Done – display is restarting ..." },

  // Einstellungen: Netzwerk-Scan
  { "searching",    "Suche ...",                  "Searching ..." },
  { "search_again", "Neu suchen",                 "Search again" },
  { "nothing_found","Nichts gefunden – nochmal",  "Nothing found – retry" },
  { "error_again",  "Fehler – nochmal",           "Error – retry" },

  // Fernfunktionen (K-CAN-Modul)
  { "off",          "aus",                        "off" },
  { "rc_title",     "Fernfunktionen",             "Remote functions" },
  { "rc_on",        "Modul erreichbar",           "Module reachable" },
  { "rc_off",       "Modul nicht erreichbar",     "Module not reachable" },
  { "rc_lock",      "Zentralverriegelung",        "Central locking" },
  { "rc_doors",     "Türen und Klappen",          "Doors and lids" },
  { "rc_clim",      "Standklimatisierung",        "Preconditioning" },
  { "rc_unk",       "noch unbekannt",             "not known yet" },
  { "rc_locked",    "verriegelt",                 "locked" },
  { "rc_unlocked",  "entriegelt",                 "unlocked" },
  { "rc_driver",    "Fahrertür entriegelt",       "driver door unlocked" },
  { "rc_closed",    "alles zu",                   "all closed" },
  { "rc_running",   "läuft",                      "running" },
  { "rd_fl",        "vorne links",                "front left" },
  { "rd_fr",        "vorne rechts",               "front right" },
  { "rd_rl",        "hinten links",               "rear left" },
  { "rd_rr",        "hinten rechts",              "rear right" },
  { "rd_hood",      "Fronthaube",                 "front hood" },
  { "rd_trunk",     "Heckklappe",                 "tailgate" },
  { "rc_b_clim",    "Klimatisieren",              "Climate" },
  { "rc_b_lock",    "Verriegeln",                 "Lock" },
  { "rc_b_unlock",  "Entriegeln",                 "Unlock" },
  { "rc_b_flash",   "Lichthupe",                  "Flash lights" },
  { "rc_sure",      "Wirklich?",                  "Really?" },
  { "rc_nocon",     "Keine Verbindung zum Adapter", "No connection to the adapter" },
  { "rc_badbus",    "Bus nicht lesbar, Anschluss prüfen", "Bus not readable, check wiring" },
  { "rc_pw",        "Über den Hotspot gesperrt, solange er das Standard-Passwort hat. Im Heim-WLAN geht alles.",
                    "Blocked on the hotspot while it has the default password. Everything works from the home Wi-Fi." },
  { "kc_title",     "K-CAN-Modul",                "K-CAN module" },
  { "kc_intro",     "Zweiter ESP (MeatPi WiCAN-USB) am Innenraum-Bus für Verriegeln, Entriegeln, Klimatisieren und Lichthupe. Er redet nur mit diesem Adapter. Modul einstecken und innerhalb von 10 Minuten koppeln.",
                    "Second ESP (MeatPi WiCAN-USB) on the interior bus for lock, unlock, climate and flashing the lights. It only talks to this adapter. Power the module and pair it within 10 minutes." },
  { "kc_pair",      "Koppeln",                    "Pair" },
  { "kc_cancel",    "Abbrechen",                  "Cancel" },
  { "kc_wait",      "Suche das Modul, noch %s s ...", "Looking for the module, %s s left ..." },
  { "kc_maint",     "Wartungs-WLAN öffnen",       "Open maintenance Wi-Fi" },
  { "kc_maint_t",   "Das Modul öffnet gleich für 10 Minuten das WLAN %s, Passwort %p. Damit verbinden und http://192.168.4.1 öffnen. So lange gehen keine Fernbefehle.",
                    "The module is about to open the Wi-Fi %s for 10 minutes, password %p. Join it and open http://192.168.4.1. Remote commands are paused meanwhile." },
  { "kc_unpair",    "Entkoppeln",                 "Unpair" },
  { "kc_unpair_q",  "Modul wirklich entkoppeln? Ist es nicht erreichbar, muss es danach kurz vom Strom getrennt werden, um es neu zu koppeln.",
                    "Really unpair the module? If it is not reachable, it must be power-cycled before it can be paired again." },
  { "kc_state",     "Zustand",                    "State" },
  { "kc_last",      "Letzte Meldung",             "Last contact" },
  { "kc_bus",       "Innenraum-Bus",              "Interior bus" },
  { "kc_awake",     "wach",                       "awake" },
  { "kc_asleep",    "schläft",                    "asleep" },
  { "kc_frames",    "Nachrichten",                "messages" },
  { "kc_errs",      "Fehler",                     "errors" },
  { "kc_clk",       "Uhr des Autos (0x2F8)",      "Car clock (0x2F8)" },
  { "cap_title",    "Mitschnitt",                 "Capture" },
  { "cap_text",     "Das Modul zeichnet den K-CAN bis zu 10 Minuten auf: jede ID beim ersten Auftauchen, Änderungen im Inhalt "
                    "und alle Frames der letzten Sekunden. Es hört von selbst auf, kurz nachdem das Außenlicht angeht (z. B. "
                    "Lichthupe aus der BMW-App), und schickt die Aufnahme dann per Funk hierher.",
                    "The module records the K-CAN for up to 10 minutes: every ID when it first appears, changes in content and "
                    "all frames of the last few seconds. It stops by itself shortly after the exterior lights come on (e.g. "
                    "flashing the lights from the BMW app) and then sends the recording here by radio." },
  { "cap_start",    "Mitschnitt starten",         "Start capture" },
  { "cap_end",      "Beenden und holen",          "Stop and fetch" },
  { "cap_dl",       "Mitschnitt herunterladen",   "Download capture" },
  { "cap_armed",    "Warte auf das Modul (bis zu 10 s im Stand) ...", "Waiting for the module (up to 10 s while parked) ..." },
  { "cap_rec",      "Nimmt seit %s auf. Jetzt in der BMW-App die Lichthupe auslösen.",
                    "Recording for %s. Now flash the lights from the BMW app." },
  { "cap_recv",     "Aufnahme kommt an:",         "Receiving the recording:" },
  { "cap_done",     "Aufnahme angekommen.",        "Recording received." },
  { "cap_fail",     "Mitschnitt fehlgeschlagen",  "Capture failed" },
  { "cap_have",     "Gespeicherter Mitschnitt: %s KB", "Stored capture: %s KB" },
  { "kc_clk_raw",   "0x2F8 roh",                  "0x2F8 raw" },
  { "kc_clk_own",   "Uhr des Adapters",           "Adapter clock" },
  { "kc_src_car",   "vom Auto",                   "from the car" },
  { "kc_src_ntp",   "NTP, bis die Uhr des Autos da ist", "NTP, until the car clock arrives" },
  { "kc_clk_old",   "erst ab Modul-Firmware 1.12.11", "from module firmware 1.12.11" },
  { "kc_clk_none",  "noch nicht gesehen (Auto wecken)", "not seen yet (wake the car)" },
  { "kc_clk_bad",   "nicht plausibel",            "not plausible" },
  { "kc_clk_unk",   "unbekannt",                  "unknown" },
};

static const char *lookup(const char *key, size_t len) {
  if (len == 5 && strncmp(key, "fwver", 5) == 0) return FW_VERSION;
  for (const TrEntry &e : TR) {
    if (strlen(e.key) == len && strncmp(e.key, key, len) == 0) return cfg.lang == 1 ? e.en : e.de;
  }
  return nullptr;
}

// Stueckweise statt am Stueck: Die Statusseite hat ueber 40 kB. Als String zusammengebaut braeuchte sie ein
// Mehrfaches davon im RAM, und Arduino schneidet Strings bei Speichermangel ohne Fehlermeldung ab.
void i18n_stream(const char *s, I18nSink sink) {
  while (*s) {
    const char *a = strstr(s, "{{");
    if (!a) {
      sink(s, strlen(s));
      return;
    }
    if (a > s) sink(s, a - s);
    const char *b = strstr(a + 2, "}}");
    size_t klen = b ? (size_t)(b - a - 2) : 0;
    const char *t = (b && klen > 0 && klen < 24) ? lookup(a + 2, klen) : nullptr;
    if (t) {
      sink(t, strlen(t));
      s = b + 2;
    } else {
      sink("{{", 2);
      s = a + 2;
    }
  }
}
