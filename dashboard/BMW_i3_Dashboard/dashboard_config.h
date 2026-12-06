#pragma once
/*
 * dashboard_config.h - Einstellungen, die zum WiCAN passen muessen
 * ------------------------------------------------------------------------
 * Hotspot-Name und -Passwort wie in der WiCAN-Weboberflaeche unter
 * Einstellungen -> Hotspot. Standard der Firmware: "BMW-i3" / "i3dashboard".
 */

#define WICAN_AP_SSID "BMW-i3"
#define WICAN_AP_PASS "i3dashboard"

// Feste Adresse des WiCAN in seinem eigenen Hotspot
#define WICAN_API_URL "http://192.168.4.1/api/data"

// Optional: Heim-WLAN. Ist der Hotspot des WiCAN nicht in Reichweite (Display im Haus,
// Auto in der Garage), verbindet sich das Display hiermit und holt die Werte vom WiCAN
// ueber dessen Adresse im Heimnetz. Leer lassen = nur Hotspot.
#define HOME_WIFI_SSID ""
#define HOME_WIFI_PASS ""
// Adresse des WiCAN im Heimnetz: Geraetename (mDNS, ohne ".local") oder feste IP, z. B. "10.0.1.100"
#define WICAN_HOME_HOST "bmw-i3"

// So oft werden die Werte abgefragt (ms). Der WiCAN fragt Spannung/Strom
// bei verbundenem Display jede Sekunde beim Auto ab.
#define WICAN_POLL_MS 500

// Nach dieser Zeit ohne Antwort zeigt das Display "Warte auf WiCAN"
#define WICAN_STALE_MS 4000

// Temperatur-Ampel fuer die Batterie (Balken gruen -> amber -> rot)
#define BATT_TEMP_AMBER_C 35
#define BATT_TEMP_RED_C   45
#define BATT_TEMP_COLD_C  0     // darunter amber (kalte Batterie, weniger Leistung)

// Skala des Leistungsbalkens (kW)
#define POWER_SCALE_DRIVE_KW  50   // Verbrauch, springt bei Ueberschreitung auf 125
#define POWER_SCALE_CHARGE_KW 11   // Laden, springt bei Ueberschreitung auf 50 (DC)
