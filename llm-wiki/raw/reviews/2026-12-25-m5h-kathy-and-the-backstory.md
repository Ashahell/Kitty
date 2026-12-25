# M5h: Kathy, and a backstory that can grow

> Source: the Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

Follows the owner's message of the same day ([decision](../project/2026-12-25-player-is-kathy-and-long-game.md)). Made by the session itself.

## What changed

- **D311:** the story's text is data: `data/story/core_awakening.story`, whose head says how a page is written. A page has a part (the
  opening, before a Core, after a Core), a picture, a title and up to 9 lines. More pages need no code, up to 64. `src/ui/story.cpp` reads and
  draws them. It takes the place of the texts M5g had in `menu.cpp`. A file that is wrong is logged (`story_bad`, with the line) and
  the game goes on without pages.
- **The opening** has six pages: one Core where everybody had a turn; the five modules; the Great Panic, with Deadlock's whisper; the
  System frozen; "You are Kathy", with the menu's picture of her in the era's style; below the System, the five Cores.
- **Every Core** has a page about itself before its goal, and each module says a line when it is free.
- The credits' title is "Core Awakening", like the splash.

The story follows GDD v3 3.1, 3.2 and 3.4. New in it: that this happens long before Kitty ("One day there will be a Kitty. She will need a
System to run on."), that Kathy was asleep in swap space when it happened, and the modules' lines.

## Checked

- `t-menu`: the shipped file is good, every page fits, and ten kinds of wrong files are refused with their line.
- All 9 gates; the live gates M4g to M4p without M4m; `m5g_story_gates.sh`, with the longer opening and a wrong story file.

## Open

- The owner has not read the texts. They are a draft.
- "Kitty" is still in the window's title, in the GDD, and in code names and logs.
- `data/readme/prev_kitty_*.txt`, by "the previous Kitty", is not shown in the game. It does not fit yet with Kathy as the first process.
- Not run on the Dell.
