/*
 * ============================================================================
 *  BMW i3 K-CAN-Modul - Firmware fuer den MeatPi WiCAN-USB (ESP32-C3)
 * ============================================================================
 *  Sitzt fest unter der Ruecksitzbank am K-CAN4 (Stecker der Telematik) und fuehrt
 *  Fernbefehle aus: Ver-/Entriegeln, Klimatisieren, Lichthupe. Dazu meldet es
 *  Schloss, Tueren, Klappen und Klimatisierung.
 *
 *  Es redet NUR mit dem Haupt-Adapter (Firmware BMW_i3_WiCAN am OBD-Stecker), per
 *  ESP-NOW und mit unterschriebenen Nachrichten. Kein WLAN, kein MQTT, keine eigene
 *  Weboberflaeche. Bedienung und Einrichtung laufen ueber den Haupt-Adapter.
 *
 *  BAUEN
 *    PlatformIO:  pio run -e kcan
 *    Arduino-IDE: Board "ESP32C3 Dev Module", USB CDC On Boot: Enabled, Flash 4 MB.
 *                 Keine zusaetzlichen Bibliotheken.
 *
 *  Nutzung auf eigene Gefahr.
 * ============================================================================
 */
#include "version.h"
#include "hw_usb.h"
#include "modul_log.h"
#include "kcan_bus.h"
#include "kcan_exec.h"
#include "kcan_radio.h"
#include "maint.h"
#include "kcan_cap.h"
#include <stdarg.h>
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "esp_ota_ops.h"
#include "esp_task_wdt.h"
#include "esp_heap_caps.h"

#define BOOT_AWAKE_MS     60000     // nach dem Start mindestens so lange wach
#define BUS_QUIET_MS      10000     // Bus so lange still = Auto schlaeft
#define CONFIRM_MS        60000
#define CONFIRM_LIMIT_MS  900000    // neue Firmware ohne Kontakt zum Haupt-Adapter: zurueck zur alten
#define SERIAL_AWAKE_MS   120000    // nach einem gueltigen Befehl am seriellen Monitor so lange wach

static Exec ex;
static bool s_result_seen = true;
static uint32_t s_last_id = 0;
static uint8_t s_pending_sys = KC_NONE;
static bool s_ota = false;                       // Update ueber Funk angefordert
extern const char I3_FW_ID[] = "I3FW-ID:kcan";  // Update ueber Funk nimmt nur Dateien mit dieser Kennung
static bool s_confirmed = false;
static uint32_t s_serial_at = 0;               // letzter gueltiger Befehl am seriellen Monitor (0 = keiner)
static bool s_cap_resend = false;              // Mitschnitt noch einmal schicken (KC_CAP_SEND)

// Wie beim Haupt-Adapter: Eine neue Firmware gilt erst als gut, wenn sie laeuft UND den
// Haupt-Adapter erreicht. Sonst startet der Bootloader wieder die vorherige.
extern "C" bool verifyRollbackLater() { return true; }

// --- Bruecke fuer kcan_radio ------------------------------------------------
bool modul_active() {
  return bus_recent(BUS_QUIET_MS) || exec_active(ex) || !s_result_seen || millis() < BOOT_AWAKE_MS ||
         cap_recording() || cap_send_due() ||
         (s_serial_at && millis() - s_serial_at < SERIAL_AWAKE_MS);
}

void modul_idle() { bus_loop(); }

void modul_fill(KpPoll &p) {
  uint8_t f = 0;
  if (bus_recent(BUS_QUIET_MS)) f |= KS_BUS_AWAKE;
  if (bus_info().bad) f |= KS_BUS_BAD;
  if (car.doors_valid) f |= KS_DOORS_VALID;
  if (car.clim_valid) f |= KS_CLIM_VALID;
  // Bei schlafendem Bus laeuft keine Klimatisierung mehr
  if (car.clim_valid && car.clim_on && bus_recent(BUS_QUIET_MS)) f |= KS_CLIM_ON;
  if (car_not_parked(car, millis())) f |= KS_NOT_PARKED;
  if (car_lights_known(car, millis())) {     // fuer die Helligkeit der Displays
    f |= KS_LIGHTS_VALID;
    if (car.lights_on) f |= KS_LIGHTS_ON;
  }
  p.st.flags = f;
  p.st.lock = car.lock;
  p.st.lock_raw = car.lock_raw;
  p.st.doors = car.doors;
  p.st.reset_reason = (uint8_t)esp_reset_reason();
  p.st.frames = bus_frames();
  p.st.errors = bus_errors();
  p.st.uptime_s = millis() / 1000;
  p.cmd_id = ex.id;
  p.cmd = ex.cmd;
  p.result = ex.result;
}

void modul_fill_clock(KpClock &c) {
  c.dlc = car.clk_dlc;
  memcpy(c.raw, car.clk, sizeof(c.raw));
  uint32_t age = car.clk_ms ? (millis() - car.clk_ms) / 1000 : 0xFFFF;
  c.age_s = age > 0xFFFE && car.clk_ms ? 0xFFFE : (uint16_t)age;
}

bool modul_command(uint8_t cmd, uint32_t id) {
  if (!id || id == s_last_id) return false;      // schon uebernommen (Haupt-Adapter wiederholt bis zum Ergebnis)
  if (exec_running(ex)) return false;
  s_last_id = id;
  s_result_seen = false;
  if (cmd == KC_OTA) {                           // gleich anfangen, der Haupt-Adapter wartet schon
    ex.cmd = cmd;
    ex.id = id;
    ex.result = KR_CONFIRMED;
    s_ota = true;
    mlog("Update ueber Funk angefordert");
  } else if (cmd == KC_CAPTURE || cmd == KC_CAP_SEND) {
    ex.cmd = cmd;
    ex.id = id;
    ex.result = KR_CONFIRMED;
    if (cmd == KC_CAPTURE) {
      // Speicher fuer den Mitschnitt: was frei ist, abzueglich Reserve fuer Funk und CAN
      size_t freeb = heap_caps_get_free_size(MALLOC_CAP_8BIT), budget = freeb > 45000 ? freeb - 45000 : 0;
      if (cap_start(millis(), FW_VERSION, budget)) mlog("Mitschnitt laeuft (%u Bytes frei)", (unsigned)freeb);
      else { ex.result = KR_NO_MEMORY; mlog("Mitschnitt: zu wenig Speicher (%u Bytes frei)", (unsigned)freeb); }
    } else if (cap_recording()) {
      cap_stop(millis(), KT_STOP);               // schickt sich danach von selbst
      mlog("Mitschnitt von Hand beendet");
    } else if (cap_ready()) {
      s_cap_resend = true;
    } else {
      ex.result = KR_NO_CAPTURE;
    }
  } else if (cmd == KC_MAINT || cmd == KC_UNPAIR) {
    ex.cmd = cmd;
    ex.id = id;
    ex.result = KR_CONFIRMED;
    s_pending_sys = cmd;                         // ausfuehren, sobald der Haupt-Adapter das Ergebnis hat
    mlog(cmd == KC_MAINT ? "Wartung angefordert" : "Entkoppeln angefordert");
  } else {
    exec_start(ex, cmd, id, millis());
    mlog("Befehl %u (Bus %s)", cmd, bus_awake() ? "wach" : "still");
  }
  radio_poll_soon();
  return true;
}

void modul_result_seen(uint32_t id) {
  if (id == ex.id) s_result_seen = true;
}

// --- Befehle an den CAN-Treiber ----------------------------------------------
static bool io_send(const CarFrame &f) { return bus_send(f); }
static void io_listen() { bus_set(BUS_LISTEN); }
static const ExecIo IO = { io_send, io_listen };

// --- USB: Diagnose am Schreibtisch ------------------------------------------
// Der WiCAN-USB hat am USB-C einen eigenen USB-Seriell-Chip (CH343) an UART0 (Serial0).
// Serial ist der eingebaute USB des C3 (nur bei anderen Boards angeschlossen). Beide werden bedient.
static void out(const char *fmt, ...) {
  char m[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(m, sizeof(m), fmt, ap);
  va_end(ap);
  Serial.print(m);
  Serial0.print(m);
}

static void serial_cmd(const String &l) {
  // Nur echte Befehle halten wach, nicht jedes Zeichen: Stoerungen auf der Leitung sehen auch wie Eingaben aus
  if (l == "status" || l == "log") s_serial_at = millis() ? millis() : 1;
  if (l == "status") {
    out(FW_NAME " " FW_VERSION "\ngekoppelt: %s, Kontakt vor: %ld s, Kanal %u\nFrames: %lu, Fehler: %lu, Bus %s\n",
        radio_paired() ? "ja" : "nein", radio_contact_age() == UINT32_MAX ? -1L : (long)(radio_contact_age() / 1000),
        radio_channel(), (unsigned long)bus_frames(), (unsigned long)bus_errors(), bus_awake() ? "wach" : "still");
    KpClock c;
    modul_fill_clock(c);
    KpTime t;
    if (!c.dlc) out("Uhr (2F8): noch nicht gesehen\n");
    else {
      char hx[32] = "";
      for (int i = 0; i < c.dlc; i++) snprintf(hx + strlen(hx), sizeof(hx) - strlen(hx), "%02X ", c.raw[i]);
      if (kp_clock_decode(c.raw, c.dlc, t))
        out("Uhr (2F8): %02u.%02u.%04u %02u:%02u:%02u, vor %u s, roh %s\n", t.day, t.mon, t.year, t.hour, t.min, t.sec, c.age_s, hx);
      else out("Uhr (2F8): unplausibel, vor %u s, roh %s\n", c.age_s, hx);
    }
  } else if (l == "log") {
    for (int i = mlog_count() - 1; i >= 0; i--) out("%s\n", mlog_line(i).c_str());
  } else if (l == "entkoppeln") {
    radio_forget();
    out("Kopplung geloescht, Neustart\n");
    Serial0.flush();
    delay(200);
    ESP.restart();
  } else if (l.length()) {
    out("Befehle: status, log, entkoppeln\n");
  }
}

static void serial_read(Stream &s, String &l) {
  while (s.available()) {
    char c = s.read();
    if (c != '\n' && c != '\r') { if (c >= ' ' && c <= '~' && l.length() < 40) l += c; continue; }
    String cmd = l;
    l = "";
    cmd.trim();
    serial_cmd(cmd);
  }
}

static void serial_loop() {
  static String l_usb, l_uart;
  serial_read(Serial, l_usb);
  serial_read(Serial0, l_uart);
}

// --- Firmware bestaetigen ----------------------------------------------------
static void confirm_loop() {
  if (s_confirmed || millis() < CONFIRM_MS) return;
  esp_ota_img_states_t st;
  const esp_partition_t *run = esp_ota_get_running_partition();
  if (esp_ota_get_state_partition(run, &st) != ESP_OK || st != ESP_OTA_IMG_PENDING_VERIFY) {
    s_confirmed = true;
    return;
  }
  if (!radio_paired() || radio_contact(60000)) {
    esp_ota_mark_app_valid_cancel_rollback();
    s_confirmed = true;
    mlog("Firmware bestaetigt");
  } else if (millis() > CONFIRM_LIMIT_MS) {
    mlog("Kein Kontakt mit neuer Firmware, zurueck zur vorherigen");
    delay(200);
    esp_ota_mark_app_invalid_rollback_and_reboot();
    esp_ota_mark_app_valid_cancel_rollback();   // nur erreicht, wenn es keine vorherige gibt
    s_confirmed = true;
  }
}

// --- Schlafen ----------------------------------------------------------------
static bool may_sleep() {
  if (modul_active() || radio_searching()) return false;
  if (!s_confirmed) return false;
  if (HWCDC::isPlugged()) return false;    // am PC: USB-Verbindung nicht abreissen lassen
  return true;
}

static bool s_slept = false;               // zuletzt geschlafen (fuer den Wachgrund im Protokoll)

static const char *awake_reason() {
  if (bus_recent(BUS_QUIET_MS)) return "Verkehr auf dem Bus";
  if (exec_active(ex) || !s_result_seen) return "Befehl";
  if (cap_recording() || cap_send_due()) return "Mitschnitt";
  if (s_serial_at && millis() - s_serial_at < SERIAL_AWAKE_MS) return "Befehl am seriellen Monitor";
  if (radio_searching()) return "sucht Haupt-Adapter";
  if (HWCDC::isPlugged()) return "USB";
  return "anderer Grund";
}

static void sleep_step() {
  static bool was_awake = true;
  if (bus_mode() != BUS_OFF) bus_set(BUS_OFF);
  if (was_awake) mlog("Auto schlaeft, Modul auch");
  was_awake = false;
  s_slept = true;
  radio_off();
  // so oft kurz auf den Bus schauen wie melden: Reaktionszeit im Stand (2, 5 oder 10 s)
  uint32_t ms = radio_sleep_due_ms();
  if (ms > radio_react_ms()) ms = radio_react_ms();
  if (ms >= 20) {
    Serial0.flush();             // Log fertig senden, im Schlaf steht die UART
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    // Nur der Zeitgeber weckt. Von 1.12.8 bis 1.13.4 weckte auch die serielle Leitung (RX) und hielt das Modul
    // danach 2 min wach: Ohne Eingabe loeste das staendig aus, das Modul zog auch im Stand ~25-30 mA.
    // Pegel halten: Im Leichtschlaf trennt das IDF sonst alle Pins, der CAN-Transceiver bliebe nicht sicher im Standby.
    for (int pin : { PIN_CAN_STBY, PIN_LED_PWR, PIN_LED_CONNECTED, PIN_LED_ACTIVE }) gpio_sleep_sel_dis((gpio_num_t)pin);
    esp_light_sleep_start();
  }
  if (bus_probe()) {
    bus_set(BUS_LISTEN);
    // bis zum ersten lesbaren Frame warten, sonst schlaeft das Modul gleich wieder ein
    uint32_t t0 = millis();
    while (millis() - t0 < 400 && !bus_awake()) { bus_loop(); delay(2); }
    if (bus_awake()) {
      was_awake = true;
      mlog("Auto ist wach");
      radio_poll_soon();
    }
  }
}

// LEDs bleiben immer aus (Wunsch des Besitzers: unter der Sitzbank sieht sie niemand)
static void leds_off() {
  pinMode(PIN_LED_PWR, OUTPUT);
  pinMode(PIN_LED_CONNECTED, OUTPUT);
  pinMode(PIN_LED_ACTIVE, OUTPUT);
  digitalWrite(PIN_LED_PWR, LOW);
  digitalWrite(PIN_LED_CONNECTED, HIGH);
  digitalWrite(PIN_LED_ACTIVE, HIGH);
}

void setup() {
  setCpuFrequencyMhz(80);        // reicht fuer CAN und Funk, braucht weniger Strom als 160 MHz
  leds_off();
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);      // ohne PC nie blockieren
  Serial0.setTxBufferSize(1024); // Log ueber den CH343 (USB-C des WiCAN-USB), blockiert nicht
  Serial0.begin(115200);
  delay(200);
  mlog(FW_NAME " " FW_VERSION ", Startgrund %d", (int)esp_reset_reason());

  // Fest verbaut: Haengt das Programm 20 s, startet es neu
  esp_task_wdt_config_t w = {};
  w.timeout_ms = 20000;
  w.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);
  esp_task_wdt_add(nullptr);

  bus_begin();
  bus_set(BUS_LISTEN);
  radio_begin(esp_reset_reason() == ESP_RST_POWERON);
}

void loop() {
  esp_task_wdt_reset();
  serial_loop();
  bus_loop();
  uint8_t before = ex.result;
  exec_loop(ex, car, bus_info(), IO, millis());
  if (ex.result != before) {
    mlog("Befehl %u: Ergebnis %u nach %u Versuch(en)", ex.cmd, ex.result, ex.tries);
    radio_poll_soon();
  }
  if (bus_changed()) radio_poll_soon();
  radio_loop();
  if (s_ota) {
    s_ota = false;
    radio_ota_run();                             // kommt nur bei Fehler/Abbruch zurueck
  }
  confirm_loop();

  // Mitschnitt: fertig geworden (Ausloeser, Zeit, von Hand) oder neu angefordert -> schicken,
  // sobald der Haupt-Adapter das Ergebnis des Befehls hat
  cap_loop(millis());
  if ((cap_send_due() || s_cap_resend) && s_result_seen && !exec_running(ex)) {
    if (cap_send_due()) mlog("Mitschnitt fertig: %lu Bytes", (unsigned long)cap_size());
    s_cap_resend = false;
    cap_sent(radio_cap_send());
  }

  if (s_pending_sys && s_result_seen) {
    uint8_t c = s_pending_sys;
    s_pending_sys = KC_NONE;
    if (c == KC_UNPAIR) {
      radio_forget();
      mlog("Entkoppelt, Neustart");
      delay(200);
      ESP.restart();
    }
    maint_run();
  }

  if (may_sleep()) {
    sleep_step();
  } else {
    if (bus_mode() == BUS_OFF) bus_set(BUS_LISTEN);
    if (s_slept) {
      s_slept = false;
      mlog("Modul bleibt wach: %s", awake_reason());
    }
    delay(1);
  }
}
