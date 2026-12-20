# The Kitty AGENTS.md no longer exists (2026-12-20)

> Source: Kitty Claude Code session, 2026-12-20: filesystem search, `~/.config/opencode/AGENTS.md`,
> `LICENSE`, `Docs/Development/dispatch/`, Opencode's blocker list.
> Collected: 2026-12-20
> Published: 2026-12-20

On 2026-12-20 Opencode listed "AGENTS.md stale against v2" as open blocker #1: "Wrong deps list,
wrong line budget (predates v2 and the 23k engine-cap decision). Referenced by every milestone
process."

What was measured:

- No Kitty AGENTS.md exists on disk. The file belonged to the old design folder, which described
  itself as "not a git repo; the code lives in `repo/`". `~/Work/Kitty` is now the repo itself and
  holds no AGENTS.md. The file survives only as the raw records `2026-10-30-agents-md.md` and
  `2026-11-13-agents-md.md`.
- The only AGENTS.md agents read for Kitty is the global `~/.config/opencode/AGENTS.md`: 3 lines
  (the Fork/Join milestone line and the Basalt/RTX 5070 Ti rule), with no deps list and no line
  budget.
- Of the current M3/M4 dispatch prompts, only `m4a_fork_join_opencode_prompt.md` mentions AGENTS.md.
- The repo's `LICENSE` begins `MIT License`; GDD v3 says "license: open decision D3". The licence
  question stays open.

Owner decision 2026-12-20: mark the "AGENTS.md is stale against v2" item outdated ("Mark it
outdated").
