#!/usr/bin/env python3
"""
Vorschau der Weboberflaeche ohne Hardware.

Liest HTML/CSS/JS direkt aus firmware/BMW_i3_WiCAN/web_pages.h, liefert die
Seiten mit Beispieldaten aus und macht auf Wunsch Screenshots (Playwright).

    python3 tools/web_preview.py              # http://localhost:8080
    python3 tools/web_preview.py --shots      # docs/web_*.png
"""
import json
import time
import re
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = (ROOT / "firmware/BMW_i3_WiCAN/web_pages.h").read_text(encoding="utf-8")


def block(name):
    m = re.search(r"static const char " + name + r"\[\] PROGMEM = R\"HTML\((.*?)\)HTML\";", SRC, re.S)
    return m.group(1)


HEAD, FOOT = block("PAGE_HEAD"), block("PAGE_FOOT")
FWVER = re.search(r'FW_VERSION "([^"]+)"', (ROOT / "firmware/BMW_i3_WiCAN/version.h").read_text()).group(1)
LANG = 1 if "--en" in sys.argv else 0
CHARGING = "--charging" in sys.argv

# Uebersetzungstabelle aus i18n.cpp lesen (wie i18n_apply in der Firmware)
_lit = r'(?:\s*"(?:[^"\\]|\\.)*")+'
TR = {}
for m in re.finditer(r'\{\s*"(\w+)",(' + _lit + r')\s*,(' + _lit + r')\s*\}',
                     (ROOT / "firmware/BMW_i3_WiCAN/i18n.cpp").read_text(encoding="utf-8")):
    txt = lambda g: "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', g)).replace('\\"', '"')
    TR[m.group(1)] = (txt(m.group(2)), txt(m.group(3)))


def tr(html):
    return re.sub(r"\{\{(\w+)\}\}", lambda m: TR[m.group(1)][LANG] if m.group(1) in TR else m.group(0), html)


NAV = [("/", "Status"), ("/mehr", ("Mehr Werte", "More values")), ("/config", ("Einstellungen", "Settings")), ("/update", "Update"),
       ("/dp", ("Diagnose", "Diagnostics"))]


def meta():
    """Beschreibung aller Werte wie /api/meta: aus der Firmware-Quelle gebaut (tools/meta_dump.cpp)"""
    import subprocess, tempfile
    exe = Path(tempfile.gettempdir()) / "i3_meta_dump"
    subprocess.run(["g++", "-std=c++17", "-I" + str(ROOT / "firmware/BMW_i3_WiCAN"), str(ROOT / "tools/meta_dump.cpp"),
                    str(ROOT / "firmware/BMW_i3_WiCAN/i3_protocol.cpp"), "-o", str(exe)], check=True)
    return subprocess.run([str(exe), "en" if LANG else "de"], check=True, capture_output=True, text=True).stdout


def page(title, active, body):
    nav = "".join(f"<a href='{u}'{' class=\"act\"' if u == active else ''}>{t if isinstance(t, str) else t[LANG]}</a>"
                  for u, t in NAV)
    t = title if isinstance(title, str) else title[LANG]
    page = HEAD + f"<nav><span class='brand'>BMW i3 WiCAN<small class='ver'>{FWVER}</small></span>{nav}</nav><div class='w'><h1>{t}</h1>" + body + FOOT
    return tr(page.replace("{{fwver}}", FWVER))


LIVE_END = 600 + time.time() if "--live" in sys.argv else 0

API = {
    "v": {"soc": 98.7, "soc_hv": 81.2, "soc_max": 84.7, "soc_min": 11.0, "spannung": 389.9, "strom": -3.77,
          "leistung": -1.47, "temp_min": -5.0, "temp_max": -3.0, "temp_avg": -3.7, "zelle_min": 4.059,
          "zelle_max": 4.063, "zelle_avg": 4.061, "kapazitaet": 86.67, "kapazitaet_min": 86.02,
          "kapazitaet_max": 87.76, "soh": 86, "reichweite": 161, "aussentemp": -6.0,
          "ac_spannung": 0, "ac_strom": 0, "ac_leistung": 0, "restladezeit": 0, "ac_phasen": 0, "ladeverfahren": 0, "ladestatus": 0,
          "reichweite_kombi": 108, "reichweite_comfort": 102, "reichweite_ecopro": 102, "reichweite_ecoproplus": 161,
          "innentemp": 19, "kilometerstand": 61842,
          "reifen_vl": 2.38, "reifen_vr": 2.41, "reifen_hl": 2.62, "reifen_hr": 2.79,
          "reifen_soll_vl": 2.4, "reifen_soll_vr": 2.4, "reifen_soll_hl": 2.8, "reifen_soll_hr": 2.8,
          "reifentemp_vl": 4, "reifentemp_vr": 4, "reifentemp_hl": 3, "reifentemp_hr": 3,
          "reifensensor_vl": 41, "reifensensor_vr": 43, "reifensensor_hl": 40, "reifensensor_hr": 44,
          "nebenverbraucher": 2.85, "verbrauch_reichweite": 15.5, "verbrauch_fahrt": 14.2, "tempo_fahrt": 36.6,
          "verbrauch_reset": 15.9, "tempo_reset": 34.5,
          "widerstand": 0.903, "alterungsfaktor": 90.3, "zell_soc_min": 81.23, "zell_soc_max": 83.02, "zell_soc": 81.92,
          "geschwindigkeit": 0, "parkbremse": 1, "klimakompressor": 0, "klimakompressor_leistung": 0, "klima_aus": 0,
          "ladekabel": 0, "fahrbereit": 0, "ladestecker": 0, "motortemp_1": 2, "motortemp_2": 3, "ruhespannung_min": 3.889},
    "mode": "wach", "awake": 1, "busc": 1, "mq": 1, "vbat": 14.12, "awakev": 13.2, "sleep": 1, "sleepin": 0, "resp": 1, "bus": "ok",
    "lastresp": 1800, "chg": 0, "sta": 1, "setup": 0, "ssid": "Garage", "ip": "192.168.1.57", "rssi": -61,
    "apssid": "BMW-i3", "apip": "192.168.4.1", "apn": 1, "disp": 1, "dver": "1.12.6", "mqtt": "verbunden", "mqhost": "192.168.1.10",
    "fw": "1.0.0", "host": "bmw-i3", "heap": 151000, "up": 93784,
    # K-CAN-Modul gekoppelt, Auto verriegelt (ohne Modul: {"p": 0})
    "kc": {"p": 1, "on": 1, "pl": 0, "age": 400, "ul": 1, "bus": 1, "bad": 0, "l": 1, "lr": 132, "d": 0, "k": 1,
           "fr": 184220, "er": 0, "up": 93790, "rr": 1, "mac": "A0:76:4E:12:34:56", "fw": FWVER,
           "ck": [2026, 12, 19, 21, 16, 5], "cr": "15 10 05 13 C2 EA 07 F2", "ca": 2, "nt": [2026, 12, 19, 21, 16, 7], "ns": "car",
           "cs": 2, "csec": 74, "cp": 0, "ch": 41250},   # Mitschnitt laeuft, ein frueherer ist gespeichert
}

# DC-Laden (Werte vom Auto, 29.12.2026)
DC = {"soc": 86.0, "soc_hv": 73.9, "spannung": 393.3, "strom": 53.2, "leistung": 20.92, "ac_leistung": 20.92,
      "ac_spannung": 0, "ac_strom": 0, "ac_spannung_2": 0, "ac_strom_2": 0, "ac_spannung_3": 0, "ac_strom_3": 0,
      "ac_phasen": 0, "ladeverfahren": 9, "ladestatus": 2, "restladezeit": 60, "netzfrequenz": 0, "wallbox_strom": 0,
      "lader_hv_strom": 0, "temp_avg": 2.0, "temp_min": 1.2, "temp_max": 2.6, "aussentemp": -1.0,
      "reichweite": 192, "reichweite_kombi": 162, "reichweite_comfort": 132, "reichweite_ecopro": 159, "reichweite_ecoproplus": 192}
PH3 = {"ac_spannung": 236, "ac_spannung_2": 236, "ac_spannung_3": 233, "ac_strom": 15.8, "ac_strom_2": 15.2, "ac_strom_3": 15.9,
       "ac_leistung": 11.02, "leistung": 10.4, "ac_phasen": 3, "restladezeit": 71, "wallbox_strom": 19}

RC = {"entriegeln": (1, "Entriegeln", "Unlock"), "verriegeln": (2, "Verriegeln", "Lock"),
      "klimatisieren": (3, "Klimatisieren", "Climate"), "lichthupe": (4, "Lichthupe", "Flash lights")}
RC_LAST = {}


def kcan():
    """Zustand des K-CAN-Moduls, spielt Befehle aus /api/remote durch (2,5 s)"""
    k = dict(API["kc"])
    if "--nokcan" in sys.argv:
        return {"p": 0}
    if "--defpass" in sys.argv:
        k["ul"] = 0
    if RC_LAST:
        n, de, en = RC[RC_LAST["c"]]
        dt = time.time() - RC_LAST["t"]
        run = dt < 2.5
        k.update(c=n, r=1 if run else 2, a=int((dt if run else dt - 2.5) * 1000), ct=en if LANG else de,
                 rt=("sending" if LANG else "wird gesendet") if run else ("done" if LANG else "erledigt"))
        if not run and n == 1:
            k.update(l=3, lr=131)
    return k

DP = {
    "req": [
        {"n": "SOC", "ecu": "07", "did": "DDBC", "raw": "62 DD BC 03 DB 03 4F 00 6E", "age": 1200, "ok": 412, "fail": 3, "err": ""},
        {"n": "Spannung", "ecu": "07", "did": "DD68", "raw": "62 DD 68 98 50", "age": 400, "ok": 3120, "fail": 2, "err": ""},
        {"n": "Strom", "ecu": "07", "did": "DD69", "raw": "62 DD 69 FF FF FE 87", "age": 300, "ok": 3118, "fail": 4, "err": ""},
        {"n": "SOC HV", "ecu": "07", "did": "DDC4", "raw": "62 DD C4 1F B8 01", "age": 1300, "ok": 410, "fail": 0, "err": ""},
        {"n": "Temperatur", "ecu": "07", "did": "DDC0", "raw": "62 DD C0 FE 0D FE D5 FE 90", "age": 1350, "ok": 410, "fail": 1, "err": ""},
        {"n": "Zellspannung", "ecu": "07", "did": "DDBF", "raw": "62 DD BF 0F DB 0F DF", "age": 1400, "ok": 409, "fail": 0, "err": ""},
        {"n": "Kapazitaet", "ecu": "07", "did": "DFA0", "raw": "62 DF A0 21 9A 22 48 21 DB 9E 8D 9E B7 9E A3 FE 0D FE D5 FE 90 FF FF FF FF 23 44 1F BB 20 6E 20 00 FF FF FF FF FF FF 23 44", "age": 21000, "ok": 31, "fail": 0, "err": ""},
        {"n": "SOH", "ecu": "07", "did": "6335", "raw": "62 63 35 00 00 00 56", "age": 21100, "ok": 31, "fail": 0, "err": ""},
        {"n": "Reichweite", "ecu": "60", "did": "420C", "raw": "62 42 0C 00 6C 00 66 00 66 00 A1", "age": 21200, "ok": 29, "fail": 2, "err": ""},
        {"n": "Aussentemp", "ecu": "60", "did": "D112", "raw": "62 D1 12 44 44", "age": 21300, "ok": 29, "fail": 2, "err": ""},
        {"n": "Lader DF25", "ecu": "15", "did": "DF25", "raw": "62 DF 25 00", "age": 240000, "ok": 4, "fail": 0, "err": ""},
        {"n": "Lader DE86", "ecu": "15", "did": "DE86", "raw": "62 DE 86 00 00 10 68 0F 43 8D 8D 00 00 00 00", "age": 240000, "ok": 4, "fail": 0, "err": ""},
    ],
    "log": ["26:03:04  MQTT: verbunden mit 192.168.1.10:1883", "26:03:02  WLAN: verbunden mit \"Garage\", IP 192.168.1.57, -61 dBm",
            "26:02:55  Bordnetz 14.1 V: Auto wach", "26:02:55  Abfrage freigegeben", "26:02:54  CAN: gestartet (500 kbit/s)",
            "00:01:00  Firmware bestätigt (kein Rollback mehr)", "00:00:00  Start: BMW i3 WiCAN 1.0.0, Bordnetz 12.4 V"],
}

CONFIG_FORM = """<form><div class='card'><h2>Sprache / Language</h2>
<div class='row'><label>Sprache / Language</label><select><option>Deutsch</option></select><div class='h'>Weboberfläche, Home Assistant und Display</div></div></div>
<div class='card'><h2>Heim-WLAN</h2>
<div class='row'><label>WLAN-Name</label><div style='display:flex;gap:8px'><input id='ssid' value='Garage'><button type='button' class='sm' id='sb' onclick='scan()'>Suchen</button></div><div id='nets' class='nets'></div></div>
<div class='row'><label>Passwort</label><input id='pass' type='password' placeholder='gespeichert – leer lassen = unverändert'></div>
<div class='row'><label>2. WLAN (optional)</label><input value='Zuhause'><div class='h'>z. B. Garage und Haus</div></div>
<div class='row'><label>Gerätename</label><input value='bmw-i3'><div class='h'>erreichbar als http://name.local</div></div></div>
<div class='card'><h2>Hotspot (Display &amp; Einrichtung)</h2>
<div class='row'><label>Hotspot-Name</label><input value='BMW-i3'><div class='h'>muss im Display gleich eingestellt sein</div></div>
<div class='row'><label>Hotspot-Passwort</label><input type='password' placeholder='gespeichert – leer lassen = unverändert'><div class='h'>mind. 8 Zeichen, Standard: i3dashboard</div></div>
<div class='row'><label>API-PIN (Display)</label><input value=''><div class='h'>optional, 4–10 Ziffern, schützt /api/data. Im Display gleich eintragen. Leer = aus.</div></div></div>
<div class='card'><h2>MQTT</h2>
<div class='row'><label>MQTT aktiv</label><div><input type='checkbox' checked></div></div>
<div class='row'><label>Server</label><input value='192.168.1.10'><div class='h'>IP oder Name des Brokers (ioBroker, Mosquitto, Home Assistant)</div></div>
<div class='row'><label>Port</label><input value='1883'></div>
<div class='row'><label>Topic-Präfix</label><input value='bmw_i3'><div class='h'>Topics: präfix/Akku/SOC usw.</div></div>
<div class='row'><label>Home-Assistant-Discovery</label><div><input type='checkbox' checked></div><div class='h'>legt alle Sensoren in Home Assistant automatisch an</div></div></div>
<div class='card'><h2>Energie</h2><div class='info'>Der Adapter sendet nur, wenn das Bordnetz über der Wach-Schwelle liegt (DC/DC-Wandler aktiv: Fahren, Laden, Klimatisierung). So weckt er das Auto nie auf.</div>
<div class='row'><label>Auto wach ab (V)</label><input value='13.2'><div class='h'>Standard 13,2 V. 0 = Spannung ignorieren und immer abfragen (nur zum Testen!)</div></div>
<div class='row'><label>Schlafmodus</label><div><input type='checkbox' checked></div><div class='h'>WLAN und CAN aus, wenn das Auto schläft (gleiches Verfahren wie die Original-Firmware)</div></div>
<div class='row'><label>Schlafen nach (min)</label><input value='3'></div></div>
<div class='btns'><input type='submit' value='Speichern &amp; neu starten'></div></form>"""


def config_form(en):
    """Beispiel-Einstellungen, auf Englisch mit den Texten aus web_ui.cpp: TXT("deutsch", "englisch")"""
    if not en:
        return CONFIG_FORM
    src = (ROOT / "firmware/BMW_i3_WiCAN/web_ui.cpp").read_text(encoding="utf-8")
    lit = r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
    join = lambda s: "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', s))
    pairs = {join(a): join(b) for a, b in re.findall(r"TXT\(\s*" + lit + r",\s*" + lit + r"\)", src)}
    pairs.update({"gespeichert – leer lassen = unverändert": "saved – leave empty to keep", "Zuhause": "Home", ">Deutsch<": ">English<"})
    f = CONFIG_FORM
    for de in sorted(pairs, key=len, reverse=True):
        if len(de) > 4:
            f = f.replace(de, pairs[de])
    return f


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, body, ctype="text/html; charset=utf-8"):
        b = body.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_POST(self):   # /api/refresh, /reboot usw.: nur bestaetigen
        global LIVE_END
        if self.path.startswith("/api/live"):
            LIVE_END = time.time() + 600 if "on=1" in self.path else 0
            self.send(json.dumps({"live": max(0, int(LIVE_END - time.time() + 0.999))}), "application/json")
            return
        if self.path.startswith("/api/remote?cmd="):
            assert self.headers.get("X-I3") == "1"
            RC_LAST.update(c=self.path.split("=")[1], t=time.time())
        if self.path.startswith("/api/kcanupd"):
            self.send('{"err":"Vorschau: kein echtes Modul"}', "application/json")
            return
        if self.path.startswith("/api/dispupd"):
            self.send('{"err":"Vorschau: kein echtes Display"}', "application/json")
            return
        if self.path.startswith("/api/kcan?do=maint"):
            self.send('{"ok":1,"ssid":"BMW-i3-KCAN","pass":"beispiel23"}', "application/json")
            return
        self.send('{"ok":1}', "application/json")

    def do_GET(self):
        p = self.path.split("?")[0]
        if p == "/":
            self.send(page("BMW i3", "/", block("PAGE_STATUS")))
        elif p == "/dp":
            self.send(page(("Diagnose", "Diagnostics"), "/dp", block("PAGE_DIAG")))
        elif p == "/mehr":
            self.send(page(("Mehr Werte", "More values"), "/mehr", block("PAGE_MORE")))
        elif p == "/api/meta":
            self.send(META, "application/json")
        elif p == "/api/kcanupd":
            self.send(json.dumps({"paired": 1, "online": 1, "fw": "1.12.5", "st": "idle", "pct": 0}), "application/json")
        elif p == "/api/dispupd":
            self.send(json.dumps({"disp": 1, "ver": "1.12.4", "st": "idle"}), "application/json")
        elif p == "/api/sohhist":
            self.send(soh_hist(), "application/json")
        elif p == "/update":
            self.send(page("Firmware-Update", "/update", block("PAGE_UPDATE")))
        elif p == "/config":
            self.send(page(("Einstellungen", "Settings"), "/config", config_form(LANG) + block("KCAN_CARD") + block("CONFIG_SCRIPT")))
        elif p == "/scan":
            self.send(json.dumps([{"s": "Garage", "r": -52, "e": 1}, {"s": "Zuhause", "r": -71, "e": 1},
                                  {"s": "Nachbar-5G", "r": -84, "e": 1}, {"s": "Garage", "r": -60, "e": 1},
                                  {"s": "Gast", "r": -66, "e": 0}]), "application/json")
        elif p == "/api":
            a = json.loads(json.dumps(API))
            if CHARGING:
                a["v"].update(soc=93.2, soc_hv=77.6, spannung=371.4, strom=3.4, leistung=1.26, temp_avg=-1.9,
                              temp_min=-3.0, temp_max=-0.8, ac_spannung=230, ac_strom=5.9, ac_leistung=1.36,
                              restladezeit=226, ac_phasen=1, ladeverfahren=2, ladestatus=2, reichweite=145, aussentemp=-7.0,
                              reichweite_kombi=145, reichweite_comfort=133, reichweite_ecopro=145, reichweite_ecoproplus=145,
                              lader_hv_spannung=390.6, lader_hv_strom=3.3, netzfrequenz=49.75,
                              lader_leistungsgrenze=100, wallbox=1, wallbox_strom=16,
                              ac_spannung_2=0, ac_spannung_3=0, ac_strom_2=0, ac_strom_3=0)
                if "--3ph" in sys.argv:
                    a["v"].update(ac_spannung_2=231, ac_spannung_3=229, ac_strom_2=15.9, ac_strom_3=16.0,
                                  ac_strom=16.0, ac_leistung=11.0, leistung=10.4, ac_phasen=3)
                if "--dc" in sys.argv:
                    a["v"].update(DC)
                    a["dc"] = 1
                a["chg"] = 1
                if "--est" in sys.argv: a["socest"] = 1
            if LANG:
                a.update(mode="awake", mqtt="connected")
            a["kc"] = kcan()
            a["live"] = max(0, int(LIVE_END - time.time() + 0.999))
            self.send(json.dumps(a), "application/json")
        elif p == "/api/hist":
            import math
            pts = []
            for i in range(240):
                ago = (239 - i) * 30
                if 2400 < ago < 3300:      # Auto hat geschlafen: kein SOC, CAN still
                    pts.append([ago, None, None, 0])
                    continue
                t = i / 239
                soc = 62 + 32 * t if CHARGING else 81 - 18 * t
                kw = (1.3 + 0.1 * math.sin(i / 5)) if CHARGING else (-12 - 10 * math.sin(i / 7) - (6 if i % 17 < 4 else 0) + (14 if i % 23 < 3 else 0))
                pts.append([ago, round(soc, 1), round(kw, 2), 1])
            self.send(json.dumps({"step": 30, "p": pts}), "application/json")
        elif p == "/api/dp":
            self.send(json.dumps(DP), "application/json")
        else:
            self.send_error(404)


META = meta()


def soh_hist(days=330):
    """Beispiel fuer /api/sohhist: SOH und Kapazitaet sinken langsam, mit Luecken (Auto nicht gefahren)"""
    import math, random, time
    random.seed(3)
    today, pts = int(time.time() // 86400), []
    for i in range(days):
        if random.random() < 0.25:
            continue
        x = i / days
        cap = 88.4 - 1.7 * x + 0.25 * math.sin(i / 23) + random.uniform(-0.12, 0.12)
        soh = round(88 - 2.2 * x)
        pts.append([today - days + 1 + i, soh, round(cap, 2)])
    return json.dumps({"p": pts})


def main():
    srv = ThreadingHTTPServer(("127.0.0.1", 8080), H)
    if "--shots" not in sys.argv:
        print("http://localhost:8080")
        srv.serve_forever()
        return
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    from playwright.sync_api import sync_playwright
    with sync_playwright() as pw:
        br = pw.chromium.launch(executable_path="/usr/bin/google-chrome" if Path("/usr/bin/google-chrome").exists() else None)
        sfx = ("_charging" if CHARGING else "") + ("_en" if LANG else "")
        # Pfad, Name, Breite, Hoehe, Ausschnitt: True = ganze Seite, False = Fenster, "#id" = nur dieses Element
        shots = [("/", "web_status", 1000, 900, True), ("/", "web_top", 1000, 760, False)]
        if not CHARGING:
            shots += [("/", "web_mobile", 400, 860, False), ("/config", "web_config", 1000, 900, False),
                      ("/dp", "web_diagnose", 1000, 900, False), ("/mehr", "web_more", 1000, 900, False),
                      ("/", "web_remote", 1000, 900, "#rc"), ("/config", "web_kcan", 1000, 900, "#kc")]
        # Auto-Karte in verschiedenen Zustaenden: Werte im Browser aendern, danach nicht mehr abfragen
        hot = {"soc": 46, "motortemp_1": 84, "motortemp_2": 91, "innentemp": 43, "aussentemp": 34, "temp_avg": 46}
        drive = {"soc": 62, "motortemp_1": 48, "motortemp_2": 56, "innentemp": 21, "aussentemp": 18.5, "temp_avg": 24.3}
        cars = [("web_car", {"v": {"soc": 64}}, 1000)] if CHARGING else [
            ("web_car", {"v": {"soc": 71}}, 1000), ("web_car_open", {"v": hot, "kc": {"d": 63, "l": 2}}, 1000),
            ("web_car_door", {"v": drive, "kc": {"d": 33, "l": 2}}, 1000),
            ("web_car_tire", {"v": dict(drive, reifen_hl=2.52, reifen_vr=1.95)}, 1000), ("web_car_mobile", {"v": drive}, 400)]
        shots += [("/", n, w, 1200, "#car", mod) for n, mod, w in cars]
        if CHARGING:
            shots += [("/", "web_charge_dc", 1000, 1200, "#chg", {"v": DC, "dc": 1}), ("/", "web_charge_3ph", 1000, 1200, "#chg", {"v": PH3})]
        for path, name, w, h, full, *mod in shots:
            name += sfx if not name.startswith("web_charge_") else ("_en" if LANG else "")
            pg = br.new_page(viewport={"width": w, "height": h}, device_scale_factor=1 if w > 500 else 2)
            errors = []
            pg.on("pageerror", lambda e: errors.append(str(e)))   # JavaScript-Fehler = Seite kaputt
            pg.goto("http://127.0.0.1:8080" + path)
            pg.wait_for_timeout(2500)
            if mod:
                pg.evaluate("""async m=>{window.poll=()=>{};clearTimeout(PT);const d=await(await fetch('/api')).json();
                    Object.assign(d.v,m.v||{});Object.assign(d.kc,m.kc||{});d.dc=m.dc||0;upd(d);clearTimeout(PT);
                    document.querySelector('nav').style.position='static'}""", mod[0])
                pg.wait_for_timeout(1500)
            if isinstance(full, str):
                pg.locator(full).screenshot(path=str(ROOT / f"docs/{name}.png"))
            else:
                pg.screenshot(path=str(ROOT / f"docs/{name}.png"), full_page=full)
            print(f"docs/{name}.png")
            if errors:
                print(f"FEHLER in {path}: {errors}")
                sys.exit(1)
        br.close()
    srv.shutdown()


if __name__ == "__main__":
    main()
