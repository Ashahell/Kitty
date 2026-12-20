#!/usr/bin/env python3
"""Splash screen, L1 look (art bible §2.1/§3.3), with Kitty's niece.

Draws the 320x256 boot splash in the four Chapter 1 colours only, one index
per pixel, no anti-aliasing, top-left key light (art bible §2.2). The cat is
Kitty's niece (owner decision 2026-12-21), an original character drawn from
scratch: the family resemblance comes only from the art bible's own traits
(big ears, long tail, the scarf) plus Kitty's own family cues, drawn in our own
hand: large pointed eyes with narrow pupils and a sharp brow, a big white
plume of a tail, and white paws. Nothing is traced or copied from any existing Kitty artwork, and no AROS branding is used, so the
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
    """Kitty's niece, seated, three-quarter view facing right; (ox, oy) is the floor
    point under her front paws. Returns shapes: ("poly", pts) | ("ell", box) |
    ("disc", x, y, r)."""
    P = lambda pts: [(ox + x, oy + y) for x, y in pts]
    E = lambda x0, y0, x1, y1: (ox + x0, oy + y0, ox + x1, oy + y1)
    sh = []
    # Haunch: one big round mass behind, the seated-cat pear.
    sh.append(("ell", E(-40, -50, 8, 0)))
    # Back and chest, rising to the neck.
    sh.append(("poly", P([(-30, -36), (-14, -60), (4, -70), (20, -68), (28, -48), (28, 0), (-20, 0)])))
    # Front legs and paws (two, the near one in front).
    sh.append(("poly", P([(8, -34), (18, -34), (18, -3), (24, -3), (24, 0), (8, 0)])))
    sh.append(("poly", P([(19, -36), (28, -36), (29, -3), (35, -3), (35, 0), (19, 0)])))
    # Head: round skull, short muzzle to the right.
    sh.append(("ell", E(-2, -96, 32, -66)))
    sh.append(("poly", P([(22, -86), (34, -82), (38, -76), (34, -70), (22, -68)])))
    # Big ears, wide at the base (cat, not hare): tall enough to carry expression.
    sh.append(("poly", P([(-1, -84), (0, -110), (14, -94)])))
    sh.append(("poly", P([(15, -95), (30, -112), (31, -84)])))
    return sh


def tail_plume(ox, oy):
    """The family tail: thin where it leaves her, swelling into a big white
    cloud that sweeps up behind her and curls over toward her head, with a
    scalloped (fluffy) outer edge."""
    curve = bezier([(-26, -8), (-70, -10), (-82, -70), (-46, -100)], 40)
    curve += bezier([(-46, -100), (-26, -116), (-6, -110), (-10, -96)], 16)[1:]
    n = len(curve)
    cx, cy = ox - 10, oy - 50           # body centre: "outward" points away from it
    discs = []
    for k, (x, y) in enumerate(curve):
        t = k / (n - 1)
        r = 3 + 15 * (t / 0.8) ** 0.8 if t < 0.8 else 18 - 9 * ((t - 0.8) / 0.2) ** 2
        X, Y = ox + x, oy + y
        discs.append((X, Y, r))
        if k % 4 == 2 and t > 0.15:     # fluff scallops on the outer edge
            a, b = curve[max(k - 1, 0)], curve[min(k + 1, n - 1)]
            nx, ny = -(b[1] - a[1]), b[0] - a[0]
            L = math.hypot(nx, ny) or 1
            nx, ny = nx / L, ny / L
            if (X + nx - cx) ** 2 + (Y + ny - cy) ** 2 < (X - cx) ** 2 + (Y - cy) ** 2:
                nx, ny = -nx, -ny
            discs.append((X + nx * r * 0.8, Y + ny * r * 0.8, r * 0.45))
    return discs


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

    ox, oy = 158, 176  # floor point under the front paws
    # Dimetric 2:1 floor tile under her: white top-left edges, black lower-right.
    cx, cy, tw, th = ox - 6, oy, 150, 52
    top, right, bot, left = (cx, cy - th // 2), (cx + tw // 2, cy), (cx, cy + th // 2), (cx - tw // 2, cy)
    d.line([left, top, right], fill=WHITE)
    d.line([right, bot, left], fill=BLACK)
    # Contact shadow, offset away from the top-left light.
    d.ellipse([ox - 40, oy - 5, ox + 44, oy + 7], fill=BLACK)

    # The white plume tail, behind her: a black edge on the lower right (away
    # from the light), then the white mass.
    plume = tail_plume(ox, oy)
    for x, y, r in plume:
        d.ellipse([x - r + 1, y - r + 1, x + r + 2, y + r + 2], fill=BLACK)
    for x, y, r in plume:
        d.ellipse([x - r, y - r, x + r, y + r], fill=WHITE)
    # Fur strands: short black flicks along the plume's outer edge.
    for k in range(8, len(plume) - 8, 9):
        x, y, r = plume[k]
        d.line([(x - r * 0.7, y + r * 0.1), (x - r * 0.25, y - r * 0.15)], fill=BLACK)
    # Her: white rim (top-left light) under a black silhouette.
    shapes = cat_shapes(ox, oy)
    for sh in shapes:
        fill_shape(d, sh, WHITE, -2, -2)
    for sh in shapes:
        fill_shape(d, sh, BLACK)
    # Leg separation: a 1 px gap of background between the near leg and the far
    # leg, and between the legs and the haunch, so the pose reads at 1x.
    d.line([(ox + 18, oy - 30), (ox + 18, oy - 1)], fill=BLUE)
    d.line([(ox + 7, oy - 26), (ox + 7, oy - 1)], fill=BLUE)
    # Inner ears and the eye, orange; a white catchlight.
    d.polygon([(ox + 3, oy - 93), (ox + 3, oy - 103), (ox + 10, oy - 96)], fill=ORANGE)
    d.polygon([(ox + 19, oy - 96), (ox + 28, oy - 106), (ox + 28, oy - 94)], fill=ORANGE)
    # Family eyes: large, a pointed outer corner sweeping up and back, a
    # rounder inner corner by the nose, a narrow upright pupil set toward the
    # nose, and a sharp brow stroke above. L1 has no yellow, so the iris is
    # orange here; L2 and up use the family yellow.
    eye = [(ox + 10, oy - 90), (ox + 18, oy - 87), (ox + 27, oy - 85), (ox + 30, oy - 81),
           (ox + 26, oy - 76), (ox + 19, oy - 77), (ox + 13, oy - 82)]
    d.polygon(eye, fill=ORANGE)
    d.polygon([(ox + 23, oy - 85), (ox + 26, oy - 84), (ox + 25, oy - 77), (ox + 23, oy - 77)], fill=BLACK)
    d.line([(ox + 9, oy - 93), (ox + 19, oy - 90), (ox + 31, oy - 86)], fill=BLACK, width=2)   # brow
    d.point((ox + 24, oy - 84), fill=WHITE)                                                   # catchlight
    d.point((ox + 37, oy - 77), fill=WHITE)  # nose glint
    # White paw tips (family socks).
    d.rectangle([ox + 8, oy - 4, ox + 17, oy - 1], fill=WHITE)
    d.rectangle([ox + 19, oy - 4, ox + 34, oy - 1], fill=WHITE)
    d.line([(ox + 18, oy - 4), (ox + 18, oy - 1)], fill=BLUE)
    # The scarf (identity carrier): orange band at the neck, both ends streaming
    # back-left, one white stripe (the art bible's stripe slot).
    d.polygon([(ox + 2, oy - 70), (ox + 27, oy - 66), (ox + 27, oy - 58), (ox + 1, oy - 62)], fill=ORANGE)
    d.polygon([(ox + 4, oy - 66), (ox - 14, oy - 62), (ox - 30, oy - 52), (ox - 26, oy - 46),
               (ox - 10, oy - 54), (ox + 6, oy - 60)], fill=ORANGE)
    d.polygon([(ox + 2, oy - 62), (ox - 10, oy - 50), (ox - 16, oy - 38), (ox - 10, oy - 36),
               (ox - 4, oy - 47), (ox + 6, oy - 58)], fill=ORANGE)
    d.line([(ox - 18, oy - 59), (ox - 21, oy - 52)], fill=WHITE, width=2)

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
