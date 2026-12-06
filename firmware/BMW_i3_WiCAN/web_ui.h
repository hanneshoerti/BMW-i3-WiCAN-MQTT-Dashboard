#pragma once
/*
 * web_ui.h - Weboberflaeche und JSON-API
 * ------------------------------------------------------------------------
 *   /          Live-Dashboard
 *   /config    Einstellungen (WLAN, Hotspot, MQTT, Abfrage, Energie, Schutz)
 *   /update    Firmware einspielen (auch zurueck zur Original-Firmware)
 *   /dp        Diagnose: Rohantworten und Ereignisse
 *   /api       alle Werte + Status als JSON (fuer die Weboberflaeche)
 *   /api/data  kompakte Werte fuer das Display (?pin=... falls API-PIN gesetzt)
 */
void web_begin();
void web_loop();
