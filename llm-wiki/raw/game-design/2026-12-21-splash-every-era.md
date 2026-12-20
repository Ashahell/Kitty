# The splash in every look level (2026-12-21)

> Source: Kitty Claude Code session, 2026-12-21 (owner approval and request),
> `tools/art/splash_eras.py`
> Collected: 2026-12-21
> Published: 2026-12-21

## Owner decision and request

On 2026-12-21 the owner approved the L1 splash ("Approved.") and asked: "We need a version of this
representing every era".

## How it is built

`tools/art/splash_eras.py` redraws the approved picture once, at any scale, as a map of colour
roles (background, body, hair, eye, contour, scarf, title, ...), then each look level turns the
roles into pixels its own way. `--check-l1` proves the L1 output is byte-identical to the approved
splash (`L1 identical to approved: True`).

| Level | Size | Colours | How |
|---|---|---|---|
| L1 | 320x256 | 4 | the approved splash, flat |
| L2 | 640x256, non-square pixels | 12 of 16 | flat; grey Workbench 2.x background, bevelled floor tile, black title with a dark-grey drop shadow |
| L3 | 640x512 | 19 of 24 | Gouraud-style light from the top left, ordered-dithered (4x4 Bayer) back to the palette; grey gradient background with the Foundry's rose heat glow |
| L4 | 640x512 | true colour | per-pixel light, sky-to-meadow gradient with haze at the horizon, warm lamp light pooling on the tile, a soft shadow |

From L2 on she has her family colours: yellow eyes, pink inner ears, nose and mouth, and dark red
contour lines; her hair stays orange. L4 is pre-rendered at 2x and filtered down, like a movie-clip
frame; the realtime L4 renderer has no anti-aliasing on the baseline tier.

## Palettes (proposed)

- L2: the art bible's core four (grey `#AAAAAA`, black, white, blue `#6688BB`) plus light grey
  `#CCCCCC`, dark grey `#777777`, a hair ramp (`#E07020`, `#9A3A10`, `#FFB060`), yellow `#FFD840`,
  pink `#E890A0`, dark red `#8A2030` and dark blue `#445588`.
- L3: the art bible's core eight plus a body ramp (`#15131C`, `#2B2838`, `#474360`), a hair ramp
  (`#7A2C10`, `#B8501A`, `#E8782A`, `#FFB868`), yellows `#FFD23C` and `#B48A14`, pink `#E68C9A`,
  dark red `#7E2230`, dark grey `#5A5A5A` and light blue `#6A92CA`.

The art bible lists only the core colours for L2 and L3; the warm character ramps are proposed and
need the owner's agreement. The art bible's Ch5 composite (each region in an earlier level) is not
made; it can be cut from these four.
