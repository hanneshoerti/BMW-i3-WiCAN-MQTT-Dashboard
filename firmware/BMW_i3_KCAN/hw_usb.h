#pragma once
/*
 * Hardware des MeatPi WiCAN-USB (ESP32-C3)
 * Pinbelegung aus der Original-Firmware (meatpiHQ/wican-fw, main/hw_config.h).
 */
#define PIN_CAN_TX        0
#define PIN_CAN_RX        3
#define PIN_CAN_STBY      6    // LOW = aktiv, HIGH = Standby

#define PIN_LED_PWR       7
#define PIN_LED_CONNECTED 8    // aktiv-LOW: Kontakt zum Haupt-Adapter
#define PIN_LED_ACTIVE    9    // aktiv-LOW: Verkehr auf dem Bus

// USB-C des WiCAN-USB: USB-Seriell-Chip CH343 (VID 1a86, PID 55d3) an UART0 = Serial0.
// Der eingebaute USB des C3 (Serial) ist dort nicht angeschlossen.
#define PIN_UART_RX       20
