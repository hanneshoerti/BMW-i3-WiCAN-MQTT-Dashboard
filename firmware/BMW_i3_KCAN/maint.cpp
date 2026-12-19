/*
 * maint.cpp - Wartungs-Hotspot
 * ------------------------------------------------------------------------
 * Wird nur vom Haupt-Adapter aus geoeffnet (Knopf in dessen Weboberflaeche), Passwort aus dem
 * gemeinsamen Schluessel. Schliesst nach 10 min ohne Zugriff von selbst.
 */
#include "maint.h"
#include "kcan_radio.h"
#include "kcan_bus.h"
#include "modul_log.h"
#include "version.h"
#include "hw_usb.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include "esp_task_wdt.h"
#include "esp_wifi.h"

#define MAINT_MS 600000

static WebServer srv(80);
static uint32_t s_until = 0, s_restart = 0;
static bool s_ok = false;

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang='de'><head><meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'><title>K-CAN-Modul</title><style>
body{margin:0;background:#16191d;color:#e9edf2;font:15px/1.5 system-ui,sans-serif}.w{max-width:680px;margin:0 auto;padding:22px 16px}
h1{font-size:24px;margin:0 0 4px}h2{font-size:17px;margin:0 0 10px}.s{color:#8c96a3;font-size:13px}
.c{background:#1d2126;border:1px solid #2f353d;border-radius:14px;padding:18px;margin:14px 0}
button{background:#1c69d4;color:#fff;border:0;border-radius:9px;padding:10px 20px;font:600 15px system-ui;margin-top:12px;cursor:pointer}
button.g{background:#242930;border:1px solid #2f353d}progress{width:100%;display:none;margin-top:12px}
pre{font:12px/1.5 ui-monospace,Consolas,monospace;white-space:pre-wrap;margin:0;color:#c3cad3}</style></head><body><div class='w'>
<h1>K-CAN-Modul</h1><div class='s'>Firmware %VER%. Wartung, schließt nach 10 Minuten ohne Zugriff.</div>
<div class='c'><h2>Firmware aktualisieren</h2><input type='file' id='f' accept='.bin'><br><button onclick='up()'>Hochladen</button>
<progress id='p' max='100' value='0'></progress><div id='m' class='s'></div></div>
<div class='c'><h2>Protokoll</h2><pre>%LOG%</pre></div>
<button class='g' onclick="fetch('/ende',{method:'POST'}).then(()=>document.body.textContent='Modul startet neu. Wieder mit dem normalen WLAN verbinden.')">Wartung beenden</button>
</div><script>function up(){const f=document.getElementById('f').files[0],m=document.getElementById('m'),p=document.getElementById('p');
if(!f){m.textContent='Bitte eine .bin-Datei wählen.';return}const x=new XMLHttpRequest(),d=new FormData();d.append('u',f,f.name);p.style.display='block';
x.upload.onprogress=e=>{p.value=e.loaded/e.total*100;m.textContent=Math.round(p.value)+' %'};
x.onload=()=>m.textContent=x.status==200?'Fertig. Das Modul startet neu und meldet sich beim Haupt-Adapter.':'Fehler: '+x.responseText;
x.onerror=()=>m.textContent='Verbindung abgebrochen.';x.open('POST','/update');x.send(d)}</script></body></html>)HTML";

static void touch() { s_until = millis() + MAINT_MS; }

static String html_esc(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  return s;
}

static void h_root() {
  touch();
  String p = FPSTR(PAGE), l;
  for (int i = 0; i < mlog_count(); i++) l += html_esc(mlog_line(i)) + "\n";
  p.replace("%VER%", FW_VERSION);
  p.replace("%LOG%", l);
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(200, "text/html; charset=utf-8", p);
}

static void h_upload() {
  HTTPUpload &u = srv.upload();
  touch();
  esp_task_wdt_reset();
  if (u.status == UPLOAD_FILE_START) {
    s_ok = false;
    mlog("Update: %s", u.filename.c_str());
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    Update.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    s_ok = Update.end(true);
    mlog(s_ok ? "Update: %u Bytes" : "Update fehlgeschlagen (%u Bytes)", (unsigned)u.totalSize);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

static void h_update_done() {
  if (!s_ok) {
    srv.send(500, "text/plain", Update.errorString());
    return;
  }
  srv.send(200, "text/plain", "OK");
  s_restart = millis() + 1500;
}

void maint_run() {
  char pw[11];
  radio_maint_password(pw);
  if (!pw[0]) return;
  mlog("Wartungs-Hotspot BMW-i3-KCAN offen");
  bus_set(BUS_OFF);
  radio_off();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("BMW-i3-KCAN", pw);
  // radio_off() stoppt das WLAN direkt (esp_wifi_stop). Davon weiss der Arduino-Teil nichts und startet es
  // in WiFi.mode() nicht wieder: Der Hotspot war bis 1.12.5 eingerichtet, aber nie an. Darum hier selbst starten.
  esp_wifi_start();
  mlog("Hotspot %s", WiFi.softAPIP().toString().c_str());
  srv.on("/", HTTP_GET, h_root);
  srv.on("/update", HTTP_POST, h_update_done, h_upload);
  srv.on("/ende", HTTP_POST, []() { srv.send(200, "text/plain", "OK"); s_restart = millis() + 800; });
  srv.onNotFound([]() { srv.sendHeader("Location", "http://192.168.4.1/", true); srv.send(302, "text/plain", ""); });
  srv.begin();
  touch();
  while ((int32_t)(s_until - millis()) > 0 && !(s_restart && (int32_t)(millis() - s_restart) >= 0)) {
    esp_task_wdt_reset();
    srv.handleClient();
    digitalWrite(PIN_LED_CONNECTED, (millis() / 250) & 1);
    delay(2);
  }
  ESP.restart();
}
