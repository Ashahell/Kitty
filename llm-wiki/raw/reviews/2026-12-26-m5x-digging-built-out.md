# M5x: the digging game built out

> Source: this session, 2026-12-26, after the owner played M5w and said: "It's fun, build it out / I add sounds and more levels; room 12 keeps its current fight for now"
> Collected: 2026-12-26
> Published: Unknown

- The owner's run of [M5w](2026-12-26-m5w-digging-rough-version.md): all four levels won at the first try, three of nine lives left. Lives lost: 1, 3, 0
  and 2. The guards were the easiest level, the boss took 35 s on the level's clock, by three hits; more bytes were taken than needed.
- **D348:** seven levels (`kitty --dig N`, 1 to 7): Free bytes, The guards, Rolling blocks, The leak, The exchange, Everything at once, Level Seven.
  - Guards now take 12 ticks a cell (16 before), and that level has a fourth one and comes second.
  - The leak: memory that grows over memory and empty cells (every 64 ticks, 40 from 8 cells, 24 from 16). Shut in, it turns into free bytes; above 45 cells into blocks.
  - The exchange: a block that falls on it comes out below as a free byte, on the lowest free cell.
  - Every byte of a level gives a life back, once a level, never above nine. Meant to pay cycles later.
  - Level Seven has a second half. Three hits, or shutting it in at home, now end the first: it breaks out, all inner walls turn to memory and it
    digs itself (6 ticks more a cell). Then three more hits, or its eight bytes and out. With fewer than five blocks left a new one appears in the top row every 4 s.
  - R (the level again) works on the last life too and then gives nine new ones; before, neither key did anything there.
- **D349:** sounds: `sfx_play` / `sfx_mix` in `src/audio/audio.cpp`, four voices of square, triangle or noise over the music, whole numbers only. Fifteen
  sounds, a table in `main.cpp`. They wait for the queued music, so about 80 ms late at most. Only the digging game uses them.
- Checks: a search found a winning run of every level and both endings of the boss; they are in `tests/t-dig.cpp`. Sounds: `tests/t-modplay.cpp`.
  Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell.
- Not played by hand yet; the sounds have not been heard by anybody. Still Chapter 1's colours, borrowed music, nothing saved, no way in from the village.
