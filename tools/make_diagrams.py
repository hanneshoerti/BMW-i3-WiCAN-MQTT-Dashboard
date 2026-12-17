#!/usr/bin/env python3
"""Zeichnet die Grafiken fuer README und Anleitungen in beiden Sprachen (docs/overview*.svg, docs/wiring*.svg)."""
from pathlib import Path

DOCS = Path(__file__).resolve().parent.parent / "docs"
BG, BOX, LINE, TXT, MUT, BLUE, GREEN, WARN = "#16191d", "#1d2126", "#3a424d", "#e9edf2", "#9aa4b1", "#4d94ff", "#57d98a", "#f0a03c"
FONT = "Segoe UI, Roboto, Helvetica, Arial, sans-serif"


def svg(w, h, title, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" font-family="{FONT}" role="img">\n<title>{title}</title>\n'
            f'<defs><marker id="a" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
            f'<path d="M0,0 L10,5 L0,10 z" fill="{MUT}"/></marker></defs>\n<rect width="{w}" height="{h}" rx="16" fill="{BG}"/>\n{body}\n</svg>\n')


def t(x, y, s, size=13, col=TXT, a="start", b=False):
    return f'<text x="{x}" y="{y}" fill="{col}" font-size="{size}" text-anchor="{a}"{" font-weight=\"700\"" if b else ""}>{s}</text>'


def box(x, y, w, h, stroke=LINE, dash=False, fill=BOX, sw=1.5):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="12" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"{" stroke-dasharray=\"6 5\"" if dash else ""}/>'


def path(d, col=MUT, sw=2.2, both=False, dash=False, arrow=True):
    m = ' marker-end="url(#a)"' if arrow else ""
    if both:
        m += ' marker-start="url(#a)"'
    return f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{sw}"{m}{" stroke-dasharray=\"6 5\"" if dash else ""}/>'


def overview(en):
    L = lambda de, e: e if en else de
    o = [box(24, 24, 470, 392, fill="#191c21"), t(44, 54, "BMW i3", 17, b=True)]
    # Haupt-Adapter
    o += [box(184, 72, 290, 128, BLUE, sw=2), t(204, 100, "MeatPi WiCAN-OBD", 16, BLUE, b=True),
          t(204, 120, L("Haupt-Adapter an der OBD-Buchse", "Main adapter on the OBD port"), 12.5, MUT),
          t(204, 146, L("Liest Akku, Laden, Reifen, Verbrauch", "Reads battery, charging, tires, trip")),
          t(204, 166, L("Weboberfläche, MQTT, Verläufe", "Web interface, MQTT, history")),
          t(204, 186, L("Schläft mit dem Auto", "Goes to sleep with the car"))]
    o += [t(104, 122, L("Diagnose-CAN", "Diagnostic CAN"), 12.5, MUT, "middle"), path("M44,136 H180", both=True), t(104, 156, L("nur lesen", "read only"), 12.5, MUT, "middle")]
    # Modul
    o += [box(184, 268, 290, 128, GREEN, dash=True, sw=2), t(204, 296, "MeatPi WiCAN-USB", 16, GREEN, b=True),
          t(204, 316, L("Optional, unter der Rücksitzbank", "Optional, under the rear seat"), 12.5, MUT),
          t(204, 342, L("Verriegeln, Entriegeln, Klimatisieren,", "Lock, unlock, climate, headlight flash")),
          t(204, 362, L("Lichthupe", "Lock, door and lid status")), t(204, 382, L("Zustand von Schloss und Türen", ""))]
    o += [t(104, 318, "K-CAN4", 12.5, MUT, "middle"), path("M44,332 H180", both=True), t(104, 352, L("Innenraum", "interior bus"), 12.5, MUT, "middle")]
    o += [path("M329,204 V264", both=True), t(343, 232, L("signierter Funk", "signed radio link"), 12.5, MUT), t(343, 248, "ESP-NOW", 12.5, MUT)]
    # Smart Home
    o += [box(640, 24, 296, 148), t(788, 54, "Smart Home", 16, a="middle", b=True)]
    for x, n in ((660, "Home Assistant"), (794, "ioBroker")):
        o += [f'<rect x="{x}" y="72" width="122" height="36" rx="8" fill="{BG}" stroke="{BLUE}"/>', t(x + 61, 95, n, 13, a="middle")]
    o += [t(788, 138, L("MQTT, Discovery", "MQTT, discovery"), 12.5, MUT, "middle"), t(788, 156, L("oder jeder andere MQTT-Client", "or any other MQTT client"), 12.5, MUT, "middle")]
    o += [path("M478,112 C560,112 560,98 636,98", both=True)]
    # Browser
    o += [box(640, 190, 296, 92), t(660, 220, "Browser", 16, b=True), t(660, 242, "http://bmw-i3.local", 13, MUT), t(660, 262, L("Dashboard, Einstellungen, Update", "Dashboard, settings, update"), 13, MUT)]
    o += [path("M478,142 C580,142 540,236 636,236", both=True), t(566, 84, L("Heim-WLAN", "home Wi-Fi"), 12.5, MUT, "middle")]
    # Display
    o += [box(640, 300, 296, 116, dash=True), t(660, 330, L("Display im Auto", "In-car display"), 16, b=True), t(660, 352, L("Optional: AMOLED 1,8\" oder Touch 4\"", "Optional: 1.8\" AMOLED or 4\" touch"), 13, MUT),
          t(660, 372, L("Leistung, Ladezustand, Reichweite, Akku", "Power, charge, range, battery"), 13, MUT), t(660, 392, L("Verbindet sich mit dem Hotspot BMW-i3", "Joins the BMW-i3 hotspot"), 13, MUT)]
    o += [path("M478,172 C600,172 530,358 636,358"), t(556, 392, "Hotspot", 12.5, MUT, "middle")]
    return svg(960, 440, L("Aufbau: Haupt-Adapter, optionales K-CAN-Modul, Smart Home, Browser und Display",
                           "Overview: main adapter, optional K-CAN module, smart home, browser and display"), "\n".join(x for x in o))


def wiring(en):
    L = lambda de, e: e if en else de
    rows = [(1, L("12 V Dauerplus", "12 V permanent"), "#e5534b"), (14, L("Masse", "Ground"), "#b08968"), (5, "K-CAN4 High", "#b9c0c9"), (6, "K-CAN4 Low", "#6d7785")]
    ys = [112, 176, 262, 320]
    o = [box(24, 24, 250, 372), t(149, 54, L("Telematik-Stecker", "Telematics plug"), 16, a="middle", b=True), t(149, 74, L("26-polig, bleibt eingesteckt", "26 pins, stays plugged in"), 12.5, MUT, "middle")]
    for (pin, n, c), y in zip(rows, ys):
        o += [f'<circle cx="238" cy="{y}" r="17" fill="{BG}" stroke="{c}" stroke-width="2.5"/>', t(238, y + 5, str(pin), 14, a="middle", b=True), t(210, y + 5, n, 13, a="end")]
    o += [t(149, 374, L("Pins vorher nachmessen", "Verify the pins first"), 12, MUT, "middle")]
    # Wandler
    o += [box(440, 88, 180, 112), t(530, 116, L("Spannungswandler", "Buck converter"), 14.5, a="middle", b=True), t(530, 137, L("12 V auf 5 V", "12 V to 5 V"), 13, a="middle"),
          t(530, 159, L("kleiner Eigenverbrauch", "low idle current"), 12.5, MUT, "middle")]
    # WiCAN-USB
    o += [box(700, 88, 236, 308, GREEN, sw=2), t(818, 120, "MeatPi WiCAN-USB", 16, GREEN, "middle", True), t(818, 140, L("Firmware BMW_i3_KCAN", "BMW_i3_KCAN firmware"), 12.5, MUT, "middle")]
    o += [f'<rect x="692" y="154" width="58" height="26" rx="6" fill="{BG}" stroke="{MUT}"/>', t(721, 172, "USB-C", 12.5, a="middle")]
    for n, y in (("GND", 220), ("CANH", 262), ("CANL", 320), ("TR", 362)):
        o += [f'<rect x="692" y="{y-14}" width="58" height="28" rx="6" fill="{BG}" stroke="{WARN if n=="TR" else MUT}"/>', t(721, y + 5, n, 13, a="middle", b=True)]
    o += [t(764, 367, L("frei lassen", "leave open"), 13, WARN)]
    # Leitungen
    o += [path("M255,112 H440", rows[0][2], 3, arrow=False), f'<rect x="318" y="101" width="58" height="22" rx="4" fill="{BG}" stroke="{rows[0][2]}" stroke-width="2"/>', t(347, 117, "1 A", 12.5, a="middle", b=True),
          t(347, 92, L("Sicherung", "Fuse"), 12.5, MUT, "middle")]
    o += [path("M255,176 H440", rows[1][2], 3, arrow=False), f'<circle cx="400" cy="176" r="4.5" fill="{rows[1][2]}"/>', path("M400,176 V220 H692", rows[1][2], 3, arrow=False)]
    o += [path("M620,167 H692", BLUE, 3, arrow=False), t(656, 157, "5 V", 12.5, MUT, "middle")]
    o += [path("M255,262 H692", rows[2][2], 3, arrow=False), path("M255,320 H692", rows[3][2], 3, arrow=False)]
    o += [t(480, 254, L("am Testfahrzeug: grau", "grey on the test car"), 12.5, MUT, "middle"), t(480, 312, L("am Testfahrzeug: schwarz", "black on the test car"), 12.5, MUT, "middle")]
    o += [t(480, 354, L("parallel anklemmen, nichts auftrennen", "tap in parallel, do not cut anything"), 12.5, MUT, "middle")]
    return svg(960, 420, L("Anschluss des K-CAN-Moduls am Telematik-Stecker", "Wiring of the K-CAN module to the telematics plug"), "\n".join(o))


for en in (False, True):
    s = "_en" if en else ""
    (DOCS / f"overview{s}.svg").write_text(overview(en), encoding="utf-8")
    (DOCS / f"wiring{s}.svg").write_text(wiring(en), encoding="utf-8")
print("docs/overview*.svg, docs/wiring*.svg")
