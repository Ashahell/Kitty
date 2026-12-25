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


def thick(a, b, w):
    """A limb: the quad from a to b with width w (a polygon point list)."""
    (x0, y0), (x1, y1) = a, b
    L = math.hypot(x1 - x0, y1 - y0) or 1
    nx, ny = -(y1 - y0) / L * w / 2, (x1 - x0) / L * w / 2
    return [(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)]


# Her head, relative to the head origin (hx, hy): three-quarters to the viewer.
HEAD = [(-10, -26), (-2, -33), (12, -33), (22, -26), (26, -18), (31, -12), (23, -10), (18, -2),
        (10, 1), (2, -3), (-5, -9), (-14, -11), (-10, -18)]
EAR_L = [(-10, -24), (-17, -52), (2, -31)]
EAR_R = [(10, -32), (29, -52), (24, -22)]


def cat_shapes(ox, oy):
    """Kitty's niece: an adult, humanoid cat like her aunt, sitting on the floor
    with her legs folded to one side, leaning on her straight left arm, her
    right elbow up and that hand at her chin. (ox, oy) is the floor point under
    her hip. Returns shapes: ("poly", pts) | ("ell", box) | ("disc", x, y, r)."""
    P = lambda pts: [(ox + x, oy + y) for x, y in pts]
    sh = []
    # A slender tail from behind her hip, out along the floor and up to a curl.
    curve = bezier([(-16, -10), (-60, -4), (-74, -44), (-60, -64)], 34)
    curve += bezier([(-60, -64), (-54, -76), (-42, -72), (-48, -64)], 10)[1:]
    n = len(curve)
    for k, (x, y) in enumerate(curve):
        sh.append(("disc", ox + x, oy + y, 4.0 - 2.0 * k / (n - 1)))
    # Legs folded to her left (viewer's right): thigh forward, shin tucked back.
    # Thigh, forward to the knee; shin tucked back under it to a pointed foot.
    sh.append(("poly", P([(-20, -26), (4, -32), (26, -24), (35, -16), (33, -10), (8, -11),
                          (-18, -11)])))
    sh.append(("poly", P([(33, -12), (35, -6), (29, -2), (-12, -2), (-22, -5), (-14, -9)])))
    # Torso with a feminine line: round hips, a narrow waist, a bust curve,
    # slim shoulders.
    sh.append(("poly", P([(-22, -22), (4, -30), (1, -46), (5, -56), (10, -63), (8, -70),
                          (11, -75), (-16, -77), (-16, -66), (-10, -52), (-17, -38)])))
    # Neck.
    sh.append(("poly", P([(-6, -74), (4, -74), (4, -84), (-6, -84)])))
    # Straight left arm (viewer's left) propping her up, hand on the floor.
    sh.append(("poly", P(thick((-17, -72), (-40, -6), 6))))
    # Head and tall ears.
    hx, hy = ox - 6, oy - 86
    HP = lambda pts: [(hx + x, hy + y) for x, y in pts]
    sh.append(("poly", HP(HEAD)))
    sh.append(("poly", HP(EAR_L)))
    sh.append(("poly", HP(EAR_R)))
    # Right arm: upper arm out to the elbow above her knee, forearm up to her chin.
    sh.append(("poly", P(thick((9, -72), (24, -44), 6))))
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

    ox, oy = 170, 186  # floor point under her hip
    # Dimetric 2:1 floor tile under her: white top-left edges, black lower-right.
    cx, cy, tw, th = ox - 10, oy, 150, 52
    top, right, bot, left = (cx, cy - th // 2), (cx + tw // 2, cy), (cx, cy + th // 2), (cx - tw // 2, cy)
    d.line([left, top, right], fill=WHITE)
    d.line([right, bot, left], fill=BLACK)
    # Contact shadow, offset away from the top-left light.
    # A dithered contact shadow (L1 has no shadow shade: art bible §2.1 uses a
    # dither for anything partly transparent), so it reads apart from her body.
    sm = Image.new("1", (W, H), 0)
    ImageDraw.Draw(sm).ellipse([ox - 40, oy - 6, ox + 44, oy + 6], fill=1)
    px, mk = img.load(), sm.load()
    for yy in range(oy - 7, oy + 8):
        for xx in range(ox - 41, ox + 45):
            if 0 <= xx < W and 0 <= yy < H and mk[xx, yy] and (xx + yy) % 2 == 0:
                px[xx, yy] = BLACK

    # Her hair, behind her: long and flowing down her back to the waist, with a
    # wavy, pointed-lock outer edge against the background so it reads as hair.
    hx, hy = ox - 6, oy - 86
    HP = lambda pts: [(hx + x, hy + y) for x, y in pts]
    back_hair = [(-8, -30), (-16, -24), (-22, -12), (-26, 2), (-30, 14), (-26, 22), (-34, 30),
                 (-28, 36), (-34, 46), (-24, 44), (-20, 54), (-16, 42), (-10, 48), (-10, 30),
                 (-4, 18), (1, 8), (-2, -6)]
    d.polygon([(x - 1, y - 1) for x, y in HP(back_hair)], fill=WHITE)
    d.polygon(HP(back_hair), fill=ORANGE)

    # Her: white rim (top-left light) under a black silhouette.
    shapes = cat_shapes(ox, oy)
    mask = Image.new("1", (W, H), 0)
    md = ImageDraw.Draw(mask)
    for sh in shapes:
        fill_shape(md, sh, 1)
    # Rim light: one pixel just outside her outline on the up-left side only
    # (top-left key light), and none near the floor, where it made stray lines.
    mp, px = mask.load(), img.load()
    for yy in range(1, oy - 14):
        for xx in range(1, W - 1):
            if (px[xx, yy] == BLUE and not mp[xx, yy] and mp[xx + 1, yy + 1]
                    and (mp[xx + 1, yy] or mp[xx, yy + 1])):
                px[xx, yy] = WHITE
    for sh in shapes:
        fill_shape(d, sh, BLACK)
    # Separate the raised forearm and the folded legs from the body behind them.
    # The raised forearm lies in front of her chest: blue contour lines on both
    # edges separate it from the black body behind it.
    fore = [(ox + x, oy + y) for x, y in thick((24, -44), (8, -82), 5)]
    d.polygon(fore, fill=BLACK)
    d.line([fore[0], fore[1]], fill=BLUE)
    d.line([fore[3], fore[2]], fill=BLUE)
    # Contour lines in the L1 blue, in the manner of her aunt's coloured
    # contours: they separate thigh from shin and model knee, hip, waist and bust.
    for line in (
        [(3, -31), (18, -26), (30, -19)],              # top of the thigh
        [(33, -11), (20, -10), (4, -9), (-12, -9)],    # thigh over shin
        [(31, -18), (34, -14), (32, -11)],             # knee
        [(-20, -24), (-12, -28), (-2, -31)],           # hip curve
        [(-9, -52), (-10, -44), (-14, -36)],           # waist to hip, near side
        [(-3, -63), (3, -60), (8, -62)],               # bust curve
        [(-10, -73), (-4, -71), (3, -72)],             # collarbone
    ):
        d.line([(ox + x, oy + y) for x, y in line], fill=BLUE)
    # Strand lines in the back hair.
    for a, b in (((-14, -14), (-22, 30)), ((-10, -6), (-16, 40)), ((-20, 4), (-28, 34))):
        d.line([HP([a])[0], HP([b])[0]], fill=BLACK)

    # Family eyes, half-closed and knowing: almonds with upswept outer corners,
    # a heavy lid, narrow slit pupils, a sharp brow. L1 has no yellow, so the
    # irises are orange; L2 and up use the family yellow.
    for eye, lid, pupil in (
        ([(-8, -17), (-2, -16), (5, -15), (7, -12), (3, -10), (-3, -11)],
         [(-9, -18), (-2, -17), (7, -15)], (2, -14, -11)),
        ([(9, -13), (13, -15), (20, -16), (26, -19), (23, -12), (15, -10)],
         [(8, -14), (15, -16), (27, -20)], (17, -15, -11)),
    ):
        d.polygon(HP(eye), fill=ORANGE)
        d.line(HP(lid), fill=BLACK, width=2)
        x, y0, y1 = pupil
        d.rectangle([hx + x, hy + y0, hx + x + 1, hy + y1], fill=BLACK)
    d.point((hx + 19, hy - 13), fill=WHITE)                       # catchlight
    # Lashes: short flicks at the outer corners (blue contour colour).
    for line in ([(-9, -18), (-12, -21)], [(-8, -16), (-12, -17)],
                 [(27, -20), (30, -23)], [(26, -18), (30, -19)]):
        d.line(HP(line), fill=BLUE)
    d.point((hx + 10, hy - 8), fill=WHITE)                        # nose glint
    d.line(HP([(6, -4), (10, -3), (14, -4), (16, -6)]), fill=WHITE)  # one-sided smirk

    # Front hair: a full crown and pointed bangs that break the head's outline,
    # with black strand lines so the locks read separately.
    crown = [(-12, -26), (-6, -38), (6, -42), (18, -38), (26, -28), (24, -24), (20, -28),
             (17, -22), (13, -29), (8, -21), (3, -28), (-2, -22), (-5, -29), (-11, -20),
             (-16, -18)]
    d.polygon([(x + 1, y + 1) for x, y in HP(crown)], fill=BLACK)
    d.polygon(HP(crown), fill=ORANGE)
    for a, b in (((0, -38), (3, -28)), ((10, -39), (13, -29)), ((-6, -33), (-5, -29))):
        d.line(HP([a, b]), fill=BLACK)
    d.line(HP([(-2, -39), (6, -41)]), fill=WHITE)                   # shine

    # White hands and feet (family socks).
    d.ellipse([ox - 45, oy - 9, ox - 35, oy - 2], fill=WHITE)      # hand on the floor
    d.ellipse([ox + 2, oy - 86, ox + 11, oy - 79], fill=WHITE)     # hand under her chin
    d.ellipse([ox - 26, oy - 10, ox - 16, oy - 2], fill=WHITE)     # tucked foot
    # The scarf (identity carrier): a slim white band at the neck with one
    # orange stripe.
    d.polygon([(ox - 8, oy - 77), (ox + 4, oy - 75), (ox + 4, oy - 73), (ox - 8, oy - 75)], fill=WHITE)
    d.line([(ox - 3, oy - 76), (ox - 3, oy - 74)], fill=ORANGE, width=2)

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
