# Splash screen v0 and Kitty's niece (2026-12-21)

> Source: Kitty Claude Code session, 2026-12-21 (owner request), `tools/art/splash_l1.py`
> Collected: 2026-12-21
> Published: 2026-12-21

## Owner decision

On 2026-12-21 the owner asked to start the artwork with the splash screen: "The cat doesn't ahve
to be exactly Kitty, it can be her niece if that avoids licensing issues. There should be a clear
family resemblance of course."

## What was made

- `tools/art/splash_l1.py` draws the boot splash at 320x256 in the L1 look: the four Chapter 1
  colours only (blue `#0055AA`, white `#FFFFFF`, black `#000022`, orange `#FF8800`), one palette
  index per pixel, no anti-aliasing, top-left key light shown as a white rim on the upper-left of
  the silhouette, a contact shadow to the lower right, and one dimetric 2:1 floor tile.
- The cat is Kitty's niece, drawn from scratch: seated, three-quarter view facing right, a round
  haunch, big wide-based ears with orange insides, a long tail rising in an S and curling at the
  tip, an orange eye with a slit pupil, and an orange scarf whose ends stream back with one white
  stripe. Her family traits are the art bible's own (big ears, long tail, the scarf as identity
  carrier); nothing is traced or copied from existing Kitty artwork.
- No AROS branding: the title reads "CORE AWAKENING" (no "Kitty:" prefix), set in the game's own
  8x8 font read from `src/ui/font.cpp`, 2x with a black drop shadow; "PRESS FIRE" in orange below.
- Output is an indexed PNG, `build/art/splash_l1.png`, with a 3x nearest preview.

## Open points

- A niece with a clear family resemblance lowers the licensing risk but does not remove it: if
  the resemblance is close enough, the character could still count as derived from Kitty. The GDD
  §2 permission check still applies before she ships under a name tied to Kitty.
- The engine has no splash state or full-screen image path yet; the art bible's movie-clip path
  (one full-screen quad, CPU-decoded frames) or a textured UI quad would show it.
- Only the L1 version exists; the art bible wants the same silhouette at every level.
