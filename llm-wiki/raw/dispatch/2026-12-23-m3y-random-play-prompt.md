# M3y dispatch prompt: random play (t-fuzz)

> Source: Docs/Development/dispatch/m3y_random_play_opencode_prompt.md and m3y_random_play_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "is there anything we can dispatch to basalt/harness2/qwen4?" and put the RTX 5070 Ti
on the `nvidia` driver for it. The round is CPU-only and runs beside M3x: it writes only
`tests/t-fuzz.cpp` and the Makefile, which M3x does not touch.

## Why this task

Defects that passed every hand-written test: the one-fork shortcut of r22 and r33, the clones that
could not use pedestals in play, and the quad bound that a cancelled requester breaks.

## What the prototype found (3a4d6b3, 20,000 plays of each of the 22 rooms, 65 s)

- **Rewind after a JOIN is wrong.** `restore_to_tick` (`src/snapshot/snapshot.cpp:88`) replays only
  the World's own input log; the join and the clones' recorded lines are not in it. Between 2,943 and
  3,815 of the 20,000 plays in each forkjoin room rewound to a wrong World. Without a joined clone: none.
  Not reachable in play today, because a room with a forkjoin gate does not offer the pie's rewind.
  No rule for the fix is decided.
- **The solver's minimum is not always the shortest.** r04_patrol can be won in 95 lines (its log has
  101, its PAR is 112), r26_clone_lock in 125 (log and PAR 126). The solver moves in whole cells.
- **Clean:** two runs of the same lines never differed, nobody stood in a wall, no frame went over
  `room_quads_max`, no lock had a holder that was never spawned.

## Launch

`tools/h2/h2_dispatch_launch.sh --out build/m3y-run --ref 3a4d6b3 --model basalt/qwen4`, started
2026-12-23 at about 09:27, limit 3 hours. The first Kitty round on the local Basalt server (started in
a terminal tab of its own with Vulkan4AROS `scripts/basalt_serve.sh`; about 295 tokens per second).
Kitty's launcher got its `basalt/*` case for this, with `tools/h2/opencode-basalt.json`, both taken
from Vulkan4AROS; not committed when this record was written.

The round's own gate runs the suite twice, with more plays and another seed, and against five broken
copies of the code. The prototype caught all five.

## The prompt as dispatched

# opencode prompt: Kitty, **M3y** (t-fuzz: random play checks the rules of every room) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M3y (host only, CPU only). Three defects of the last days passed every hand-written
           test and were found by accident. This round adds a test that plays at random.
    BOOTS GRANTED: 0
    GPU: none. Create no Vulkan instance in this round. The model you run on holds the only
           NVIDIA card.
    WRITE: ~/Work/Kitty/ at 3a4d6b3, only: tests/t-fuzz.cpp (created here) and Makefile (additive:
           this test). Anything else goes under build/m3y/.
    DO NOT EDIT: everything else, in particular src/ (all of it: another round, M3x, has unlanded
           changes there), tools/, every existing test, tests/rooms/, tests/replays/,
           tests/gates/, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode, basalt), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report. **A defect this test finds in `src/`
is reported, never fixed here.**

## How to work

- Use all relevant skills: `karpathy-guidelines` and `karpathy-llm-wiki`. No AROS binary is built.
- Consult the Kitty wiki (`llm-wiki/wiki/index.md`; the M3u to M3w sections of
  `wiki/process/m3-implementation.md`). The Vulkan4AROS wiki and its audit script
  (`scripts/aros_audit.sh`) are not needed: nothing here touches Vulkan or AROS. Research on the
  internet only if these fall short.
- Read at most 20 minutes before the first edit: `src/session/session.{h,cpp}`;
  `src/include/sim_types.h`; `restore_to_tick` in `src/snapshot/snapshot.cpp`;
  `src/roomview/roomview.h`; `tests/t-roomview.cpp` (the style, and how a room is loaded and a
  `.krpl` replayed); in the Makefile the four places that name `t-roomview`.
- One small working step at a time. The session can end at any moment; what is on disk counts.
- **Quick check, after each step:** `make -s build/tests/t-fuzz && time build/tests/t-fuzz`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. Large objects (Session is 234 KB) go in `static` arrays.

## Facts (measured at 3a4d6b3 on a throw-away prototype)

| Fact | Measured |
|---|---|
| Speed | 200 plays of each of the 22 rooms: 0.65 s; 20,000 of each: 65 s. |
| Clean today | In 20,000 plays per room: no difference between two runs of the same lines, nobody in a wall, no frame over `room_quads_max`, no lock with a holder that was never spawned. |
| The log | `tests/replays/<room>.krpl` holds 4 bytes a tick: dir, fire, verb, arg. Verbs 5 and 6 are FORK and JOIN, which the session makes from the fire line itself. r03, r06, r09, r10, r11 and r12 have other verbs and cannot be won from keys alone. |
| Shorter wins | Changing the committed solutions a little beats them: r04_patrol in 95 lines (its log has 101), r26_clone_lock in 125 (126). The solver moves in whole cells, so this is no failure of the rules. |
| Rewind, no clone joined | After `session_rewind(s, t)` the World equals the one the session had at tick t. It returns false when no keyframe at or before t is in the ring (every t below 25, for one); the World is then something else, by design. |
| **Known defect: rewind after a JOIN** | `restore_to_tick` replays only the World's own input log. The join and the clones' recorded lines are not in it, so once a clone has joined the rewound World can be wrong: 2,900 to 3,800 of 20,000 plays in each forkjoin room. No rule for the fix is decided. |

## Design (D241 to D243: implement exactly)

**D241: `tests/t-fuzz.cpp`.** For each room of `tests/rooms/` (named in a table), N plays (default
300). Options: `--plays N`, `--seed S`, `--room NAME`, `--play K` (only that play). Every play has
its own generator state, made from the seed, the room's index and the play's index with
`splitmix64`, then `xorshift64star` (`sim_types.h`), so a play can be repeated alone. No other
source of chance, no time, no address.

- Even plays: 600 lines made from pieces: a direction held for 1 to 4 cells of 8 ticks, now and
  then one tick short; nothing for 1 to 12 ticks; a tap of 1 to 3 ticks and its release; a hold of
  25 to 30 ticks. Directions are most of them, about 7 in 10.
- Odd plays, in rooms that can be won from keys: the committed log with 1 to 4 changes, each one a
  run of 1 to 9 lines removed or one line repeated 1 to 9 times. In the other rooms: as even plays.
- The lines go through `session_tick_line`. No verb is committed by the test. A play ends at the
  last line, a win or a loss.

**D242: what is checked**, after every line unless it says otherwise:

1. *wall*: Kitty and every active clone stand in the room, on no wall (`sim_wall_at`).
2. *holder*: a pedestal (`pad[2 + g]`, `K_PEDESTAL`) is free, Kitty's, or belongs to a clone slot
   that has been spawned (`length != 0`); a mutex gate that has a pedestal is open exactly while
   the pedestal is held. Read `lock_step` for the order in which the two change.
3. *bound*: `room_frame` succeeds with at most `room_quads_max` quads, taken before the first line.
4. *same* (at the end): a second session fed the same lines has the same `hash_state`.
5. *rewind* (at the end, only when no clone has joined): a rewind to a random earlier tick, at most
   400 back, gives the `hash_state` of that tick; a refusal is counted, not failed. Skipped plays
   are counted too, and a comment names the known defect.

The first failure of each check in a room prints
`FAIL <check> room=<name> seed=<S> play=<K> line=<i> <what was seen>`; later ones are only counted.

**D243: the output.** One line per room:
`fuzz room=<name> plays=<n> wins=<n> losses=<n> joins=<n> rewinds=<n> refused=<n> skipped=<n> best=<lines or ->`.
A win in fewer lines than the committed log prints, once per room and for the best one,
`shorter room=<name> lines=<n> log=<n> seed=<S> play=<K>`: news, not a failure. The end is
`t-fuzz checks=<n> fails=<n>` and `PASS t-fuzz` or `FAIL t-fuzz`, rc 0 or 1. No `HASH` lines.

**Makefile:** t-fuzz joins `TESTS`, the `test` loop and `test-ubsan` (there with `--plays 60`), the
way `t-roomview` does, linked from `build/tests/t-fuzz.o`, the same objects in `build/tests/obj/`
and `room_parse.o`.

After the suite is in place, run it once with `--plays 20000` (about a minute or two) and put
every `FAIL` and `shorter` line in the report.

## What the round's own gate does afterwards

It runs the suite twice (identical output, at most 10 s), with `--plays 3000 --seed 77`, and against
five broken copies of the code: walls ignored, a wrong lock holder, a World that drifts between
runs, a rewind one tick short, a bound too low. Each must give a `FAIL` line in the form above.

## Report (`build/m3y/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. What the long run found: each `FAIL` and `shorter` line, and for a `FAIL` the cause in `src/`
   with file and line, if you know it.
4. Skills, wiki pages and web pages used, one line each.
