# M5n: the town after Chapter 4 in detail (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner on M5m: "Keep it after chapter 4. but we feel the town design including the foilage is too blocky, after chaper 4 it can look more
like a modern AAA game". So the last style stays behind Chapter 4 (decided). Not committed when written; the owner has not judged this one yet.

- **D320, the last style of the village in detail** (`src/roomiso/town_fine.h`): broad trees and firs with leaves that sway, round hedges, grass
  and flowers with petals; houses with bent roofs, ridge tiles, timber or corner stones, shutters, flower boxes, ivy and chimneys; a clock tower
  whose hands go round, a shop with a striped awning, a round well, a stone arch; arched bridges, a boat, a dock of planks. Kathy, Fred and the
  Nybbles are round here too.
- **Light:** every vertex can carry a normal (two unused bytes; 0 = the face's own, so all other scenes keep their pictures). Soft shadows on the
  ground, worked out once per village. Light through the leaves, a sky light, a little shine. `at.w` is 3 in this village.
- **Picture size:** `data/look/town.klook` has 1280x1024. It is used on a graphics card, or when `LP_NUM_THREADS` is 4 or more. With one thread,
  the engine's default (Q01), the same shapes are drawn at look 4's 640x512.
- **The reduced resolution setting** keeps the plain village of M5m. Styles 1 to 3 are unchanged.

## Checks

- t-roomiso draws it from every open cell: at most 28658 triangles and 57316 vertices. The art bible's 17000 for look 4 does not hold here; the
  test's limit is 31000, and the 16-bit indices end at 65535 vertices. Grass is left out first when a view gets too full.
- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j. Live gates m4g to m4l, m4n to m4p, m5g and m5j pass.
- Speed on this computer, software renderer, standing still: one thread 42 frames a second at 640x512 and 18 at 1280x1024; four threads about 50
  at 1280x1024. The game's clock lost at most one tick.
- It compiles for AROS and passes the lint, but has not run there, neither in a guest nor on the Dell.
