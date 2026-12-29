#pragma once
/*
 * i3_protocol.h - Diagnose-Kennungen des BMW i3 (I01) und ISO-TP-Empfang
 * ------------------------------------------------------------------------
 * Bewusst ohne Arduino-Abhaengigkeiten, damit sich Dekodierung und ISO-TP
 * am PC gegen echte Mitschnitte testen lassen (siehe tools/test_protocol.cpp).
 *
 * Grundlagen (siehe docs/protocol.md):
 *   - CAN 500 kbit/s, 11-Bit-IDs, erweiterte Adressierung
 *   - Anfrage an 0x6F1: [Steuergeraet, 03, 22, DID-hi, DID-lo, 00, 00, 00]
 *   - Antwort von 0x600 + Steuergeraet, erstes Byte F1 (= Tester-Adresse)
 *   - Flow Control nach dem First Frame: [Steuergeraet, 30, 00, 00, ...]
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define I3_TESTER_ID   0x6F1
#define I3_TESTER_ADDR 0xF1

// Steuergeraete
#define ECU_SME    0x07   // Batteriesteuergeraet (Hochvoltspeicher)
#define ECU_KOMBI  0x60   // Kombiinstrument
#define ECU_LADER  0x15   // Ladeelektronik (AC), zwei Ladegeraete
#define ECU_LIM    0x1A   // Antriebselektronik EME: Restladezeit, Ladeverfahren, drittes Ladegeraet
#define ECU_BUCHSE 0x14   // Ladebuchse: Pilotsignal der Wallbox
#define ECU_KLIMA  0x78   // Klimaautomatik
#define ECU_DSC    0x29   // Fahrdynamik, Reifendruck
#define ECU_BDC    0x40   // Body Domain Controller (Fahrgestellnummer; Parkbremse, Klimakompressor)

// ---------------------------------------------------------------------
// Messwerte
// ---------------------------------------------------------------------
enum ValId {
  V_SOC = 0, V_SOC_HV, V_SOC_MAX, V_SOC_MIN,
  V_VOLT, V_CURR, V_POWER,
  V_T_MIN, V_T_MAX, V_T_AVG,
  V_C_MIN, V_C_MAX, V_C_AVG,
  V_CAP, V_CAP_MIN, V_CAP_MAX,
  V_SOH, V_RANGE, V_OUT_T,
  V_AC_VOLT, V_AC_CURR, V_AC_POWER, V_CHG_REMAIN, V_AC_PHASES,
  V_RANGE_KOMBI, V_RANGE_COMFORT, V_RANGE_ECOPRO, V_RANGE_ECOPROPLUS,
  // Laden (Phase 2/3, Hochvoltseite, Netz, Wallbox)
  V_AC_VOLT2, V_AC_VOLT3, V_AC_CURR2, V_AC_CURR3,
  V_CHG_HV_VOLT, V_CHG_HV_CURR, V_GRID_HZ, V_CHG_DERATE,
  V_PILOT_ON, V_PILOT_A,
  // Innenraum, Kilometerstand
  V_IN_T, V_ODO,
  // Reifen (Druck, Solldruck, Temperatur, Restlaufzeit der Sensorbatterie; VL VR HL HR)
  V_TP_FL, V_TP_FR, V_TP_RL, V_TP_RR,
  V_TPS_FL, V_TPS_FR, V_TPS_RL, V_TPS_RR,
  V_TT_FL, V_TT_FR, V_TT_RL, V_TT_RR,
  V_TPB_FL, V_TPB_FR, V_TPB_RL, V_TPB_RR,
  // Verbrauch (Kombi)
  V_AUX_KW, V_CONS_RANGE, V_BC_CONS, V_BC_SPEED, V_BC_CONS_R, V_BC_SPEED_R,
  // Akku-Alterung (aus DFA0)
  V_RES_AVG, V_AGE, V_CSOC_MIN, V_CSOC_MAX, V_CSOC_AVG, V_OCV_MIN, V_OCV_MAX, V_OCV_AVG,
  // Weitere, noch ungepruefte Werte
  V_SPEED, V_PARKBRAKE, V_ACC_STAT, V_ACC_PWM, V_HVAC_OFF, V_CHG_CONN, V_READY, V_CABLE_A, V_PLUG_ST, V_EM_T1, V_EM_T2,
  // Ladeverfahren und Ladestatus aus DE6E (siehe i3_dc_charging)
  V_CHG_KIND, V_CHG_STATE,
  V_COUNT
};

// Menge von Werten (geaendert / gesetzt), unabhaengig von der Anzahl der Werte
struct ValMask {
  static const int N = (V_COUNT + 31) / 32;
  uint32_t w[N];
  void clear() { memset(w, 0, sizeof(w)); }
  void all() { memset(w, 0xFF, sizeof(w)); }
  void set(int i) { w[i >> 5] |= 1u << (i & 31); }
  bool has(int i) const { return (w[i >> 5] >> (i & 31)) & 1u; }
  bool any() const { for (int k = 0; k < N; k++) if (w[k]) return true; return false; }
  void merge(const ValMask &o) { for (int k = 0; k < N; k++) w[k] |= o.w[k]; }
};

struct ValDef {
  const char *key;      // JSON-Schluessel, HA unique_id (MQTT-Topic dazu: mqtt_topics.h)
  const char *name_de;
  const char *name_en;
  const char *unit;
  const char *dev_class; // Home-Assistant device_class (oder nullptr)
  const char *icon;      // mdi-Icon (oder nullptr)
  uint8_t decimals;
  bool diag;             // in HA als Diagnose-Entitaet
  bool binary;           // 0/1: in HA als binary_sensor (1 = ON)
};

extern const ValDef I3_VALS[V_COUNT];

// Gruppe fuer die Seite "Mehr Werte" und wie gut ein Wert geprueft ist
enum ValGroup { G_BATT = 0, G_RANGE, G_CHARGE, G_TIRES, G_BODY, G_DRIVE, G_COUNT };
enum ValCheck { C_OPEN = 0,      // am eigenen Auto noch nicht geprueft (nur diese bekommen in der Weboberflaeche ein Etikett)
                C_PLAUSIBLE,     // Umrechnung vermutet, passt zu unseren Mitschnitten
                C_CHECKED };     // mit der App electrified bzw. am Auto des Besitzers bestaetigt
int i3_val_group(int id);
int i3_val_check(int id);
// Wert realistisch? (z. B. Reifendruck 0,5-4,5 bar). Steuergeraete melden ohne Messwert Platzhalter.
bool i3_val_plausible(int id, float v);

// ---------------------------------------------------------------------
// Anfragen
// ---------------------------------------------------------------------
enum ReqKind {
  K_LIVE = 0,  // Spannung/Strom: bei verbundenem Display jede Sekunde
  K_FAST,      // Batteriewerte
  K_SLOW,      // aendert sich selten
  K_CHG,       // Laden (AC): wie K_FAST
  K_RAW        // noch nicht entschluesselt, nur Rohdaten fuer die Diagnose
};

struct ReqDef {
  const char *name;
  uint8_t ecu;
  uint16_t did;
  uint8_t kind;
  bool primary;   // antwortet diese nicht, schlaeft das Auto
};

#define I3_MAX_REQS 48   // Platz fuer den Zustand je Anfrage (i3_can.cpp)
extern const ReqDef I3_REQS[];
extern const int I3_REQ_COUNT;

// Wird fuer jeden dekodierten Wert aufgerufen.
typedef void (*i3_value_sink_t)(int val_id, float value, void *ctx);

// p = Antwort ab dem Byte 0x62 (positive Antwort), len = Laenge.
// Gibt false zurueck, wenn die Antwort nicht passt (falsche DID, zu kurz).
bool i3_decode(int req_index, const uint8_t *p, int len, i3_value_sink_t sink, void *ctx);

// Laedt das Auto mit Gleichstrom? kind und state aus DE6E (V_CHG_KIND, V_CHG_STATE), amps = Akkustrom
// (positiv = in den Akku), ready = fahrbereit. Strom und Fahrbereitschaft sichern ab, dass ein
// stehengebliebener Status beim Fahren (Rekuperation) nicht als Laden gilt.
bool i3_dc_charging(float kind, float state, float amps, bool ready);

// Zweites und drittes Ladegeraet: nur beim AC-Laden interessant, sonst nicht abfragen
bool i3_req_ac_only(const ReqDef &r);

// ---------------------------------------------------------------------
// ISO-TP-Empfang (erweiterte Adressierung)
// ---------------------------------------------------------------------
#define ISOTP_MAX 256

struct IsoTpRx {
  uint8_t buf[ISOTP_MAX];
  int len;      // erwartete Laenge
  int got;      // bereits empfangen
  uint8_t sn;   // naechste erwartete Sequenznummer
  bool multi;   // First Frame gesehen
};

enum IsoTpResult {
  ISOTP_NONE = 0,     // Frame ignoriert / nichts zu tun
  ISOTP_FC_NEEDED,    // First Frame empfangen -> jetzt Flow Control senden
  ISOTP_PENDING,      // 7F xx 78: Steuergeraet braucht laenger, weiter warten
  ISOTP_DONE,         // Antwort komplett in buf[0..len)
  ISOTP_ERROR         // Sequenzfehler
};

void isotp_reset(IsoTpRx &s);
// d = 8 Datenbytes eines Frames vom Steuergeraet (d[0] muss F1 sein)
IsoTpResult isotp_feed(IsoTpRx &s, const uint8_t *d, int dlc);
