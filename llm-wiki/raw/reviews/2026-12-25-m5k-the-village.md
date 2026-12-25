# M5k: the hub is a small village (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner asked: "Can we change the hub such, that it's not just a square but a small village with streets etcetera?" Not committed
when written; the owner has not judged the look yet.

- **D317, the map:** `tests/hub/village.hub` has a map of 28 by 17 letters: streets, a square with the Heart, houses, gardens, a
  canal with bridges, a quay. The parser checks it against the walkable grid in `village.room`. Changing the village is
  changing these two files. `hub_v0` stays for the tests only.
- **Places:** the clock on the north street, the shop in the west, the garden gate and the well over the canal, the Heart in the
  square, Fred on the quay (6,13) with his dock on the water. Eight residents.
- **The view** follows Kathy (1.35 units a cell). A house or tree that would cover her sinks as far as needed (`stands`).
- **Depth:** the renderer keeps x + y + 2z from -2 to 32, enough for a room and not for a village. `put` moves every point of it
  half the way to the middle along the line of sight, which changes nothing on the screen. The renderer is unchanged.
- **Captions** have a panel, for there is a village under them.

## Checks

- Eight of nine gates pass on the patch; `hashes` names only the four old splash pictures of M5j, as before.
- Live gates m4g to m4l, m4n to m4p, m5g and m5j pass. m4i and m5j walk new ways; m4i's picture check and m4l's `hub` reference are new.
- Tests: every open cell can be reached, no resident is stuck in 10000 ticks, and from every open cell in every style the picture
  fits the arrays, the depth range and the budget of 4400 triangles (at most 4378; the square had 1806).
- Not tested: the Dell. The hub draws over twice the triangles it did and fills the whole screen, so it will be slower there.
- Limit: a place the player has not been to may be out of sight, and nothing points the way. Kathy starts at the next Core.
