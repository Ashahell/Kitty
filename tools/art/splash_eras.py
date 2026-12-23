#!/usr/bin/env python3
"""The boot splash in every look level (art bible §2.1, §3.3): L1, L2, L3, L4.

The character is Kathy, Kitty's ancestor (owner naming, 2026-12-21). Each era
draws her in more detail and with more colours: L1 the approved picture, L2
adds iris rings, catchlights, whiskers, fur gloss, hair strands and shaded
white fur; L3 adds lower lids, ear tufts, a shaped nose, cheek fur and more
strands; L4 adds fine fur and hair fibres, radial irises and lit ears.

The approved design is the L1 splash in tools/art/splash_l1.py (owner approval
2026-12-21). This script redraws that same picture once, at any scale, as a
map of colour *roles* (background, body, hair, eye, contour, ...), then each
look level turns the roles into pixels its own way:

  L1  320x256, the four Chapter 1 colours, flat. Reproduces the approved
      splash byte for byte (checked by --check-l1).
  L2  640x256, non-square pixels (2x vertical), a 16-colour Workbench-2.x-style
      palette, flat shading, bevels: white top-left edge, black bottom-right.
  L3  640x512, a 24-colour MagicWB-style palette, Gouraud-style shading
      ordered-dithered (4x4 Bayer) back to the palette.
  L4  640x512, true colour inside the Chapter 4 colour script (sky gradient,
      soft greens and greys, warm lamp light), per-pixel light, soft shadow.

Usage: python3 tools/art/splash_eras.py OUTDIR [--check-l1 APPROVED.png] [--pack DIR] [--menu]
With --menu it draws the settings menu's backgrounds instead (data/menu, M4g D260).
Writes OUTDIR/splash_l{1,2,3,4}.png and a same-size-on-screen preview of each
(OUTDIR/preview_l*.png, 960x768). With --pack DIR, also writes the engine
asset DIR/l{1,2,3,4}.ksplash and DIR/manifest.txt (M3r D205): L1-L3 indexed
with their own palettes, L4 direct RGB, each image PackBits-packed; the
manifest lists every file's size and the FNV-1a 64 of its decoded RGBA8 image.
"""
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).resolve().parent))
from splash_l1 import FONT, HEAD, EAR_L, EAR_R, bezier, cat_shapes, text_width, thick  # noqa: E402


def chaikin(pts, n):
    """Corner-cutting: n rounds make a closed outline smoother and rounder."""
    for _ in range(n):
        out = []
        for i in range(len(pts)):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
            out += [(0.75 * x0 + 0.25 * x1, 0.75 * y0 + 0.25 * y1),
                    (0.25 * x0 + 0.75 * x1, 0.25 * y0 + 0.75 * y1)]
        pts = out
    return pts


def cubic(p0, p1, p2, p3, n):
    return [((1 - t) ** 3 * p0[0] + 3 * (1 - t) ** 2 * t * p1[0] + 3 * (1 - t) * t * t * p2[0] + t ** 3 * p3[0],
             (1 - t) ** 3 * p0[1] + 3 * (1 - t) ** 2 * t * p1[1] + 3 * (1 - t) * t * t * p2[1] + t ** 3 * p3[1])
            for t in (i / n for i in range(n + 1))]


def path(start, segs, n):
    """A closed outline from cubic segments (c1, c2, end), n samples each."""
    pts, cur = [start], start
    for c1, c2, end in segs:
        pts += cubic(cur, c1, c2, end, n)[1:]
        cur = end
    return pts


def limb(c0, c1, c2, c3, w0, w1, n):
    """A limb along a cubic centre line. w0, w1: widths at the two ends, or w0
    a list of widths spread evenly along it (shoulder, upper arm, elbow, ...),
    with w1 None. Returns (outline, one edge, the other edge)."""
    prof = list(w0) if w1 is None else [w0, w1]
    ctr = cubic(c0, c1, c2, c3, max(n, 2) * 2)
    a, b = [], []
    for i, (x, y) in enumerate(ctr):
        j0, j1 = max(i - 1, 0), min(i + 1, len(ctr) - 1)
        dx, dy = ctr[j1][0] - ctr[j0][0], ctr[j1][1] - ctr[j0][1]
        m = max(1e-6, (dx * dx + dy * dy) ** 0.5)
        t = i / (len(ctr) - 1)
        f = t * (len(prof) - 1)
        i0 = min(int(f), len(prof) - 2)
        w = (prof[i0] + (prof[i0 + 1] - prof[i0]) * (f - i0)) / 2
        a.append((x - dy / m * w, y + dx / m * w))
        b.append((x + dy / m * w, y - dx / m * w))
    return a + b[::-1], a, b


def brush(pts, w):
    """A tapered ink stroke along a polyline: thin at both ends, w at the middle."""
    import math
    n = len(pts)
    a, b = [], []
    for i, (x, y) in enumerate(pts):
        j0, j1 = max(i - 1, 0), min(i + 1, n - 1)
        dx, dy = pts[j1][0] - pts[j0][0], pts[j1][1] - pts[j0][1]
        m = max(1e-6, (dx * dx + dy * dy) ** 0.5)
        hw = max(0.18, w * math.sin(math.pi * (0.08 + 0.84 * i / max(1, n - 1))) ** 0.8) / 2
        a.append((x - dy / m * hw, y + dx / m * hw))
        b.append((x + dy / m * hw, y - dx / m * hw))
    return a + b[::-1]


def kathy_model(ox, oy, detail):
    """Kathy's model for L2 and later, drawn as smooth curves like an
    illustrator's: an hourglass figure (arched back, narrow waist, round hip, a
    bust line), long tapered legs and arms with slim wrists and ankles, in the
    approved pose. Each era samples the curves more finely (L2 angular like
    period pixel art, L4 smooth). Returns (shapes, forearm outline, its two
    edges, contour curves), all in screen design coordinates."""
    n = {1: 3, 2: 8, 3: 20}[detail]
    P = lambda pts: [(ox + x, oy + y) for x, y in pts]
    sh = []
    curve = bezier([(-16, -10), (-60, -4), (-74, -44), (-60, -64)], 34)
    curve += bezier([(-60, -64), (-54, -76), (-42, -72), (-48, -64)], 10)[1:]
    for i, (x, y) in enumerate(curve):
        sh.append(("disc", ox + x, oy + y, 4.2 - 2.4 * i / (len(curve) - 1)))
    torso = path((-6, -86), [
        ((-8, -80), (-13, -79), (-14, -74)),     # nape to shoulder
        ((-15, -66), (-10, -60), (-10, -52)),    # back, arched in to the waist
        ((-10, -44), (-25, -40), (-27, -28)),    # out to a round hip
        ((-28, -18), (-22, -11), (-14, -10)),    # seat
        ((-4, -10), (8, -20), (10, -30)),
        ((11, -38), (6, -44), (6, -50)),         # belly up to the narrow waist
        ((6, -54), (10, -56), (13, -60)),        # under the bust
        ((18, -64), (15, -72), (8, -74)),        # bust line
        ((5, -76), (4, -80), (4, -86)),          # chest to throat
    ], n)
    thigh = path((-20, -31), [
        ((-6, -37), (20, -35), (34, -25)),       # top of the thigh to the knee
        ((41, -20), (41, -12), (35, -10)),       # round knee
        ((20, -8), (0, -8), (-18, -10)),
        ((-26, -14), (-27, -26), (-20, -31)),
    ], n)
    shin = path((36, -14), [
        ((38, -8), (34, -2), (26, -1)),          # knee down the shin
        ((10, -1), (-6, -1), (-14, -2)),         # to a slim ankle
        ((-20, -2), (-27, -3), (-29, -5)),       # pointed foot
        ((-24, -7), (-18, -7), (-12, -6)),
        ((4, -6), (24, -8), (36, -14)),          # calf back to the knee
    ], n)
    for o in (torso, thigh, shin):
        sh.append(("poly", P(o)))
    sh.append(("poly", P([(-6, -74), (4, -74), (4, -88), (-6, -88)])))           # neck
    # Arms with a shoulder, a slimmer upper arm, a narrow elbow, a forearm that
    # swells a little below it, and a slim wrist.
    arm_l, _, _ = limb((-11, -72), (-21, -58), (-33, -32), (-39, -7),
                       [8.0, 6.4, 5.2, 4.4, 5.0, 4.4, 3.4], None, n)
    sh.append(("poly", P(arm_l)))
    hx, hy = ox - 6, oy - 86
    HP = lambda pts: [(hx + x, hy + y) for x, y in pts]
    sh.append(("poly", HP(chaikin(HEAD, 1 if detail >= 2 else 0))))
    sh.append(("poly", HP(EAR_L)))
    sh.append(("poly", HP(EAR_R)))
    upper, _, _ = limb((6, -72), (12, -64), (20, -54), (24, -45), [8.0, 6.6, 5.8, 5.0], None, n)
    sh.append(("poly", P(upper)))
    fore, ea, eb = limb((24, -44), (20, -58), (14, -72), (9, -81), [5.0, 5.4, 4.6, 3.8, 3.2], None, n)
    contours = [
        cubic((-15, -31), (-4, -35), (18, -33), (33, -23), n * 2),   # hip into the thigh
        cubic((34, -11), (20, -9), (2, -8), (-14, -9), n * 2),       # thigh over the shin
        cubic((3, -60), (6, -57), (10, -57), (13, -60), n),          # under the bust
        cubic((-11, -50), (-12, -44), (-18, -38), (-23, -31), n * 2),  # waist to hip
        cubic((-9, -75), (-6, -73), (0, -72), (4, -74), n),          # collarbone
        cubic((-25, -24), (-22, -17), (-16, -14), (-10, -14), n),    # seat
    ]
    return sh, P(fore), P(ea), P(eb), [P(c) for c in contours]


# Kathy's white paws, in body coordinates: (palm ellipses, toe discs, lines
# between the toes, the wrist where the white fur meets the black).
PAWS = (
    # Left hand, flat on the floor, fingers forward to the viewer's left.
    ([(-44.5, -8.0, -36.0, -1.2)], [(-45.6, -2.4, 2.2), (-46.4, -5.0, 2.1), (-45.0, -7.4, 1.9)],
     [[(-44.0, -3.7), (-42.4, -3.8)], [(-43.8, -6.1), (-42.2, -5.8)]], [(-39.5, -8.5), (-36.5, -5.5)]),
    # Foot, lying on the floor, toes to the left.
    ([(-27.5, -7.0, -16.5, -1.0)], [(-28.4, -2.4, 2.2), (-29.0, -5.0, 2.1)],
     [[(-27.0, -3.7), (-25.2, -3.8)]], [(-17.5, -7.2), (-15.5, -1.5)]),
    # Right hand, curled under her chin, knuckles up.
    ([(3.0, -85.2, 10.6, -79.6)], [(3.4, -84.6, 1.7), (5.2, -86.0, 1.7), (7.4, -86.6, 1.6), (9.6, -86.0, 1.5)],
     [[(4.4, -84.0), (4.8, -82.4)], [(6.3, -84.6), (6.5, -83.0)], [(8.5, -84.6), (8.4, -83.0)]],
     [(7.5, -79.5), (11.0, -81.5)]),
)


def draw_paws(R, ox, oy, detail):
    """White paws with toes, a bevel shade at the bottom right, lines between
    the toes and a tufted edge at the wrist."""
    B = lambda pts: [(ox + x, oy + y) for x, y in pts]
    for palms, toes, seps, cuff in PAWS:
        def shape(dx, dy, r):
            for x0, y0, x1, y1 in palms:
                R.ellipse((ox + x0 + dx, oy + y0 + dy, ox + x1 + dx, oy + y1 + dy), r)
            for x, y, rad in toes:
                R.shape(("disc", ox + x + dx, oy + y + dy, rad), r)
        # A thin dark outline, so the white paw reads against a light floor.
        e = 1.0 if detail == 1 else 0.6
        for x0, y0, x1, y1 in palms:
            R.ellipse((ox + x0 - e, oy + y0 - e, ox + x1 + e, oy + y1 + e), R_LID)
        for x, y, rad in toes:
            R.shape(("disc", ox + x, oy + y, rad + e), R_LID)
        shape(0, 0, R_FUR_SHADE)
        sh = 0.8 if detail >= 2 else 1.0
        tmp = Roles(R.k)
        tmp.img, tmp.d = Image.new("L", R.img.size, 255), None
        tmp.d = ImageDraw.Draw(tmp.img)
        for x0, y0, x1, y1 in palms:
            tmp.ellipse((ox + x0 - sh, oy + y0 - sh, ox + x1 - sh, oy + y1 - sh), R_FUR)
        for x, y, rad in toes:
            tmp.shape(("disc", ox + x - sh, oy + y - sh, rad), R_FUR)
        t, cur = np.array(tmp.img), np.array(R.img)
        sel = (t != 255) & (cur == R_FUR_SHADE)
        cur[sel] = t[sel]
        R.img = Image.fromarray(cur); R.d = ImageDraw.Draw(R.img)
        for sp in seps:
            R.polygon(brush(B(cubic(sp[0], sp[0], sp[1], sp[1], 4)), 0.7 if detail >= 2 else 0.9),
                      R_FUR_SHADE)
        # Tufts where the white meets the black: small points into the arm.
        (ax, ay), (bx_, by_) = cuff
        for i in range(3 if detail >= 2 else 2):
            f = (i + 0.5) / (3 if detail >= 2 else 2)
            px, py = ax + (bx_ - ax) * f, ay + (by_ - ay) * f
            nx, ny = (by_ - ay), -(bx_ - ax)
            m = max(1e-6, (nx * nx + ny * ny) ** 0.5)
            nx, ny = nx / m, ny / m
            tx, ty = (bx_ - ax) / m * 0.9, (by_ - ay) / m * 0.9
            R.polygon(B([(px - tx, py - ty), (px + nx * 1.6, py + ny * 1.6), (px + tx, py + ty)]), R_FUR)


# Kathy's own hairdo from L2 on: a full, jaw-length bob with a side-swept
# fringe, in head coordinates. BOB_BACK sits behind her head; BOB_FRONT is the
# crown and the fringe sweeping to her left, ending in a lock past her cheek.
BOB_BACK = [(-4, -38), (-14, -34), (-21, -26), (-25, -14), (-26, -2), (-30, 7), (-22, 6),
            (-17, 9), (-12, 3), (-6, 0), (0, -10), (10, -38)]
BOB_FRONT = [(-15, -26), (-11, -35), (-1, -41), (12, -42), (23, -37), (28, -28), (25, -23),
             (19, -27), (11, -24), (2, -22), (-5, -21), (-10, -19), (-13, -14), (-15, -6),
             (-14, 1), (-19, 7), (-20, -4), (-20, -16)]


MENU = False  # --menu: the settings menu's background, Kathy at the right and no title
DW, DH = 320, 256  # design space: the L1 splash's own pixels

# Colour roles.
(R_BG, R_BAR, R_BAR_LINE, R_BAR_TEXT, R_GADGET, R_TILE_FACE, R_TILE_LIGHT, R_TILE_DARK,
 R_HAIR_RIM, R_HAIR, R_RIM, R_BODY, R_CONTOUR, R_HAIR_STRAND, R_EYE, R_LID, R_PUPIL, R_CATCH,
 R_LASH, R_NOSE, R_MOUTH, R_HAIR_EDGE, R_HAIR_SHINE, R_FUR, R_SCARF, R_STRIPE, R_TITLE,
 R_TITLE_SHADOW, R_PROMPT, R_INNER_EAR,
 # Detail roles: drawn only from L2 up (L1 never draws them).
 R_IRIS, R_WHISKER, R_SHEEN, R_FUR_SHADE, R_NOSE_HI, R_EAR_TUFT) = range(36)
UNDER_SHADOW = (R_BG, R_TILE_FACE, R_TILE_LIGHT, R_TILE_DARK)


class Roles:
    """Draws design-space shapes as roles onto a (DW*k) x (DH*k) canvas."""

    def __init__(self, k):
        self.k = k
        self.img = Image.new("L", (DW * k, DH * k), R_BG)
        self.d = ImageDraw.Draw(self.img)
        self.o = (k - 1) / 2

    def P(self, pts):
        k, o = self.k, self.o
        return [(x * k + o, y * k + o) for x, y in pts]

    def box(self, b):
        k = self.k
        x0, y0, x1, y1 = b
        return [x0 * k, y0 * k, x1 * k + k - 1, y1 * k + k - 1]

    def polygon(self, pts, r):
        self.d.polygon(self.P(pts), fill=r)

    def line(self, pts, r, width=1):
        self.d.line(self.P(pts), fill=r, width=width * self.k)

    def rect(self, b, r, outline=False):
        if outline:
            self.d.rectangle(self.box(b), outline=r, width=self.k)
        else:
            self.d.rectangle(self.box(b), fill=r)

    def ellipse(self, b, r):
        self.d.ellipse(self.box(b), fill=r)

    def point(self, xy, r):
        self.rect((xy[0], xy[1], xy[0], xy[1]), r)

    def shape(self, sh, r):
        if sh[0] == "poly":
            self.polygon(sh[1], r)
        elif sh[0] == "ell":
            self.ellipse(sh[1], r)
        else:
            _, x, y, rad = sh
            self.ellipse((x - rad, y - rad, x + rad, y + rad), r)

    def overlay(self, allowed, draw):
        """Run draw(ImageDraw) on a scratch layer and copy its pixels only onto
        pixels whose role is in allowed."""
        tmp = Image.new("L", self.img.size, 255)
        draw(ImageDraw.Draw(tmp))
        t, cur = np.array(tmp), np.array(self.img)
        sel = (t != 255) & np.isin(cur, allowed)
        cur[sel] = t[sel]
        self.img = Image.fromarray(cur)
        self.d = ImageDraw.Draw(self.img)

    def text(self, s, x, y, r, scale=1, shadow=None):
        px, k = self.img.load(), self.k
        Wk, Hk = self.img.size
        for pr, dx, dy in ([(shadow, scale, scale)] if shadow is not None else []) + [(r, 0, 0)]:
            cx = x
            for ch in s:
                g = FONT.get(ch, FONT["?"])
                for row in range(8):
                    for col in range(8):
                        if g[row] & (0x80 >> col):
                            X0 = (cx + col * scale + dx) * k
                            Y0 = (y + row * scale + dy) * k
                            for yy in range(Y0, Y0 + scale * k):
                                for xx in range(X0, X0 + scale * k):
                                    if 0 <= xx < Wk and 0 <= yy < Hk:
                                        px[xx, yy] = pr
                cx += 8 * scale


def draw_roles(k, detail=0):
    """The approved splash, step for step as in splash_l1.draw(), as roles.
    detail 0 is the approved L1 picture; 1, 2 and 3 add the finer detail of
    L2, L3 and L4 (add_detail). Returns (role array, shadow mask, body mask,
    layout dict)."""
    R = Roles(k)
    R.rect((0, 0, DW - 1, 10), R_BAR)
    R.line([(0, 11), (DW - 1, 11)], R_BAR_LINE)
    for x0 in (DW - 30, DW - 16):
        R.rect((x0, 2, x0 + 11, 8), R_GADGET, outline=True)
    R.rect((DW - 27, 4, DW - 22, 7), R_GADGET)
    R.text("CORE AWAKENING", 4, 2, R_BAR_TEXT)

    ox, oy = (252, 204) if MENU else (170, 186)
    cx, cy, tw, th = ox - 10, oy, 150, 52
    top, right, bot, left = (cx, cy - th // 2), (cx + tw // 2, cy), (cx, cy + th // 2), (cx - tw // 2, cy)
    R.polygon([top, right, bot, left], R_TILE_FACE)
    R.line([left, top, right], R_TILE_LIGHT)
    R.line([right, bot, left], R_TILE_DARK)
    sm = Image.new("1", R.img.size, 0)
    ImageDraw.Draw(sm).ellipse(R.box((ox - 40, oy - 6, ox + 44, oy + 6)), fill=1)
    shadow = np.array(sm, dtype=bool)

    hx, hy = ox - 6, oy - 86
    HP = lambda pts: [(hx + x, hy + y) for x, y in pts]
    back_hair = [(-8, -30), (-16, -24), (-22, -12), (-26, 2), (-30, 14), (-26, 22), (-34, 30),
                 (-28, 36), (-34, 46), (-24, 44), (-20, 54), (-16, 42), (-10, 48), (-10, 30),
                 (-4, 18), (1, 8), (-2, -6)]
    if detail:
        back_hair = chaikin(BOB_BACK, {1: 0, 2: 1, 3: 2}[detail])
    R.polygon([(x - 1, y - 1) for x, y in HP(back_hair)], R_HAIR_RIM)
    R.polygon(HP(back_hair), R_HAIR)

    if detail:
        shapes, fore_m, fore_a, fore_b, contours = kathy_model(ox, oy, detail)
    else:
        shapes = cat_shapes(ox, oy)
    mimg = Image.new("1", R.img.size, 0)
    mR = Roles(k)
    mR.img, mR.d = mimg, ImageDraw.Draw(mimg)
    for sh in shapes:
        mR.shape(sh, 1)
    mask = np.array(mimg, dtype=bool)
    # Rim light: as in splash_l1, one design pixel outside the outline on the
    # up-left side, over the background only, none near the floor.
    roles = np.array(R.img)
    m_dr = np.zeros_like(mask); m_dr[:-k, :-k] = mask[k:, k:]
    m_r = np.zeros_like(mask); m_r[:, :-k] = mask[:, k:]
    m_d = np.zeros_like(mask); m_d[:-k, :] = mask[k:, :]
    rim = np.isin(roles, (R_BG, R_TILE_FACE)) & ~mask & m_dr & (m_r | m_d)
    lim = np.zeros_like(mask); lim[k:(oy - 14) * k, k:(DW - 1) * k] = True
    roles[rim & lim] = R_RIM
    R.img = Image.fromarray(roles); R.d = ImageDraw.Draw(R.img)
    for sh in shapes:
        R.shape(sh, R_BODY)
    if detail:
        R.polygon(fore_m, R_BODY)
        w = {1: 1.0, 2: 0.9, 3: 0.8}[detail]
        for c in [fore_a, fore_b] + contours:
            R.polygon(brush(c, w), R_CONTOUR)
    else:
        fore = [(ox + x, oy + y) for x, y in thick((24, -44), (8, -82), 5)]
        R.polygon(fore, R_BODY)
        R.line([fore[0], fore[1]], R_CONTOUR)
        R.line([fore[3], fore[2]], R_CONTOUR)
    for line in (() if detail else ([(3, -31), (18, -26), (30, -19)], [(33, -11), (20, -10), (4, -9), (-12, -9)],
                 [(31, -18), (34, -14), (32, -11)], [(-20, -24), (-12, -28), (-2, -31)],
                 [(-9, -52), (-10, -44), (-14, -36)], [(-3, -63), (3, -60), (8, -62)],
                 [(-10, -73), (-4, -71), (3, -72)])):
        R.line([(ox + x, oy + y) for x, y in line], R_CONTOUR)
    if not detail:
        for a, b in (((-14, -14), (-22, 30)), ((-10, -6), (-16, 40)), ((-20, 4), (-28, 34))):
            R.line([HP([a])[0], HP([b])[0]], R_HAIR_STRAND)
    # Inner ears: drawn only by levels that have a colour for them (L1 maps the
    # role to the body colour, so its pixels are unchanged).
    for ear in (EAR_L, EAR_R):
        cxe = sum(p[0] for p in ear) / 3
        cye = sum(p[1] for p in ear) / 3
        R.polygon(HP([(cxe + (x - cxe) * 0.55, cye + (y - cye) * 0.55 + 2) for x, y in ear]),
                  R_INNER_EAR)
    for eye, lid, pupil in (
        ([(-8, -17), (-2, -16), (5, -15), (7, -12), (3, -10), (-3, -11)],
         [(-9, -18), (-2, -17), (7, -15)], (2, -14, -11)),
        ([(9, -13), (13, -15), (20, -16), (26, -19), (23, -12), (15, -10)],
         [(8, -14), (15, -16), (27, -20)], (17, -15, -11)),
    ):
        R.polygon(HP(eye), R_EYE)
        if detail:
            # A heavy, curved upper lid that sweeps out into an eyeliner wing.
            far = lid[0] if lid[0][0] < lid[-1][0] else lid[-1]
            near = lid[-1] if far is lid[0] else lid[0]
            c = cubic(lid[0], lid[1], lid[1], lid[2], 12)
            R.polygon(brush(HP(c), 2.6), R_LID)
            wing = (far[0] - 4, far[1] - 2.5) if far[0] < 0 else (far[0] + 4, far[1] - 2.5)
            R.polygon(brush(HP(cubic(far, far, wing, wing, 6)), 1.6), R_LID)
        else:
            R.line(HP(lid), R_LID, width=2)
        x, y0, y1 = pupil
        R.rect((hx + x, hy + y0, hx + x + 1, hy + y1), R_PUPIL)
    R.point((hx + 19, hy - 13), R_CATCH)
    if detail:
        # Long, curled lashes at the outer corners.
        for a, c, b in (((-10, -18), (-14, -20), (-15, -24)), ((-10, -17), (-15, -17), (-17, -20)),
                        ((28, -20), (31, -22), (31, -26)), ((28, -19), (32, -19), (34, -22)),
                        ((25, -20), (27, -23), (26, -26))):
            R.polygon(brush(HP(cubic(a, c, c, b, 8)), 1.1), R_LID)
        R.point((hx + 10, hy - 8), R_NOSE)
        # A small, knowing smile with a hint of a lower lip.
        R.polygon(brush(HP(cubic((7, -4.5), (10, -3.2), (13, -3.2), (16, -6), 10)), 0.9), R_MOUTH)
        R.polygon(brush(HP(cubic((10.5, -2.6), (11.5, -2.1), (12.5, -2.1), (13.5, -2.6), 4)), 0.6), R_NOSE)
    else:
        for line in ([(-9, -18), (-12, -21)], [(-8, -16), (-12, -17)],
                     [(27, -20), (30, -23)], [(26, -18), (30, -19)]):
            R.line(HP(line), R_LASH)
        R.point((hx + 10, hy - 8), R_NOSE)
        R.line(HP([(6, -4), (10, -3), (14, -4), (16, -6)]), R_MOUTH)
    crown = [(-12, -26), (-6, -38), (6, -42), (18, -38), (26, -28), (24, -24), (20, -28),
             (17, -22), (13, -29), (8, -21), (3, -28), (-2, -22), (-5, -29), (-11, -20),
             (-16, -18)]
    if detail:
        crown = chaikin(BOB_FRONT, {1: 0, 2: 1, 3: 2}[detail])
    R.polygon([(x + 1, y + 1) for x, y in HP(crown)], R_HAIR_EDGE)
    R.polygon(HP(crown), R_HAIR)
    if not detail:
        for a, b in (((0, -38), (3, -28)), ((10, -39), (13, -29)), ((-6, -33), (-5, -29))):
            R.line(HP([a, b]), R_HAIR_STRAND)
        R.line(HP([(-2, -39), (6, -41)]), R_HAIR_SHINE)
    if detail:
        draw_paws(R, ox, oy, detail)
    else:
        R.ellipse((ox - 45, oy - 9, ox - 35, oy - 2), R_FUR)
        R.ellipse((ox + 2, oy - 86, ox + 11, oy - 79), R_FUR)
        R.ellipse((ox - 26, oy - 10, ox - 16, oy - 2), R_FUR)
    R.polygon([(ox - 8, oy - 77), (ox + 4, oy - 75), (ox + 4, oy - 73), (ox - 8, oy - 75)], R_SCARF)
    R.line([(ox - 3, oy - 76), (ox - 3, oy - 74)], R_STRIPE, width=2)
    if detail:
        add_detail(R, ox, oy, hx, hy, detail)
    if not MENU:
        title = "CORE AWAKENING"
        R.text(title, (DW - text_width(title, 2)) // 2, 204, R_TITLE, scale=2, shadow=R_TITLE_SHADOW)
        prompt = "PRESS FIRE"
        R.text(prompt, (DW - text_width(prompt)) // 2, 234, R_PROMPT)
    lay = dict(ox=ox, oy=oy, tile=(top, right, bot, left), k=k)
    return np.array(R.img), shadow, mask, lay


FURRY = (R_BODY, R_BG, R_HAIR, R_HAIR_STRAND, R_HAIR_EDGE, R_HAIR_SHINE, R_RIM, R_HAIR_RIM,
         R_SHEEN, R_TILE_FACE)


def add_detail(R, ox, oy, hx, hy, detail):
    """Kathy grows more detailed with each era: 1 = L2, 2 = L3, 3 = L4."""
    k = R.k
    B = lambda pts: R.P([(ox + x, oy + y) for x, y in pts])   # body coordinates
    Hd = lambda pts: R.P([(hx + x, hy + y) for x, y in pts])  # head coordinates
    fine = k + 1 if detail == 1 else max(1, k // 2)           # a hair-thin line
    bx = lambda b: R.box((b[0], b[1], b[2], b[3]))

    # Eyes: a darker iris ring around a bright centre, and a catchlight in both.
    for eye in ([(-8, -17), (-2, -16), (5, -15), (7, -12), (3, -10), (-3, -11)],
                [(9, -13), (13, -15), (20, -16), (26, -19), (23, -12), (15, -10)]):
        cx_ = sum(p[0] for p in eye) / len(eye)
        cy_ = sum(p[1] for p in eye) / len(eye)
        inner = [(cx_ + (x - cx_) * 0.62, cy_ + (y - cy_) * 0.55 - 0.4) for x, y in eye]
        R.overlay((R_EYE,), lambda d, e=eye: d.polygon(Hd(e), fill=R_IRIS))
        R.overlay((R_IRIS,), lambda d, e=inner: d.polygon(Hd(e), fill=R_EYE))
        if detail >= 2:
            low = eye[3:] + eye[:1]
            R.overlay((R_EYE, R_IRIS, R_BODY), lambda d, l=low: d.line(Hd(l), fill=R_LID, width=fine))
    R.overlay((R_EYE, R_IRIS, R_PUPIL), lambda d: d.rectangle(R.box((hx + 4, hy - 14, hx + 4, hy - 14)), fill=R_CATCH))

    # Whiskers on the near side of her face (she looks to the viewer's right).
    for w in ([(22, -7), (38, -11)], [(22, -5), (40, -5)], [(21, -3), (37, 1)]):
        R.overlay(FURRY, lambda d, w=w: d.line(Hd(w), fill=R_WHISKER, width=fine))

    # A gloss on the black fur: head, shoulder, arm, thigh, tail curl.
    for g in ([(-6, -73), (2, -74)], [(-15, -64), (-24, -42), (-33, -20)], [(-10, -32), (6, -34), (22, -30)],
              [(-58, -62), (-54, -70), (-48, -71)], [(37, -21), (39, -16)], [(-22, -36), (-25, -28)]):
        R.overlay((R_BODY,), lambda d, g=g: d.line(B(g), fill=R_SHEEN, width=fine))
    R.overlay((R_BODY,), lambda d: d.line(Hd([(2, -30), (12, -31)]), fill=R_SHEEN, width=fine))

    # Hair: strands sweeping with the bob and its fringe, and a band of shine.
    strands = [[(22, -36), (12, -31), (0, -27), (-10, -22)], [(14, -40), (4, -34), (-8, -27), (-14, -18)],
               [(-12, -30), (-20, -20), (-23, -6), (-25, 4)], [(-14, -12), (-17, -2), (-18, 5)]]
    shine = [[(-4, -38), (6, -40), (14, -39)]]
    if detail >= 2:
        strands += [[(26, -30), (18, -28), (8, -25)], [(6, -41), (-4, -35), (-12, -26)],
                    [(-8, -34), (-17, -27), (-21, -14), (-21, -2)], [(-18, -22), (-24, -10), (-28, 5)]]
        shine += [[(-16, -28), (-20, -20)], [(16, -37), (22, -34)]]
    for st in strands:
        R.overlay((R_HAIR,), lambda d, st=st: d.line(Hd(st), fill=R_HAIR_STRAND, width=fine))
    for st in shine:
        R.overlay((R_HAIR,), lambda d, st=st: d.line(Hd(st), fill=R_HAIR_SHINE, width=fine))


    if detail >= 2:
        # Ear tufts, a shaped nose with a highlight, cheek fur.
        for t in ([(-6, -30), (-11, -40)], [(-3, -31), (-7, -38)], [(18, -30), (23, -40)], [(21, -28), (25, -36)]):
            R.overlay((R_INNER_EAR, R_BODY), lambda d, t=t: d.line(Hd(t), fill=R_EAR_TUFT, width=fine))
        R.overlay((R_BODY, R_NOSE, R_SHEEN), lambda d: d.polygon(Hd([(8.5, -9), (12, -9), (10.5, -7)]), fill=R_NOSE))
        R.overlay((R_NOSE,), lambda d: d.line(Hd([(9.5, -9), (10.5, -9)]), fill=R_NOSE_HI, width=fine))
        for sp in ([(4, -2), (3, 3), (8, 0)], [(10, 0), (11, 4), (14, 0)]):
            R.overlay(FURRY, lambda d, sp=sp: d.polygon(Hd(sp), fill=R_BODY))


# ---------------------------------------------------------------- flat levels

def flat(roles, shadow, palette, cmap, shadow_col, under=UNDER_SHADOW, row_div=1):
    """Map roles to palette indices; shadow = 50% checker of shadow_col.
    row_div: rows per output row (2 for L2, whose rows are halved later)."""
    idx = np.zeros(roles.shape, dtype=np.uint8)
    for r, c in cmap.items():
        idx[roles == r] = c
    yy, xx = np.indices(roles.shape)
    sh = shadow & np.isin(roles, under) & ((xx + yy // row_div) % 2 == 0)
    idx[sh] = shadow_col
    img = Image.fromarray(idx, "P")
    flat_pal = [c for rgb in palette for c in rgb]
    img.putpalette(flat_pal + [0] * (768 - len(flat_pal)))
    return img


L1_PAL = [(0x00, 0x55, 0xAA), (0xFF, 0xFF, 0xFF), (0x00, 0x00, 0x22), (0xFF, 0x88, 0x00)]
BL, WH, BK, OR = 0, 1, 2, 3
L1_MAP = {R_BG: BL, R_BAR: WH, R_BAR_LINE: BK, R_BAR_TEXT: BL, R_GADGET: BK, R_TILE_FACE: BL,
          R_TILE_LIGHT: WH, R_TILE_DARK: BK, R_HAIR_RIM: WH, R_HAIR: OR, R_RIM: WH, R_BODY: BK,
          R_CONTOUR: BL, R_HAIR_STRAND: BK, R_EYE: OR, R_LID: BK, R_PUPIL: BK, R_CATCH: WH,
          R_LASH: BL, R_NOSE: WH, R_MOUTH: WH, R_HAIR_EDGE: BK, R_HAIR_SHINE: WH, R_FUR: WH,
          R_SCARF: WH, R_STRIPE: OR, R_TITLE: WH, R_TITLE_SHADOW: BK, R_PROMPT: OR,
          R_INNER_EAR: BK}


def render_l1():
    roles, shadow, _, _ = draw_roles(1)
    return flat(roles, shadow, L1_PAL, L1_MAP, BK)


# L2: Workbench 2.x spirit. Core 4 from the art bible (grey, black, white,
# blue) plus ramps: all 16 allowed. The warm character ramps (hair, eyes,
# ears, contours) are proposed: the art bible lists only the core four.
L2_PAL = [(0xAA, 0xAA, 0xAA), (0x00, 0x00, 0x00), (0xFF, 0xFF, 0xFF), (0x66, 0x88, 0xBB),
          (0xCC, 0xCC, 0xCC), (0x77, 0x77, 0x77), (0xE0, 0x70, 0x20), (0x9A, 0x3A, 0x10),
          (0xFF, 0xB0, 0x60), (0xFF, 0xD8, 0x40), (0xE8, 0x90, 0xA0), (0x8A, 0x20, 0x30),
          (0x44, 0x55, 0x88), (0x3A, 0x38, 0x50), (0xC0, 0x80, 0x18), (0x5A, 0x1C, 0x0C)]
G2, K2, W2, B2, LG2, DG2, HO2, HD2, HL2, YE2, PK2, RD2, DB2, SH2, AM2, HX2 = range(16)
L2_MAP = {R_BG: G2, R_BAR: W2, R_BAR_LINE: K2, R_BAR_TEXT: K2, R_GADGET: K2, R_TILE_FACE: LG2,
          R_TILE_LIGHT: W2, R_TILE_DARK: K2, R_HAIR_RIM: W2, R_HAIR: HO2, R_RIM: W2, R_BODY: K2,
          R_CONTOUR: RD2, R_HAIR_STRAND: HD2, R_EYE: YE2, R_LID: K2, R_PUPIL: K2, R_CATCH: W2,
          R_LASH: RD2, R_NOSE: PK2, R_MOUTH: PK2, R_HAIR_EDGE: HX2, R_HAIR_SHINE: HL2, R_FUR: W2,
          R_SCARF: W2, R_STRIPE: HO2, R_TITLE: K2, R_TITLE_SHADOW: DG2, R_PROMPT: B2,
          R_INNER_EAR: PK2, R_IRIS: AM2, R_WHISKER: LG2, R_SHEEN: SH2, R_FUR_SHADE: LG2,
          R_NOSE_HI: W2, R_EAR_TUFT: LG2}


def render_l2():
    roles, shadow, mask, _ = draw_roles(2, detail=1)
    roles = cel_roles(roles, mask, 2)
    # Bevels (art bible §3.3): the floor tile keeps its white top-left and
    # black bottom-right edges, like a Workbench 2 panel.
    img = flat(roles, shadow, L2_PAL, L2_MAP, DB2, row_div=2)
    # Non-square pixels: 640x256, each pixel shown 1 wide x 2 tall.
    return img.resize((640, 256), Image.NEAREST)


# ------------------------------------------------------------- shaded levels

def blur(a, sigma):
    im = Image.fromarray((a * 255).astype(np.uint8), "L").filter(ImageFilter.GaussianBlur(sigma))
    return np.asarray(im, dtype=np.float32) / 255.0


def pillow(mask, sigma, light=(-0.55, -0.62, 0.56)):
    """Gouraud-like light on a flat shape: a normal from the blurred mask,
    lit from the top left. Returns 0..1 per pixel."""
    h = blur(mask.astype(np.float32), sigma)
    gy, gx = np.gradient(h)
    s = sigma * 2.2
    n = np.dstack([-gx * s, -gy * s, np.ones_like(h)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    L = np.array(light, dtype=np.float32)
    L /= np.linalg.norm(L)
    return np.clip((n @ L), 0, 1)


def ramp(t, cols):
    """Piecewise-linear colour ramp; t 0..1 -> RGB float array."""
    cols = np.array(cols, dtype=np.float32)
    t = np.clip(t, 0, 1) * (len(cols) - 1)
    i = np.minimum(t.astype(int), len(cols) - 2)
    f = (t - i)[..., None]
    return cols[i] * (1 - f) + cols[i + 1] * f


def hexc(h):
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


def streaks(  # unused since the cel-shading pass; kept for later fur work
        shape, direction, length, seed=0):
    """Fine fibres: white noise smeared along a direction; 0..1, mean ~0.5."""
    rng = np.random.default_rng(seed)
    n = rng.random(shape, dtype=np.float32)
    dx, dy = direction
    m = np.hypot(dx, dy); dx, dy = dx / m, dy / m
    acc = np.zeros(shape, np.float32)
    steps = max(2, int(length))
    for i in range(steps):
        acc += np.roll(n, (int(round(dy * i)), int(round(dx * i))), axis=(0, 1))
    acc /= steps
    acc = (acc - acc.mean()) / (acc.std() + 1e-6)
    return np.clip(0.5 + 0.18 * acc, 0, 1)


def cel(t, cuts, cols):
    """Hard-edged tones: cols[0] below cuts[0], cols[1] up to cuts[1], then cols[2]."""
    cols = [np.asarray(c, np.float32) for c in cols]
    out = np.where((t < cuts[0])[..., None], cols[0], cols[1])
    return np.where((t >= cuts[1])[..., None], cols[2], out)


def cel_roles(roles, mask, k):
    """The same cel shading for the flat L2 palette: lit black fur becomes the
    gloss colour, hair gets a shadow and a light tone, white fur a shadow."""
    roles = roles.copy()
    body_all = mask | np.isin(roles, (R_BODY, R_CONTOUR, R_LID, R_PUPIL, R_INNER_EAR, R_EYE))
    bl = pillow(body_all, 2.0 * k)
    roles[(roles == R_BODY) & (bl >= 0.64)] = R_SHEEN
    hair = roles == R_HAIR
    hl = pillow(hair | (roles == R_HAIR_STRAND), 2.5 * k)
    roles[hair & (hl < 0.42)] = R_HAIR_STRAND
    roles[hair & (hl >= 0.76)] = R_HAIR_SHINE
    fur = roles == R_FUR
    roles[fur & (pillow(fur, 1.5 * k) < 0.45)] = R_FUR_SHADE
    return roles


def shade_scene(roles, shadow, mask, lay, look):
    """Per-pixel RGB for the character and props; look = 'l3' or 'l4'."""
    k = lay["k"]
    Hk, Wk = roles.shape
    yy, xx = np.indices(roles.shape)
    out = np.zeros(roles.shape + (3,), dtype=np.float32)
    S = {}  # per-look colours
    if look == "l3":
        S.update(body=["0E0C14", "15131C", "2B2838", "474360"], hair=["7A2C10", "B8501A", "E8782A", "FFB868"],
                 fur=["959595", "AFAFAF", "FFFFFF"], eye=["B48A14", "FFD23C"], contour="7E2230",
                 pink="E68C9A", bar="AFAFAF", bar_text="000000", title="FFFFFF", title_sh="000000",
                 prompt="FFA997", tile=["7B7B7B", "959595", "AFAFAF"], rim="FFFFFF",
                 iris="B48A14", whisker="D8D8E0", sheen="5E5A7E", fur_shade="AFAFAF", tuft="F6D2D8",
                 gloss="6A92CA")
    else:
        S.update(body=["07060A", "0F0D14", "1E1B28", "3C3850"], hair=["6E240A", "B44A14", "EC7A26", "FFC478"],
                 fur=["C9C4D2", "EDEAF2", "FFFFFF"], eye=["C89A12", "FFE04A"], contour="8C2A22",
                 pink="EE98A6", bar="E8EAF0", bar_text="20242C", title="FFF8EC", title_sh="1A1C24",
                 prompt="FFB04A", tile=["8E9A84", "B4BCA8", "D8DCCB"], rim="FFE6B8",
                 iris="9A6A08", whisker="ECE8F2", sheen="6A6690", fur_shade="B8B2C4", tuft="FFE2E8",
                 gloss="9AA8E8")
    C = {k_: (np.array(hexc(v), dtype=np.float32) if isinstance(v, str)
              else np.array([hexc(c) for c in v], dtype=np.float32))
         for k_, v in S.items()}

    # Background.
    t = yy / (Hk - 1)
    if look == "l3":
        bg = ramp(t, [hexc("5A5A5A"), hexc("7B7B7B"), hexc("959595")])
        # The Foundry's rose heat glow behind her, low on the screen.
        gx, gy = lay["ox"] * k, (lay["oy"] - 30) * k
        g = np.exp(-(((xx - gx) / (110 * k)) ** 2 + ((yy - gy) / (70 * k)) ** 2))
        bg = bg * (1 - 0.35 * g[..., None]) + np.array(hexc("FFA997"), np.float32) * 0.35 * g[..., None]
    else:
        horizon = 0.62
        sky = ramp(np.clip(t / horizon, 0, 1), [hexc("6E9CCC"), hexc("A9C6E0"), hexc("F2DFBA")])
        ground = ramp(np.clip((t - horizon) / (1 - horizon), 0, 1), [hexc("A8BE8C"), hexc("7E9A68"), hexc("5E7A4E")])
        mix = np.clip((t - horizon + 0.04) / 0.08, 0, 1)[..., None]
        bg = sky * (1 - mix) + ground * mix
        fog = np.exp(-((t - horizon) / 0.10) ** 2)[..., None] * 0.6
        bg = bg * (1 - fog) + np.array(hexc("EEE6D4"), np.float32) * fog
        # The AROS Garden in the distance: two hazy ridges at the horizon.
        for amp, freq, ph, base, col, a in ((0.035, 2.1, 0.7, 0.625, "9DB09A", 0.55),
                                            (0.025, 3.7, 2.1, 0.645, "86A07C", 0.7)):
            ridge = base - amp * (0.6 + 0.4 * np.sin(xx / Wk * np.pi * freq + ph))
            hill = np.clip((t - ridge) * Hk / 3.0, 0, 1)[..., None] * (t < horizon + 0.05)[..., None]
            bg = bg * (1 - a * hill) + np.array(hexc(col), np.float32) * a * hill
    out[:] = bg

    # The floor tile: a shaded plate.
    tile = np.isin(roles, (R_TILE_FACE,))
    if tile.any():
        tl = pillow(tile, 3 * k)
        out[tile] = ramp(tl, C["tile"])[tile]
    out[roles == R_TILE_LIGHT] = (255, 255, 255) if look == "l3" else hexc("F4F2EA")
    out[roles == R_TILE_DARK] = (0, 0, 0) if look == "l3" else hexc("4A5A40")
    if look == "l4":
        # Warm lamp light pooling on the tile around her (art bible: light pools).
        gx, gy = lay["ox"] * k, lay["oy"] * k
        pool = np.exp(-(((xx - gx) / (70 * k)) ** 2 + ((yy - gy) / (30 * k)) ** 2))[..., None]
        out = out * (1 - 0.45 * pool) + np.array(hexc("FFD9A0"), np.float32) * 0.45 * pool

    # Contact shadow: soft in L4, a 50% Bayer dither in L3 (done by the
    # quantiser through a darker target colour).
    under = np.isin(roles, UNDER_SHADOW)
    if look == "l4":
        sb = blur(shadow.astype(np.float32), 4 * k)
        out *= (1 - 0.55 * (sb * under)[..., None])
    else:
        out[shadow & under] *= 0.55

    # Hair: back hair and crown, one lit material.
    hair = np.isin(roles, (R_HAIR,))
    hl = pillow(hair | (roles == R_HAIR_STRAND), 2.5 * k)
    # Cel shading, as in classic animation: hard-edged tones, not gradients.
    out[hair] = cel(hl, (0.42, 0.76), [C["hair"][1], C["hair"][2], C["hair"][3]])[hair]
    out[roles == R_HAIR_STRAND] = C["hair"][0]
    out[roles == R_HAIR_EDGE] = C["hair"][0] * 0.45
    out[roles == R_HAIR_SHINE] = C["hair"][3] * 0.4 + 150
    out[roles == R_HAIR_RIM] = C["hair"][0] * 0.45

    # Body: black fur with soft highlights, lit from the top left.
    body_all = mask | np.isin(roles, (R_BODY, R_CONTOUR, R_LID, R_PUPIL, R_LASH, R_INNER_EAR,
                                      R_EYE, R_CATCH, R_NOSE, R_MOUTH))
    bl = pillow(body_all, 2.0 * k)
    body = roles == R_BODY
    # Black fur, cel style: black, a hard-edged blue-violet highlight on the lit
    # side, and a small bright gloss at the very edge.
    out[body] = cel(bl, (0.64, 0.86), [C["body"][1], C["body"][3], C["gloss"]])[body]
    sheen = roles == R_SHEEN
    out[sheen] = C["body"][3]
    out[roles == R_RIM] = C["rim"]
    out[roles == R_CONTOUR] = C["contour"]
    out[roles == R_LASH] = C["contour"]
    out[roles == R_INNER_EAR] = C["pink"] * 0.85
    out[roles == R_NOSE] = C["pink"]
    out[roles == R_MOUTH] = C["pink"]
    eye = roles == R_EYE
    out[eye] = ramp(1 - (yy - yy[eye].min()) / max(1, np.ptp(yy[eye])) if eye.any() else yy, C["eye"])[eye]
    iris = roles == R_IRIS
    out[iris] = C["iris"]
    if look == "l4" and (eye | iris).any():
        # Irises with radial fibres, brighter round the pupil.
        e2 = eye | iris
        for px_ in (2.5, 17.5):
            cxp = (lay["ox"] - 6 + px_) * k + (k - 1) / 2
            cyp = (lay["oy"] - 86 - 12.5) * k
            near = e2 & (np.abs(xx - cxp) < 9 * k)
            r_ = np.hypot(xx - cxp, (yy - cyp) * 1.6) / (5 * k)
            ang = np.arctan2(yy - cyp, xx - cxp)
            fib = 0.5 + 0.5 * np.sin(ang * 23 + 3 * np.sin(ang * 7))
            glow = np.clip(1.15 - 0.55 * r_, 0.45, 1.15)[..., None]
            out[near] = (ramp(np.clip(1.1 - r_, 0, 1), [C["iris"], C["eye"][0], C["eye"][1]])
                         * glow * (0.9 + 0.18 * fib)[..., None])[near]
    out[np.isin(roles, (R_LID, R_PUPIL))] = (0, 0, 0)
    out[roles == R_CATCH] = (255, 255, 255)
    out[roles == R_WHISKER] = C["whisker"]
    out[roles == R_EAR_TUFT] = C["tuft"]
    out[roles == R_NOSE_HI] = (255, 255, 255) if look == "l4" else C["tuft"]
    if look == "l4":
        ear = roles == R_INNER_EAR
        el = pillow(ear, 1.5 * k)
        out[ear] = ramp(el, [C["pink"] * 0.6, C["pink"], np.array(hexc("FFD4DC"), np.float32)])[ear]

    # White fur (hands, foot) and the scarf: soft white with shading.
    out[roles == R_FUR_SHADE] = C["fur_shade"]
    for rr in (R_FUR, R_SCARF):
        m = roles == rr
        if m.any():
            fl = pillow(m, 1.5 * k)
            out[m] = cel(fl, (0.45, 2.0), [C["fur"][0], C["fur"][2], C["fur"][2]])[m]
    out[roles == R_STRIPE] = C["hair"][2]

    # Title bar and text.
    out[roles == R_BAR] = C["bar"]
    out[np.isin(roles, (R_BAR_LINE, R_GADGET))] = C["bar_text"]
    out[roles == R_BAR_TEXT] = C["bar_text"]
    out[roles == R_TITLE_SHADOW] = C["title_sh"]
    out[roles == R_TITLE] = C["title"]
    out[roles == R_PROMPT] = C["prompt"]
    return np.clip(out, 0, 255)


# L3: MagicWB spirit. The art bible's 8 core colours plus ramps: all 24.
# The warm character ramps are proposed (the art bible lists only the core 8).
L3_PAL = ["959595", "7B7B7B", "AFAFAF", "000000", "FFFFFF", "3B67A2", "AA907C", "FFA997",
          "15131C", "2B2838", "474360", "7A2C10", "B8501A", "E8782A", "FFB868", "FFD23C",
          "B48A14", "E68C9A", "7E2230", "5A5A5A", "6A92CA", "5E5A7E", "D8D8E0", "F6D2D8"]
BAYER4 = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], np.float32) / 16 - 0.47


def ordered_dither(rgb, pal_hex, spread=40.0):
    pal = np.array([hexc(h) for h in pal_hex], dtype=np.float32)
    Hh, Ww, _ = rgb.shape
    b = np.tile(BAYER4, (Hh // 4 + 1, Ww // 4 + 1))[:Hh, :Ww][..., None]
    v = rgb + b * spread
    d = ((v[:, :, None, :] - pal[None, None, :, :]) ** 2).sum(-1)
    idx = d.argmin(-1).astype(np.uint8)
    img = Image.fromarray(idx, "P")
    flat_pal = [c for rgb_ in pal.astype(int).tolist() for c in rgb_]
    img.putpalette(flat_pal + [0] * (768 - len(flat_pal)))
    return img


def render_l3():
    roles, shadow, mask, lay = draw_roles(2, detail=2)
    rgb = shade_scene(roles, shadow, mask, lay, "l3")
    return ordered_dither(rgb, L3_PAL)


def render_l4():
    roles, shadow, mask, lay = draw_roles(4, detail=3)
    rgb = shade_scene(roles, shadow, mask, lay, "l4")
    big = Image.fromarray(rgb.astype(np.uint8), "RGB")
    # Pre-rendered at 2x and filtered down: a splash is a still image, so it is
    # smoothed like a movie-clip frame (the realtime L4 renderer has no AA on
    # the baseline tier).
    return big.resize((640, 512), Image.LANCZOS)


# ------------------------------------------------------------- M3r D205: pack

def packbits(data):
    """PackBits (IFF ILBM ByteRun1): a control byte 0..127 introduces a literal
    run of control+1 bytes; 129..255 repeats the next byte 257-control times
    (2..128); 128 is a no-op. Single bytes stay literal; the stream has no end
    marker, so the decoder knows the image size from the file header."""
    out = bytearray()
    i, n = 0, len(data)
    while i < n:
        run = 1
        while run < 128 and i + run < n and data[i + run] == data[i]:
            run += 1
        if run >= 2:
            out.append(257 - run)
            out.append(data[i])
            i += run
            continue
        start = i
        i += 1
        while i < n and i - start < 128:
            r = 1
            while r < 128 and i + r < n and data[i + r] == data[i]:
                r += 1
            if r >= 2:
                break
            i += 1
        out.append(i - start - 1)
        out += data[start:i]
    return bytes(out)


def fnv1a64(data):
    """FNV-1a 64 (the sim's constants): offset 0xcbf29ce484222325, prime
    0x100000001b3, over the bytes in order."""
    h = 0xcbf29ce484222325
    for b in data:
        h ^= b
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


def splash_rgba(im, pal):
    """The decoded image as RGBA8 bytes (alpha 255, row order): the manifest's
    hashed image, and what src/ui/splash.cpp's decoder writes."""
    w, h = im.size
    if im.mode == "RGB":
        rgb = im.tobytes()
        out = bytearray(w * h * 4)
        out[0::4] = rgb[0::3]
        out[1::4] = rgb[1::3]
        out[2::4] = rgb[2::3]
        out[3::4] = b"\xff" * (w * h)
        return bytes(out)
    lut = bytearray()
    for r, g, b in pal_rgb(pal):
        lut += bytes((r, g, b, 255))
    out = bytearray()
    for i in im.tobytes():
        out += lut[i * 4:i * 4 + 4]
    return bytes(out)


def pal_rgb(pal):
    """L1 and L2 palettes are RGB tuples; L3's is hex strings, ordered_dither's
    input. Both become a list of (r, g, b) tuples."""
    return [hexc(c) if isinstance(c, str) else tuple(c) for c in pal]


def ksplash_bytes(level, im, pal):
    """One .ksplash record (D205), all integers little-endian: magic "KSPL",
    version 1, the level, width and height, ncolours (0 for direct RGB), the
    palette (3*n RGB bytes, absent when 0), the packed length and the PackBits
    stream of the index bytes (indexed) or the RGB bytes (direct)."""
    w, h = im.size
    if im.mode == "RGB":
        ncol, pal_b = 0, b""
    else:
        pal = pal_rgb(pal)
        ncol = len(pal)
        pal_b = bytes(c for rgb in pal for c in rgb)
    raw = im.tobytes()
    stream = packbits(raw)
    head = struct.pack("<4sBBHHH", b"KSPL", 1, level, w, h, ncol)
    return head + pal_b + struct.pack("<I", len(stream)) + stream


def pack_ksplash(pack_dir, imgs):
    """Write pack_dir/l{1,2,3,4}.ksplash and pack_dir/manifest.txt: one line
    per file, `l<N> <width>x<height> ncolours=<n> bytes=<file size>
    fnv1a64=<16 hex>`, the hash over the decoded RGBA8 image. L1-L3 are
    indexed with their own palettes, L4 direct RGB."""
    pals = {"l1": L1_PAL, "l2": L2_PAL, "l3": L3_PAL}
    lines = []
    for level in (1, 2, 3, 4):
        name = "l%d" % level
        im = imgs[name]
        pal = pals.get(name, [])
        blob = ksplash_bytes(level, im, pal)
        (pack_dir / (name + ".ksplash")).write_bytes(blob)
        w, h = im.size
        ncol = 0 if im.mode == "RGB" else len(pal)
        lines.append("%s %dx%d ncolours=%d bytes=%d fnv1a64=%016x"
                     % (name, w, h, ncol, len(blob), fnv1a64(splash_rgba(im, pal))))
        print("packed %s.ksplash: %d bytes" % (name, len(blob)))
    (pack_dir / "manifest.txt").write_text("\n".join(lines) + "\n")


def main():
    global MENU
    MENU = "--menu" in sys.argv
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    imgs = {"l1": render_l1(), "l2": render_l2(), "l3": render_l3(), "l4": render_l4()}
    if "--check-l1" in sys.argv:
        ref = Image.open(sys.argv[sys.argv.index("--check-l1") + 1])
        a = np.array(imgs["l1"]); b = np.array(ref)
        same = a.shape == b.shape and (a == b).all() and imgs["l1"].getpalette()[:12] == ref.getpalette()[:12]
        print("L1 identical to approved:", same, "" if same else f"({(a != b).sum()} pixels differ)")
        if not same:
            sys.exit(1)
    for name, im in imgs.items():
        im.save(out / f"splash_{name}.png", optimize=True)
        n = len(set(im.convert("RGB").get_flattened_data())) if im.mode != "RGB" else "true colour"
        prev = im.convert("RGB").resize((960, 768), Image.NEAREST if name != "l4" else Image.LANCZOS)
        prev.save(out / f"preview_{name}.png")
        print(f"{name}: {im.size[0]}x{im.size[1]} colours={n}")
    if "--pack" in sys.argv:
        pack_dir = Path(sys.argv[sys.argv.index("--pack") + 1])
        pack_dir.mkdir(parents=True, exist_ok=True)
        pack_ksplash(pack_dir, imgs)


if __name__ == "__main__":
    main()
