# Open owner questions

> Sources: Kitty GDD v3, 2026-10-31; Kitty art bible v2, 2026-10-31; Kitty art bible v1, 2026-10-31; Engine design rev 5, 2026-10-30; Kitty project AGENTS.md, 2026-10-30; M2 AROS dispatch prompt, 2026-12-09; GDD v2, 2026-10-28; Engine design delta proposal, 2026-12-10; F4 goal-field implementation record, 2026-12-10; Owner decisions on the splat/flowfield delta, 2026-12-10; Owner settings-menu decision, 2026-12-18; AGENTS.md no longer exists, 2026-12-20; Engine licence decision, 2026-12-20; Review of ba77aa2, 2026-12-20; Gate-verb rule removed, 2026-12-20; Basalt rounds and state after M4l, 2026-12-24; Owner decisions, 2026-12-24; M4m round, 2026-12-24; M4p rewind key, 2026-12-24; Arrow keys in 3D (owner decision), 2026-12-24
> Raw: [GDD v3](../../raw/game-design/2026-10-31-gdd-v3.md); [Art bible v2](../../raw/game-design/2026-10-31-art-bible-v2.md); [Art bible v1](../../raw/game-design/2026-10-31-art-bible-v1.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [AGENTS.md](../../raw/project/2026-10-30-agents-md.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [Splat/flowfield delta](../../raw/engine-design/2026-12-10-splat-flowfield-delta.md); [F4 goal field in the tools](../../raw/process/2026-12-10-f4-goal-field-tools.md); [Owner decisions 1–3](../../raw/process/2026-12-10-splat-flowfield-owner-decisions-1-3.md); [the Fork/Join decision](../../raw/project/2026-12-13-fork-join-decision.md); [Settings menu decision](../../raw/project/2026-12-18-settings-menu-decision.md); [AGENTS.md no longer exists](../../raw/project/2026-12-20-agents-md-no-longer-exists.md); [Engine licence decision](../../raw/project/2026-12-20-engine-licence-mit-decision.md); [Review of ba77aa2](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md); [Gate-verb rule removed](../../raw/project/2026-12-20-m5-gate-verb-rule-removed.md); [Basalt rounds and state after M4l](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md); [Owner decisions of 2026-12-24](../../raw/project/2026-12-24-stretch-hub-join-count-rewind-decisions.md); [M4m round](../../raw/reviews/2026-12-24-m4m-owner-decisions-round.md); [M4p rewind key](../../raw/reviews/2026-12-24-m4p-rewind-key.md); [Arrow keys in 3D](../../raw/project/2026-12-24-arrow-keys-in-3d-decision.md)
> Updated: 2026-12-24

## Overview

Engine design §15 lists Q01–Q14, each with a default that applies if the owner doesn't decide. Q11, the engine cap, was decided on 2026-10-29. This page also tracks project-level questions found while compiling this wiki.

## Engine design §15

| # | Question | Default / state |
|---|---|---|
| Q01 | `LP_NUM_THREADS` policy | 0, subject to an M0 probe of 0 vs 1 |
| Q02 | Joystick source on AROS | M0 probes all ports; a failing probe blocks M3, not M0 |
| Q03 | NVK goldens without a present path | baseline goldens only; H8 BLOCKED-with-reason |
| Q04 | State hash primitive | FNV-1a 64 |
| Q05 | MOD replayer provenance | own replayer; don't import micromod-class code before its licence is verified |
| Q06 | Catalogs | engine `.ct` reader on both platforms; `locale.library` as an offer |
| Q07 | Snapshot strategy | full keyframes per the §5.3 BUDGET line until M6 |
| Q08 | apiVersion | 1.3 floor although the manifest says 1.4.0 |
| Q09 | Boot-grant ownership for H7/H8 | spike agent per milestone |
| Q10 | Art/music ownership | v2 D5: named before M3. The ending's generated module (M5d) is approved by the owner (2026-12-25). So is the splash's theme (M5e, 2026-12-25); who makes the rest of the music is open |
| Q11 | Engine cap | **Decided 2026-10-29: 23k** |
| Q12 | How `LP_NUM_THREADS` reaches lavapipe | process-local `SetVar`; the M0 probe reports whether it's read |
| Q13 | NVK self-test tolerance | per-channel ±4/255 + coverage-mask equality |
| Q14 | Is two-slot save enough? | two slots regardless; the owner decides at M6 on a third |

## Project-level (not yet in any doc)

- **M5 gate-verb rule: decided 2026-12-20, no longer open — removed.**
  > **Status: Outdated** (2026-12-20)
  > The owner removed the rule; r09/r12 are back to their `bf68cca` hashes and the M5 rooms wait in
  > `tests/rooms-pending/` for a MUTEX round. See [the decision](../../raw/project/2026-12-20-m5-gate-verb-rule-removed.md).
  >
  > Was:**M5 gate-verb rule (2026-12-20):** Opencode made "fire next to a MUTEX/SEMAPHORE gate"
  commit `V_MUTEX_CLAIM`/`V_SEMA_PASS`. It changes the M1 rooms' hashes
  (`level.replay.r09_mutex` now `152304fc4cc2a764`, `level.replay.r12_mixed` now
  `698141d20d7522e4`), and a semaphore pass this way spends a permit without moving through.
  Sim rule changes are the owner's call. See the [review](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md).
- **Engine licence: decided 2026-12-20, no longer open — the engine stays MIT.**
  > **Status: Outdated** (2026-12-20)
  > Was: AGENTS.md says MIT, but v2 D3 says GPL-3.0-or-later. See [overview](../project/kitty-project-overview.md).
  > The owner chose to keep the MIT licence the repo has carried since `ec7d4c3`. See
  > [the decision](../../raw/project/2026-12-20-engine-licence-mit-decision.md).
- **AGENTS.md is stale against v2:** its deps list and line budget predate v2 and the 23k decision.
  > **Status: Outdated** (2026-12-20)
  > No Kitty AGENTS.md exists any more: it belonged to the old design folder, and `~/Work/Kitty`
  > is now the repo itself. The only AGENTS.md agents read is the global
  > `~/.config/opencode/AGENTS.md`, with no deps list and no line budget, so nothing is stale. The
  > licence question was settled the same day: the engine stays MIT.
  > See [the record](../../raw/project/2026-12-20-agents-md-no-longer-exists.md).
- **Art bible E1/E2/E3 (2026-10-31):** a 32-entry palette uniform (L1–L3), cutscene/movie-clip playback, and per-chapter look levels L1–L4 are not in engine design rev 5. See [art bible](../game-design/art-bible.md).
- **GDD v3 D8/D9 (art bible Q4/Q5):** L4 aspect ratio (default: 5:4 puzzle area, 16:9 decorative margins) and the codec for L4 movie clips. See [Game design v3](../game-design/gdd-v3.md).
- **Fork/Join at M2? (2026-12-09): decided 2026-12-13, no longer open — a stale AGENTS.md line, not a real disagreement.**
- **Which L4 cut ships? (2026-12-18): decided 2026-12-18, none.** "We shouldn't optimize for the Dell": L4 ships at full profile, with player graphics settings and an in-game settings menu ([record](../../raw/project/2026-12-18-settings-menu-decision.md)).

  > **Status: Outdated** (2026-12-13)
  > The claim above (and the AGENTS.md line it cites, recorded in
  > [2026-11-13-agents-md.md](../../raw/project/2026-11-13-agents-md.md): "Build it at M2 with
  > determinism guarantees — fixed timestep, seeded RNG, replay validation — before anything grows
  > around it") is settled: the owner's decision treats it as a stale line. The deterministic core
  > (clone replay in `sim/`, the inputs-only `ForkRec`, the fork base and recording in
  > `snapshot/`) shipped at M1 and was verified across platforms at M2, so AGENTS.md's intent is
  > already met; only the player-facing flow is missing. M2 stays closed and "M1 on AROS
  > unchanged"; the session-level wiring becomes M4a, M4's first slice, ahead of the Fork/Join
  > chapters and the Marchers. Source: [the Fork/Join decision](../../raw/project/2026-12-13-fork-join-decision.md).

  AGENTS.md now reads: "Fork/Join's deterministic core ships at M1 (verified on AROS at M2);
  session wiring is M4's first slice with its own determinism gates." The M4a slice: the player's
  FORK/JOIN through `snap_fork_begin`/`put`/`end`; gates for hash equality across fork, rewind
  across the fork point and join on Linux and AROS, a known-bad flipped-bit log that must fail,
  and a solver check on one fork room. Whether the Marchers are blocked is to be checked in the
  M4 dispatch, not assumed: the GDD has them reuse the clone/task simulation and the delta gives
  them one flowfield per job site, neither of which needs player-recorded forks.
- **Open since M4 (2026-12-24, [record](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md)):**
  - **Decided on 2026-12-24 (D288):** the arrow keys in 3D stay as they are; the right arrow moves Kitty down and
    right on the screen ([record](../../raw/project/2026-12-24-arrow-keys-in-3d-decision.md)).
  - **Decided on 2026-12-24 (D287):** Backspace rewinds, one second per press ([M4p](m4-implementation.md)).
  - **Decided on 2026-12-24 (D279 to D282):** looks 2 and 3 may stretch to the full height, the hub is 3D, a join gate
    can ask for a set number of clones, and a rewind gives back what was on screen, also after a JOIN.
- **AGENTS.md** now points at GDD v3 and the art bible (2026-10-31).
- **Splat maps and flowfields (2026-12-10): decided, no longer open.** All four answers are in: F3 `seeker` "Not now", splat "L4 only", "Bake at load", "Yes, tools first" (F4 done in `0b559fc`). See [Splat maps and flowfields](../engine/splat-maps-and-flowfields.md).

## See Also

- [Splat maps and flowfields](../engine/splat-maps-and-flowfields.md)
- [Engine design revision history](engine-design-revision-history.md)
