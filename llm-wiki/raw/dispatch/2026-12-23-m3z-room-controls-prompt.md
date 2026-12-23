# M3z dispatch prompt: room controls (jump, Forbid, mutex doors, requesters)

> Source: Docs/Development/dispatch/m3z_room_controls_opencode_prompt.md and m3z_room_controls_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "dispatch the next most logical task to Opencode, same rules". Six of the 22 rooms
could not be won from the keys, because no gesture commits their verbs.

## Owner decisions (2026-12-23)

- **Forbid:** "Hold fire anywhere (Recommended)": hold for half a second and everything freezes until
  fire is let go; in rooms without a Fork gate, where a hold means FORK. The other choice was the GDD's
  keyboard node, which no room has.
- **Requester:** "Left/right picks, fire confirms (Recommended)", Retry selected first.

Chosen in the session, not by the owner: a press beside a plain mutex door claims it; any other press
jumps (the GDD's "Tap fire = jump"); a frozen room gets a border.

## What the prototype found (6d9b28b, about 110 lines)

- All six rooms are won by keys alone, tick by tick. r03, r06 and r11 end at their committed replay's
  hash. In the real windowed loop with injected keys, r03, r09, r10, r11 and r12 were won; r06 was not
  (the injected timing met the patrol), so r06 is checked tick by tick only.
- **r10_requester was wrong:** its Cancel walled cell 6,1, between the door and the goal, so only
  V_REQUESTER_RETRY won, and in the sim that verb just opens the door. The GDD says Retry resets the room
  and Cancel closes something behind you. The seal moves to 2,1 and the solver no longer offers Retry.
- That changes the logs and hashes of r10_requester, r12_mixed and all_verbs. With the prototype, the
  standard gates and the round's own gate gave `CENSUS gates=10 pass=8 fails=2 blocked=0`; the two fails
  are `hashes` and `replays`, on exactly those three. The reviewer regenerates them.
- Build trap: some test objects do not list `session.h` as a dependency. After a change to `Session`,
  t-fuzz fails with `FAIL rewind` lines until `build/` is rebuilt.

## Launch

`tools/h2/h2_dispatch_launch.sh --out build/m3z-run --ref 6d9b28b --model nvidia/qwen/qwen4-35b-a3b`,
started 2026-12-23 at about 11:17, limit 3 hours.

## The prompt as dispatched

# opencode prompt: Kitty, **M3z** (room controls: jump, Forbid, mutex doors and requesters from the keys) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M3z (host only). r03, r06, r09, r10, r11 and r12 cannot be won from the keys: no key or
           gesture commits JUMP, FORBID_HOLD, MUTEX_CLAIM or a requester's choice.
    OWNER DECISIONS (2026-12-23): Forbid is "hold fire anywhere"; the requester is "left/right
           picks, fire confirms", with Retry selected first.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance. Never the NVIDIA or the RADV driver.
    WRITE: ~/Work/Kitty/ at 6d9b28b, only: src/session/session.h, src/session/session.cpp,
           src/ui/menu.h, src/ui/menu.cpp, src/roomview/roomview.cpp (one line, D247),
           src/app/main.cpp, tools/solve.cpp and tests/rooms/r10_requester.room (D248 only),
           tests/t-session.cpp, tests/t-menu.cpp, tests/t-roomview.cpp. Anything else goes under
           build/m3z/.
    DO NOT EDIT: everything else, in particular src/sim/, src/snapshot/, src/input/, src/render/,
           tests/replays/, tests/gates/, tests/t-fuzz.cpp, Makefile, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- Use all relevant skills: `karpathy-guidelines` and `karpathy-llm-wiki`. `aros-development` and
  `aros-architecture` only if you touch AROS code; this round should not.
- Consult the Kitty wiki (`llm-wiki/wiki/index.md`; the M3v to M3y sections of
  `wiki/process/m3-implementation.md`; the verb table and section 5.2 of
  `llm-wiki/raw/game-design/2026-10-31-gdd-v3.md`). The Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`) and its audit script
  (`scripts/aros_audit.sh`, read-only) are not needed: nothing here touches that repo.
  Research on the internet only if these fall short.
- Read at most 15 minutes before the first edit: `src/session/session.{h,cpp}`; `tick`,
  `move_actor` and `verb_commit` in `src/sim/sim.cpp`; `render_room`, `room_step`, `room_reset`
  and the `--room` part of `run_engine` in `src/app/main.cpp`; `src/ui/menu.{h,cpp}`.
- One small working step at a time. The session can end at any moment; what is on disk counts.
- **After every change to a header**, run `rm -rf build/tests build/linux/obj build/tools/obj` once
  before the next build. Some test objects don't list `session.h` as a dependency, so a changed
  `Session` otherwise makes t-fuzz fail with `FAIL rewind` lines that mean nothing.
- **Quick check, after each step:** `make -s -j8 linux tools tests && build/tools/kitty-lint src &&
  build/tests/t-session && build/tests/t-menu && build/tests/t-roomview && build/tests/t-fuzz`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a
  space (L7). No `static Type name;` in `src/` (L5).

## Facts (measured at 6d9b28b, on a throw-away prototype of this design: about 110 lines)

| Fact | Measured |
|---|---|
| Boundary | A log's verb commits right after its line's tick. So do these gestures. |
| Same end | With the gestures on, r03, r06 and r11 end by keys alone at their committed replay's hash. |
| Keys that win | r03 `E*16 -!*1 E*24`; r06 `-*15 E*8 -!*25 E!*32 N!*16 E!*32`; r09 `E*16 -!*1 E*24`; r10 `E*24 -*1 E*1 -!*1 E*32`; r11 `-!*25 E!*40 N!*16 E!*48`; r12 `E*32 -*1 E*1 -!*1 E*24 -!*1 E*16` (direction, `!` = fire down, `*` ticks). With the gestures off none of these wins. |
| r10 today | Its Cancel walls cell 6,1, between the door and the goal, so only `V_REQUESTER_RETRY` wins, which in the sim just opens the door. The GDD says Retry resets the room and Cancel "closes something behind you". |
| Solver | It offers Retry first, so the logs of r10, r12 and `tests/replays/all_verbs` use it. |
| `Session::prev_fire` | The last tick's fire. `fire_spent` (D227) is cleared by the first fire-up line; it already keeps one hold from doing two things. |
| `UiFrame` | `room_frame` makes rects only; `frame_rect` and `frame_text` in `menu.cpp` can then be appended, rects first. |

## Design (D244 to D248: implement exactly; the gate reads these names)

**D244: live play.** `Session` gets `u32 play, prev_dir, req_open, req_sel, retry`. `play` is 0 after
`session_init` and is not changed by `session_load_room`, which clears the other four. The engine
sets `play = 1` in room mode without `--room-log`; with a log it stays 0, because the log carries
its verbs. With `play` 0 nothing in this module behaves differently from today: every replay, hash
and t-fuzz play is unchanged. The gestures run in `session_tick`, after `tick` and the keyframe,
only while `play` is 1, no recording is open, the room has no forkjoin gate (there a hold is FORK),
and the World is not won or lost. A press is fire down on this line and up on the one before.

**D245: fire.** In this order, when no dialog is open (D246):
1. A press on a pedestal cell (`K_PEDESTAL`, `pad[2..9]`): nothing. The sim's lock step took it.
2. A press beside (N, E, S, W, in that order) a mutex gate with `holders == 0` that no pedestal
   drives (`pad[2 + g].kind != K_PEDESTAL`): `verb_commit(V_MUTEX_CLAIM, g)` and `fire_spent = 1`.
3. Any other press: `verb_commit(V_JUMP, 0)`.
4. No press, `in.fire_hold >= PIE_HOLD_TICKS`, not `fire_spent`, not frozen:
   `verb_commit(V_FORBID_HOLD, 0)`. Letting go thaws; the sim does that already.

**D246: the requester.** `req_open` is 1 + the index of the requester in Kitty's cell that is
`REQ_OPEN` and not `REQ_RESOLVED`, else 0.
- On the tick it opens: `req_sel = 0` (Retry), `fire_spent = 1` if fire is down, nothing else. So a
  press on that tick, or a fire held into the door, confirms nothing.
- While it is open: a direction that was up on the line before (`prev_dir`) selects: W Retry (0),
  E Cancel (1). A held direction moves nothing. Then a press confirms, with `fire_spent = 1`:
  Retry sets `retry = 1`; Cancel commits `V_REQUESTER_CANCEL` and clears `req_open`. No jump, no
  claim and no Forbid while it is open.
- `void requester_frame(u32 sel, UiFrame* out)` in `src/ui/menu.{h,cpp}` appends the dialog to a
  frame that holds rects only; it does nothing when `nquad != nrect` or `nquad + REQ_QUADS >
  UI_QUAD_MAX` (`constexpr u32 REQ_QUADS = 32`). Edge rect 72,194 to 248,242; panel rect 74,196 to
  246,240; highlight 72 wide from x 84 (Retry) or 164 (Cancel), y 218 to 234; texts "System
  Request" at 104,202, "Retry" at 100,222, "Cancel" at 176,222, the selected one in the panel
  colour, the rest in the text colour. `render_room` calls it after `room_frame` when
  `req_open != 0`. The engine's refusal check (`reason=quads`) adds `REQ_QUADS` for a room that has
  a requester.

**D247: starting again, and seeing the freeze.** `void session_restart(Session&, const RoomBin&)`:
`session_init` and `session_load_room`, keeping `play`, `in.dir` and `in.fire`, with
`prev_dir = in.dir`, `prev_fire = in.fire` and `fire_spent = in.fire`, so a key held across it does
nothing until it is let go. `room_reset` uses it in place of the two calls. `room_step` calls
`room_reset` after `session_tick` when `retry` is 1, so Retry logs `room_retry n=` like R does.
In `roomview.cpp`, `draw_border` gets one more case after `recording`: palette 11 while
`w.tasks.frozen`.

**D248: Retry is never a solution.** `legal_macros` in `tools/solve.cpp` no longer offers
`V_REQUESTER_RETRY`. In `r10_requester.room` the seal becomes `cancel-seals=2,1`, behind Kitty, and
the header comment says what Retry and Cancel do. PAR stays 96 1 0; the solver then reports r10 in
81 ticks, r12 in 122, all_verbs in 188. `V_REQUESTER_RETRY` stays as it is in the sim. The logs
and hashes of r10, r12 and all_verbs change with this; that is intended. Don't regenerate them:
the reviewer does, and the `hashes` and `replays` gates will report exactly those three.

## Tests to write

- `t-session`: each of the six rooms won by the keys above with `play` 1, and not with `play` 0;
  each rule of D245 and D246, the opening tick and the held direction included; the claiming or
  confirming press, held on for 40 ticks, does not freeze; 24 ticks don't freeze, 25 do, letting go
  thaws; a forkjoin room (r21) has none of these; `session_restart` with fire and a direction down.
  For r24_lock: a press on the pedestal takes the lock and does not jump.
- `t-menu`: `requester_frame` after a frame with some rects: rects stay before glyphs, at most
  `REQ_QUADS` added, the highlight moves with `sel`; a nearly full frame and one with glyphs are
  left alone.
- `t-roomview`: a frozen World has the border in palette 11, a won one still in 6.
- Large objects (Session, World, RoomSource) go in `static` storage, not on the stack.

## Report (`build/m3z/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.
4. Skills, wiki pages and web pages used, one line each.
