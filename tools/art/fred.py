#!/usr/bin/env python3
"""Frederick, who keeps the disks in the hub (D313): a fish on two legs with big glasses, a cardigan and
a box of floppies, in every look level. The pictures stand behind his conversations, as Kathy's
(tools/art/splash_eras.py --menu) stand behind the menu: he is at the right, the left is free.

He is a tribute to Fred Fish, a real person, and our own design: not drawn after a photo of him, nor
after another game's creature. Ask his family before a release (owner decision of 2026-12-25).

The figure is one drawing in flat role colours; rsvg-convert turns it into pixels. L1 and L2 map the
roles to their palettes, L3 and L4 shade them with splash_eras' own light and hard-edged tones.

Usage: python3 -B tools/art/fred.py OUTDIR [--pack DIR]
"""
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import splash_eras as era  # noqa: E402

# Role: L1 and L2 palette entries, and for L3 and L4 its shadow, middle and light tone.
INK = ("ink", 2, 1, ("14121E", "14121E", "14121E"))
ROLES = [
    INK,
    ("skin", 3, 6, ("B8501A", "E8782A", "FFB868")), ("skin2", 3, 6, ("9C4416", "C8641E", "E8782A")),
    ("fin", 3, 7, ("7A2C10", "B8501A", "E8782A")), ("lip", 1, 8, ("E8782A", "FFB868", "FFD9A8")),
    ("belly", 1, 2, ("AFAFAF", "FFFFFF", "FFFFFF")), ("coat", 0, 3, ("27507E", "3B67A2", "6A92CA")),
    ("glass", 1, 2, ("D8D8E0", "FFFFFF", "FFFFFF")),
    ("white", 1, 2, ("FFFFFF", "FFFFFF", "FFFFFF")), ("box", 1, 4, ("8A705C", "AA907C", "C8AE98")),
    ("box2", 1, 5, ("6E5846", "8A705C", "AA907C")), ("d1", 2, 13, ("15131C", "2B2838", "474360")),
    ("d2", 3, 11, ("7E2230", "B03440", "D05A5A")), ("d3", 0, 3, ("27507E", "3B67A2", "6A92CA")),
    ("lab", 1, 2, ("D8D8E0", "FFFFFF", "FFFFFF")), ("btn", 3, 9, ("B48A14", "FFD23C", "FFD23C")),
]
COLOUR = {r[0]: "#%02X%02X%02X" % (i * 12 + 10, 255 - i * 12, 128) for i, r in enumerate(ROLES)}
SS = 4   # samples a pixel, each way: the role with the most of them has the pixel


def svg(c):
    o=f'stroke="{c["ink"]}" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"'
    t=f'stroke="{c["ink"]}" stroke-width="1.3" fill="none" stroke-linecap="round"'
    def disk(x,y,col,r=0,s=18):
        return f'<g transform="translate({x},{y}) rotate({r})"><rect x="0" y="0" width="{s}" height="{s}" fill="{col}" stroke="{c["white"] if col==c["d1"] else c["ink"]}" stroke-width="1.4"/><rect x="4" y="0" width="{s-8}" height="5" fill="{c["lab"]}"/><rect x="3" y="9" width="{s-6}" height="{s-10}" fill="{c["lab"]}"/></g>'
    def arm(d):
        return "".join(f'<path d="{d}" stroke="{c[k]}" stroke-width="{w}" fill="none" stroke-linejoin="round" stroke-linecap="round"/>'
                       for k, w in (("ink", 16), ("coat", 12)))
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 320 256" shape-rendering="crispEdges">
<g transform="translate(174,20) scale(0.88)">
<!-- tail behind him -->
<g transform="translate(166,6) scale(-1,1)"><path d="M60 178 C46 184 38 182 30 176 C24 168 18 164 8 162 C12 172 14 178 13 184 C10 194 10 202 14 212 C22 206 28 202 34 198 C44 200 54 198 62 194 Z" fill="{c['fin']}" {o}/>
<path d="M32 182 L15 169 M31 187 L17 187 M32 193 L18 204" {t}/></g>
<!-- the box of disks on its small table -->
<path d="M11 194 L10 215 L15 215 L17 194 Z M43 194 L45 215 L50 215 L49 194 Z" fill="{c['fin']}" {o}/>
<path d="M5 189 L55 189 L55 195 L5 195 Z" fill="{c['skin2']}" {o}/>
{disk(12,148,c['d1'],-5,16)}{disk(22,146,c['d2'],3,16)}{disk(33,148,c['d3'],-2,16)}
<path d="M9 161 L51 161 L49 189 L11 189 Z" fill="{c['box']}" {o}/>
<path d="M9 161 L51 161 L50.6 166 L9.4 166 Z" fill="{c['box2']}" {o}/>
<rect x="15" y="171" width="24" height="11" fill="{c['lab']}" stroke="{c['ink']}" stroke-width="1.2"/>
<path d="M18.5 174.5 H35.5 M18.5 178.5 H30" {t}/>
<!-- both arms come from behind the body: one hand rests on the box, the other holds a disk up -->
{arm("M68 141 L49 149 L36 158")}
{arm("M111 141 L132 155 L143 135")}
<!-- legs and webbed feet -->
<path d="M68 192 L66 212 L80 212 L82 194 Z M96 194 L98 212 L112 212 L110 192 Z" fill="{c['skin2']}" {o}/>
<path d="M66 210 C56 213 50 217 48 222 L56 219 L61 223 L67 219 L74 223 L81 217 L81 210 Z M97 210 L97 217 L104 223 L111 219 L117 223 L122 219 L130 222 C128 217 122 213 112 210 Z" fill="{c['fin']}" {o}/>
<!-- body: shirt belly and cardigan -->
<path d="M62 128 C46 150 46 182 60 198 L118 198 C132 182 132 150 116 128 Z" fill="{c['coat']}" {o}/>
<path d="M76 130 C70 152 70 180 76 198 L102 198 C108 180 108 152 102 130 Z" fill="{c['belly']}" {o}/>
<path d="M76 158 C84 162 94 162 102 158 M75 170 C84 174 94 174 103 170 M76 182 C84 186 94 186 102 182" {t}/>
<g fill="{c['btn']}" stroke="{c['ink']}" stroke-width="1"><circle cx="108.5" cy="160" r="2.3"/><circle cx="108.5" cy="174" r="2.3"/><circle cx="106.5" cy="188" r="2.3"/></g>
<!-- crest fin -->
<path d="M66 70 C62 56 70 44 86 38 C84 46 88 48 94 40 C96 48 100 50 108 46 C106 54 110 58 114 68 Z" fill="{c['fin']}" {o}/>
<path d="M78 64 C77 56 80 50 84 46 M92 62 L93 50 M103 64 C104 58 104 55 105 53" {t}/>
<!-- ear fins -->
<path d="M50 94 C38 86 30 86 24 90 C30 94 29 98 26 103 C33 103 33 107 32 113 C40 112 48 110 54 106 Z" fill="{c['fin']}" {o}/>
<path d="M129 94 C141 86 149 86 155 90 C149 94 150 98 153 103 C146 103 146 107 147 113 C139 112 131 110 125 106 Z" fill="{c['fin']}" {o}/>
<path d="M48 98 L33 92 M48 103 L36 107 M131 98 L146 92 M131 103 L143 107" {t}/>
<!-- head: wide and round -->
<path d="M89.5 60 C116 60 134 76 134 100 C134 124 114 138 89.5 138 C65 138 45 124 45 100 C45 76 63 60 89.5 60 Z" fill="{c['skin']}" {o}/>
<path d="M55 110 C62 111 76 111 89.5 115 C103 111 117 111 124 110 C119 128 104 135 89.5 135 C75 135 60 128 55 110 Z" fill="{c['lip']}" {o}/>
<path d="M55 110 C64 127 115 127 124 110" stroke="{c['ink']}" stroke-width="2" fill="none" stroke-linecap="round"/>
<path d="M49 108 C48 115 50 121 55 127 M130 108 C131 115 129 121 124 127" {t}/>
<!-- barbels -->
<path d="M66 124 C62 130 62 138 66 143 M113 124 C117 130 117 138 113 143" stroke="{c['ink']}" stroke-width="2.2" fill="none" stroke-linecap="round"/>
<path d="M86 105 L86.5 106 M93 105 L92.5 106" stroke="{c['ink']}" stroke-width="2" stroke-linecap="round"/>
<!-- scales on the brow -->
<path d="M74 68 C76 71 80 71 82 68 C84 71 88 71 90 68 C92 71 96 71 98 68 C100 71 104 71 106 68 M78 73 C80 76 84 76 86 73 C88 76 92 76 94 73 C96 76 100 76 102 73" {t}/>
<!-- glasses -->
<g fill="{c['glass']}" stroke="{c['ink']}" stroke-width="3"><circle cx="70" cy="91" r="15.5"/><circle cx="109" cy="91" r="15.5"/></g>
<path d="M85 89 C88 86 91 86 94 89 M54.5 89 L47 87 M124.5 89 L132 87" stroke="{c['ink']}" stroke-width="3" fill="none"/>
<circle cx="73" cy="92" r="6.2" fill="{c['ink']}"/><circle cx="106" cy="92" r="6.2" fill="{c['ink']}"/>
<circle cx="71" cy="89.5" r="2.2" fill="{c['white']}"/><circle cx="104" cy="89.5" r="2.2" fill="{c['white']}"/>
<path d="M60 84 C65 80 75 80 80 84 M99 84 C104 80 114 80 119 84" {t}/>
<path d="M56 72 C62 66 70 66 75 70 M104 70 C109 66 117 66 123 72" stroke="{c['ink']}" stroke-width="2.6" fill="none" stroke-linecap="round"/>
<!-- hands -->
<path d="M40 150 C33 150 27 153 25 158 L22 166 L28 163 L29 169 L34 164 L38 169 L41 162 L46 160 Z" fill="{c['fin']}" {o}/>
{disk(141,98,c['d2'],10,22)}
<path d="M139 131 C136 124 137 119 141 116 L144 120 L147 114 L150 120 L155 116 L155 123 C155 129 153 133 151 136 Z" fill="{c['fin']}" {o}/>
</g></svg>'''


def figure(k):
    """The role numbers of a 320k x 256k picture, 255 where he is not."""
    w, h = era.DW * k, era.DH * k
    png = subprocess.run(["rsvg-convert", "-w", str(w * SS), "-h", str(h * SS)], input=svg(COLOUR).encode(),
                         stdout=subprocess.PIPE, check=True).stdout
    import io
    im = np.array(Image.open(io.BytesIO(png)).convert("RGBA")).astype(np.int32)
    key = im[..., 0] << 16 | im[..., 1] << 8 | im[..., 2]
    key[im[..., 3] < 128] = -1
    n = np.zeros((len(ROLES) + 1, h, w), np.float32)
    for i, r in enumerate(ROLES):
        m = (key == int(COLOUR[r[0]][1:], 16)).reshape(h, SS, w, SS).sum((1, 3))
        n[i] = m * (1.35 if r is INK and k == 1 else 1.0)       # thin lines stay whole in L1
    n[-1] = (key == -1).reshape(h, SS, w, SS).sum((1, 3))
    out = n.argmax(0)
    return np.where(out == len(ROLES), 255, out)


def scene(k):
    """The menu's picture without Kathy: the bar, the tile and the shadow."""
    R = era.Roles(k)
    R.rect((0, 0, era.DW - 1, 10), era.R_BAR)
    R.line([(0, 11), (era.DW - 1, 11)], era.R_BAR_LINE)
    for x0 in (era.DW - 30, era.DW - 16):
        R.rect((x0, 2, x0 + 11, 8), era.R_GADGET, outline=True)
    R.rect((era.DW - 27, 4, era.DW - 22, 7), era.R_GADGET)
    R.text("CORE AWAKENING", 4, 2, era.R_BAR_TEXT)
    cx, cy, tw, th = 252, 210, 134, 48
    top, right, bot, left = (cx, cy - th // 2), (cx + tw // 2, cy), (cx, cy + th // 2), (cx - tw // 2, cy)
    R.polygon([top, right, bot, left], era.R_TILE_FACE)
    R.line([left, top, right], era.R_TILE_LIGHT)
    R.line([right, bot, left], era.R_TILE_DARK)
    sm = Image.new("1", R.img.size, 0)
    era.ImageDraw.Draw(sm).ellipse(R.box((cx - 42, cy - 2, cx + 46, cy + 10)), fill=1)
    lay = dict(ox=cx, oy=cy, tile=(top, right, bot, left), k=k)
    return np.array(R.img), np.array(sm, dtype=bool), lay


def flat(level):
    k = level
    roles, shadow, _ = scene(k)
    im = (era.flat(roles, shadow, era.L1_PAL, era.L1_MAP, era.BK) if level == 1 else
          era.flat(roles, shadow, era.L2_PAL, era.L2_MAP, era.DB2, row_div=2))
    a, f = np.array(im), figure(k)
    for i, r in enumerate(ROLES):
        a[f == i] = r[level]
    out = Image.fromarray(a, "P")
    out.putpalette(im.getpalette())
    if level == 2:
        out = out.resize((640, 256), Image.NEAREST)
    return out


def scales(rgb, f, k):
    """D322: scales on his skin, as FS_lit's `covering` draws them on the small Frederick: rows that lie over each other."""
    h, w = f.shape
    y, x = np.mgrid[0:h, 0:w].astype(np.float32) / k
    sx, sy = 7.6, 5.6                                       # a scale, in the drawing's 320 x 256
    # The head is round: towards its sides the scales come closer together.
    cx, cy, rx, ry = 174 + 89.5 * 0.88, 20 + 99 * 0.88, 41.0, 37.0
    a, b = (x - cx) / rx, (y - cy) / ry
    head = a * a + b * b < 1
    a = np.where(head, np.arcsin(np.clip(a / np.sqrt(np.maximum(1 - np.clip(b, -.9, .9) ** 2 * 0.6, 0.05)), -1, 1)) * rx, x - cx)
    v0 = (cy - y) / sy + 40
    row = np.floor(v0)
    v, u = v0 - row, a / sx + 40 + 0.5 * (row % 2)

    def edge(u):
        q = u - np.floor(u) - 0.5
        return 0.62 * (1 - np.sqrt(np.maximum(1 - 3.6 * q * q, 0)))
    under = v < edge(u)
    row, v, u = np.where(under, row - 1, row), np.where(under, v + 1, v), np.where(under, u + 0.5, u)
    low, over = v - edge(u), v - 1 - edge(u + 0.5)
    ident = np.sin(np.floor(u) * 12.9898 + row * 78.233) * 43758.547
    ident -= np.floor(ident)
    shade = np.clip((-0.02 - over) / 0.35, 0, 1)
    gain = (0.62 + 0.38 * shade) * (0.90 + 0.20 * ident) * (1.10 - 0.16 * np.clip(low, 0, 1))
    m = np.isin(f, [i for i, r in enumerate(ROLES) if r[0] == "skin"])
    rgb[m] = np.clip(rgb[m] * gain[m][:, None] + (22 * np.clip(1 - low / 0.16, 0, 1))[m][:, None] * np.array([1.0, 1.0, 0.7]), 0, 255)


def shaded(level):
    k = 2 if level == 3 else 4
    roles, shadow, lay = scene(k)
    rgb = era.shade_scene(roles, shadow, np.zeros_like(shadow), lay, "l%d" % level)
    f = figure(k)
    for i, r in enumerate(ROLES):
        m = f == i
        if m.any():
            tone = [era.hexc(c) for c in r[3]]
            rgb[m] = era.cel(era.pillow(m | (f == 0) & (f != 255), 3.0 * k), (0.42, 0.76), tone)[m]
    scales(rgb, f, k)
    if level == 3:
        return era.ordered_dither(rgb, era.L3_PAL)
    return Image.fromarray(rgb.astype(np.uint8), "RGB").resize((640, 512), Image.LANCZOS)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    imgs = {"l1": flat(1), "l2": flat(2), "l3": shaded(3), "l4": shaded(4)}
    for name, im in imgs.items():
        im.convert("RGB").resize((960, 768), Image.NEAREST).save(out / f"fred_{name}.png")
    if "--pack" in sys.argv:
        pack = Path(sys.argv[sys.argv.index("--pack") + 1])
        pack.mkdir(parents=True, exist_ok=True)
        era.pack_ksplash(pack, imgs)


if __name__ == "__main__":
    main()
