#pragma once
/*
 * kcan_bus.h - CAN-Treiber am K-CAN4 (500 kbit/s)
 * ------------------------------------------------------------------------
 * Im Normalfall reines Mithoeren (Listen-Only): Das Modul sendet und quittiert nichts.
 * Nur fuer einen Befehl schaltet es kurz in den Normalmodus.
 */
#include <Arduino.h>
#include "kcan_car.h"
#include "kcan_exec.h"

enum BusMode : uint8_t { BUS_OFF, BUS_LISTEN, BUS_NORMAL };

extern Car car;

void bus_begin();
void bus_set(BusMode m);
BusMode bus_mode();
void bus_loop();                     // empfangene Frames auswerten, oft aufrufen
bool bus_send(const CarFrame &f);    // schaltet in den Normalmodus
bool bus_awake();
uint32_t bus_quiet_ms();             // so lange kein Frame (seit dem Start, wenn noch keiner kam)                    // lesbarer Frame in den letzten 1,5 s
bool bus_recent(uint32_t ms);        // ... in den letzten ms
ExecBus bus_info();
bool bus_changed();                  // Zustand (Schloss, Tueren, Klima) neu seit dem letzten Aufruf
uint32_t bus_frames();
uint32_t bus_errors();
bool bus_probe();                    // kurz nach dem Aufwachen: ist Verkehr auf der Leitung? (Treiber aus)
void bus_transceiver_off();
