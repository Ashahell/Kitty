# M1 wrap-up: operational findings

> Source: OpenCode session in `~/Work/Kitty/repo`, 2026-12-09 (after the M1 commits)
> Collected: 2026-12-09
> Published: 2026-12-09

# Findings after the M1 host commits (`2b8f2f8`, `6099fa5`)

## 1. The host has no git identity

The first commit attempt failed with `Author identity unknown … got 'miller@frostmourne.(none)'`.
There is no global `user.name`/`user.email` on this machine. The repo now has them set locally to
match the upstream history (`Ashahell <peterjmolenaar@gmail.com>`, taken from
`git log -1 --format='%an <%ae>'`). Any future dispatch that commits must either rely on the
local config or set it explicitly.

## 2. The wiki evidence checker's suspects are a known false-positive shape

`scripts/check_evidence.py` (karpathy-llm-wiki skill) reports **19 fidelity suspects, 0 evidence
errors, 0 unreferenced raw files**. Every suspect is a sentence whose high-signal literal was a
backticked identifier (`World`, `ForkRec`, `AHI_NO_UNIT`, …) that the checker strips before
grepping, so the literal never matches its raw. The pre-existing articles show the same shape
(`audio.md`, `renderer.md`, `saves-and-settings.md`), so the count is baseline behaviour, not new
drift. No article was changed in response; the log records the run.

## 3. The AROS v1 toolchain path is exported but absent on this host

`AROS_ABI=v1 . ~/Work/projects/Vulkan4Aros/scripts/aros_build_env.sh` exports
`AROS_CXX=…/src/abi/v1/toolchain-core-x86_64/x86_64-aros-g++` (clang 20.1.0 per the M0b prompts),
but **that directory does not exist** here. The repo-root
`~/Work/projects/Vulkan4Aros/toolchain-core-x86_64/` exists and holds binutils
(`x86_64-aros-ld`, `-objdump`, `-readelf`, `-collect-aros`, …) plus the `x86_64-aros` sysroot,
but no gcc/g++. The M0b prompts' note that the script "re-execs into WSL, where the toolchain
lives" is the accurate description: the cross-compile of the four new M1 modules is a lane job,
full stop. Sharpened from the earlier session record's wording.

## 4. State at wrap

`main` is at `6099fa5`, tree clean, `origin/main` behind by two commits (M1 + the wiki hash pin).
M2 (the AROS half of M1) is next: lane dispatch, boot grant, H7 hash-equality on the guest.