#!/usr/bin/env python3
"""Generate ultra-crisp NFS ProStreet touch_icons.h (18 icons, 192x192 ARGB, idle + pressed).
Rendered at 4x supersampling (768x768) -> LANCZOS downsample to 192x192 for SVG-sharp edges on 2400x1080.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

HDR = Path(r"C:\Project\nfsps-android\ps_online\android\touch_icons.h")
LAUNCHER_ICONS_DIR = Path(r"C:\Project\nfsps-android\launcher\assets\touch_icons")
PREVIEW = Path(r"C:\Project\nfsps-android\work\touch_prostreet_v4_preview.png")

SZ = 192
SS = 4
S = SZ * SS  # 768
U = S / 512.0


def px(v):
    return int(round(v * U))


# Crisp ProStreet high-contrast palette
BG_IDLE = (28, 34, 26, 186)
BG_HELD = (196, 240, 0, 232)
BG_NITRO_IDLE = (14, 42, 54, 196)
BG_NITRO_HELD = (48, 224, 255, 236)
RING_INNER_IDLE = (82, 98, 70, 140)
RING_INNER_HELD = (18, 24, 8, 130)
RIM_IDLE = (212, 255, 0, 215)
RIM_HELD = (240, 255, 110, 255)
CYAN_RIM = (64, 226, 255, 235)
GLYPH_IDLE = (238, 255, 150, 250)
GLYPH_HELD = (10, 14, 4, 255)
AMBER_IDLE = (255, 204, 48, 248)
RED_IDLE = (255, 96, 62, 250)
CYAN_IDLE = (76, 230, 255, 250)
HALO_IDLE = (0, 0, 0, 110)
HALO_HELD = (0, 0, 0, 165)


def load_font(px_size):
    for path in (
        r"C:\Windows\Fonts\impact.ttf",
        r"C:\Windows\Fonts\arialbd.ttf",
        r"C:\Windows\Fonts\segoeuib.ttf",
        r"C:\Windows\Fonts\verdanab.ttf",
    ):
        if Path(path).exists():
            try:
                return ImageFont.truetype(path, px(px_size))
            except Exception:
                pass
    return ImageFont.load_default()


def base_plate(pressed, rounded_square=False, cyan=False):
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    pad = px(18)
    bg = (BG_NITRO_HELD if pressed else BG_NITRO_IDLE) if cyan else (BG_HELD if pressed else BG_IDLE)
    rim = (RIM_HELD if pressed else CYAN_RIM) if cyan else (RIM_HELD if pressed else RIM_IDLE)
    inner = RING_INNER_HELD if pressed else ((38, 128, 156, 150) if cyan else RING_INNER_IDLE)
    if not rounded_square:
        d.ellipse([pad - px(9), pad - px(9), S - pad + px(9), S - pad + px(9)],
                  fill=HALO_HELD if pressed else HALO_IDLE)
        d.ellipse([pad, pad, S - pad, S - pad], fill=bg)
        d.ellipse([pad + px(2), pad + px(2), S - pad - px(2), S - pad - px(2)],
                  outline=rim, width=px(12 if pressed else 9))
        d.ellipse([pad + px(24), pad + px(24), S - pad - px(24), S - pad - px(24)],
                  outline=inner, width=px(4))
    else:
        r = px(92)
        d.rounded_rectangle([pad - px(9), pad - px(9), S - pad + px(9), S - pad + px(9)],
                            radius=r + px(8), fill=HALO_HELD if pressed else HALO_IDLE)
        d.rounded_rectangle([pad, pad, S - pad, S - pad], radius=r, fill=bg,
                            outline=rim, width=px(12 if pressed else 9))
        d.rounded_rectangle([pad + px(22), pad + px(22), S - pad - px(22), S - pad - px(22)],
                            radius=r - px(16), outline=inner, width=px(4))
    return img, d


def draw_centered_text(d, text, font, fill, cy_off=0):
    bb = d.textbbox((0, 0), text, font=font)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    d.text(((S - tw) / 2 - bb[0], (S - th) / 2 - bb[1] + px(cy_off)), text, font=font, fill=fill)


def render_arrow(direction, pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2
    if direction == "left":
        pts = [(cx - px(106), cy), (cx + px(54), cy - px(112)), (cx + px(54), cy - px(52)),
               (cx + px(96), cy - px(52)), (cx + px(96), cy + px(52)), (cx + px(54), cy + px(52)),
               (cx + px(54), cy + px(112))]
    else:
        pts = [(cx + px(106), cy), (cx - px(54), cy - px(112)), (cx - px(54), cy - px(52)),
               (cx - px(96), cy - px(52)), (cx - px(96), cy + px(52)), (cx - px(54), cy + px(52)),
               (cx - px(54), cy + px(112))]
    d.polygon(pts, fill=fg)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_brake(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2
    d.rounded_rectangle([cx - px(108), cy - px(78), cx + px(108), cy + px(78)], radius=px(22), fill=fg)
    slot = BG_HELD if pressed else BG_IDLE
    for dy in (-38, 0, 38):
        d.rounded_rectangle([cx - px(74), cy + px(dy - 10), cx + px(74), cy + px(dy + 10)], radius=px(8), fill=slot)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_gas(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2 + px(6)
    d.rounded_rectangle([cx - px(76), cy - px(112), cx + px(76), cy + px(116)], radius=px(22), fill=fg)
    slot = BG_HELD if pressed else BG_IDLE
    for dy in (-72, -32, 8, 48):
        d.rounded_rectangle([cx - px(46), cy + px(dy - 9), cx + px(46), cy + px(dy + 9)], radius=px(6), fill=slot)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_pause(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2
    bw, bh, gap = px(44), px(180), px(32)
    d.rounded_rectangle([cx - gap - bw, cy - bh // 2, cx - gap, cy + bh // 2], radius=px(12), fill=fg)
    d.rounded_rectangle([cx + gap, cy - bh // 2, cx + gap + bw, cy + bh // 2], radius=px(12), fill=fg)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_handbrake(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else AMBER_IDLE
    d.arc([px(110), px(110), S - px(110), S - px(110)], start=138, end=222, fill=fg, width=px(22))
    d.arc([px(110), px(110), S - px(110), S - px(110)], start=318, end=42, fill=fg, width=px(22))
    d.ellipse([px(154), px(154), S - px(154), S - px(154)], outline=fg, width=px(18))
    draw_centered_text(d, "P", load_font(152), fg, cy_off=-4)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_shift(up, pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx = S // 2
    if up:
        d.polygon([(cx - px(118), px(270)), (cx, px(136)), (cx + px(118), px(270)),
                   (cx + px(78), px(270)), (cx, px(182)), (cx - px(78), px(270))], fill=fg)
        d.rounded_rectangle([cx - px(64), px(324), cx + px(64), px(358)], radius=px(8), fill=fg)
        d.rounded_rectangle([cx - px(17), px(276), cx + px(17), px(406)], radius=px(8), fill=fg)
    else:
        d.polygon([(cx - px(118), px(244)), (cx, px(378)), (cx + px(118), px(244)),
                   (cx + px(78), px(244)), (cx, px(332)), (cx - px(78), px(244))], fill=fg)
        d.rounded_rectangle([cx - px(66), px(150), cx + px(66), px(186)], radius=px(8), fill=fg)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_gear(label, pressed):
    img, d = base_plate(pressed, rounded_square=True)
    fg = GLYPH_HELD if pressed else (RED_IDLE if label == "R" else GLYPH_IDLE)
    bar_fg = (18, 24, 8, 150) if pressed else (188, 224, 48, 185)
    y0 = px(78)
    d.line([(px(160), y0), (S - px(160), y0)], fill=bar_fg, width=px(7))
    for gx in (px(160), S // 2, S - px(160)):
        d.line([(gx, y0 - px(18)), (gx, y0 + px(18))], fill=bar_fg, width=px(7))
    draw_centered_text(d, label, load_font(264), fg, cy_off=24)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_nitro(pressed):
    img, d = base_plate(pressed, cyan=True)
    fg = GLYPH_HELD if pressed else CYAN_IDLE
    cx, cy = S // 2, S // 2
    # Crisp N2O bottle silhouette + twin jet chevrons
    d.rounded_rectangle([cx - px(62), cy - px(66), cx + px(62), cy + px(114)], radius=px(36), outline=fg, width=px(16))
    d.rounded_rectangle([cx - px(26), cy - px(102), cx + px(26), cy - px(58)], radius=px(10), fill=fg)
    d.rounded_rectangle([cx - px(46), cy - px(120), cx + px(46), cy - px(98)], radius=px(8), fill=fg)
    draw_centered_text(d, "N2O", load_font(74), fg, cy_off=26)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_swipe_shift(pressed):
    img, d = base_plate(pressed, rounded_square=True)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2
    # Up chevron
    d.polygon([(cx - px(102), cy - px(56)), (cx, cy - px(158)), (cx + px(102), cy - px(56)),
               (cx + px(66), cy - px(56)), (cx, cy - px(120)), (cx - px(66), cy - px(56))], fill=fg)
    # Center bar
    d.rounded_rectangle([cx - px(84), cy - px(14), cx + px(84), cy + px(14)], radius=px(8), fill=fg)
    # Down chevron
    d.polygon([(cx - px(102), cy + px(56)), (cx, cy + px(158)), (cx + px(102), cy + px(56)),
               (cx + px(66), cy + px(56)), (cx, cy + px(120)), (cx - px(66), cy + px(56))], fill=fg)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_clutch(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else AMBER_IDLE
    cx, cy = S // 2, S // 2
    d.ellipse([px(126), px(126), S - px(126), S - px(126)], outline=fg, width=px(18))
    draw_centered_text(d, "CL", load_font(148), fg, cy_off=-4)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_badge(text, pressed, font_sz=118, color=None):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else (color if color else GLYPH_IDLE)
    draw_centered_text(d, text, load_font(font_sz), fg, cy_off=-2)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_cam(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else GLYPH_IDLE
    cx, cy = S // 2, S // 2 + px(8)
    d.rounded_rectangle([cx - px(104), cy - px(62), cx + px(104), cy + px(68)], radius=px(20), outline=fg, width=px(16))
    d.polygon([(cx - px(48), cy - px(62)), (cx - px(30), cy - px(96)), (cx + px(30), cy - px(96)), (cx + px(48), cy - px(62))], fill=fg)
    d.ellipse([cx - px(42), cy - px(36), cx + px(42), cy + px(48)], outline=fg, width=px(14))
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_reset_car(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else AMBER_IDLE
    d.arc([px(128), px(128), S - px(128), S - px(128)], start=45, end=315, fill=fg, width=px(24))
    d.polygon([(px(345), px(122)), (px(408), px(196)), (px(310), px(208))], fill=fg)
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def render_lookback(pressed):
    img, d = base_plate(pressed)
    fg = GLYPH_HELD if pressed else CYAN_IDLE
    cx, cy = S // 2, S // 2
    d.polygon([(cx - px(108), cy + px(16)), (cx, cy + px(112)), (cx + px(108), cy + px(16)),
               (cx + px(64), cy + px(16)), (cx, cy + px(70)), (cx - px(64), cy + px(16))], fill=fg)
    d.rounded_rectangle([cx - px(74), cy - px(92), cx + px(74), cy - px(38)], radius=px(14), outline=fg, width=px(14))
    return img.resize((SZ, SZ), Image.Resampling.LANCZOS)


def img_to_argb(img):
    return [(a << 24) | (r << 16) | (g << 8) | b for r, g, b, a in img.get_flattened_data()]


def argb_to_img(vals):
    img = Image.new("RGBA", (SZ, SZ))
    img.putdata([((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF, (v >> 24) & 0xFF) for v in vals])
    return img


def main():
    icons_raw = [
        ("left",        render_arrow("left", False),  render_arrow("left", True)),
        ("right",       render_arrow("right", False), render_arrow("right", True)),
        ("brake",       render_brake(False),          render_brake(True)),
        ("gas",         render_gas(False),            render_gas(True)),
        ("pause",       render_pause(False),          render_pause(True)),
        ("handbrake",   render_handbrake(False),      render_handbrake(True)),
        ("shift_down",  render_shift(False, False),   render_shift(False, True)),
        ("shift_up",    render_shift(True, False),    render_shift(True, True)),
        ("gear_R",      render_gear("R", False),      render_gear("R", True)),
        ("gear_N",      render_gear("N", False),      render_gear("N", True)),
        ("gear_1",      render_gear("1", False),      render_gear("1", True)),
        ("gear_2",      render_gear("2", False),      render_gear("2", True)),
        ("gear_3",      render_gear("3", False),      render_gear("3", True)),
        ("gear_4",      render_gear("4", False),      render_gear("4", True)),
        ("gear_5",      render_gear("5", False),      render_gear("5", True)),
        ("gear_6",      render_gear("6", False),      render_gear("6", True)),
        ("nitro",              render_nitro(False),               render_nitro(True)),
        ("swipe_shift",        render_swipe_shift(False),         render_swipe_shift(True)),
        ("clutch",             render_clutch(False),              render_clutch(True)),
        ("cam_change",         render_cam(False),                 render_cam(True)),
        ("reset_car",          render_reset_car(False),           render_reset_car(True)),
        ("lookback",           render_lookback(False),            render_lookback(True)),
        ("toggle_minimap",     render_badge("MAP", False, 108),   render_badge("MAP", True, 108)),
        ("toggle_bestline",    render_badge("LINE", False, 96),   render_badge("LINE", True, 96)),
        ("toggle_arrows",      render_badge("ARR", False, 104),   render_badge("ARR", True, 104)),
        ("toggle_leaderboard", render_badge("POS", False, 104),   render_badge("POS", True, 104)),
    ]

    LAUNCHER_ICONS_DIR.mkdir(parents=True, exist_ok=True)
    icons = []
    for name, img_idle, img_held in icons_raw:
        img_idle.save(LAUNCHER_ICONS_DIR / f"{name.lower()}.png")
        icons.append((name, [img_to_argb(img_idle), img_to_argb(img_held)]))
    print(f"Exported {len(icons)} PNGs to {LAUNCHER_ICONS_DIR}")

    lines = [
        f"/* Auto-generated by gen_touch_icons.py: crisp ProStreet style ({len(icons)} icons, {SZ}x{SZ} ARGB). */",
        "#pragma once",
        "#include <stdint.h>",
        f"#define TOUCH_ICON_SIZE {SZ}",
        f"#define TOUCH_ICON_COUNT {len(icons)}",
        "enum {",
    ]
    for i, (name, _) in enumerate(icons):
        lines.append(f"  TOUCH_ICON_{name.upper()} = {i},")
    lines.append("};")
    lines.append(f"static const uint32_t g_touch_icon_argb[{len(icons)}][2][{SZ * SZ}] = {{")
    for name, states in icons:
        lines.append(f"  {{ /* {name} */")
        for st in range(2):
            lines.append("    {")
            vals = states[st]
            for row in range(0, SZ * SZ, 16):
                lines.append("      " + ",".join(f"0x{vals[row + k]:08x}u" for k in range(16)) + ",")
            lines.append("    },")
        lines.append("  },")
    lines.append("};")
    HDR.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Updated {HDR} ({HDR.stat().st_size:,} B, {len(icons)} icons, {SZ}x{SZ})")


if __name__ == "__main__":
    main()
