#!/usr/bin/env python3
"""Draws Mirage's pixel art and writes it as plain C data for user/mirage.c.

Run from the repo root:  python3 tools/gen/mirage_art.py            (rewrite user/mirage_sprites.h and art/mirage/sheet.png)
                         python3 tools/gen/mirage_art.py --check    (fail if the header is stale)

Every figure is a letter map, a letter a pixel. Figures are shaded the way Hamurapi's are (its art/build.py): light
from the top left leans warm, shade leans cool, a soft step under each colour change, and the outline is a dark
version of the colour it wraps instead of flat black. Tiles are drawn flat, with their own light and dark letters, so
they repeat without seams; each room swaps in its own rock colours.

The header holds one sheet of palette indices (index 0 is clear), the palette as 0x00RRGGBB, and a table of sprite
rectangles with an enum, so C can say MG_WREN_STAND. art/mirage/sheet.png is the same sheet for looking at."""
import os, sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
OUT_H = os.path.join(ROOT, "user", "mirage_sprites.h")
OUT_PNG = os.path.join(ROOT, "art", "mirage", "sheet.png")

PAL = {
    "k": "#2a2420", "w": "#fff7e8", "c": "#efe4cf", "C": "#c9b99a",
    "r": "#b5502c", "R": "#8a3a1f", "o": "#dd7d52",
    "b": "#4a6fa0", "B": "#2f4c78", "u": "#7fb2e0",
    "n": "#4f8a3c", "N": "#33692a", "z": "#8cb447",
    "y": "#e8b02e", "Y": "#b98717", "f": "#ffe27a",
    "t": "#c49a6c", "T": "#8e6a44", "m": "#8e5a34", "M": "#5e3a20",
    "s": "#d9b38c", "S": "#b08a62", "d": "#6b4423",
    "p": "#c2454b", "P": "#8e2f36", "h": "#ffd0c0",
    "i": "#3a3632", "I": "#57524c", "l": "#a39a8c",
    "1": "#f6d9bd", "2": "#e6b98c", "3": "#c68d5c", "4": "#8f5e3c", "5": "#4a3020",
    "H": "#7a4a2a", "W": "#e8e4dc", "g": "#6aa84f", "G": "#3f6e3a", "e": "#e9dcc4",
}


def rgb(ch): h = PAL[ch].lstrip("#"); return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def shade(rows, outline=True):
    """Flat letters in, shaded RGBA out (the figure's own size; the outline sits on clear pixels inside it)."""
    h, w = len(rows), len(rows[0])
    assert all(len(r) == w for r in rows), rows
    px = {(x, y): ch for y, r in enumerate(rows) for x, ch in enumerate(r) if ch != "."}
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    for (x, y), ch in px.items():
        r, g, b = rgb(ch)
        lit = (x, y - 1) not in px or (x - 1, y) not in px
        dark = (x, y + 1) not in px or (x + 1, y) not in px
        if lit and not dark: r, g, b = r * 1.10 + 8, g * 1.08 + 4, b * 1.02
        elif dark and not lit: r, g, b = r * 0.80, g * 0.82, b * 0.90 + 6
        elif px.get((x, y - 1)) not in (None, ch): r, g, b = r * 0.94, g * 0.94, b * 0.96
        im.putpixel((x, y), (min(255, int(r)), min(255, int(g)), min(255, int(b)), 255))
    if outline:
        for (x, y), ch in px.items():
            r, g, b = rgb(ch)
            edge = (int(r * 0.32 + 8), int(g * 0.32 + 10), int(b * 0.36 + 18), 255)
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + dx, y + dy)
                if q not in px and 0 <= q[0] < w and 0 <= q[1] < h: im.putpixel(q, edge)
    return im


def flat(rows, sub):
    h, w = len(rows), len(rows[0])
    assert all(len(r) == w for r in rows), rows
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch != ".": im.putpixel((x, y), sub[ch] + (255,) if isinstance(sub[ch], tuple) else rgb(sub[ch]) + (255,))
    return im


def hexrgb(s): s = s.lstrip("#"); return tuple(int(s[i:i + 2], 16) for i in (0, 2, 4))


# ---- the people ------------------------------------------------------------------------------------------------
WREN_TOP = [
    "................",
    ".....HHHHH......",
    "....HHmmmHH.....",
    "..HHrrrrrrrHH...",
    "....55333333....",
    "....5333k33.....",
    "....53333333....",
    ".....333333.....",
    "....rrrrrro.....",
    "...rrrrrrrrr....",
    "...rccccccc3....",
    "....cccCccc.....",
]
WREN = {
    "stand": WREN_TOP + ["....bbbbbbb.....", "....bb...bb.....", "....bb...bb.....", "...kkk..kkkk...."],
    "step": WREN_TOP + ["....bbbbbbb.....", "...bb....bb.....", "..bb......bb....", ".kkk......kkk..."],
    "jump": [
        "................",
        ".....HHHHH......",
        "....HHmmmHH.....",
        "..HHrrrrrrrHH...",
        "....55333333....",
        "....5333k33.....",
        "..3.53333333....",
        "..3..333333.....",
        "..rrrrrrrro.....",
        ".rrrrrrrrrrr....",
        "...cccccccc.....",
        "....cccCccc.....",
        "...bbbbbbbb.....",
        "..bb.....bb.....",
        ".kkk....kkk.....",
        "................",
    ],
}
PINA = [
    "......WWW.......",
    ".....WWWWW......",
    "....WWWWWWW.....",
    "....W444444.....",
    "....W44k444.....",
    "....W4444444....",
    ".....44444......",
    "...nnnnnnnn.....",
    "..nnNnnnnNnn.m..",
    "..n4cccccc4n.m..",
    "...cccccccc..m..",
    "...ccCcccCc..m..",
    "...cccccccc..m..",
    "...cccccccc.mm..",
    "....kk..kk......",
    "................",
]
TICO = [
    "................",
    "................",
    "......bbbb......",
    ".....bbbbbbb....",
    ".....uuuuuuuu...",
    ".....111111.....",
    ".....11k111.....",
    ".....1111111....",
    "......1111......",
    ".....yyyyyy.....",
    "....yyyYyyyy....",
    "....1yyyyyy1....",
    ".....tttttt.....",
    ".....tt..tt.....",
    ".....11..11.....",
    "....kkk..kkk....",
]
SIGN = [
    "................",
    "................",
    ".tttttttttttttt.",
    ".tMMtMMMtMMtMMt.",
    ".tttttttttttttt.",
    ".tMMMtMMtMMMtTt.",
    ".tttttttttttttt.",
    ".TTTTTTTTTTTTTT.",
    "......tT........",
    "......tT........",
    "......tT........",
    "......tT........",
    "......tT........",
    ".....ttTT.......",
    "................",
    "................",
]
# ---- the creatures ---------------------------------------------------------------------------------------------
SCORP = [[
    "................",
    "................",
    "...........RRR..",
    "..........R...R.",
    "..............R.",
    ".............RR.",
    "............RR..",
    "....rrrrrrrrr...",
    "..rrrooooooorr..",
    ".krroooooooorr..",
    "kk.rrrrrrrrrr...",
    "...R.R.R.R.R....",
    "..R.R.R.R.R.....",
    "................",
    "................",
    "................",
], [
    "................",
    "................",
    "...........RRR..",
    "..........R...R.",
    "..............R.",
    ".............RR.",
    "............RR..",
    "....rrrrrrrrr...",
    "..rrrooooooorr..",
    ".krroooooooorr..",
    "kk.rrrrrrrrrr...",
    "....R.R.R.R.R...",
    "...R.R.R.R.R....",
    "................",
    "................",
    "................",
]]
BAT = [[
    "................",
    "................",
    "I.............I.",
    "II...........II.",
    "III..i...i..III.",
    ".IIIiiiiiiiIII..",
    "..IIiifififiI...",
    "....iiiiiii.....",
    "......iii.......",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
], [
    "................",
    "................",
    "................",
    "................",
    ".....i...i......",
    "....iiiiiii.....",
    "..IIiifififII...",
    ".IIIiiiiiiiIII..",
    "III.........III.",
    "II...........II.",
    "I.............I.",
    "................",
    "................",
    "................",
    "................",
    "................",
]]
KEY = [
    "................",
    "................",
    "................",
    ".....yyy........",
    "....yYYYy.......",
    "....yY.Yy.......",
    ".....yyy........",
    "......y.........",
    "......yyy.......",
    "......y.........",
    "......yy........",
    "......y.........",
    "................",
    "................",
    "................",
    "................",
]
PEAR = [
    "................",
    "................",
    "......g.g.......",
    ".......g........",
    ".....pppp.......",
    "....pphppp......",
    "...pphpppPp.....",
    "...ppppppPP.....",
    "...pppppPPP.....",
    "....ppppPP......",
    ".....pppP.......",
    "................",
    "................",
    "................",
    "................",
    "................",
]


def king(ph):
    """The Dust King, 32 by 32: a crowned head, glowing eyes, a dust devil's funnel whose bands turn with ph."""
    half = ["....SSSSSSSS", "...SssssssSs", "..Ssssssssss", "..sssskkkkss", "..ssskffffkk",
            "..ssskfwwfkk", "..sssskkkkss", "..ssssssssss", "..Sssssskkkk", "...Ssssskktk", "....SSssssss"]
    face = [x + x[::-1] for x in half]
    head = ["y....y....y....y", "yy..yyy..yyy..yy", "yyyyyyyyyyyyyyyy", "YfYyyfYyyfYyyfYY"]
    W = 32
    c = lambda r: ("." * ((W - len(r)) // 2) + r + "." * W)[:W]
    rows = [c(r) for r in head] + [c(r) for r in face]
    for y in range(15, 30):
        w = max(6, 22 - (y - 15) * 16 // 14); w -= (W - w) % 2
        x0 = (W - w) // 2; row = ["."] * W
        for x in range(x0, x0 + w): row[x] = "sSt"[((x + y * 2 + ph * 3) // 3) % 3]
        if y in (16, 17, 18):
            for k in range(1, 8 - (y - 16) * 2):
                ch = "S" if (k + ph) % 3 else "s"
                if x0 - k >= 0: row[x0 - k] = ch
                if x0 + w - 1 + k < W: row[x0 + w - 1 + k] = ch
        rows.append("".join(row))
    for y, w in ((30, 14), (31, 18)):
        x0 = (W - w) // 2; row = ["."] * W
        for x in range(x0, x0 + w): row[x] = "S" if (x + y + ph) % 4 else "s"
        rows.append("".join(row))
    return rows


# ---- tiles (flat; R rock, L its sunlit lip, D cracks and shade, P pebbles, each room its own colours) ----------
ROCK_TOP = [
    "LLLLLLLLLLLLLLLL",
    "LLLLLLLLLLLLLLLL",
    "RLLRRLLLRRLLRLLR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRDRRRRRRRRR",
    "RRRRRDRRRRRRRPRR",
    "RRRRRRRRRRRRRRRR",
    "RRPRRRRRRRRRRRRR",
    "RRRRRRRRRDRRRRRR",
    "RRRRRRRRDDRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRPRR",
    "RDRRRRRRRRRRRRRR",
    "RRDRRRRPRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "DRRRRRRRRRRRDRRD",
]
ROCK = [
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRDRRRRRR",
    "RRPRRRRRRDRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "DDDRRRRRRRRRRRDD",
    "RRRDDRRRRRRDDDRR",
    "RRRRRDDDDDDRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRPRRR",
    "RPRRRRRRRRRRRRRR",
    "RRRRRRDRRRRRRRRR",
    "RRRRRRRDRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRPRRRR",
    "DRRRRRRRRRRRRRRR",
    "RDRRRRRRRRRRRRRD",
]
LEDGE = [
    "wwwwwwwwwwwwwwww",
    "tttttttttttttttt",
    "tttTttttttttTttt",
    "tttttttMtttttttt",
    "TTTTTTTTTTTTTTTT",
    "tttttttttttttttt",
    "tTtttttttttttTtt",
    "MMMMMMMMMMMMMMMM",
    "..M..........M..",
    "..M..........M..",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
]
SPINES = [
    "................",
    "................",
    "................",
    "......e.........",
    ".....eNe........",
    "......N.........",
    "..e..eNe....e...",
    ".eNe..N....eNe..",
    "..N..nNn....N...",
    "..N.ennNe.e.N...",
    ".nNn.nNn.eNenNn.",
    "enNnenNne.NnnNne",
    ".nNn.nNn.nNn.Nn.",
    ".nNn.nNn.nNn.Nn.",
    "nnNnnnNnnnNnnNnn",
    "NNNNNNNNNNNNNNNN",
]
GATE = [
    "iiiiiiiiiiiiiiii",
    "IIIIIIIIIIIIIIII",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    "iiiiiiiiiiiiiiii",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
    ".iI..iI..iI..iI.",
]
DRY = [
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "LLLLLLLLLLLLLLLL",
    "RRRRDRRRRRRRDRRR",
    "RRRDRRRRRRRRRDRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
]
WET = [
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "uuuwwuuuuuuwwuuu",
    "bbbbbbbbbbbbbbbb",
    "bbbbbuubbbbbbbbb",
    "BbbbbbbbbbbuubbB",
    "bbbbbbbbbbbbbbbb",
    "BBbbbbbbbbbbbbBB",
    "bbbbbbbbbbbbbbbb",
    "BBBBBBBBBBBBBBBB",
]
# each room's rock (R, L, D, P): the town's sandstone, the canyon's red, the caves' slate, the salt crust, the mesa's rust
ROOM_ROCK = [
    ("#d9b26a", "#ebcb86", "#b8904e", "#a07a40"),
    ("#963a2a", "#bf5a3c", "#722a1e", "#5e2018"),
    ("#454b5a", "#5d6577", "#33384a", "#2a2e3c"),
    ("#e9e4d8", "#ffffff", "#c9c2b2", "#b3ab99"),
    ("#7a2e22", "#a8452e", "#55201a", "#441812"),
]


def sprites():
    out = []
    out += [("WREN_STAND", shade(WREN["stand"])), ("WREN_STEP", shade(WREN["step"])), ("WREN_JUMP", shade(WREN["jump"]))]
    out += [("PINA", shade(PINA)), ("TICO", shade(TICO)), ("SIGN", shade(SIGN))]
    out += [("SCORP_0", shade(SCORP[0])), ("SCORP_1", shade(SCORP[1])), ("BAT_0", shade(BAT[0])), ("BAT_1", shade(BAT[1]))]
    out += [("KEY", shade(KEY)), ("PEAR", shade(PEAR)), ("KING_0", shade(king(0))), ("KING_1", shade(king(1)))]
    for r, (R, L, D, P) in enumerate(ROOM_ROCK):
        sub = {"R": hexrgb(R), "L": hexrgb(L), "D": hexrgb(D), "P": hexrgb(P)}
        out += [(f"ROCK_TOP_{r}", flat(ROCK_TOP, sub)), (f"ROCK_{r}", flat(ROCK, sub))]
    stone = {"R": hexrgb("#a39a8c"), "L": hexrgb("#c2b9aa"), "D": hexrgb("#7f776b"), "P": hexrgb("#6b645a")}
    out += [("LEDGE", flat(LEDGE, PAL_SUB)), ("SPINES", flat(SPINES, PAL_SUB)), ("GATE", flat(GATE, PAL_SUB)),
            ("SPRING_DRY", flat(DRY, stone)), ("SPRING_WET", flat(WET, PAL_SUB))]
    return out


PAL_SUB = {k: rgb(k) for k in PAL}


def build():
    items = sprites()
    # pack into rows 256 wide: 16-high things in a strip, the 32-high king below
    W = 256
    x = y = rowh = 0
    rects = []
    for name, im in items:
        if x + im.width > W: x, y, rowh = 0, y + rowh, 0
        rects.append((name, x, y, im.width, im.height)); x += im.width; rowh = max(rowh, im.height)
    H = y + rowh
    sheet = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    for (name, im), (_, rx, ry, _, _) in zip(items, rects): sheet.paste(im, (rx, ry))
    colours = sorted({p[:3] for p in sheet.getdata() if p[3]})
    assert len(colours) < 256, len(colours)
    index = {c: i + 1 for i, c in enumerate(colours)}
    data = [index[p[:3]] if p[3] else 0 for p in sheet.getdata()]
    lines = [f"/* Written by tools/gen/mirage_art.py from its letter maps. Do not edit by hand. */",
             "#ifndef MIRAGE_SPRITES_H", "#define MIRAGE_SPRITES_H", "",
             f"#define MG_SHEET_W {W}", f"#define MG_SHEET_H {H}", "",
             "/* 0x00RRGGBB; index 0 is clear */",
             f"static const unsigned MG_PAL[{len(colours) + 1}] = {{",
             "    0x00000000, " + ", ".join("0x00%02X%02X%02X" % c for c in colours) + ",", "};", "",
             "enum {" + ", ".join(f"MG_{n}" for n, *_ in rects) + ", MG_COUNT};",
             "struct mg_spr { unsigned short x, y, w, h; };",
             "static const struct mg_spr MG_SPR[MG_COUNT] = {",
             *[f"    {{{rx}, {ry}, {rw}, {rh}}},   /* {n} */" for n, rx, ry, rw, rh in rects], "};", "",
             f"static const unsigned char MG_SHEET[{W * H}] = {{"]
    for i in range(0, len(data), 32): lines.append("    " + ",".join(str(v) for v in data[i:i + 32]) + ",")
    lines += ["};", "", "#endif", ""]
    return "\n".join(lines), sheet


def main():
    text, sheet = build()
    if sys.argv[1:] == ["--check"]:
        if open(OUT_H).read() != text: sys.exit("FAIL: user/mirage_sprites.h is stale: run python3 tools/gen/mirage_art.py")
        print("PASS: user/mirage_sprites.h matches its letter maps"); return
    open(OUT_H, "w").write(text)
    os.makedirs(os.path.dirname(OUT_PNG), exist_ok=True)
    sheet.save(OUT_PNG)
    big = sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST)
    big.save(OUT_PNG.replace(".png", "-4x.png"))
    print(f"wrote {OUT_H} ({sheet.width}x{sheet.height}) and {OUT_PNG}")


if __name__ == "__main__":
    main()
