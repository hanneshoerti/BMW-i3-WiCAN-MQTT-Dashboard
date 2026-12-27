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
    0xE001: (1.4, "M4 7h9M19 7h1M4 17h1M11 17h9M13.4 7a2.6 2.6 0 1 0 5.2 0a2.6 2.6 0 1 0 -5.2 0Z"
                  "M5.4 17a2.6 2.6 0 1 0 5.2 0a2.6 2.6 0 1 0 -5.2 0Z"),
    0xE002: (1.4, "M8 12a4 4 0 1 0 8 0a4 4 0 1 0 -8 0ZM12 3v2M12 19v2M3 12h2M19 12h2M5.6 5.6l1.4 1.4M17 17l1.4 1.4"
                  "M5.6 18.4L7 17M17 7l1.4 -1.4"),
    0xE003: (1.4, "M20 14.5A8.5 8.5 0 1 1 9.5 4a7 7 0 0 0 10.5 10.5Z"),
    0xE004: (1.7, "M3 9.5a13 13 0 0 1 18 0M6.2 13a8.4 8.4 0 0 1 11.6 0M9.4 16.4a3.8 3.8 0 0 1 5.2 0"
                  "M11.5 19.3a.5 .5 0 1 0 1 0a.5 .5 0 1 0 -1 0Z"),
    0xE005: (1.7, "M4 16.5v-3.8l2 -5a2 2 0 0 1 1.9 -1.2h8.2A2 2 0 0 1 18 7.7l2 5v3.8ZM4.5 12.5h15M7 16.5v2M17 16.5v2"),
}

# Auto von oben fuer die Reifenseite, 144 x 296: helle Aussenlinien, dunklere Innenlinien
CAR_W, CAR_H = 144, 296
CAR_LIGHT = ("M72 4C100 4 118 12 123 32C128 56 129 88 129 128V230C129 260 124 278 114 286C102 294 42 294 30 286"
             "C20 278 15 260 15 230V128C15 88 16 56 21 32C26 12 44 4 72 4Z"
             "M30 94C52 80 92 80 114 94L106 128C86 120 58 120 38 128Z"
             "M40 244C60 250 84 250 104 244L112 268C88 277 56 277 32 268Z"
             "M28 30C36 22 42 20 50 19M116 30C108 22 102 20 94 19"
             "M15 102L2 108V116L15 114M129 102L142 108V116L129 114")
CAR_DARK = ("M38 128V238M106 128V238M26 102L32 132V180L25 184M118 102L112 132V180L119 184M32 184V238M112 184V238")


def stroke(d, width):
    p = pathops.Path()
    parse_path(d, p.getPen())
    p.stroke(width, pathops.LineCap.ROUND_CAP, pathops.LineJoin.ROUND_JOIN, 4)
    p.convertConicsToQuads()
    p.simplify(fix_winding=True)
    return p


def icon_font(path):
    upm = 960                                    # 24 Rasterpunkte zu je 40 Einheiten
    fb = FontBuilder(upm, isTTF=True)
    names = [".notdef"] + ["i%04X" % c for c in ICONS]
    fb.setupGlyphOrder(names)
    fb.setupCharacterMap({c: "i%04X" % c for c in ICONS})
    glyphs = {".notdef": TTGlyphPen(None).glyph()}
    for c, (w, d) in ICONS.items():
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


def car_image():
    from PIL import Image, ImageDraw
    s = 8
    img = Image.new("L", (CAR_W * s, CAR_H * s), 0)
    for d, w, a in ((CAR_DARK, 1.8, 115), (CAR_LIGHT, 1.9, 255)):
        mask = Image.new("L", img.size, 0)
        p = stroke(d, w)
        dr = ImageDraw.Draw(mask)
        contours = []
        for c in p.contours:
            pts = []
            for v, q in c.segments:
                if v == "moveTo":
                    pts.append(q[0])
                elif v == "lineTo":
                    pts.append(q[0])
                elif v in ("qCurveTo", "curveTo"):
                    pts += bezier(pts[-1], v, q)
            contours.append(pts)
        contours.sort(key=lambda c: -abs(area(c)))
        for c in contours:                       # aussen fuellen, Loecher wieder ausschneiden
            dr.polygon([(x * s, y * s) for x, y in c], fill=255 if area(c) * area(contours[0]) > 0 else 0)
        img.paste(a, (0, 0), mask)
    img = img.resize((CAR_W, CAR_H), Image.LANCZOS)
    px = img.load()
    rows = []
    for y in range(CAR_H):
        rows.append("  " + ",".join("0x%02x" % ((px[x, y] + 8) // 17 << 4 | (px[x + 1, y] + 8) // 17)
                                     for x in range(0, CAR_W, 2)) + ",")
    with open(os.path.join(OUT, "f4_car.c"), "w") as f:
        f.write("/* Auto von oben (Reifenseite), nur Deckkraft, 4 Bit. Erzeugt mit tools/make_fonts4.py */\n"
                '#include "lvgl.h"\n\nstatic const LV_ATTRIBUTE_LARGE_CONST uint8_t map[] = {\n' + "\n".join(rows) +
                "\n};\n\nconst lv_img_dsc_t f4_car = {\n  .header.always_zero = 0,\n  .header.w = %d,\n  .header.h = %d,\n"
                "  .header.cf = LV_IMG_CF_ALPHA_4BIT,\n  .data_size = sizeof(map),\n  .data = map,\n};\n" % (CAR_W, CAR_H))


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
        for w in (300, 400):
            tabular(f"{t}/package/files/barlow-semi-condensed-latin-{w}-normal.woff2", f"{t}/b{w}.ttf")
        icon_font(t + "/icons.ttf")
        light, regular = t + "/b300.ttf", t + "/b400.ttf"
        conv("f4_num_128", 128, ["--font", light, "--symbols", "0123456789.-"])
        conv("f4_num_112", 112, ["--font", light, "--symbols", "0123456789.-"])
        conv("f4_num_58", 58, ["--font", light, "--symbols", "0123456789.-"])
        conv("f4_num_76", 76, ["--font", regular, "--symbols", "0123456789:"])      # Uhr
        conv("f4_num_38", 38, ["--font", regular, "--symbols", "0123456789.-"])
        conv("f4_num_32", 32, ["--font", regular, "--symbols", "0123456789.-°"])
        for s in (18, 20, 24):
            conv("f4_text_%d" % s, s, ["--font", regular, "-r", TEXT] + ([] if s == 20 else ["--font", FA, "-r", FA_ICONS]))
        conv("f4_icon_40", 40, ["--font", t + "/icons.ttf", "-r", "0xE001-0xE005"])
    car_image()


if __name__ == "__main__":
    main()
