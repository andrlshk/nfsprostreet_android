#!/usr/bin/env python3
"""Retheme the 5 existing NFSHPR SVG-based touch buttons in touch_icons.h
with authentic NFS ProStreet acid-green (#D4FF00) accents.

Preserves exact silhouette/alpha of every button, outputs updated touch_icons.h
AND a PNG preview sheet at C:/Project/nfsps-android/work/touch_prostreet_preview.png.
"""
import re
from pathlib import Path
from PIL import Image, ImageDraw

HDR = Path(r"C:\Project\nfsps-android\ps_online\android\touch_icons.h")
BAK = HDR.with_suffix(".h.bak")
PREVIEW = Path(r"C:\Project\nfsps-android\work\touch_prostreet_preview.png")

SZ = 128
# ProStreet acid-green / lime-chartreuse accent
ACID_R, ACID_G, ACID_B = 0xD4, 0xFF, 0x00
DARK_R, DARK_G, DARK_B = 0x10, 0x12, 0x0E


def retheme_pixel(argb, pressed):
    a = (argb >> 24) & 0xFF
    if a == 0:
        return argb
    r = (argb >> 16) & 0xFF
    g = (argb >> 8) & 0xFF
    b = argb & 0xFF
    lum = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0

    if not pressed:
        # Idle: keep dark charcoal body crisp, tint bright rim/glyph with ProStreet acid green
        if lum >= 0.62:
            t = min(1.0, (lum - 0.62) / 0.38)
            nr = int(r * (1.0 - 0.72 * t) + ACID_R * (0.72 * t))
            ng = int(g * (1.0 - 0.72 * t) + ACID_G * (0.72 * t))
            nb = int(b * (1.0 - 0.72 * t) + ACID_B * (0.72 * t))
        else:
            nr = int(r * 0.85 + DARK_R * 0.15)
            ng = int(g * 0.92 + 12)
            nb = int(b * 0.82)
    else:
        # Pressed: electric acid-green flash on brights + lime-tinted dark body
        if lum >= 0.52:
            nr, ng, nb = ACID_R, ACID_G, ACID_B
        else:
            nr = int(r * 0.40 + ACID_R * 0.25)
            ng = int(g * 0.40 + ACID_G * 0.28)
            nb = int(b * 0.35)

    nr = max(0, min(255, nr))
    ng = max(0, min(255, ng))
    nb = max(0, min(255, nb))
    return (a << 24) | (nr << 16) | (ng << 8) | nb


def main():
    if not BAK.exists():
        BAK.write_text(HDR.read_text(encoding="utf-8"), encoding="utf-8")
    src = BAK.read_text(encoding="utf-8")
    vals = [int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{8})u", src)]
    expected = 5 * 2 * SZ * SZ
    assert len(vals) == expected, f"expected {expected} pixels, got {len(vals)}"

    names = ["left", "right", "brake", "gas", "nitro"]
    out_vals = []
    sheet = Image.new("RGBA", (5 * (SZ + 16) + 16, 2 * (SZ + 30) + 20), (14, 15, 20, 255))
    draw = ImageDraw.Draw(sheet)

    for bi in range(5):
        for st in range(2):
            base = (bi * 2 + st) * SZ * SZ
            img = Image.new("RGBA", (SZ, SZ))
            px = []
            for p in range(SZ * SZ):
                nv = retheme_pixel(vals[base + p], st == 1)
                out_vals.append(nv)
                a = (nv >> 24) & 0xFF
                r = (nv >> 16) & 0xFF
                g = (nv >> 8) & 0xFF
                b = nv & 0xFF
                px.append((r, g, b, a))
            img.putdata(px)
            x0 = 16 + bi * (SZ + 16)
            y0 = 16 + st * (SZ + 30)
            sheet.alpha_composite(img, (x0, y0))
            draw.text((x0 + 4, y0 + SZ + 2), f"{names[bi]} {'HELD' if st else 'IDLE'}", fill=(212, 255, 0, 255))

    PREVIEW.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(PREVIEW)
    print(f"Saved preview -> {PREVIEW}")

    # Rewrite touch_icons.h cleanly
    lines = [
        "/* Auto-generated: NFSHPR SVG base + NFS ProStreet acid-green (#D4FF00) retheme (128x128 ARGB). */",
        "#pragma once",
        "#include <stdint.h>",
        "#define TOUCH_ICON_SIZE 128",
        "#define TOUCH_ICON_COUNT 5",
        "static const uint32_t g_touch_icon_argb[5][2][16384] = {",
    ]
    for bi in range(5):
        lines.append(f"  {{ /* {names[bi]} */")
        for st in range(2):
            lines.append("    {")
            base = (bi * 2 + st) * SZ * SZ
            for row in range(0, SZ * SZ, 16):
                chunk = ",".join(f"0x{out_vals[base + row + k]:08x}u" for k in range(16))
                lines.append("      " + chunk + ",")
            lines.append("    },")
        lines.append("  },")
    lines.append("};")
    HDR.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Updated {HDR} ({HDR.stat().st_size:,} B)")


if __name__ == "__main__":
    main()
