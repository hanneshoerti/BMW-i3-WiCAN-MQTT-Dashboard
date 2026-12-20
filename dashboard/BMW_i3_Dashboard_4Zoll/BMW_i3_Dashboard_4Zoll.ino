/*
 * ============================================================================
 *  BMW_i3_Dashboard_4Zoll - Anzeige fuer den BMW i3 auf dem Waveshare
 *  ESP32-S3-Touch-LCD-4 (480 x 480, V3 und V4)
 * ============================================================================
 *  Holt die Werte wie das 1,8-Zoll-Display per WLAN vom WiCAN (eigene Firmware
 *  aus diesem Repository, /api/data). CAN am Display bleibt frei.
 *
 *  Bedienung
 *    Wischen links/rechts   Seite wechseln: Fahren, Fahrt, Akku, Reifen
 *    Sonne/Mond             Helligkeit Tag/Nacht (mit K-CAN-Modul auch automatisch nach dem Fahrlicht)
 *    Zahnrad                Einstellungen
 *    BOOT-Taster            kurz = naechste Seite, lang = Tag/Nacht (geht auch ohne Touch)
 *
 *  Bauen:  ./tools/fetch_display_libs.sh   (einmalig)
 *          pio run -e dashboard4 -t upload
 *
 *  Hotspot-Name und -Passwort: ../BMW_i3_Dashboard/dashboard_config.h
 *  Nutzung auf eigene Gefahr. Siehe README.md.
 * ============================================================================
 */
#include <Arduino.h>
#include <HWCDC.h>
#include <Preferences.h>
#include "ui4.h"
#include "board4.h"

#define DASH4_BUILD 2
#define BOOT_BTN_PIN 0
#define SCREEN_OFF_MS (5UL * 60UL * 1000UL)   // WiCAN meldet 5 min lang "Auto schlaeft": Backlight aus
#define CHARGE_DIM_MS (10UL * 60UL * 1000UL)  // laedt 10 min ohne Bedienung: fast dunkel (Display schonen)
#define CHARGE_DIM_PCT 5

HWCDC USBSerial;
extern const char I3_FW_ID[] = "I3FW-ID:dashboard4";   // Update ueber WLAN nimmt nur Dateien mit dieser Kennung

static ui4_settings_t cfg;
static bool carActive = false;                // frische Daten: Auto wach, laedt oder Strom fliesst
static uint32_t lastActive = 0;
static bool charging = false;                 // frische Daten: Auto laedt
static bool chgDim = false;                   // beim Laden heruntergeregelt
static uint32_t chgCalm = 0;                  // seit dann laedt es ohne Bedienung
static uint32_t lastButton = 0;

static int activeBrightness(const ui4_settings_t *s) {
  if (chgDim) return CHARGE_DIM_PCT;
  return s->night ? s->bright_night : s->bright_day;
}

static void saveSettings() {
  Preferences p;
  p.begin("i3dash4", false);
  p.putInt("day", cfg.bright_day);
  p.putInt("nightb", cfg.bright_night);
  p.putBool("night", cfg.night);
  p.putBool("autonight", cfg.auto_night);
  p.putBool("flip", cfg.flipped);
  p.putString("apipin", cfg.api_pin);
  p.end();
}

static void onSettings(const ui4_settings_t *s, bool save) {
  board_set_brightness(activeBrightness(s));
  if (!save) return;                          // nur Vorschau beim Schieben
  if (s->flipped != cfg.flipped) board_set_flipped(s->flipped);
  cfg = *s;
  wican_set_api_pin(cfg.api_pin);
  saveSettings();
}

static void onWicanState(bool connected) { ui4_set_link(connected); }

static void onWicanData(const i3_data_t *d) {
  if (d->lang >= 0 && d->lang != ui_lang()) { // Sprache kommt vom WiCAN
    ui_set_lang(d->lang);
    ui4_refresh_lang();
    Preferences p;
    p.begin("i3dash4", false);
    p.putInt("lang", d->lang);
    p.end();
  }
  // Nicht nur die 12-V-Schwelle: Fliesst Strom aus dem oder in den Akku, faehrt oder laedt das Auto
  carActive = d->awake || d->charging || (d->power.valid && fabsf(d->power.v) >= 0.3f);
  charging = d->charging;
  ui4_set_waiting(false);
  ui4_set_data(d);
}

static void handleButton() {
  static bool wasDown = false, longDone = false;
  static uint32_t since = 0;
  bool down = digitalRead(BOOT_BTN_PIN) == LOW;
  uint32_t now = millis();
  if (down && !wasDown) {
    since = now;
    longDone = false;
    lastActive = now;
    lastButton = now;
  } else if (down && !longDone && now - since > 700) {
    longDone = true;
    ui4_toggle_night();
  } else if (!down && wasDown && !longDone && now - since > 30) {
    ui4_next_page();
  }
  wasDown = down;
}

void setup() {
  USBSerial.begin(115200);
  USBSerial.setTxTimeoutMs(0);
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);

  Preferences p;
  p.begin("i3dash4", true);
  cfg.bright_day = constrain(p.getInt("day", 100), 5, 100);
  cfg.bright_night = constrain(p.getInt("nightb", 35), 5, 100);
  cfg.night = p.getBool("night", false);
  cfg.auto_night = p.getBool("autonight", true);
  cfg.flipped = p.getBool("flip", false);
  strlcpy(cfg.api_pin, p.getString("apipin", "").c_str(), sizeof(cfg.api_pin));
  int lang = p.getInt("lang", 0);
  p.end();

  board_begin(cfg.flipped);
  strlcpy(cfg.board, board_name(), sizeof(cfg.board));
  cfg.soft_dim = board_soft_dim();
  ui_set_lang(lang);
  ui4_create(&cfg, onSettings);
  board_set_brightness(activeBrightness(&cfg));

  wican_set_api_pin(cfg.api_pin);
  wican_set_callbacks(onWicanState, onWicanData);
  wican_start(WICAN_AP_SSID, WICAN_AP_PASS);

  USBSerial.printf("[BMW_i3_Dashboard_4Zoll] Build %d, frei intern %u, PSRAM %u\n", DASH4_BUILD,
                   (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

void loop() {
  lv_timer_handler();
  handleButton();
  wican_loop();

  static uint32_t lastSlow = 0;
  uint32_t now = millis();
  if (now - lastSlow >= 500) {
    lastSlow = now;
    if (wican_data_age_ms() > WICAN_STALE_MS) {
      ui4_set_waiting(true);
      carActive = false;
      charging = false;
    }
    static int lastUpd = -1;
    int upd = wican_update_progress();
    if (upd != lastUpd) {
      lastUpd = upd;
      ui4_show_update(upd);
    }
    // Dunkel nur, wenn der WiCAN ausdruecklich meldet, dass das Auto schlaeft. Ohne Daten vom WiCAN
    // (Verbindung weg, z. B. beim Wechsel vom Heim-WLAN auf den Hotspot) bleibt das Display an:
    // Beim Fahren darf es nie ausgehen. Ohne Strom vom Auto schaltet sich das Display ohnehin ab.
    bool fresh = wican_data_age_ms() <= WICAN_STALE_MS;
    if (carActive || !fresh || upd >= 0 || now - board_last_touch_ms() < 1000) lastActive = now;
    board_set_backlight(now - lastActive < SCREEN_OFF_MS);
    // Beim Laden bleibt das Display an (Klemme 30B ist an): nach 10 min ohne Bedienung auf 5 % herunter.
    // Antippen oder BOOT-Taste: wieder normal hell, nach 10 min wieder dunkel.
    if (!charging || upd >= 0 || now - board_last_touch_ms() < 1000 || now - lastButton < 1000) chgCalm = now;
    bool dim = now - chgCalm >= CHARGE_DIM_MS;
    if (dim != chgDim) {
      chgDim = dim;
      board_set_brightness(activeBrightness(&cfg));
    }
    static bool half = false;
    half = !half;
    if (half) ui4_refresh_settings();
  }
  delay(4);
}
