# Art bible

> Sources: Kitty art bible v2, 2026-10-31; Kitty GDD v3, 2026-10-31; Kitty art bible v1, 2026-10-31; GDD v2, 2026-10-28; GDD v1, 2026-10-28; Splash screen v0, 2026-12-21; Flat first, 3D from Chapter 3 (owner decision), 2026-12-23
> Raw: [Art bible v2](../../raw/game-design/2026-10-31-art-bible-v2.md); [Art bible v1](../../raw/game-design/2026-10-31-art-bible-v1.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [GDD v1](../../raw/game-design/2026-10-28-gdd-v1.md); [GDD v3](../../raw/game-design/2026-10-31-gdd-v3.md); [Splash screen and Kitty's niece](../../raw/game-design/2026-12-21-splash-screen-and-kittys-niece.md); [Niece family resemblance](../../raw/game-design/2026-12-21-niece-family-resemblance-v1.md); [Niece from owner reference](../../raw/game-design/2026-12-21-niece-from-owner-reference.md); [Niece's own hairdo](../../raw/game-design/2026-12-21-niece-own-hairdo.md); [Niece adult attitude pass](../../raw/game-design/2026-12-21-niece-adult-attitude-pass.md); [Niece humanoid and hair](../../raw/game-design/2026-12-21-niece-humanoid-and-hair.md); [Niece contours and figure](../../raw/game-design/2026-12-21-niece-contours-and-figure.md); [Niece rim and dither shadow](../../raw/game-design/2026-12-21-niece-rim-and-dither-shadow.md); [Splash in every era](../../raw/game-design/2026-12-21-splash-every-era.md); [Kathy, Kitty's ancestor](../../raw/game-design/2026-12-21-kathy-kittys-ancestor.md); [Kathy's fuller model and bob](../../raw/game-design/2026-12-21-kathy-fuller-model-and-bob.md); [Kathy's illustrated model](../../raw/game-design/2026-12-21-kathy-illustrated-model.md); [Kathy's limbs and paws](../../raw/game-design/2026-12-21-kathy-limbs-and-paws.md); [Kathy cel-shaded](../../raw/game-design/2026-12-21-kathy-cel-shaded.md); [Flat first, 3D from Chapter 3](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md)
> Updated: 2026-12-23

## Overview

The art bible (`Docs/Development/kitty_art_bible.md`, v2) fixes the visual rules for every asset: models, rooms, UI, animation, cutscenes and movie clips. The owner is the human art director (GDD D5). Values marked "proposed" need sign-off.

## Owner decision: the look improves as the game goes on

Owner decision of 2026-10-31: graphics quality "should improve" as the player progresses (art bible v2 §0).

- It restores GDD v1 §8: "the engine visibly evolves with the story".
- GDD v3 (2026-10-31) now carries it. It overrides:
  - GDD v2 §4: one 320×256 look for the whole game, set by the CPU baseline, dithered rather than blended;
  - the shader cap in GDD v2 §4.1;
  - the engine rev 5 non-goal "per-core art divergence".
- It does not change:
  - identical gameplay on both device tiers;
  - NVK never being required;
  - the fixed camera.

> **Status: Outdated** (2026-10-31)
> Art bible v1 fixed one canvas for the whole game: 320×256, palette only, flat per face, dither and never blending. Art bible v2 replaces this with per-chapter look levels.

## Look levels (proposed)

| Level | Chapter | Baseline internal res | Colour | Shading | Transparency |
|---|---|---|---|---|---|
| L1 Dawn | Ch1 | 320×256 | palette, 4 core colours | flat per face | 4×4 Bayer dither |
| L2 Bevel | Ch2 | 640×256 (2× vertical) | palette ≤ 16 | flat, geometry bevels | dither |
| L3 Foundry | Ch3 | 640×512 | palette ≤ 24 | Gouraud dithered back to the palette | dither |
| L4 Modern | Ch4 | 640×512; NVK up to 1920×1080 | true colour (RGBA8, sRGB) | per-pixel: 1 key light + ≤ 4 point lights | alpha blend |

Also part of the look levels:

- **Ch5 regions:** each region of the screen draws in an earlier level, composited into an L4 frame. (Since M5l the owner has the rooms of Ch5 as a stone hall instead, D318.)
- **The hub:** uses the highest completed level. (Its level 4 is drawn in more detail, up to 31000 triangles, D320.)
- **Device tiers:** both show the same level in each chapter. NVK only adds resolution, frame rate and anti-aliasing.
- **Triangle totals per frame (proposed):**
  - 3,000 on L1/L2;
  - 6,280 on L3;
  - 17,000 on L4.
- **L4 on lavapipe:** if it misses 40 ms, the cut order is:
  1. bloom and fog;
  2. point lights;
  3. resolution, down to 480×384;
  4. triangles.

## Rules that hold on every level

- **Camera:** fixed dimetric camera, flip-screen rooms, 5:4 puzzle safe area.

  > **Status: Outdated** (2026-12-23)
  > The owner decided (D272) that Chapters 1 and 2 show the rooms flat, seen from above, and that the
  > isometric view starts at Chapter 3. Flip-screen rooms and the lack of camera control stay
  > ([decision](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md)).

- **Simulation:** fixed at 50 Hz.
- **Light:** from the top-left. The top/left/right value relationship must still read in greyscale on L4.
- **Palette slot map (L1–L3):**
  - 0–23: chapter;
  - 24/25: Guru red/black;
  - 26–30: clone stripes;
  - 31: UI highlight.
  - On L4 the same eight system colours become fixed sRGB constants.
- **Assets:** one silhouette per asset, with a variant per level. The L4 silhouette must match the L1 one.
- **Kitty and Process 1:** they share one rig. The mesh is ≤ 120 tris on L1/L2 and ≤ 900 on L4.
- **Clones:** dithered on L1–L3; on L4, alpha-blended at 50 % with a stripe rim light.
- **Guru box:** identical on every level.
- **Characters:**
  - Deadlock is a ring of links;
  - Frederick (called Fred until [the owner renamed him](../../raw/project/2026-12-25-frederick.md)) is our own fish-man with glasses, a cardigan and a box of disks (M5j). Until 2026-12-25 the rule was that Fred Fish is
    never depicted; his family should be asked before a release ([decision](../../raw/project/2026-12-25-fred-and-kathys-hair.md)).

## Cutscenes and movie clips

The engine must support both:

- **In-engine cutscenes** (the default) play through the replay path at the chapter's level.
  - Each chapter opens with an in-engine transition that upgrades the level.
- **Movie clips:**
  - L1–L3 clips are palette-indexed and ANIM-style delta-compressed;
  - L4 clips are true colour in an open codec, still to be chosen (Q5).
  - Proposed limits: each clip ≤ 60 s, all clips together ≤ 32 MB.
  - A clip that shows a branded character needs a Process 1 variant.

> **Status: Outdated** (2026-10-31)
> The Gouraud dispute is resolved by level in art bible v2. Before that, GDD v2 §4 allowed "flat or Gouraud from vertex colors", while art bible v1 Q2 allowed flat shading only. Now L1–L2 are flat, L3 uses dithered index interpolation, and L4 uses real shading.

## Engine changes it asks for (rev 6)

- **E1:** a 32-entry palette uniform, for L1–L3 only. M0 uses 16.
- **E2:**
  - a sequence player and a clip decoder, covering both the indexed and the true-colour clip formats;
  - in-engine cutscenes by M3, clips by M5.
- **E3:** look profiles per chapter, loaded as data:
  - an indexed and a true-colour path;
  - render targets per level plus a composite pass;
  - pipeline sets per level, never created inside a room;
  - goldens per level.
  - **Gate:** an L4 test room is measured on lavapipe before Ch4 art starts.

## Splash screen v0 and Kitty's niece (2026-12-21)

The owner allowed the game's cat to be Kitty's niece instead of Kitty, to avoid licensing issues,
with a clear family resemblance. The first asset is the L1 boot splash, drawn by
`tools/art/splash_l1.py` at 320x256 in the four Chapter 1 colours: the niece seated on one floor
tile, white rim from the top-left light, orange inner ears, eye and scarf, and "CORE AWAKENING"
in the game's own font (no "Kitty:" prefix, no AROS branding). Her family traits are the art
bible's own (big ears, long tail, the scarf); nothing is copied from Kitty artwork.

Open: a close resemblance may still count as derived from Kitty, so the GDD §2 permission check
still applies; the engine has no splash state yet; only the L1 version exists.
See [the record](../../raw/game-design/2026-12-21-splash-screen-and-kittys-niece.md).

> **Status: Outdated** (2026-12-21)
> The owner found v0 "way too much a generic cat". The niece now carries Kitty's family cues,
> drawn in our own hand: big slanted eyes under a heavy lid (orange in L1, yellow from L2), a
> swept-back white forelock and white paws. The engine's MIT licence covers code only; the Kitty
> character belongs to its artist and the AROS Team, so the closer resemblance raises the GDD §2
> permission question. See [the resemblance pass](../../raw/game-design/2026-12-21-niece-family-resemblance-v1.md).
>
> **Status: Outdated** (2026-12-21)
> The owner's reference image showed that Kitty's white mass is her plume of a tail, not a
> forelock. The niece now has the white plume tail, large pointed eyes with narrow pupils and a
> sharp brow, and white paws; the forelock is gone. Yellow eyes, pink ears and red contours wait
> for L2, since L1 has only four colours. See [the revision](../../raw/game-design/2026-12-21-niece-from-owner-reference.md).
>
> **Status: Outdated** (2026-12-21)
> Owner correction: Kitty's white mass is hair on her head, not a tail. The niece has a black tail
> again and her own hairdo in a different colour: an orange fringe and ponytail. Her scarf is now
> white with an orange stripe. See [the hairdo record](../../raw/game-design/2026-12-21-niece-own-hairdo.md).
>
> **Status: Outdated** (2026-12-21)
> Owner: "Kitty is sexy, this cat isn't". The niece is now an adult with Kitty's confident appeal,
> kept game-appropriate: a slim seated pose with a long neck, her head turned to the viewer,
> half-closed knowing eyes and a smirk, fuller orange hair. See [the attitude pass](../../raw/game-design/2026-12-21-niece-adult-attitude-pass.md).
>
> **Status: Outdated** (2026-12-21)
> Owner: the hair was not recognizable at low res, and she should be more humanoid like Kitty. She
> now sits like a person, legs folded to one side, leaning on one arm, chin on her other hand; her
> long orange hair has pointed locks and strand lines. See [the humanoid pass](../../raw/game-design/2026-12-21-niece-humanoid-and-hair.md).

Contour lines in the L1 blue now shade her black body the way Kitty's coloured contours do,
separating thigh from shin; her figure is more feminine (hips, waist, bust, lashes). See
[the contour pass](../../raw/game-design/2026-12-21-niece-contours-and-figure.md).

The rim light is now one pixel on her outer up-left edges only, the forearm is separated by blue
contours, and her contact shadow is a black-on-blue dither so it reads apart from her body. See
[the rim and shadow pass](../../raw/game-design/2026-12-21-niece-rim-and-dither-shadow.md).

The owner approved the L1 splash on 2026-12-21. `tools/art/splash_eras.py` now makes it in every
look level from one drawing: L1 (byte-identical to the approved image), L2 (640x256, 12 colours,
flat with bevels), L3 (640x512, 19 colours, dithered Gouraud-style light) and L4 (640x512, true
colour, sky gradient, lamp-light pool, soft shadow). From L2 she has yellow eyes, pink ears and
dark red contours. The warm character ramps in the L2 and L3 palettes are proposed: the art bible
lists only the core colours. See [the record](../../raw/game-design/2026-12-21-splash-every-era.md).

On 2026-12-21 the owner named the character Kathy, Kitty's ancestor; "Kitty's niece" above is the
same character. Each later era now draws her in more detail with more colours: L2 uses all 16
(iris rings, catchlights, whiskers, fur gloss, more hair strands, shaded white fur), L3 a 24-colour
palette (lower eye lines, ear tufts, a shaped nose, cheek fur), and L4 true colour (fine hair and
fur fibres, radial irises, lit inner ears, a knit scarf, the Garden's ridges on the horizon). See
[the record](../../raw/game-design/2026-12-21-kathy-kittys-ancestor.md).

From L2 on Kathy has a fuller figure (thicker limbs and tail, wider hips, a fuller bust), outlines
rounded more in each era, and a new hairdo: a jaw-length bob with a side-swept fringe. L1 keeps the
approved long hair. See [the record](../../raw/game-design/2026-12-21-kathy-fuller-model-and-bob.md).
Since 2026-12-25 the bob is gone: she has the long hair, and wider shoulders, in every style
([decision](../../raw/project/2026-12-25-fred-and-kathys-hair.md)).

Later the same day, Kathy's L2-L4 body was redrawn from smooth curves instead of polygons: an
hourglass figure with an arched back, narrow waist, round hip, bust line and tapered limbs, with
tapered ink form lines, an eyeliner wing, long lashes and a small smile. Each era samples the curves
more finely, so L2 stays angular and L4 is smooth. The figure description in the paragraph above
("thicker limbs") is superseded. See [the record](../../raw/game-design/2026-12-21-kathy-illustrated-model.md).

Her arms now have a shoulder, a narrow elbow and a slim wrist, and her white paws have toes, lines
between them, a dark outline and tufts at the wrist. See [the record](../../raw/game-design/2026-12-21-kathy-limbs-and-paws.md).

Asked to draw her the way Kitty's creator would, Kathy's L2-L4 look is now cel-shaded: hard-edged
tones, a blue-violet highlight and a bright gloss on her black fur, three tones in her hair, a dark
hair outline. The L4 fur and hair fibre textures above are superseded. Drawing closer to the
creator's style makes the Kitty licence question weigh more. See [the record](../../raw/game-design/2026-12-21-kathy-cel-shaded.md).

## See Also

- [Game design v3](gdd-v3.md)
- [Game design v2](gdd-v2.md)
- [Renderer](../engine/renderer.md)
- [Open owner questions](../process/open-questions.md)
