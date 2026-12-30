#!/usr/bin/env python3
"""Erzeugt Schriften, Symbole und Autobild fuer das 4-Zoll-Display (f4_*.c).

Nur noetig, wenn Zeichen, Groessen oder Symbole geaendert werden. Braucht:
  pip install fonttools brotli skia-pathops pillow
  npm i -g lv_font_conv@1.5.3
  ./tools/fetch_display_libs.sh          (FontAwesome aus LVGL)
Barlow Semi Condensed (OFL) kommt aus dem npm-Paket @fontsource/barlow-semi-condensed.
"""
import glob
import os
import subprocess
import tempfile

import pathops
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.svgLib.path import parse_path
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "dashboard/BMW_i3_Dashboard_4Zoll")
FA = os.path.join(ROOT, "lib_display4/lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff")
FA_ICONS = "0xF00D,0xF071,0xF0E7,0xF2DC"        # Schliessen, Warnung, Blitz, Schneeflocke
TEXT = "0x20-0x7F,0xB0,0xB7,0xC4,0xD6,0xDC,0xE4,0xF6,0xFC,0xDF,0xD8,0xF8,0x2013"

# Linien-Symbole der Kopfzeile: (Zeichen, Strichstaerke, Pfade) im Raster 24 x 24
ICONS = {
    0xE001: (1.7, "M4 7h9M19 7h1M4 17h1M11 17h9M13.4 7a2.6 2.6 0 1 0 5.2 0a2.6 2.6 0 1 0 -5.2 0Z"
                  "M5.4 17a2.6 2.6 0 1 0 5.2 0a2.6 2.6 0 1 0 -5.2 0Z"),
    0xE002: (1.7, "M8 12a4 4 0 1 0 8 0a4 4 0 1 0 -8 0ZM12 3v2M12 19v2M3 12h2M19 12h2M5.6 5.6l1.4 1.4M17 17l1.4 1.4"
                  "M5.6 18.4L7 17M17 7l1.4 -1.4"),
    0xE003: (1.7, "M20 14.5A8.5 8.5 0 1 1 9.5 4a7 7 0 0 0 10.5 10.5Z"),
    0xE004: (1.7, "M3 9.5a13 13 0 0 1 18 0M6.2 13a8.4 8.4 0 0 1 11.6 0M9.4 16.4a3.8 3.8 0 0 1 5.2 0"
                  "M11.5 19.3a.5 .5 0 1 0 1 0a.5 .5 0 1 0 -1 0Z"),
    0xE005: (1.7, "M4 16.5v-3.8l2 -5a2 2 0 0 1 1.9 -1.2h8.2A2 2 0 0 1 18 7.7l2 5v3.8ZM4.5 12.5h15M7 16.5v2M17 16.5v2"),
}
# Meldungen auf der Reifenseite (f4_icon_30)
ICONS_MSG = {
    0xE006: (3.0, "M3.2 12L9.6 18.4L20.8 5.6"),
    0xE007: (2.2, "M12 2.8L22 20.6H2ZM12 9.4V14.4M12 17.7V17.8"),
}

# Bilder: nur Deckkraft (4 Bit), eingefaerbt wird im Programm. Auf schwarzem Grund ergibt die Deckkraft die Graustufe.
# Ebene: (Pfad, Strichstaerke oder None = Flaeche, Deckkraft 0..255). Verschiebung und Massstab: siehe IMAGES
CAR_BODY = ("M78 6C104 6 121 14 126 34C131 58 132 90 132 130V236C132 266 127 284 118 292C106 300 50 300 38 292"
            "C29 284 24 266 24 236V130C24 90 25 58 30 34C35 14 52 6 78 6Z")
CAR_GLASS = ("M38 98C60 84 96 84 118 98L110 134C92 126 64 126 46 134Z", "M48 250C68 256 88 256 108 250L115 274C92 283 64 283 41 274Z")
CAR_LINES = "M46 134V242M110 134V242M36 106L41 138V186H33M120 106L115 138V186H123M41 190V244M115 190V244"
CAR_LAMPS = "M38 32C45 25 51 23 58 22M118 32C111 25 105 23 98 22"

# Kleines Auto auf der Fahrseite, wenn etwas offen ist (Raster 100 x 124, Ursprung 0 / -3)
OPEN_BODY = ("M50 12C62 12 69 16 71 25C73 34 73 42 73 52V84C73 95 70 101 64 103C56 106 44 106 36 103C30 101 27 95 27 84V52"
             "C27 42 27 34 29 25C31 16 38 12 50 12Z")
OPEN_GLASS = "M34 42C42 37 58 37 66 42L63 51C54 48 46 48 37 51Z", "M37 86C46 89 54 89 63 86L65 93C56 96 44 96 35 93Z"
OPEN_PARTS = (                                   # Reihenfolge wie die Bits KD_* (Tueren, Haube, Kofferraum)
    ("M26 47L8 57", 7), ("M74 47L92 57", 7), ("M26 83L9 74", 7), ("M74 83L91 74", 7),
    ("M33 27C40 23 60 23 67 27L64 3C56 0 44 0 36 3Z", None),
    ("M34 98C44 102 56 102 66 98L63 118C54 121 46 121 37 118Z", None),
)
THERMO = "M5 6a4 4 0 0 1 8 0V19a7.5 7.5 0 1 1 -8 0Z"


def stroke(d, width):
    p = pathops.Path()
    parse_path(d, p.getPen())
    p.stroke(width, pathops.LineCap.ROUND_CAP, pathops.LineJoin.ROUND_JOIN, 4)
    p.convertConicsToQuads()
    p.simplify(fix_winding=True)
    return p


def icon_font(path, icons):
    upm = 960                                    # 24 Rasterpunkte zu je 40 Einheiten
    fb = FontBuilder(upm, isTTF=True)
    names = [".notdef"] + ["i%04X" % c for c in icons]
    fb.setupGlyphOrder(names)
    fb.setupCharacterMap({c: "i%04X" % c for c in icons})
    glyphs = {".notdef": TTGlyphPen(None).glyph()}
    for c, (w, d) in icons.items():
        pen = TTGlyphPen(None)
        stroke(d, w).draw(TransformPen(Cu2QuPen(pen, 0.5), (40, 0, 0, -40, 0, upm)))
        glyphs["i%04X" % c] = pen.glyph()
    fb.setupGlyf(glyphs)
    fb.setupHorizontalMetrics({n: (upm, getattr(glyphs[n], "xMin", 0)) for n in names})
    fb.setupHorizontalHeader(ascent=upm, descent=0)
    fb.setupNameTable({"familyName": "i3 Icons", "styleName": "Regular"})
    fb.setupOS2(sTypoAscender=upm, usWinAscent=upm)
    fb.setupPost()
    fb.save(path)


def tabular(src, dst):
    """Ziffern gleicher Breite fest einbauen (LVGL kennt keine OpenType-Merkmale)."""
    f = TTFont(src)
    f.flavor = None
    sub = {}
    if "GSUB" in f:
        g = f["GSUB"].table
        for r in g.FeatureList.FeatureRecord:
            if r.FeatureTag == "tnum":
                for i in r.Feature.LookupListIndex:
                    for st in g.LookupList.Lookup[i].SubTable:
                        sub.update(getattr(getattr(st, "ExtSubTable", st), "mapping", {}))
    for t in f["cmap"].tables:
        for code, name in list(t.cmap.items()):
            if 0x30 <= code <= 0x39 and name in sub:
                t.cmap[code] = sub[name]
    cm = f.getBestCmap()
    assert len({f["hmtx"][cm[c]][0] for c in range(0x30, 0x3A)}) == 1, "Ziffern sind nicht gleich breit"
    f.save(dst)


def conv(name, size, sources):
    out = os.path.join(OUT, name + ".c")
    cmd = ["lv_font_conv", "--bpp", "4", "--no-compress", "--no-prefilter", "--format", "lvgl", "--size", str(size)]
    subprocess.run(cmd + sources + ["--lv-font-name", name, "-o", out], check=True)
    # Pfade aus dem Kopf entfernen, damit die Datei auf jedem Rechner gleich aussieht
    txt = open(out).read().split("\n")
    for i, l in enumerate(txt[:8]):
        if l.startswith(" * Opts:"):
            txt[i] = " * Erzeugt mit tools/make_fonts4.py"
    open(out, "w").write("\n".join(txt))


def outline(d):
    p = pathops.Path()
    parse_path(d, p.getPen())
    p.convertConicsToQuads()
    return p


def image(name, w, h, layers, scale=1.0, dx=0.0, dy=0.0):
    """Zeichnet die Ebenen geglaettet und schreibt sie als LVGL-Bild (4 Bit Deckkraft)."""
    from PIL import Image, ImageDraw
    w += w & 1
    s = 8
    img = Image.new("L", (w * s, h * s), 0)
    for d, width, a in layers:
        mask = Image.new("L", img.size, 0)
        p = stroke(d, width) if width else outline(d)
        dr = ImageDraw.Draw(mask)
        contours = []
        for c in p.contours:
            pts = []
            for v, q in c.segments:
                if v in ("moveTo", "lineTo"):
                    pts.append(q[0])
                elif v in ("qCurveTo", "curveTo"):
                    pts += bezier(pts[-1], v, q)
            contours.append(pts)
        contours.sort(key=lambda c: -abs(area(c)))
        for c in contours:                       # aussen fuellen, Loecher wieder ausschneiden
            fill = 255 if not width or area(c) * area(contours[0]) > 0 else 0
            dr.polygon([((x * scale + dx) * s, (y * scale + dy) * s) for x, y in c], fill=fill)
        img.paste(a, (0, 0), mask)
    img = img.resize((w, h), Image.LANCZOS)
    px = img.load()
    rows = []
    for y in range(h):
        rows.append("  " + ",".join("0x%02x" % ((px[x, y] + 8) // 17 << 4 | (px[x + 1, y] + 8) // 17)
                                     for x in range(0, w, 2)) + ",")
    with open(os.path.join(OUT, name + ".c"), "w") as f:
        f.write("/* Nur Deckkraft, 4 Bit. Erzeugt mit tools/make_fonts4.py */\n"
                '#include "lvgl.h"\n\nstatic const LV_ATTRIBUTE_LARGE_CONST uint8_t map[] = {\n' + "\n".join(rows) +
                "\n};\n\nconst lv_img_dsc_t %s = {\n  .header.always_zero = 0,\n  .header.w = %d,\n  .header.h = %d,\n"
                "  .header.cf = LV_IMG_CF_ALPHA_4BIT,\n  .data_size = sizeof(map),\n  .data = map,\n};\n" % (name, w, h))


def images():
    image("f4_car", 110, 300, [(CAR_BODY, None, 24), (CAR_BODY, 3, 255)] + [(g, None, 58) for g in CAR_GLASS] +
          [(g, 2.4, 255) for g in CAR_GLASS] + [(CAR_LINES, 2.4, 128), (CAR_LAMPS, 3, 255)], 1, -23, -2)
    k = 0.95
    image("f4_open_car", 48, 94, [(OPEN_BODY, None, 34), (OPEN_BODY, 3.4, 255)] + [(g, None, 150) for g in OPEN_GLASS],
          k, 24 - 50 * k, 2 - 10 * k)
    for i, (d, w) in enumerate(OPEN_PARTS[:4]):  # Tueren: 24 x 20
        x = min(float(v) for v in (d[1:].split("L")[0].split()[0], d.split("L")[1].split()[0]))
        y = min(float(v) for v in (d[1:].split("L")[0].split()[1], d.split("L")[1].split()[1]))
        image("f4_open_%d" % i, 26, 20, [(d, w, 255)], k, 4.5 - x * k, 4.5 - y * k)
    image("f4_open_4", 34, 28, [(OPEN_PARTS[4][0], None, 255)], k, 17 - 50 * k, 1)
    image("f4_open_5", 32, 24, [(OPEN_PARTS[5][0], None, 255)], k, 16 - 50 * k, 1 - 98 * k)
    image("f4_thermo", 18, 34, [(THERMO, 2.4, 255), ("M5 25a4 4 0 1 0 8 0a4 4 0 1 0 -8 0Z", None, 255)])


def area(c):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(c, c[1:] + c[:1])) / 2


def bezier(p0, kind, q, n=10):
    out = []
    if kind == "curveTo":
        a, b, c = q
        for i in range(1, n + 1):
            t = i / n
            u = 1 - t
            out.append(tuple(u ** 3 * p0[k] + 3 * u * u * t * a[k] + 3 * u * t * t * b[k] + t ** 3 * c[k] for k in (0, 1)))
        return out
    pts = list(q)                                # TrueType: Zwischenpunkte liegen in der Mitte zweier Kontrollpunkte
    for i in range(len(pts) - 1):
        c = pts[i]
        e = pts[i + 1] if i == len(pts) - 2 else tuple((pts[i][k] + pts[i + 1][k]) / 2 for k in (0, 1))
        for j in range(1, n + 1):
            t = j / n
            out.append(tuple((1 - t) ** 2 * p0[k] + 2 * (1 - t) * t * c[k] + t * t * e[k] for k in (0, 1)))
        p0 = e
    return out


def main():
    with tempfile.TemporaryDirectory() as t:
        subprocess.run(["npm", "pack", "--silent", "@fontsource/barlow-semi-condensed"], cwd=t, check=True,
                       stdout=subprocess.DEVNULL)
        subprocess.run(["tar", "xzf", glob.glob(t + "/*.tgz")[0]], cwd=t, check=True)
        for w in (400, 500):
            tabular(f"{t}/package/files/barlow-semi-condensed-latin-{w}-normal.woff2", f"{t}/b{w}.ttf")
        icon_font(t + "/icons.ttf", ICONS)
        icon_font(t + "/msg.ttf", ICONS_MSG)
        regular, medium = t + "/b400.ttf", t + "/b500.ttf"
        for s in (144, 122, 100, 84, 70, 56, 48):
            conv("f4_num_%d" % s, s, ["--font", regular, "--symbols", "0123456789.-"])
        conv("f4_num_76", 76, ["--font", regular, "--symbols", "0123456789:"])      # Uhr
        for s in (42, 40, 36):
            conv("f4_num_%d" % s, s, ["--font", regular, "--symbols", "0123456789.-°"])
        conv("f4_num_38", 38, ["--font", regular, "--symbols", "0123456789.-° Cbisto"])  # "22 bis 26 °C"
        for s in (18, 20, 22, 24, 26, 28):
            conv("f4_text_%d" % s, s, ["--font", regular, "-r", TEXT] +
                 (["--font", FA, "-r", FA_ICONS] if s in (18, 20, 24, 26) else []))
        for s in (26, 28):
            conv("f4_bold_%d" % s, s, ["--font", medium, "-r", TEXT] + (["--font", FA, "-r", "0xF0E7"] if s == 26 else []))
        conv("f4_icon_40", 40, ["--font", t + "/icons.ttf", "-r", "0xE001-0xE005"])
        conv("f4_icon_30", 30, ["--font", t + "/msg.ttf", "-r", "0xE006-0xE007"])
    images()


if __name__ == "__main__":
    main()
