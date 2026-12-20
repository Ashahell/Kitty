#!/usr/bin/env python3
"""Splash screen, L1 look (art bible §2.1/§3.3), with Kitty's niece.

Draws the 320x256 boot splash in the four Chapter 1 colours only, one index
per pixel, no anti-aliasing, top-left key light (art bible §2.2). The cat is
Kitty's niece (owner decision 2026-12-21), an original character drawn from
scratch: the family resemblance comes only from the art bible's own traits
(big ears, long tail, the scarf) plus Kitty's own family cues, drawn in our own
hand: large pointed eyes with narrow pupils and a sharp brow, white paws, and
hair of her own (an orange fringe and ponytail; her aunt has a white mane). Nothing is traced or copied from any existing Kitty artwork, and no AROS branding is used, so the
title drops the "Kitty:" prefix. Text uses the
game's own 8x8 font (src/ui/font.cpp, D187), read straight from the source.

Usage: python3 tools/art/splash_l1.py OUT.png [PREVIEW.png]
OUT is the indexed 320x256 source asset; PREVIEW (optional) is a 3x nearest
upscale for review.
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw

W, H = 320, 256
# Chapter 1 / L1 palette (art bible §3.3): blue, white, black, orange.
BLUE, WHITE, BLACK, ORANGE = 0, 1, 2, 3
PALETTE = [(0x00, 0x55, 0xAA), (0xFF, 0xFF, 0xFF), (0x00, 0x00, 0x22), (0xFF, 0x88, 0x00)]

REPO = Path(__file__).resolve().parents[2]


def load_font():
    src = (REPO / "src/ui/font.cpp").read_text()
    body = src[src.index("k_font_glyphs"):]
    body = body[body.index("{") + 1:body.index("};")]
    rows = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", body)]
    assert len(rows) == 95 * 8, len(rows)
    return {chr(0x20 + i): rows[i * 8:(i + 1) * 8] for i in range(95)}


FONT = load_font()


def text(img, s, x, y, col, scale=1, shadow=None):
    px = img.load()
    for pass_col, dx, dy in ([(shadow, scale, scale)] if shadow is not None else []) + [(col, 0, 0)]:
        cx = x
        for ch in s:
            g = FONT.get(ch, FONT["?"])
            for r in range(8):
                for c in range(8):
                    if g[r] & (0x80 >> c):
                        for sy in range(scale):
                            for sx in range(scale):
                                X, Y = cx + c * scale + sx + dx, y + r * scale + sy + dy
                                if 0 <= X < W and 0 <= Y < H:
                                    px[X, Y] = pass_col
            cx += 8 * scale


def text_width(s, scale=1):
    return len(s) * 8 * scale


def bezier(pts, steps):
    """Points along a cubic Bezier through 4 control points."""
    (x0, y0), (x1, y1), (x2, y2), (x3, y3) = pts
    out = []
    for k in range(steps + 1):
        t = k / steps
        u = 1 - t
        out.append((u**3 * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t**3 * x3,
                    u**3 * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t**3 * y3))
    return out


def cat_shapes(ox, oy):
    """Kitty's niece, an adult cat: a slim, elegant seated pose with a long neck,
    her head turned three-quarters to the viewer; (ox, oy) is the floor point
    under her front paws. Returns shapes: ("poly", pts) | ("ell", box) |
    ("disc", x, y, r)."""
    P = lambda pts: [(ox + x, oy + y) for x, y in pts]
    E = lambda x0, y0, x1, y1: (ox + x0, oy + y0, ox + x1, oy + y1)
    sh = []
    # A slender tail sweeping out along the floor, then up in an S to a curl.
    curve = bezier([(-28, -4), (-74, 0), (-72, -52), (-54, -72)], 34)
    curve += bezier([(-54, -72), (-46, -84), (-34, -78), (-40, -70)], 10)[1:]
    n = len(curve)
    for k, (x, y) in enumerate(curve):
        sh.append(("disc", ox + x, oy + y, 4.0 - 2.0 * k / (n - 1)))
    # Small, neat haunch, and a torso that tucks in at the waist.
    sh.append(("ell", E(-36, -38, 0, 0)))
    sh.append(("poly", P([(-10, -72), (2, -40), (-4, -18), (-30, -30), (-22, -50)])))
    # Long neck and chest, curving forward to the front legs.
    sh.append(("poly", P([(-2, -92), (14, -92), (20, -78), (22, -62), (20, -46), (4, -42),
                          (-6, -58), (-10, -74)])))
    # Long, slender front legs; the near one a little in front.
    sh.append(("poly", P([(6, -48), (12, -48), (12, -3), (16, -3), (16, 0), (6, 0)])))
    sh.append(("poly", P([(14, -52), (21, -52), (21, -3), (27, -3), (27, 0), (14, 0)])))
    # Head, three-quarters to the viewer: high cheekbones with cheek tufts, a
    # narrow pointed chin.
    sh.append(("poly", P([(-8, -114), (0, -121), (14, -121), (24, -114), (28, -106),
                          (33, -100), (25, -98), (20, -90), (12, -87), (4, -91),
                          (-3, -97), (-12, -99), (-8, -106)])))
    # Big ears, tall and pointed.
    sh.append(("poly", P([(-8, -112), (-15, -140), (4, -119)])))
    sh.append(("poly", P([(12, -120), (31, -140), (26, -110)])))
    return sh


def fill_shape(d, shape, col, dx=0, dy=0):
    if shape[0] == "poly":
        d.polygon([(x + dx, y + dy) for x, y in shape[1]], fill=col)
    elif shape[0] == "ell":
        x0, y0, x1, y1 = shape[1]
        d.ellipse([x0 + dx, y0 + dy, x1 + dx, y1 + dy], fill=col)
    else:
        _, x, y, r = shape
        d.ellipse([x - r + dx, y - r + dy, x + r + dx, y + r + dy], fill=col)


def draw():
    img = Image.new("P", (W, H), BLUE)
    img.putpalette([c for rgb in PALETTE for c in rgb] + [0] * (768 - 12))
    d = ImageDraw.Draw(img)

    # Screen title bar (white), with two plain depth squares at the right.
    d.rectangle([0, 0, W - 1, 10], fill=WHITE)
    d.line([0, 11, W - 1, 11], fill=BLACK)
    for x0 in (W - 30, W - 16):
        d.rectangle([x0, 2, x0 + 11, 8], outline=BLACK)
    d.rectangle([W - 27, 4, W - 22, 7], fill=BLACK)
    text(img, "CORE AWAKENING", 4, 2, BLUE)

    ox, oy = 168, 184  # floor point under the front paws
    # Dimetric 2:1 floor tile under her: white top-left edges, black lower-right.
    cx, cy, tw, th = ox - 16, oy, 150, 52
    top, right, bot, left = (cx, cy - th // 2), (cx + tw // 2, cy), (cx, cy + th // 2), (cx - tw // 2, cy)
    d.line([left, top, right], fill=WHITE)
    d.line([right, bot, left], fill=BLACK)
    # Contact shadow, offset away from the top-left light.
    d.ellipse([ox - 44, oy - 5, ox + 36, oy + 7], fill=BLACK)

    # Her: white rim (top-left light) under a black silhouette.
    shapes = cat_shapes(ox, oy)
    for sh in shapes:
        fill_shape(d, sh, WHITE, -2, -2)
    for sh in shapes:
        fill_shape(d, sh, BLACK)
    # Leg separation: a 1 px gap of background between the legs.
    d.line([(ox + 13, oy - 46), (ox + 13, oy - 1)], fill=BLUE)
    # Family eyes, half-closed and knowing: almonds with the outer corners
    # sweeping up, a heavy lid across the top, narrow slit pupils, a sharp brow.
    # L1 has no yellow, so the irises are orange; L2 and up use the family yellow.
    for eye, lid, pupil in (
        ([(-6, -105), (0, -104), (7, -103), (9, -100), (5, -98), (-1, -99)],
         [(-7, -106), (0, -105), (9, -103)], (4, -102, -99)),
        ([(11, -101), (15, -103), (22, -104), (28, -107), (25, -100), (17, -98)],
         [(10, -102), (17, -104), (29, -108)], (19, -103, -99)),
    ):
        d.polygon([(ox + x, oy + y) for x, y in eye], fill=ORANGE)
        d.line([(ox + x, oy + y) for x, y in lid], fill=BLACK, width=2)
        x, y0, y1 = pupil
        d.rectangle([ox + x, oy + y0, ox + x + 1, oy + y1], fill=BLACK)
    d.point((ox + 21, oy - 101), fill=WHITE)                    # catchlight, near eye
    # A small nose glint and a one-sided smirk.
    d.point((ox + 12, oy - 96), fill=WHITE)
    d.line([(ox + 8, oy - 92), (ox + 12, oy - 91), (ox + 16, oy - 92), (ox + 18, oy - 94)], fill=WHITE)
    # Her own hair (owner 2026-12-21: hers differs in shape and colour from her
    # aunt's white mane): orange, full at the crown, a side-swept bang over the
    # far brow, and a long lock falling behind her neck to the shoulder.
    hair = [(-6, -113), (2, -126), (14, -128), (23, -122), (26, -114), (20, -118), (15, -115),
            (10, -119), (3, -114), (-1, -116), (-7, -106), (-14, -96), (-22, -84), (-18, -74),
            (-12, -84), (-9, -95)]
    d.polygon([(ox + x + 1, oy + y + 1) for x, y in hair], fill=BLACK)
    d.polygon([(ox + x, oy + y) for x, y in hair], fill=ORANGE)
    d.line([(ox + 4, oy - 123), (ox + 12, oy - 125)], fill=WHITE)  # hair shine
    # White paw tips (family socks).
    d.rectangle([ox + 6, oy - 3, ox + 12, oy - 1], fill=WHITE)
    d.rectangle([ox + 14, oy - 3, ox + 26, oy - 1], fill=WHITE)
    # The scarf (identity carrier): a slim white band at the neck, one long end
    # falling down her chest, one orange stripe (the art bible's stripe slot).
    d.polygon([(ox - 2, oy - 88), (ox + 18, oy - 86), (ox + 18, oy - 82), (ox - 2, oy - 84)], fill=WHITE)
    d.polygon([(ox + 12, oy - 84), (ox + 18, oy - 84), (ox + 17, oy - 62), (ox + 12, oy - 64)], fill=WHITE)
    d.line([(ox + 12, oy - 70), (ox + 17, oy - 69)], fill=ORANGE, width=2)

    # Title in the game's own font, 2x, black drop shadow down-right.
    title = "CORE AWAKENING"
    text(img, title, (W - text_width(title, 2)) // 2, 204, WHITE, scale=2, shadow=BLACK)
    prompt = "PRESS FIRE"
    text(img, prompt, (W - text_width(prompt)) // 2, 234, ORANGE)
    return img


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    img = draw()
    used = set(img.get_flattened_data())
    assert used <= {BLUE, WHITE, BLACK, ORANGE}, used
    img.save(sys.argv[1], optimize=True)
    if len(sys.argv) > 2:
        img.convert("RGB").resize((W * 3, H * 3), Image.NEAREST).save(sys.argv[2])
    print(f"splash {W}x{H} colours={len(used)} -> {sys.argv[1]}")


if __name__ == "__main__":
    main()
