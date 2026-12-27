#!/usr/bin/env python3
"""Generate compact Thai glyph bitmaps from the bundled Noto Sans Thai font."""
import base64
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT_B64 = ROOT / "assets/fonts/NotoSansThai-Regular.ttf.b64"
FONT_TTF = ROOT / "assets/fonts/NotoSansThai-Regular.ttf"
OUT = ROOT / "src/thai_font.h"
FIRST, LAST = 32, 0x0E5B
W, H, SIZE = 10, 12, 10
MARKS = {0x0E31, 0x0E34, 0x0E35, 0x0E36, 0x0E37, 0x0E38, 0x0E39, 0x0E3A} | set(range(0x0E47, 0x0E4F))
BASE = "ก"
# Noto Sans Thai has no Latin glyphs, so printable ASCII (33..126) is stored here:
# 12 rows of 10 bits per glyph, 3 hex digits per row (Pillow default bitmap font).
ASCII_ROWS = (
    "000000000180180180180000180000000000",
    "000000000140140140000000000000000000",
    "0000001401403e01401403e0140140000000",
    "0000801e03203c01e00603603c0080000000",
    "0000003802a03c00801e02a00e0000000000",
    "0000000001c03001803e02c03e0000000000",
    "0000000c0080100000000000000000000000",
    "000000040080180180180180080040000000",
    "0000001000800c00c00c00c0080100000000",
    "0000000803c0180240000000000000000000",
    "0000000000800803e0080080000000000000",
    "0000000000000000000000000c0080100000",
    "0000000000000003e0000000000000000000",
    "000000000000000000000000180000000000",
    "000000020020040040080080100100000000",
    "0000001c03603603603603601c0000000000",
    "0000000c03c00c00c00c00c03f0000000000",
    "0000001c03600600c01803603e0000000000",
    "0000001c03600601c00603601c0000000000",
    "0000000600e01603603f0060060000000000",
    "0000003e03003c03600602603c0000000000",
    "0000001c03603003c03603601c0000000000",
    "0000003e03600600c00c0180180000000000",
    "0000001c03603601c03603601c0000000000",
    "0000001c03603601e00603601c0000000000",
    "000000000000000180000000180000000000",
    "000000000000000180000000180100200000",
    "0000000000c01803001800c0000000000000",
    "0000000000003c00003c0000000000000000",
    "0000000001800c00600c0180000000000000",
    "0000000001c02600c0180000180000000000",
    "0000001c03202602a02a02703001c0000000",
    "0000000003c01c01403e0360370000000000",
    "0000000003c03603c03603603c0000000000",
    "0000000001e03603003003601c0000000000",
    "0000000003c03603603603603c0000000000",
    "0000000003e03003c03003603e0000000000",
    "0000000003e03003c0300300380000000000",
    "0000000001c03603003e03601e0000000000",
    "0000000003703603e0360360370000000000",
    "0000000003c01801801801803c0000000000",
    "0000000001e00c00c02c02c0380000000000",
    "0000000003603403803c03603b0000000000",
    "0000000003803003003003603e0000000000",
    "0000000002203603603e02a02a0000000000",
    "0000000003703a03a0360360320000000000",
    "0000000001c03603603603601c0000000000",
    "0000000003c03603603c0300380000000000",
    "0000000001c03603603603601c0060000000",
    "0000000003c03603603c03603b0000000000",
    "0000000001e03203c00e02603c0000000000",
    "0000000003e01a01801801803c0000000000",
    "0000000003703603603603601c0000000000",
    "0000000003703601401c01c0080000000000",
    "0000000002b02a02a03e01c0140000000000",
    "0000000003301e00c00c01e0330000000000",
    "0000000003303301e00c00c01e0000000000",
    "0000000003e03600c01803603e0000000000",
    "0000001c01801801801801801801c0000000",
    "000000200200100100080080040040000000",
    "0000001c00c00c00c00c00c00c01c0000000",
    "0000000801c0360000000000000000000000",
    "0000000000000000000000000000003f0000",
    "000000180080040000000000000000000000",
    "0000000000001c03601e03603f0000000000",
    "0000003003003c03603603603c0000000000",
    "0000000000001c03603003601c0000000000",
    "0000000e00601e03603603601f0000000000",
    "0000000000001c03603e03001e0000000000",
    "0000000e01803e01801801803e0000000000",
    "0000000000001b03603603601e00603c0000",
    "0000003003003c0360360360360000000000",
    "0000000c00003c00c00c00c03f0000000000",
    "0000000c00003c00c00c00c00c00c0380000",
    "0000003003003603c03803c0370000000000",
    "0000003c00c00c00c00c00c03f0000000000",
    "0000000000003c03e02a02a02a0000000000",
    "0000000000002c0360360360360000000000",
    "0000000000001c03603603601c0000000000",
    "0000000000003c03603603603c0300380000",
    "0000000000001b03603603601e00600f0000",
    "0000000000003701d01801803c0000000000",
    "0000000000001e03801e00703e0000000000",
    "0000001801803e01801801b00e0000000000",
    "0000000000003603603603601f0000000000",
    "0000000000003603601c01c0080000000000",
    "0000000000002b02a03e01e0140000000000",
    "0000000000003b01e00c01e0370000000000",
    "0000000000003703603601401c0180300000",
    "0000000000003e02c01803603e0000000000",
    "0000000600c00c01800c00c00c0060000000",
    "000000000080080080080080080080000000",
    "0000003001801800c0180180180300000000",
    "0000000000001a02c0000000000000000000",
)

FONT_TTF.write_bytes(base64.b64decode(FONT_B64.read_text()))
try:
    font = ImageFont.truetype(str(FONT_TTF), SIZE, layout_engine=ImageFont.Layout.BASIC)
except (AttributeError, ValueError):
    font = ImageFont.truetype(str(FONT_TTF), SIZE)

def render(text):
    image = Image.new("L", (W, H), 0)
    ImageDraw.Draw(image).text((0, 10), text, font=font, fill=255, anchor="ls")
    return image

def render_mark(cp):
    # A combining mark has no useful standalone advance/bounds in Pillow.
    # Render it with a Thai base, then subtract the base bitmap. This keeps
    # the mark's actual vertical placement while avoiding a Raqm dependency.
    base = render(BASE)
    combined = render(BASE + chr(cp))
    mark = ImageChops.subtract(combined, base)
    # Difference can be faint where anti-aliased pixels overlap. Keep any
    # changed pixels, then center the mark horizontally in its cell.
    bbox = mark.getbbox()
    if bbox is None:
        raise SystemExit("Unable to extract Thai combining mark U+%04X" % cp)
    left, top, right, bottom = bbox
    centered = Image.new("L", (W, H), 0)
    width = right - left
    offset = max(0, (W - width) // 2)
    for y in range(top, bottom):
        for x in range(left, right):
            value = mark.getpixel((x, y))
            if value:
                centered.putpixel((x - left + offset, y), value)
    return centered

rows = []
for cp in range(FIRST, LAST + 1):
    if 33 <= cp <= 126:
        packed = ASCII_ROWS[cp - 33]
        rows.append([int(packed[y * 3:y * 3 + 3], 16) for y in range(H)])
        continue
    image = render_mark(cp) if cp in MARKS else render(chr(cp))
    glyph = []
    for y in range(H):
        bits = 0
        for x in range(W):
            if image.getpixel((x, y)) >= 48:
                bits |= 1 << (W - 1 - x)
        glyph.append(bits)
    rows.append(glyph)

for cp in (0x0E01, 0x0E32, 0x0E44, 0x0E48):
    if not any(rows[cp - FIRST]):
        raise SystemExit("Missing Thai glyph U+%04X" % cp)

for cp in range(33, 127):
    if not any(rows[cp - FIRST]):
        raise SystemExit("Missing ASCII glyph U+%04X" % cp)

# Verify each combining mark can be extracted from a real Thai cluster.
for cp in MARKS:
    if render_mark(cp).getbbox() is None:
        raise SystemExit("Unable to render Thai combining mark U+%04X" % cp)

with OUT.open("w") as f:
    f.write("/* Generated by tools/gen_thai_font.py; do not edit. */\n")
    f.write("#ifndef THAI_FONT_H\n#define THAI_FONT_H\n")
    f.write("#define THAI_FONT_FIRST %d\n#define THAI_FONT_LAST %d\n" % (FIRST, LAST))
    f.write("static const unsigned short thai_glyphs[%d][%d] = {\n" % (len(rows), H))
    for glyph in rows:
        f.write(" {" + ",".join("0x%03x" % v for v in glyph) + "},\n")
    f.write("};\n#endif\n")
print("Generated", OUT, "with", len(rows), "glyphs")
