#!/usr/bin/env python3
# TA1WAN: makes core/boot_art.c, the two pictures the power-on title shows as they are, not redrawn:
# REAL TALK COMPANY's seal (assets/logo640.png from the old-digga repo) and the DESIGN BY line set in
# OLD DIGGA's Chakra Petch. Each is 2-bit coverage, run-length coded down the columns: a byte is
# level<<6 | run (1..63), a column's runs add up to the picture's height.
#   python3 tools/boot_art.py LOGO.png CHAKRA-600.woff
import sys
from PIL import Image, ImageDraw, ImageFont

def rle(img):
    w, h = img.size
    px = img.load()
    out = []
    for x in range(w):
        prev, run = None, 0
        for y in range(h):
            v = round(px[x, y] / 255 * 3)
            if v == prev and run < 63:
                run += 1
            else:
                if prev is not None:
                    out.append(prev << 6 | run)
                prev, run = v, 1
        out.append(prev << 6 | run)
    return out

def credit(font_path, text, h, tr=0.22):
    f = ImageFont.truetype(font_path, h)
    track = round(h * tr)
    w = sum(f.getlength(c) for c in text) + track * (len(text) - 1)
    img = Image.new("L", (int(w) + 4, h + 6), 0)
    d = ImageDraw.Draw(img)
    x = 2
    for c in text:
        d.text((x, 1), c, font=f, fill=255)
        x += f.getlength(c) + track
    return img.crop(img.getbbox())

def emit(name, img, f):
    data = rle(img)
    f.write("const uint16_t %s_w = %d, %s_h = %d;\n" % (name, img.size[0], name, img.size[1]))
    f.write("const uint8_t %s_rle[%d] = {\n" % (name, len(data)))
    for i in range(0, len(data), 24):
        f.write("    " + ", ".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write("};\n")
    return len(data)

logo = Image.open(sys.argv[1]).convert("RGBA").split()[3].resize((176, 176), Image.LANCZOS)
bold = sys.argv[2].replace("-600-", "-700-")
ta = credit(bold, "TA", 50, 0.08)
wan = credit(bold, "WAN", 50, 0.08)
cr = credit(sys.argv[2], "DESIGN BY MR. TRUE", 13)
with open("core/boot_art.c", "w") as f:
    f.write("/* Made by tools/boot_art.py: REAL TALK COMPANY's seal and the DESIGN BY line, as they are. */\n")
    f.write('#include "internal.h"\n\n')
    n1 = emit("boot_seal", logo, f)
    n2 = emit("boot_credit", cr, f)
    n2 += emit("boot_ta", ta, f)
    n2 += emit("boot_wan", wan, f)
print("seal", n1, "B; words", n2, "B", cr.size, ta.size, wan.size)
