#pragma once
/*
 * kcan_proto.h - Funkprotokoll zwischen Haupt-Adapter (OBD) und K-CAN-Modul
 * ------------------------------------------------------------------------
 * ACHTUNG: kcan_proto.h/.cpp liegen gleich in BMW_i3_WiCAN und BMW_i3_KCAN
 * (die Arduino-IDE kennt keine gemeinsamen Ordner). tools/test_kcan.sh prueft das.
 *
 * Uebertragung: ESP-NOW (direkt von ESP zu ESP, ohne Router und ohne IP).
 * Das Modul fragt an (POLL: Zustand + neue Zufallszahl), der Haupt-Adapter
 * antwortet (RSP: Befehl, gebunden an genau diese Zufallszahl). Beides ist mit
 * HMAC-SHA256 unterschrieben. Folgen:
 *   - ohne Schluessel laesst sich kein Befehl erzeugen,
 *   - ein mitgeschnittener Befehl ist wertlos (gilt nur fuer eine Zufallszahl),
 *   - ein Befehl kann nicht verspaetet ankommen.
 * Der Schluessel entsteht beim Koppeln per Curve25519 (ECDH) und geht nie durch die Luft.
 *
 * Ohne Arduino-Abhaengigkeiten, damit es am PC testbar ist (tools/test_kcan.cpp).
 */
#include <stdint.h>
#include <stddef.h>

#define KP_VERSION  1
#define KP_KEY_LEN  32
#define KP_TAG_LEN  16
#define KP_FW_LEN   12

enum KpType : uint8_t { KP_PAIR_REQ = 1, KP_PAIR_RSP = 2, KP_POLL = 3, KP_RSP = 4, KP_OTA_REQ = 5, KP_OTA_DATA = 6,
                        KP_CAP_DATA = 7, KP_CAP_ACK = 8 };

enum KpCmd : uint8_t {
  KC_NONE = 0,
  KC_UNLOCK = 1,
  KC_LOCK = 2,
  KC_CLIMATE = 3,
  KC_FLASH = 4,
  KC_MAINT = 100,    // Wartungs-Hotspot des Moduls oeffnen (Firmware-Update)
  KC_UNPAIR = 101,   // Schluessel im Modul loeschen
  KC_OTA = 102,      // Firmware ueber Funk holen (ab 1.12.5, siehe KpOtaReq)
  KC_CAPTURE = 103,  // Mitschnitt starten (ab 1.12.15, siehe KcapHead)
  KC_CAP_SEND = 104, // Mitschnitt beenden und schicken
};

enum KpResult : uint8_t {
  KR_NONE = 0,
  KR_RUNNING = 1,
  KR_CONFIRMED = 2,    // gesendet und Wirkung am Bus gesehen
  KR_SENT = 3,         // gesendet und quittiert, Wirkung nicht erkannt
  KR_NO_ACK = 4,       // niemand am Bus quittiert
  KR_BUS_ERROR = 5,    // Verkehr da, aber nicht lesbar (Anschluss pruefen) -> nicht gesendet
  KR_DRIVING = 6,      // Fahrstufe nicht P -> nicht gesendet
  KR_UNSUPPORTED = 7,
  KR_NO_MEMORY = 8,    // Mitschnitt: kein Speicher frei
  KR_NO_CAPTURE = 9,   // Mitschnitt schicken: es gibt keinen
  // nur im Haupt-Adapter:
  KR_UNREACHABLE = 50, // Modul hat sich nicht gemeldet
  KR_LOST = 51,        // Befehl uebergeben, aber kein Ergebnis bekommen
};

// KpState.flags
#define KS_BUS_AWAKE   0x01
#define KS_DOORS_VALID 0x02
#define KS_CLIM_VALID  0x04
#define KS_CLIM_ON     0x08
#define KS_NOT_PARKED  0x10
#define KS_BUS_BAD     0x20   // Verkehr, aber keine lesbaren Frames
#define KS_LIGHTS_VALID 0x40  // Lichtzustand (0x21A) frisch, ab 1.12.13. Aeltere Module setzen es nie
#define KS_LIGHTS_ON   0x80   // Stand- oder Abblendlicht an

// KpState.lock
#define KL_UNKNOWN  0
#define KL_LOCKED   1
#define KL_UNLOCKED 2
#define KL_DRIVER   3         // nur Fahrertuer entriegelt

// KpState.doors
#define KD_FL    0x01
#define KD_FR    0x02
#define KD_RL    0x04
#define KD_RR    0x08
#define KD_HOOD  0x10
#define KD_TRUNK 0x20

// KpRsp.flags
#define KM_STANDBY 0x01       // Haupt-Adapter ist in Bereitschaft (hoert nur zeitweise zu)
#define KM_REACT   0x06       // Bit 1-2: so oft meldet sich das Modul, solange das Auto schlaeft (ab 1.12.3)
                              // 0 = 2 s, 1 = 5 s, 2 = 10 s. Aeltere Haupt-Adapter senden 0, aeltere Module ignorieren es.
#define KM_CLOCK   0x08       // Haupt-Adapter nimmt KpPollClk an (ab 1.12.11). Erst dann schickt das Modul die Uhrzeit mit,
                              // aeltere Haupt-Adapter wuerden das laengere Paket verwerfen.

struct __attribute__((packed)) KpHead {
  uint8_t magic[3];
  uint8_t ver;
  uint8_t type;
};

struct __attribute__((packed)) KpState {
  uint8_t flags;
  uint8_t lock;
  uint8_t lock_raw;
  uint8_t doors;
  uint8_t reset_reason;
  uint32_t frames;
  uint32_t errors;
  uint32_t uptime_s;
};

struct __attribute__((packed)) KpPairReq {
  KpHead h;
  uint8_t pub[32];
  char fw[KP_FW_LEN];
};

struct __attribute__((packed)) KpPairRsp {
  KpHead h;
  uint8_t pub[32];
  uint8_t tag[KP_TAG_LEN];
};

struct __attribute__((packed)) KpPoll {
  KpHead h;
  uint32_t boot;          // zaehlt jeden Start (im Flash), mit seq zusammen immer steigend
  uint32_t seq;
  uint8_t nonce[8];
  KpState st;
  uint32_t cmd_id;        // zuletzt uebernommener Befehl ...
  uint8_t cmd;
  uint8_t result;         // ... und sein Ergebnis
  char fw[KP_FW_LEN];
  uint8_t tag[KP_TAG_LEN];
};

// Uhrzeit des Autos vom K-CAN (0x2F8), so wie sie auf dem Bus steht. Wird zuerst nur angezeigt,
// um die Zuordnung der Bytes am Auto zu pruefen.
struct __attribute__((packed)) KpClock {
  uint8_t dlc;            // 0 = noch nie gesehen
  uint8_t raw[8];
  uint16_t age_s;         // so alt ist die Nachricht (0xFFFF = noch nie)
};

// Wie KpPoll, dazu die Uhrzeit (nur wenn der Haupt-Adapter KM_CLOCK meldet)
struct __attribute__((packed)) KpPollClk {
  KpHead h;
  uint32_t boot;
  uint32_t seq;
  uint8_t nonce[8];
  KpState st;
  uint32_t cmd_id;
  uint8_t cmd;
  uint8_t result;
  char fw[KP_FW_LEN];
  KpClock clk;
  uint8_t tag[KP_TAG_LEN];
};
// Bis einschliesslich fw gleich wie KpPoll: beide Seiten lesen den gemeinsamen Teil ueber KpPoll
static_assert(offsetof(KpPollClk, clk) == offsetof(KpPoll, tag), "KpPollClk muss mit KpPoll beginnen");
static_assert(sizeof(KpPollClk) <= 250, "ESP-NOW: hoechstens 250 Byte");

struct __attribute__((packed)) KpRsp {
  KpHead h;
  uint8_t nonce[8];       // aus dem POLL
  uint8_t flags;
  uint8_t cmd;
  uint32_t cmd_id;
  uint8_t tag[KP_TAG_LEN];
};

// ---------------------------------------------------------------------
// Firmware-Update ueber Funk (ab 1.12.5)
// Nach KC_OTA bleibt das Modul wach und holt die Datei Stueck fuer Stueck: Es fragt nach
// einer Stelle (KpOtaReq.offset), der Haupt-Adapter antwortet mit den Daten ab dort, solange
// er sie gerade hat (er reicht den Upload aus der Weboberflaeche nur durch), sonst "warten".
// Jede Antwort ist an die Zufallszahl der Anfrage gebunden und unterschrieben. Am Ende prueft
// das Modul Kennung (I3FW-ID:kcan) und Pruefsumme und meldet das Ergebnis (status).
// ---------------------------------------------------------------------
#define KP_OTA_CHUNK 200

// KpOtaReq.status
#define KO_NEED      0        // brauche Daten ab offset
#define KO_DONE      1        // geprueft und eingespielt, Neustart folgt
#define KO_ERR_BEGIN 2        // zu gross / kein Platz
#define KO_ERR_WRITE 3
#define KO_ERR_FILE  4        // Kennung fehlt: keine Firmware fuer das K-CAN-Modul
#define KO_ERR_CHECK 5        // Pruefsumme falsch

// KpOtaData.flags
#define KO_DATA 0
#define KO_WAIT 1             // Daten noch nicht da, gleich noch einmal fragen
#define KO_STOP 2             // abgebrochen bzw. Ergebnis angekommen: Update-Modus beenden

struct __attribute__((packed)) KpOtaReq {
  KpHead h;
  uint32_t boot;
  uint32_t seq;
  uint8_t nonce[8];
  uint32_t offset;
  uint8_t status;
  uint8_t tag[KP_TAG_LEN];
};

struct __attribute__((packed)) KpOtaData {
  KpHead h;
  uint8_t nonce[8];       // aus der Anfrage
  uint32_t offset;
  uint32_t total;         // Groesse der Datei, 0 = noch unbekannt
  uint8_t flags;
  uint8_t len;            // gueltige Bytes in data
  uint8_t data[KP_OTA_CHUNK];
  uint8_t tag[KP_TAG_LEN];
};

// ---------------------------------------------------------------------
// Mitschnitt (ab 1.12.15): Das Modul zeichnet den K-CAN auf und schickt die Aufzeichnung
// danach Stueck fuer Stueck an den Haupt-Adapter (KpCapData, unterschrieben). Der Haupt-Adapter
// quittiert jedes Stueck (KpCapAck, an die Zufallszahl gebunden) und legt die Datei im Flash ab.
// Am Ende kommt ein Stueck ohne Daten mit offset = total.
// ---------------------------------------------------------------------
#define KP_CAP_CHUNK 200

// KpCapAck.flags
#define KCA_NEXT 0            // weiter ab next
#define KCA_DONE 1            // alles angekommen
#define KCA_STOP 2            // nicht gewollt (z. B. zu gross): aufhoeren

struct __attribute__((packed)) KpCapData {
  KpHead h;
  uint32_t boot;
  uint32_t seq;
  uint8_t nonce[8];
  uint32_t offset;
  uint32_t total;
  uint8_t len;
  uint8_t data[KP_CAP_CHUNK];
  uint8_t tag[KP_TAG_LEN];
};
static_assert(sizeof(KpCapData) <= 250, "ESP-NOW: hoechstens 250 Byte");

struct __attribute__((packed)) KpCapAck {
  KpHead h;
  uint8_t nonce[8];       // aus KpCapData
  uint32_t next;
  uint8_t flags;
  uint8_t tag[KP_TAG_LEN];
};

// Aufbau der Datei: KcapHead, n_ev Ereignisse, n_win Frames (Fenster), n_ids Zeilen KcapId
#define KCAP_VER 1
struct __attribute__((packed)) KcapHead {
  char magic[6];          // "I3CAP" + 0
  uint8_t ver;
  char fw[KP_FW_LEN];
  uint32_t dur_ms;        // Laenge der Aufnahme
  uint32_t frames;        // Frames insgesamt
  uint32_t trig_ms;       // Ausloeser, 0xFFFFFFFF = keiner
  uint8_t trig_kind;      // KT_*
  uint8_t ev_full;        // Ereignisspeicher war voll
  uint16_t n_ev, n_win, n_ids;
};

#define KT_NONE  0
#define KT_LIGHT 1            // Aussenlicht (0x21A) ging an
#define KT_5E1   2            // 0x5E1 mit 60 F1 (so kam die Lichthupe aus der App)
#define KT_STOP  3            // von Hand beendet
#define KT_TIME  4            // Zeit abgelaufen

// KcapFrame.kind
#define KK_NEW    1           // erste Nachricht dieser ID
#define KK_CHANGE 2           // Inhalt anders als zuvor
#define KK_WIN    3           // Fenster: alle Frames

struct __attribute__((packed)) KcapFrame {
  uint32_t t_ms;          // seit Start der Aufnahme
  uint16_t id;
  uint8_t dlc;
  uint8_t kind;
  uint8_t d[8];
};

struct __attribute__((packed)) KcapId {
  uint16_t id;
  uint8_t dlc;
  uint8_t changes;        // aufgezeichnete Aenderungen (255 = mehr)
  uint32_t count;
  uint32_t first_ms, last_ms;
};

// Datei als Text, Zeile fuer Zeile. read liest Bytes der Datei (false = nicht lesbar), line bekommt jede Zeile ohne \n.
// de: deutsche Beschriftung. false = keine gueltige Datei
typedef bool (*kcap_read_t)(uint32_t off, void *buf, uint32_t n, void *ctx);
typedef void (*kcap_line_t)(const char *line, void *ctx);
bool kcap_text(kcap_read_t read, kcap_line_t line, void *ctx, bool de);
uint32_t kcap_size(const KcapHead &h);   // Groesse der ganzen Datei laut Kopf, 0 = ungueltig

// Sucht die Kennung (mit abschliessendem Nullbyte) in einem Datenstrom, Stueck fuer Stueck
struct KpIdScan { size_t pos = 0; bool found = false; };
void kp_id_scan(KpIdScan &s, const char *id, const uint8_t *d, size_t n);

void kp_head(KpHead &h, KpType t);
// Paket pruefen (Laenge, Kennung, Version, Typ). 0 = kein gueltiges Paket
uint8_t kp_type(const uint8_t *d, size_t len);

// Unterschrift: alles vor den letzten KP_TAG_LEN Bytes
void kp_sign(const uint8_t key[KP_KEY_LEN], void *pkt, size_t len);
bool kp_verify(const uint8_t key[KP_KEY_LEN], const void *pkt, size_t len);

// Steigende Reihenfolge der POLLs pruefen (Wiederholungen verwerfen)
struct KpOrder { uint32_t boot = 0, seq = 0; bool any = false; };
bool kp_order_ok(KpOrder &o, uint32_t boot, uint32_t seq);

// Koppeln: Schluesselpaar, gemeinsamer Schluessel. rng wie bei mbedtls (0 = ok)
typedef int (*kp_rng_t)(void *, unsigned char *, size_t);
bool kp_keypair(uint8_t priv[32], uint8_t pub[32], kp_rng_t rng);
bool kp_shared(const uint8_t priv[32], const uint8_t peer_pub[32], const uint8_t sat_pub[32], const uint8_t main_pub[32],
               uint8_t key[KP_KEY_LEN], kp_rng_t rng);

// 0x2F8 entschluesseln (vermutet aus eigenem Mitschnitt, wie bei E8x/E9x):
// Byte 0-2 Stunde, Minute, Sekunde, Byte 3 Tag, Byte 4 oberes Nibble Monat, Byte 5-6 Jahr (Little Endian).
// false = zu kurz oder unplausibel
struct KpTime { uint16_t year; uint8_t mon, day, hour, min, sec; };
bool kp_clock_decode(const uint8_t *raw, uint8_t dlc, KpTime &t);

// Reaktionszeit im Stand (Sekunden) <-> KpRsp.flags. Erlaubt: 2, 5, 10 (anderes wird 2)
uint8_t kp_react_flags(uint8_t seconds);
uint8_t kp_react_s(uint8_t flags);

// Passwort des Wartungs-Hotspots, aus dem Schluessel abgeleitet (10 Zeichen + 0)
void kp_maint_password(const uint8_t key[KP_KEY_LEN], char out[11]);
