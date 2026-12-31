#!/usr/bin/env python3
"""
Baut die Online-Demo der Weboberflaeche (GitHub Pages) als statische Seiten.

Gleiche Seiten wie in der Firmware (aus web_pages.h, wie tools/web_preview.py), aber ohne Server:
ein kleines Skript beantwortet die Anfragen (/api, /api/hist, ...) im Browser mit Beispieldaten
und laesst die Werte etwas schwanken. Oben waehlt man das Szenario (Geparkt, Fahrt, Laden).
Dazu das 4-Zoll-Display (display4.html): die echte Oberflaeche der Firmware als WebAssembly,
uebersetzt von tools/build_display4_web.sh (braucht Emscripten und lib_display4/), Quellen in tools/demo_display4/.

    python3 tools/build_demo.py [ziel]     # Standard: site/  (Deutsch), site/en/ (Englisch)
    python3 tools/build_demo.py --no-display4 [ziel]     # nur die Weboberflaeche, ohne Emscripten
"""
import importlib.util
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ARGS = [a for a in sys.argv[1:] if not a.startswith("--")]
OUT = Path(ARGS[0]).resolve() if ARGS else ROOT / "site"
DISPLAY4 = "--no-display4" not in sys.argv

PAGES = [  # Datei, Pfad in der Firmware, Titel
    ("index.html", "/", "BMW i3"),
    ("mehr.html", "/mehr", ("Mehr Werte", "More values")),
    ("config.html", "/config", ("Einstellungen", "Settings")),
    ("update.html", "/update", "Firmware-Update"),
    ("dp.html", "/dp", ("Diagnose", "Diagnostics")),
]
LINKS = {path: f for f, path, _ in PAGES}


def load_preview(en):
    """tools/web_preview.py als Modul laden (liest die Sprache aus sys.argv)"""
    argv = sys.argv
    sys.argv = ["web_preview.py"] + (["--en"] if en else [])
    try:
        spec = importlib.util.spec_from_file_location(f"web_preview_{int(en)}", ROOT / "tools/web_preview.py")
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
    finally:
        sys.argv = argv
    return mod


def scenarios(wp, en):
    """Beispieldaten je Szenario, wie in web_preview.py"""
    base = json.loads(json.dumps(wp.API))
    if en:
        base.update(mode="awake", mqtt="connected")
    base["fw"] = wp.FWVER
    park = json.loads(json.dumps(base))
    park["v"].update(leistung=-2.95, strom=-7.6, nebenverbraucher=2.85, klimakompressor=1, klimakompressor_leistung=35,
                     innentemp=17)
    drive = json.loads(json.dumps(base))
    drive["v"].update(soc=71.4, soc_hv=62.0, spannung=372.0, strom=-48.0, leistung=-17.9, geschwindigkeit=62,
                      fahrbereit=1, parkbremse=0, reichweite=118, reichweite_kombi=96, reichweite_comfort=88,
                      reichweite_ecopro=104, reichweite_ecoproplus=118, temp_avg=12.4, temp_min=11.8, temp_max=13.1,
                      innentemp=21, nebenverbraucher=1.2, aussentemp=8.5, motortemp_1=48, motortemp_2=51)
    drive["disp"] = 1
    chg = json.loads(json.dumps(base))
    chg["v"].update(soc=93.2, soc_hv=77.6, spannung=371.4, strom=3.4, leistung=1.26, temp_avg=-1.9,
                    temp_min=-3.0, temp_max=-0.8, ac_spannung=230, ac_strom=5.9, ac_leistung=1.36,
                    restladezeit=226, ac_phasen=1, ladeverfahren=2, ladestatus=2, reichweite=145, aussentemp=-7.0,
                    reichweite_kombi=145, reichweite_comfort=133, reichweite_ecopro=145, reichweite_ecoproplus=145,
                    lader_hv_spannung=390.6, lader_hv_strom=3.3, netzfrequenz=49.75,
                    lader_leistungsgrenze=100, wallbox=1, wallbox_strom=16, ladekabel=1, ladekabel_strom=32,
                    ac_spannung_2=0, ac_spannung_3=0, ac_strom_2=0, ac_strom_3=0)
    chg["chg"] = 1
    chg3 = json.loads(json.dumps(chg))
    chg3["v"].update(soc=54.0, soc_hv=47.0, ac_spannung=230, ac_spannung_2=231, ac_spannung_3=229, ac_strom=16.0,
                     ac_strom_2=15.9, ac_strom_3=16.0, ac_leistung=11.0, leistung=10.4, strom=28.1,
                     restladezeit=118, lader_hv_strom=27.0, ac_phasen=3)
    dc = json.loads(json.dumps(chg))
    dc["v"].update(wp.DC)
    dc["dc"] = 1
    return {"park": park, "drive": drive, "chg": chg, "chg3": chg3, "dc": dc}


DEMO_JS = r"""
(function(){
const SC=__SC__,META=__META__,DP=__DP__,SOH=__SOH__,LANG_EN=__EN__;
const T=LANG_EN?{msg:'Demo: not available here.'}:{msg:'Demo: hier nicht möglich.'};
let sc='park';try{sc=sessionStorage.getItem('i3demo')||'park'}catch(e){}
if(!SC[sc])sc='park';
window.__demoSet=function(s){try{sessionStorage.setItem('i3demo',s)}catch(e){}location.reload()};
window.__demoSc=sc;
const t0=Date.now(),R=(a,b)=>a+Math.random()*(b-a);
let walk=0;
function api(){const a=JSON.parse(JSON.stringify(SC[sc])),v=a.v,s=(Date.now()-t0)/1000;
 a.up=93784+Math.round(s);a.lastresp=Math.round(R(200,1800));a.heap=151000+Math.round(R(-2000,2000));
 if(sc=='drive'){walk=Math.max(-0.6,Math.min(1,walk+R(-0.25,0.25)));const p=walk>0?walk*55:walk*25;
  v.leistung=-p;v.strom=v.leistung*1000/v.spannung;v.geschwindigkeit=Math.max(0,62+walk*40);v.soc-=s/600}
 else if(sc=='park'){v.leistung=-2.95+R(-0.15,0.15);v.strom=v.leistung*1000/v.spannung;v.nebenverbraucher=-v.leistung-0.1}
 else{const k=sc=='dc'?20.9:sc=='chg3'?10.4:1.26;v.leistung=k+R(-0.04,0.04);if(sc=='dc')v.ac_leistung=v.leistung;v.strom=v.leistung*1000/v.spannung;v.soc=Math.min(100,v.soc+s/(sc=='dc'?6:sc=='chg3'?20:160))}
 a.live=left();return a}
function hist(){const P=[],ch=sc=='chg'||sc=='chg3'||sc=='dc';
 for(let i=0;i<240;i++){const ago=(239-i)*30;if(ago>2400&&ago<3300){P.push([ago,null,null,0]);continue}const t=i/239;
  const soc=ch?62+32*t:81-18*t;
  const kw=ch?(sc=='dc'?20.9:sc=='chg3'?10.4:1.3)+0.1*Math.sin(i/5):(-12-10*Math.sin(i/7)-(i%17<4?6:0)+(i%23<3?14:0));
  P.push([ago,Math.round(soc*10)/10,Math.round(kw*100)/100,1])}
 return{step:30,p:P}}
function scan(){return[{s:'Garage',r:-52,e:1},{s:'Zuhause',r:-71,e:1},{s:'Nachbar-5G',r:-84,e:1},{s:'Gast',r:-66,e:0}]}
const J=o=>new Response(JSON.stringify(o),{status:200,headers:{'Content-Type':'application/json'}});
let LE=0;try{LE=+sessionStorage.getItem('i3live')||0}catch(e){}
const left=()=>Math.ceil(Math.max(0,LE-Date.now())/1000);
window.fetch=async function(u,o){const full=(typeof u=='string'?u:u.url).replace(location.origin,'');u=full.split('?')[0];
 if(u=='/api/live'){LE=/on=1/.test(full)?Date.now()+600000:0;try{sessionStorage.setItem('i3live',LE)}catch(e){}return J({live:left()})}
 if(o&&o.method&&o.method.toUpperCase()=='POST')return J({ok:1});
 switch(u){case'/api':return J(api());case'/api/hist':return J(hist());case'/api/sohhist':return J(SOH);
  case'/api/meta':return J(META);case'/api/dp':return J(DP);case'/scan':return J(scan());}
 return new Response('',{status:404})};
XMLHttpRequest.prototype.send=function(){alert(T.msg)};
document.addEventListener('submit',e=>{e.preventDefault();alert(T.msg)},true);
})();
"""

BANNER_CSS = """<style>
.demo{display:flex;flex-wrap:wrap;gap:8px 14px;align-items:center;margin:0 0 16px;padding:10px 14px;border-radius:14px;
 border:1px dashed color-mix(in srgb,var(--blue) 60%,var(--line));background:color-mix(in srgb,var(--blue) 8%,var(--panel));font-size:14px}
.demo b{color:var(--blue-hi)}.demo .sp{flex:1}
.demo button{font:500 13px var(--body);color:var(--text);background:#1c2430;border:1px solid var(--line);border-radius:16px;padding:4px 12px;cursor:pointer}
.demo button.on{border-color:var(--blue);background:color-mix(in srgb,var(--blue) 25%,#1c2430)}
.demo a{color:var(--mute)}
.demotabs{display:flex;gap:4px;margin:0 0 10px;padding:4px;border:1px solid var(--line);border-radius:12px;background:var(--panel);width:fit-content;max-width:100%}
.demotabs a{padding:7px 16px;border-radius:9px;color:var(--mute);text-decoration:none;font-weight:600}
.demotabs a:hover{color:var(--text)}.demotabs a.on{background:var(--blue);color:#fff}
</style>"""


def banner(en, fname="index.html"):
    sc = [("park", "Standheizung", "Preconditioning"), ("drive", "Fahrt", "Driving"),
          ("chg", "Laden 1-phasig", "Charging 1-phase"), ("chg3", "Laden 3-phasig", "Charging 3-phase"),
          ("dc", "Laden DC", "DC charging")]
    btn = "".join(f"<button data-sc='{k}' onclick=\"__demoSet('{k}')\">{e if en else d}</button>" for k, d, e in sc)
    lang = f"<a href='../{fname}'>Deutsch</a> · <b>English</b>" if en else f"<b>Deutsch</b> · <a href='en/{fname}'>English</a>"
    txt = "<b>Demo</b> with sample data" if en else "<b>Demo</b> mit Beispieldaten"
    gh = "<a href='https://github.com/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard'>GitHub</a>"
    d4 = fname == "display4.html"
    tab = lambda href, name, act: f"<a href='{href}'{' class=\"on\" aria-current=\"page\"' if act else ''}>{name}</a>"
    tabs = ("<div class='demotabs'>" + tab("index.html", "Web interface" if en else "Weboberfläche", not d4)
            + tab("display4.html", "4 inch display" if en else "4-Zoll-Display", d4) + "</div>") if DISPLAY4 else ""
    return (tabs + f"<div class='demo'>{txt}{btn}<span class='sp'></span><span>{lang} · {gh}</span></div>"
            "<script>document.querySelectorAll('.demo button').forEach(b=>b.classList.toggle('on',b.dataset.sc==window.__demoSc))</script>")


# Texte der Seite display4.html
D4_TXT = {
    "aria": ("4-Zoll-Display, bedienbar mit Maus oder Finger", "4 inch display, use it with a mouse or finger"),
    "loading": ("Display startet …", "Starting the display …"),
    "h_try": ("Ausprobieren", "Try it"),
    "door": ("Tür offen", "Door open"),
    "door_h": ("vorne links, unten in der Mitte", "front left, bottom center"),
    "tire": ("Reifendruck niedrig", "Low tire pressure"),
    "tire_h": ("vorne rechts, auf der Seite Reifen", "front right, on the Tires page"),
    "light": ("Fahrlicht an", "Headlights on"),
    "light_h": ("nach 3 Sekunden wird es dunkler, wie im Auto", "it dims after 3 seconds, as in the car"),
    "h_use": ("Bedienung", "How to use it"),
    "use": ("<li><b>Wischen</b> oder mit der Maus ziehen: Fahren, Fahrt, Akku, Reifen</li>"
            "<li><b>Regler</b> ganz links oben: Einstellungen</li><li><b>Sonne/Mond:</b> Tag und Nacht</li>"
            "<li><b>BOOT</b> kurz: nächste Seite, lang: Tag und Nacht</li>",
            "<li><b>Swipe</b> or drag with the mouse: Driving, Trip, Battery, Tires</li>"
            "<li><b>Sliders</b> at the top left: settings</li><li><b>Sun/moon:</b> day and night</li>"
            "<li><b>BOOT</b> short press: next page, long press: day and night</li>"),
    "h_about": ("Was du hier siehst", "What you are looking at"),
    "about": ("Das ist die echte Oberfläche der Display-Firmware {fw}, für den Browser übersetzt. Nur die Messwerte sind "
              "Beispiele. Am Gerät (Waveshare ESP32-S3-Touch-LCD-4) kann die Nadel weniger flüssig laufen als hier. "
              "<a href='{doc}'>Mehr zum Display</a>",
              "This is the real user interface of display firmware {fw}, compiled for the browser. Only the readings are "
              "sample data. On the device (Waveshare ESP32-S3-Touch-LCD-4) the needle may move less smoothly than here. "
              "<a href='{doc}'>More about the display</a>"),
}


def build_display4(wp, out, en):
    """Seite mit dem 4-Zoll-Display, display4.js liegt einmal im Hauptordner"""
    src = ROOT / "tools/demo_display4"
    js = OUT / "display4.js"
    if not en:
        subprocess.run([str(ROOT / "tools/build_display4_web.sh"), str(js)], check=True)
    doc = "https://github.com/hanneshoerti/BMW-i3-WiCAN-MQTT-Dashboard/blob/main/docs/" + ("en/" if en else "") + "display.md"
    page_js = ((src / "page.js").read_text(encoding="utf-8")
               .replace("__SC__", json.dumps(scenarios(wp, en))).replace("__EN__", "true" if en else "false")
               .replace("__FW__", json.dumps(wp.FWVER))
               .replace("__FAIL__", json.dumps("The display could not start. It needs a current browser with WebAssembly." if en else
                                               "Das Display konnte nicht starten. Es braucht einen aktuellen Browser mit WebAssembly.")))
    body = (src / "page.html").read_text(encoding="utf-8")
    for k, t in D4_TXT.items():
        body = body.replace("{{" + k + "}}", t[en].replace("{fw}", wp.FWVER).replace("{doc}", doc))
    body = body.replace("{{js}}", "../display4.js" if en else "display4.js").replace("{{page_js}}", page_js)
    title = "4 inch display" if en else "4-Zoll-Display"
    html = wp.page(title, "", body)
    html = re.sub(r"<nav>.*?</nav>", "", html, count=1, flags=re.S)     # Menue der Weboberflaeche gehoert nicht zum Display
    html = html.replace("<title>BMW i3</title>", f"<title>BMW i3: {title}</title>", 1)
    html = html.replace("<div class='w'>", "<div class='w'>" + BANNER_CSS + banner(en, "display4.html")
                        .replace("window.__demoSc", "''"), 1)            # Markierung setzt page.js
    (out / "display4.html").write_text(html, encoding="utf-8")


def build(en):
    wp = load_preview(en)
    out = OUT / "en" if en else OUT
    out.mkdir(parents=True, exist_ok=True)
    js = (DEMO_JS.replace("__SC__", json.dumps(scenarios(wp, en)))
          .replace("__META__", wp.META.strip())
          .replace("__DP__", json.dumps(wp.DP))
          .replace("__SOH__", wp.soh_hist())
          .replace("__EN__", "true" if en else "false"))
    for fname, path, title in PAGES:
        if path == "/":
            body = wp.block("PAGE_STATUS")
        elif path == "/mehr":
            body = wp.block("PAGE_MORE")
        elif path == "/config":
            body = wp.config_form(wp.LANG) + wp.block("KCAN_CARD") + wp.block("CONFIG_SCRIPT")
        elif path == "/update":
            body = wp.block("PAGE_UPDATE")
        else:
            body = wp.block("PAGE_DIAG")
        html = wp.page(title, path, body)
        # Links auf die statischen Dateien, Demo-Skript vor allen anderen Skripten, Banner oben
        html = re.sub(r"href='(/[a-z]*)'", lambda m: f"href='{LINKS.get(m.group(1), m.group(1))}'", html)
        html = html.replace("<meta charset='UTF-8'>", "<meta charset='UTF-8'><script>" + js + "</script>", 1)
        html = html.replace("<div class='w'>", "<div class='w'>" + BANNER_CSS + banner(en, fname), 1)
        desc = ("Demo of the web interface of a custom WiCAN firmware for the BMW i3: live charge level, range per "
                "driving mode, power meter, charging, tires and battery health with sample data. Dark dashboard with "
                "scenario buttons for preconditioning, driving and charging.") if en else (
               "Demo der Weboberfläche einer eigenen WiCAN-Firmware für den BMW i3: Ladezustand, Reichweite je "
               "Fahrmodus, Leistungsbalken, Laden, Reifen und Akku-Gesundheit mit Beispieldaten. Dunkles Dashboard "
               "mit Szenario-Knöpfen für Standheizung, Fahrt und Laden.")
        html = re.sub(r"(</title>)", r"\1<meta name='claude:search' content='" + desc + "'>", html, count=1)
        (out / fname).write_text(html, encoding="utf-8")
    if DISPLAY4:
        build_display4(wp, out, en)
    print(f"{out}/ ({'en' if en else 'de'}): {len(PAGES)} Seiten")


if __name__ == "__main__":
    build(False)
    build(True)
