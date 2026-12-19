/*
 * disp_ota.cpp - siehe disp_ota.h
 */
#include "disp_ota.h"
#include "config.h"
#include "i18n.h"
#include "net.h"
#include <WiFi.h>
#include "esp_random.h"

#define ARM_MS 60000           // so lange gilt ein Kennwort ohne Upload (das Display wartet gleich lang)

static char s_tok[17] = "";
static uint32_t s_arm_at = 0;
static bool s_ready = false;
static IPAddress s_ip;
static WiFiClient s_c;
static char s_ver[16] = "";

static void reset() {
  s_tok[0] = 0;
  s_ready = false;
  if (s_c.connected()) s_c.stop();
}

void disp_ota_seen(const IPAddress &ip, const String &ack, const String &ver) {
  strlcpy(s_ver, ver.c_str(), sizeof(s_ver));
  if (!s_tok[0] || s_ready || ack != s_tok) return;
  s_ready = true;
  s_ip = ip;
}

const char *disp_ota_version() { return s_ver; }

const char *disp_ota_token() {
  if (s_tok[0] && millis() - s_arm_at > ARM_MS && !s_c.connected()) reset();
  return s_tok;
}

bool disp_ota_arm() {
  if (!net_display_active()) return false;
  reset();
  snprintf(s_tok, sizeof(s_tok), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  s_arm_at = millis();
  return true;
}

bool disp_ota_busy() { return disp_ota_token()[0] != 0; }

const char *disp_ota_state() {
  disp_ota_token();
  return !s_tok[0] ? "idle" : s_ready ? "ready" : "wait";
}

// Eine Zeile vom Display, ohne Zeilenende. Leer = nichts gekommen.
static String read_line(uint32_t timeout_ms) {
  String l;
  uint32_t t0 = millis();
  while (millis() - t0 < timeout_ms) {
    while (s_c.available()) {
      char c = s_c.read();
      if (c == '\n') return l;
      if (c != '\r' && l.length() < 120) l += c;
    }
    if (!s_c.connected()) break;
    delay(5);
  }
  return l;
}

// Antwort des Displays in einen Text fuer die Weboberflaeche
static String reason(const String &line) {
  if (line.startsWith("ERR file")) return TXT("Die Datei ist nicht für dieses Display. Für 4 Zoll: bmw_i3_dashboard4_ota.bin, "
                                              "für 1,8 Zoll: bmw_i3_dashboard_ota.bin.",
                                              "This file is not for this display. For 4 inch: bmw_i3_dashboard4_ota.bin, "
                                              "for 1.8 inch: bmw_i3_dashboard_ota.bin.");
  if (line.startsWith("ERR short")) return TXT("Übertragung zum Display abgebrochen. Die alte Firmware bleibt.",
                                               "Transfer to the display was interrupted. The old firmware stays.");
  if (line.startsWith("ERR token")) return TXT("Display hat die Anfrage nicht erkannt, bitte noch einmal.",
                                               "The display did not recognise the request, please try again.");
  if (line.startsWith("ERR ")) return String(TXT("Display meldet: ", "Display reports: ")) + line.substring(4);
  return TXT("Keine Antwort vom Display. Die alte Firmware bleibt.", "No answer from the display. The old firmware stays.");
}

bool disp_ota_begin(uint32_t size, String &err) {
  if (!disp_ota_token()[0] || !s_ready) {
    err = TXT("Display ist nicht bereit. Seite neu laden und noch einmal.", "The display is not ready. Reload the page and try again.");
    return false;
  }
  if (size < 65536) {
    err = TXT("Keine gültige Datei", "no valid file");
    reset();
    return false;
  }
  if (!s_c.connect(s_ip, DISP_OTA_PORT, 3000)) {
    err = TXT("Display nicht erreichbar", "Display not reachable");
    reset();
    return false;
  }
  s_c.setNoDelay(true);
  s_c.printf("I3UPD %s %lu\n", s_tok, (unsigned long)size);
  String l = read_line(5000);
  if (l != "GO") {
    err = reason(l);
    reset();
    return false;
  }
  return true;
}

bool disp_ota_write(const uint8_t *buf, size_t len, String &err) {
  size_t w = 0;
  while (w < len) {
    size_t k = s_c.write(buf + w, len - w);
    if (k == 0) {
      err = reason(read_line(1000));       // vielleicht hat das Display schon einen Grund geschickt
      reset();
      return false;
    }
    w += k;
  }
  return true;
}

bool disp_ota_end(String &err) {
  String l = read_line(20000);             // Display prueft die Pruefsumme
  reset();
  if (l == "OK") return true;
  err = reason(l);
  return false;
}

void disp_ota_abort() { reset(); }
