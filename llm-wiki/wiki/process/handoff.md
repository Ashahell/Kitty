# Handoff: start here

> Sources: Kitty session handoff, 2026-12-24; Arrow keys in 3D (owner decision), 2026-12-24; M4q look 4 speed, 2026-12-24
> Raw: [Session handoff](../../raw/process/2026-12-24-session-handoff.md); [Arrow keys in 3D](../../raw/project/2026-12-24-arrow-keys-in-3d-decision.md); [M4q look 4 speed](../../raw/reviews/2026-12-24-m4q-look-4-speed.md)
> Updated: 2026-12-25

## Overview

One page for a new session. It holds the state, what comes next, and the rules that are easy to miss. Replace its
contents at the next handoff; the details live in the linked pages.

## State

- The game is playable from start to end of what exists: Chapters 1 to 4, Chapter 5 with its ending, a 3D hub, a main menu, three saved games,
  changeable keys, full screen. Chapters 1 and 2 are flat, 3 to 5 are in 3D.
- M4m is on `main` and works on the Dell. M4n (hints in the rooms, D283 and D284), M4o (every tap is a step, gliding, D285 and D286), M4p (Backspace rewinds, D287) and M4q (look 4 faster, D289 and D290) came after it; of these only M4q was tested there: look 4 went from 21.4 to 24.9 fps. The rest is not yet played there. See [M4 implementation status](m4-implementation.md).
- No dispatch is running. The next free decision number is D341.

## Next

**The story comes first (owner, 2026-12-26, [decisions](../../raw/project/2026-12-26-story-chapters-and-minigames.md)).** The owner judges the
[storyline, draft 2](../../raw/game-design/2026-12-26-storyline-draft-2.md): eight chapters, bosses that are minigames with a floppy, upgrades by
Frederick paid with cycles. Of it the digging game (items 18 to 21) and the names and pages of Chapters 1 to 5 (item 22) are built; nothing is decided beyond the owner's own points. Facts in the story must be correct; its section 8 lists what is checked. The rebuild of Chapter 2 and its boss wait for it.

The order is the owner's ([decision](../../raw/project/2026-12-25-chapter-5-semaphore-and-order-decisions.md)).

1. **The owner looks at the story around the last room (M5c, D300 to D303,
   [record](../../raw/reviews/2026-12-25-m5c-story-of-the-finale.md)):** the swarm, the README, the Contribs, FORBID and the rolling
   credits. Built and tested, on `main` since `f1de592`. Still open: a Dell run.
2. **The game on the Dell with the ending's music (M5d, D304, [record](../../raw/reviews/2026-12-25-m5d-sound-of-the-ending.md)).**
   The owner approved the music, after hearing it alone on the Dell from a small player that needs no graphics driver. Built
   and tested, on `main` since `286f023`. The game itself with this music is not tested there.

3. **The owner reads the opening and the Cores' pages (M5g to M5i, D308 to D312, with C's notes, [record](../../raw/reviews/2026-12-25-m5h-kathy-and-the-backstory.md)):** NEW GAME in the menu shows them.
   Built and tested, on `main` since `8be5b06`.
4. **M5e to M5i are on `main` since `8be5b06`.** M5e: the splash screen's theme (D305, D306,
   [record](../../raw/reviews/2026-12-25-m5e-splash-theme.md)), approved by the owner; the game now starts with the splash, which waits
   for a key. M5f: FIRE alone jumps the block in room 3 (D307, [record](../../raw/reviews/2026-12-25-m5f-fire-jumps-the-block.md)). All are built and tested, not on the Dell.
5. **M5j, Frederick and Boing! (D313 to D316, [record](../../raw/reviews/2026-12-25-m5j-fred-and-boing.md)):** built and tested, on `main` since `21722c3`. The owner
   approved Frederick's drawing; playing Boing! by hand is still to do. After it: Marchers and Gravity Marble the same way. He was called Fred until
   the owner renamed him ([decision](../../raw/project/2026-12-25-frederick.md)); the code still says `fred`. Advice: ask Fred Fish's family before a release.
6. **M5k, the hub is a village (D317, [record](../../raw/reviews/2026-12-25-m5k-the-village.md)):** built and tested, on `main` since `21722c3`. The owner
   judges the look; its speed on the Dell is not measured.
7. **M5l, the SMP Heart is a stone hall (D318, [record](../../raw/reviews/2026-12-25-m5l-the-hall-of-the-heart.md)):** built and tested, on `main`
   since `21722c3`. The owner approved the look; the new shader has not run on AROS.
8. **M5m, the town in the same look (D319, [record](../../raw/reviews/2026-12-25-m5m-the-town-like-the-heart.md)):** built and tested, on `main`
   since `21722c3`. It shows once Chapter 4 is finished, and the owner keeps it there.
9. **M5n, that town in detail (D320, [record](../../raw/reviews/2026-12-25-m5n-the-town-in-detail.md)):** built and tested, on `main` since `21722c3`.
   Round trees, houses and figures, because the owner found M5m too blocky. The sharp picture (1280x1024) needs a
   graphics card or `LP_NUM_THREADS=4`; not run on AROS.
10. **M5o, its surfaces (D321, [record](../../raw/reviews/2026-12-25-m5o-surfaces-of-the-town.md)):** built and tested, on `main` since `21722c3`.
    Textures with relief, asked for by the owner, who judges them next. Not run on AROS.
11. **M5p, Frederick's scales and Kathy's hair (D322, [record](../../raw/reviews/2026-12-25-m5p-scales-and-hair.md)):** built and tested, on `main` since `21722c3`.
    The small Kathy stays blond though her large pictures are orange (owner's choice); don't "fix" it.
12. **M5q, a harder room 2, new rooms 7 and 8, a new font, multiple Cores (D323 to D333, [record](../../raw/reviews/2026-12-25-m5q-room-2-font-and-cores.md)):** built and
    tested, on `main` since `865b978`. The story speaks of multiple Cores, not five; the modules are five.
    Of two arrows held, the last one pressed wins; when all are up she stops at the nearest cell, no taps wait.
    The line under the room tells of the rewind key after a loss and when she is shut in. Kathy has nine lives for
    each chapter; at none the chapter starts over. Room 10 has
    two ways, a short one with a guard and a long one with a
    door puzzle; doors say what they shut. Open: rooms 4 and 5, where the owner needed four restarts each: slower guards and a hint.
13. **M5r, a real Boing! ball and the first boss (D334 to D340, [record](../../raw/reviews/2026-12-25-m5r-boing-and-the-first-boss.md)):** built and
    tested, on `main` since `865b978`, not played by hand since D337, not on AROS. Each chapter is to get a boss (owner); Chapter 1 has Level Seven,
    Chapters 2 to 5 have none yet.
14. **M5s, the story's pages grow with the chapters (D341, [record](../../raw/reviews/2026-12-25-m5s-pages-grow-with-the-chapters.md)):** built and
    tested, on `main` since `ce91ed7`, not on AROS. The owner approved the looks.
15. **M5t, houses stay put and Kathy's outline shows through (D342, D343, [record](../../raw/reviews/2026-12-26-m5t-her-outline.md)):** built and
    tested, on `main` since `ce91ed7`, not on AROS. The owner approved the outline. The record also has their first win of Level Seven, and two changes to it, built in M5v.
16. **M5u, two timing faults in showing the picture fixed (D344, [record](../../raw/reviews/2026-12-26-m5u-showing-the-picture.md)):** built and
    tested, on `main` since `ce91ed7`, not on AROS. M4k and M4l now check the order of reads and writes too.
17. **M5v, Level Seven: the x turns green when a wall would hit, and a longer rest after going back (D345, D346, [record](../../raw/reviews/2026-12-26-m5v-level-seven-green-x.md)):**
    built and tested, on `main` since `ce91ed7`, not on AROS. The owner won with six lives left; a shortcut found in that win is in the record, not closed yet.
18. **M5w, a rough digging game for the new Level Seven (D347, [record](../../raw/reviews/2026-12-26-m5w-digging-rough-version.md)):** built and tested, not committed
    yet, not on AROS. `kitty --dig` starts it; the owner played it and called it fun. Room 12 got it with M5y.
19. **M5x, the digging game built out (D348, D349, [record](../../raw/reviews/2026-12-26-m5x-digging-built-out.md)):** seven levels, a second half for the boss,
    sounds. Built and tested, not pushed yet, not on AROS, not played by hand yet.
20. **M5y, the digging boss is Chapter 1's last room (D350, [record](../../raw/reviews/2026-12-26-m5y-digging-boss-in-room-12.md)):** with the chapter's lives. The
    old fight is out of reach but still in the code. Built and tested, not pushed yet, not on AROS. The owner won it with eight lives.
21. **M5z, Level Seven's floppy and Frederick's shelf (D351, [record](../../raw/reviews/2026-12-27-m5z-level-sevens-floppy.md)):** the digging game is played from
    Frederick; Boing! no longer starts over after a win. Built and tested, not pushed yet, not on AROS.
22. **M6a, draft 2's names, pages and notes (D352, [record](../../raw/reviews/2026-12-27-m6a-names-and-pages-of-draft-2.md)):** Chapters 1 to 5 tell the new
    story in the old rooms; DOS and Layers changed places. The owner approved the text; rooms and their looks stay as they are for now. Built and tested, not pushed yet, not on AROS.
23. **M6b, The Screens, a rough version (D353, [record](../../raw/reviews/2026-12-27-m6b-the-screens-rough-version.md)):** `--screens`, seven puzzles with windows and
    a sliding screen, H for a hint (D354), and Kathy pushing by hand until Intuition wakes at the end (D355). The owner was not convinced: set aside for Chapter 4. Built and tested, not pushed yet, not on AROS.
24. **M6c, The Lost Clicks, a rough version (D356, [record](../../raw/reviews/2026-12-27-m6c-the-lost-clicks.md)):** `--clicks`, three levels in which Kathy gets clicks and keys to
    their programs, for Chapter 2; the chapter keeps its old rooms until the owner likes it. Built and tested, not pushed yet, not on AROS.
    After the owner's first try: clicks queue at a blocked register, circles light up red, the bottom line says what is wrong, a calmer start (D357); she can take the wire back (D358). The owner won all three levels.
    Level 4 is the boss, The Pointer (D359); the owner beat it at the first go, by sneaking past; that is harder now (D360), and a catch gives a lost click back (D361).
25. **M6d, The Lost Clicks is Chapter 2 (D362, [record](../../raw/reviews/2026-12-27-m6d-the-lost-clicks-is-chapter-2.md)):** opened from the shop, saved after every level, with its pages and the floppy FF 1123.
    The clone rooms are out of the game, their files stay. Levels 4 to 6 are new (D363): switches that flip by themselves (rebuilt after the owner found it too hard, D364), switches that turn together, a bug to chase; the boss is level 7, a wild pointer with its address beside it and no longer the mouse pointer (D365). Chapter 3 now has to teach the clone. Built and tested, not pushed yet.
26. **M6e, The Beam, a rough version for Chapter 3 (D367, [record](../../raw/reviews/2026-12-28-m6e-the-beam-rough-version.md)):** `--beam [1-4]`, three levels (played by the owner, level 1 eased, D368) and the boss Copper Run (D369, `src/disk/copper.cpp`), not played by hand yet; the old rooms of Chapter 3 stay until the owner likes it.
    The game no longer says how many rooms there are (D366). Built and tested, not pushed yet. The next free decision number is D370.

Kitty in 3D (M4s, D292, [record](../../raw/reviews/2026-12-24-m4s-kitty-in-3d.md)) and the artwork of the hub and the 3D rooms
(M4r, D291) are approved by the owner. The speed of both on the Dell is not measured.

The arrow keys in 3D are settled: they stay as they are (D288).

Questions for the owner are in [open questions](open-questions.md).

## Rules from the owner

- Reply short and plain, without the reasoning. Use the relevant skills, this wiki and the Vulkan4AROS wiki.
- Commit and push only when asked. Record each push in the wiki at once; that commit waits for the next push
  ([practice](wiki-branch-practice.md)).
- Ask before every Dell run, and separately before a reboot.
- The owner picks the model for each dispatch.
- The player is Kathy, Kitty's ancestor: text in the game calls her Kathy. The old notes are by C, never named
  as the developer he is hinted to be ([decision](../../raw/project/2026-12-25-c-wrote-the-old-notes.md)). The game is meant to be long and to grow ([decision](../../raw/project/2026-12-25-player-is-kathy-and-long-game.md)).

## Dispatching

- Use `tools/h2/h2_dispatch_launch.sh`; it runs `tools/gates.sh` on the result, and the round's own gate script if
  there is one. Lessons: [Opencode dispatch lessons](opencode-dispatch-lessons.md).
- Briefs, gate scripts and `_dell_commands.md` are in `Docs/Development/dispatch/`. Git ignores `Docs`, so they exist
  only on this machine; the briefs are copied to `raw/dispatch/`, the gate scripts are not.
- **Local model:** its server must be started again (`scripts/basalt_serve.sh` in Vulkan4AROS). Check which model it
  serves first: `--model basalt/glimmer` takes the place of `basalt/qwen4`,
  and only when the owner's request names Basalt (owner, 2026-12-24, relayed by the Vulkan4AROS session). Every other
  dispatch keeps the launcher's default, `nvidia/stepfun-ai/step-5-preview`.

## Traps

- **Dell, before a run:** the Vulkan4AROS driver (`v4a.hidd`) may be loaded, by one of their sessions. A run on the software
  renderer then needs a reboot first; check which driver is loaded and ask the owner.
- **Dell, a crash stops everything:** after a Software Failure the agent waits for the program for ever, screenshots
  included, and only a reset helps. Try a new build in a local guest first: `scripts/qemu_repro_lane.sh` in Vulkan4AROS boots
  the Dell's AROS build in QEMU, on the processor, with lavapipe ([record](../../raw/reviews/2026-12-24-m4q-look-4-speed.md)).
- **Dell:** it is shared with the Vulkan4AROS sessions. Ask them first, check the spool is empty, delete only your own
  folder in `RAM:`, and say when you are done. Never fill its memory or run `Avail FLUSH`: only the owner can reset
  it. See [Verification and CI](verification-and-ci.md).
- **Linux tests:** draw with lavapipe only, never on the NVIDIA card. `kitty` without options plays full screen and waits at the splash for a key; use
  `SDL_VIDEODRIVER=offscreen` in scripts.
- **Gates:** `tools/gates.sh` tests the last commit. For uncommitted work, stage new files with `git add -N`, write
  `git diff --binary HEAD` to a file and pass it with `--patch FILE`.
- **Live gates** (`Docs/Development/dispatch/*_gates.sh`): at most two side by side. They depend on timing, and M4k and M4l write
  `build/spv` anew while they run.
- **Live gates that play a fresh game** need `--no-story`, or FIRE for the opening's pages (D308).
- **AROS builds:** source `Docs/Development/aros-env.sh` first.

## See Also

- [Kitty project overview](../project/kitty-project-overview.md)
- [M4 implementation status](m4-implementation.md)
- [Open questions](open-questions.md)
