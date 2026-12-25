# M5s: the pages grow with the chapters

> Source: Kitty session with the owner, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner, after the README pages of D340: "the readme's and notes need to look more modern as the player progresses through the chapters".

## Decision

- **D341, five looks for the story's pages:** the words stay the same; the window around them is of the Core's time.

  | Pages | Look |
  |---|---|
  | Opening, Chapter 1, its boss | D340's text viewer of the 1980s, unchanged |
  | Chapter 2 | a help window of Workbench 2: grey, bevels, buttons, a scroll bar (`PPC:README.guide`) |
  | Chapter 3 | a page in a web browser of the 1990s (`file:///x86/README.html`), letters without smooth edges |
  | Chapter 4 | a sheet in a document viewer of about 2008: soft slopes, round corners (`ARM:README.pdf`) |
  | Chapter 5, the Archivist's README | a dark page of today (`SMP / README.md`) |

  - `story_era` maps a part to its look. Frederick's pages take the game's look, which is that of the last chapter finished, so he
    ends at Chapter 4's; the fifth look is not used for him.
  - C's notes follow: a letter frame, a white sheet, a yellow table, a yellow sticker, a card.
  - Code: `src/ui/story_later.cpp`. The colours are `STORY_COLOUR`, set by `r_page_colours` for the page's frames only.
  - A second lettering, our own drawing, in `src/ui/type.cpp`: letters as lines and arcs. The font texture (512x384 now, the 8x8 font in its
    corner) holds the distance to them, and `FS_text` makes the edges, so one drawing serves all sizes and both weights.
  - `PIPE_TEXT` blends now. The 8x8 letters stay opaque: the menu's recorded pictures did not change.
  - `UiQuad.pad[0..1]` darken a rect at its top and bottom.
  - Not changed: the credits, the captions in the village, the hints, the menu and the reboot.
- **Approved:** the owner saw the five looks and Frederick's page (2026-12-25): "Keep these looks".
- The next free decision number is D342.

## Checks

- `t-menu` draws every page in all five looks and checks that it fits; also with undefined-behaviour checks.
- Nine of nine gates; live gates m4g to m4l, m4n to m4p, m5g, m5j and m5q pass. m4m not run.
- Seen in the running game on lavapipe: the pages of Chapters 2 to 5 and Frederick's in Chapter 4's look, at 640x512 and 1280x1024. No
  validation messages. The Archivist's README, and Frederick in looks 2 and 3, only on a sheet drawn by a test program.
- The AROS build links, `aros_lint` 0 ERR. Not run on AROS or the Dell: there the new letters are the first text with blending and `dFdx`.
