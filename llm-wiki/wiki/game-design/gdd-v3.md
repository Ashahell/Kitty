# Game design v3

> Sources: Kitty GDD v3, 2026-10-31; Kitty art bible v2, 2026-10-31; Owner settings-menu decision, 2026-12-18; Flat first, 3D from Chapter 3 (owner decision), 2026-12-23; Exit pad and rooms first (owner decision), 2026-12-25; M5a semaphore rooms, 2026-12-25; M5b finale, 2026-12-25; M5c story of the finale, 2026-12-25; M5d sound of the ending, 2026-12-25
> Raw: [GDD v3 rev a](../../raw/game-design/2026-10-31-gdd-v3a.md); [GDD v3](../../raw/game-design/2026-10-31-gdd-v3.md); [Art bible v2 rev a](../../raw/game-design/2026-10-31-art-bible-v2a.md); [Settings menu decision](../../raw/project/2026-12-18-settings-menu-decision.md); [Flat first, 3D from Chapter 3](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md); [Exit pad and rooms first](../../raw/project/2026-12-25-chapter-5-semaphore-and-order-decisions.md); [M5a semaphore rooms](../../raw/reviews/2026-12-25-m5a-semaphore-rooms.md); [M5b finale](../../raw/reviews/2026-12-25-m5b-finale.md); [M5c story of the finale](../../raw/reviews/2026-12-25-m5c-story-of-the-finale.md); [M5d sound of the ending](../../raw/reviews/2026-12-25-m5d-sound-of-the-ending.md)
> Updated: 2026-12-25

## Overview

GDD v3 (`Docs/Development/kitty_core_awakening_design_v3.md`) is the current game design document. It is GDD v2 with the presentation rules rewritten. The owner decided on 2026-10-31 that graphics quality improves as the player goes through the game, which restores v1's "the engine visibly evolves with the story". Everything else is v2: see [Game design v2](gdd-v2.md).

## What changed from v2

- **§3.2:** each chapter has a look level: Ch1 L1, Ch2 L2, Ch3 L3, Ch4 L4. Ch5 shows every earlier look at once, and the warm reboot resolves them all to L4.
  - Built so far (M5a, 2026-12-25): four regions in the chapters' colours, all in L4; not yet a real composite. Replaced in M5l by a stone hall with a portal (D318).
  - "Until one leaves" at a Semaphore Gate means: until a cat with a place steps on the gate's exit pad (owner, 2026-12-25).
  - Of the finale (3.3) the last room, the warm reboot and the credits are built (M5b), and so are steps 1 to 3 and FORBID in the last room (M5c). The Contribs do not hold locks in the room yet. The scenes have music since M5d, and the swarm thins it. The splash has a theme since M5e. The premise (3.1) and the module per Core (3.2) are told in the game since M5g, with more backstory since M5h.
  - The player is Kathy, Kitty's ancestor, where this page and the GDD say Kitty, and C, not "the previous Kitty", wrote the old notes ([decision](../../raw/project/2026-12-25-c-wrote-the-old-notes.md)) (owner, 2026-12-25, [decision](../../raw/project/2026-12-25-player-is-kathy-and-long-game.md)).
  - The owner wants a fuller story, more chapters and bosses that are minigames, upgraded for a price ([decisions](../../raw/project/2026-12-26-story-chapters-and-minigames.md), 2026-12-26; this replaces "no currency" in §6). Proposal, not judged yet: [storyline, draft 2](../../raw/game-design/2026-12-26-storyline-draft-2.md).
- **§4:** the look level comes from the chapter and the device tier from the startup self-test. The two are independent.
  - Both tiers show the same level in each chapter.
  - NVK only adds resolution, frame rate and anti-aliasing.
  - Every level must run on lavapipe.
- **Look levels:**
  - L1: 320×256, 4 core colours, flat shading;
  - L2: 640×256 (2× vertical), palette ≤ 16;
  - L3: 640×512, palette ≤ 24;
  - L4: true colour, per-pixel light, alpha blend, up to 1920×1080 on NVK.
- **§4.1 budgets:**
  - triangles: L1/L2 3,000; L3 6,280; L4 17,000;
  - frame time on every level: ≤ 40 ms on lavapipe, ≤ 20 ms on NVK;
  - shaders: a pipeline set per look level, never created inside a room. L1 keeps v2's "≤ 6 (1 VS, ≤ 5 FS)".
  - There is a separate L4 fallback order. It never cuts readability and never makes NVK required.
- **New §4.2:** cutscenes and movie clips.
  - In-engine cutscenes are the default.
  - Clips: each ≤ 60 s, all together ≤ 32 MB in 1.0.
- **Milestones:**
  - M3 adds the cutscene player and an L4 test room measured on lavapipe, which gates the start of Ch4 art;
  - M5 adds Ch4 at L4, the Ch5 composite and movie clips;
  - M6 must hit the budgets on every level.
- **§8.1, engine name:** the engine is **CopperForge**, an owner decision of 2026-10-31. It is game-agnostic so other projects can reuse it:
  - no Kitty names, assets, chapters, verbs or story in engine code;
  - the game layer depends on the engine, never the reverse;
  - Kitty data (look profiles, palettes, sequences, clips) reaches the engine as data;
  - the top-level namespace is `cf`, and the existing module prefixes stay;
  - where both share a repository, a lint gate stops engine sources from including game headers.
- **§12:** the art load is several times v2's, because every asset needs a mesh variant per level.
- **New open decisions:**
  - D8: L4 aspect ratio;
  - D9: codec for L4 movie clips.

> **Status: Outdated (2026-12-18)** — v3 calls the hold-fire pie menu "the only modal UI" and puts
> settings only in the hub's Prefs drawer, edited from the Shell. The owner decided on 2026-12-18
> that the game also gets an in-game settings menu ("the game UI should also allow the user to
> change settings, from a menu"), a second modal UI that pauses the simulation, editing the same
> `ENV:`/`ENVARC:` variables ([record](../../raw/project/2026-12-18-settings-menu-decision.md)).

## Unchanged

- Gameplay, rooms and puzzles are identical on both tiers.
- NVK is never required.
- The fixed camera and flip-screen rooms.

  > **Status: Outdated** (2026-12-23)
  > The owner decided (D272) that Chapters 1 and 2 show the rooms flat, seen from above, and that the
  > isometric view starts at Chapter 3. Flip-screen rooms and the lack of camera control stay
  > ([decision](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md)).

- The snapshot system (§5.3–§5.4).

## See Also

- [Game design v2](gdd-v2.md)
- [Art bible](art-bible.md)
- [Renderer](../engine/renderer.md)
- [Open owner questions](../process/open-questions.md)
