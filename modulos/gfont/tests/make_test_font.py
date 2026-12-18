#!/usr/bin/env python3
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import newTable
from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0

OUT = Path(__file__).with_name("assets") / "test.ttf"
UPM = 1000


def rectangle(width, height):
    pen = TTGlyphPen(None)
    pen.moveTo((100, 0))
    pen.lineTo((width, 0))
    pen.lineTo((width, height))
    pen.lineTo((100, height))
    pen.closePath()
    return pen.glyph()


def main():
    glyph_order = [".notdef", "space"]
    cmap = {0x20: "space"}
    glyphs = {".notdef": rectangle(900, 700), "space": TTGlyphPen(None).glyph()}
    metrics = {".notdef": (1000, 100), "space": (500, 100)}

    for cp in range(33, 127):
        name = f"uni{cp:04X}"
        advance = 600 + (cp % 5) * 100
        height = 700 if cp < 0x61 else 500
        glyph_order.append(name)
        cmap[cp] = name
        glyphs[name] = rectangle(advance - 100, height)
        metrics[name] = (advance, 100)

    extras = {
        0xC1: ("uni00C1", 800, 700),
        0xD1: ("uni00D1", 800, 700),
        0xD3: ("uni00D3", 800, 700),
        0xE1: ("uni00E1", 700, 500),
        0xF1: ("uni00F1", 700, 500),
        0xF3: ("uni00F3", 700, 500),
        0x3A9: ("uni03A9", 1000, 700),
    }
    for cp, (name, advance, height) in extras.items():
        glyph_order.append(name)
        cmap[cp] = name
        glyphs[name] = rectangle(advance - 100, height)
        metrics[name] = (advance, 100)

    fb = FontBuilder(UPM, isTTF=True)
    fb.setupGlyphOrder(glyph_order)
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyphs)
    fb.setupHorizontalMetrics(metrics)
    fb.setupHorizontalHeader(ascent=800, descent=-200)
    fb.setupNameTable({
        "familyName": "ProtoLab Test",
        "styleName": "Regular",
        "uniqueFontIdentifier": "ProtoLabTest-Regular",
        "fullName": "ProtoLab Test Regular",
        "psName": "ProtoLabTest-Regular",
        "version": "Version 1.0",
    })
    fb.setupOS2(sTypoAscender=800, sTypoDescender=-200, usWinAscent=800, usWinDescent=200)
    fb.setupPost()
    fb.setupMaxp()

    font = fb.font
    kern = newTable("kern")
    kern.version = 0
    subtable = KernTable_format_0()
    subtable.coverage = 1
    subtable.kernTable = {
        ("uni0041", "uni0042"): -120,
        ("uni0041", "uni03A9"): -80,
        ("uni0042", "uni0041"): 50,
    }
    kern.kernTables = [subtable]
    font["kern"] = kern
    font.save(OUT)
    print(f"{OUT} {OUT.stat().st_size} bytes {len(glyph_order)} glyphs")


if __name__ == "__main__":
    main()
