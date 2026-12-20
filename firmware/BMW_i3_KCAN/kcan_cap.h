#pragma once
/*
 * kcan_cap.h - Mitschnitt des K-CAN4 im Modul (ab 1.12.15)
 * ------------------------------------------------------------------------
 * Alles mitzuschreiben passt nicht in den Speicher (wacher Bus: etwa 400 Frames pro Sekunde).
 * Deshalb zwei Teile:
 *   Ereignisse  erste Nachricht jeder ID und Aenderungen im Inhalt (bis CAP_CHANGES je ID,
 *               bei 0x5E0-0x5FF, 0x3A3 und 0x2A2 ohne Grenze), ueber die ganze Aufnahme
 *   Fenster     alle Frames der letzten Sekunden (Ringspeicher). Er bleibt stehen, kurz nachdem
 *               das Aussenlicht angeht (0x21A) oder 0x5E1 mit 60 F1 kommt: Dann steht darin,
 *               was kurz vor der Lichthupe auf dem Bus war.
 * Dazu je ID Anzahl und Zeitpunkte. Aufbau der Datei: KcapHead in kcan_proto.h.
 *
 * Ohne Arduino-Abhaengigkeiten (am PC testbar, tools/test_kcan.cpp).
 */
#include <stdint.h>
#include <stddef.h>
#include "kcan_car.h"

#define CAP_MAX_MS    600000    // laengstens 10 min
#define CAP_AFTER_MS  3000      // nach dem Ausloeser noch so lange aufzeichnen, dann Ende
#define CAP_CHANGES   20        // Aenderungen je ID (ausser den beobachteten IDs)

// Speicher holen und aufnehmen. budget = so viele Bytes duerfen es sein. false = zu wenig Speicher
bool cap_start(uint32_t now, const char *fw, size_t budget);
void cap_frame(const CarFrame &f, uint32_t now);
void cap_loop(uint32_t now);           // Ausloeser + Nachlauf, Hoechstdauer
void cap_stop(uint32_t now, uint8_t why);   // why = KT_STOP / KT_TIME (Ausloeser bleibt, falls es einen gab)

bool cap_recording();
bool cap_ready();                      // fertig, wartet aufs Abholen bzw. kann noch einmal geschickt werden
bool cap_send_due();                   // gerade fertig geworden: von selbst schicken
void cap_sent(bool ok);                // Ergebnis des Schickens
uint32_t cap_size();
bool cap_read(uint32_t off, uint8_t *buf, uint32_t n);
void cap_free();
size_t cap_bytes_for(uint16_t win);    // Speicherbedarf bei so vielen Frames im Fenster (fuer Tests)
