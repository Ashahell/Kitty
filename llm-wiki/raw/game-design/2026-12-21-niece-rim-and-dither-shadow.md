# Kitty's niece, cleaner rim light and a dithered shadow (2026-12-21)

> Source: Kitty Claude Code session, 2026-12-21 (owner feedback), `tools/art/splash_l1.py`
> Collected: 2026-12-21
> Published: 2026-12-21

## Owner feedback

On 2026-12-21 the owner said: "Much better, but some of the white lines do not make sense. In case
you added shadows, those should be in a different shade, if possible".

## What changed

- Rim light: one pixel just outside her outline, on the up-left side only (the top-left key
  light), only over the blue background, and none near the floor. It used to be a 2-pixel offset
  copy of every shape, which left white lines at floor level, over her hair and along her arm.
- The raised forearm is separated from her chest by blue contour lines on both edges instead of a
  white rim.
- The contact shadow is a black-on-blue checkerboard dither instead of solid black, so it reads
  apart from her black body. L1 has only four colours, and the art bible gives L1 a 4x4 Bayer
  dither for transparency.
- The scarf is a slimmer band clear of her hand, and her back hair now fills the gap beside her
  neck, where a lit shoulder edge read as a white box.
