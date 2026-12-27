#!/bin/bash
# h2_dispatch_launch.sh - launch a Harness² dispatch for OpenCode against the Kitty repository.
# Kitty's copy of Vulkan4AROS scripts/h2_dispatch_launch.sh (5089788d), with Kitty's harness tree.
#
#   tools/h2/h2_dispatch_launch.sh --task FILE --out DIR [--ref REV] [--model PROVIDER/MODEL]
#                                  [--secs N] [--max-chars N] [--no-gates] [--dry-run] [-- extra h2dispatch.sh options]
#
# Takes: a dispatch brief (Docs/Development/dispatch/*_opencode_prompt.md) and an output
#   directory, which must sit under this repo's git-ignored build/ (a session scratch folder can
#   be wiped, and with it the only copy of a run's patch).
# Does:
#   1. builds a fresh harness tree in /tmp/opencode/h2tree-<out dir name>: tools/h2/h2tree/*.md
#      plus the skills in $H2_SKILLS (default: aros-development aros-audit karpathy-guidelines
#      karpathy-llm-wiki) copied from ~/.claude/skills;
#   2. for an nvidia/* model, finds the API key: $NVIDIA_API_KEY if set, else OpenCode's own
#      stored credential (`opencode auth login nvidia`, in its opencode.db), else a hidden prompt.
#      The key is never printed. h2dispatch's sandbox hides OpenCode's data directory and clears
#      the environment, so the key has to be read here and handed in with --env;
#   3. runs ~/Work/Opencode/tools/h2/h2dispatch.sh (override with $H2DISPATCH) with
#      --repo <this repo> --ref REV --tree <tree> --task FILE --out DIR --copy Docs, plus
#      --harvest build/<round> when the extra options do not name one.
#      for a basalt/* model (the local Basalt server), checks $BASALT_URL/health (default
#      http://127.0.0.1:8080) and hands in OPENCODE_CONFIG pointing at tools/h2/opencode-basalt.json
#      (override with $H2_BASALT_CONFIG). Basalt holds the RTX 5070 Ti: use it only for rounds that
#      need no GPU graphics; lavapipe is fine;
#      h2run's max=N (--max-chars, default 4000000) keeps the whole trajectory; its own default cuts
#      it at 100000 characters;
#   4. writes DIR/stop_report.txt, the evidence for why the run ended: exit code, h2run's last
#      lines, the patch's files, the trajectory's end, and the Basalt server's last completions
#      when $BASALT_LOG names its log (end=length = a reply cut at the output cap). It also holds
#      the AROS guard's verdict on changes.patch (archguard.py --report, read with the run's
#      report.md): an ERROR there means the patch is not ready to merge;
#   5. runs tools/gates.sh on the run's changes.patch, in the same sandbox, also after a timeout:
#      the model writes code, this script checks it, and no tokens go into gates. A script
#      <round>_gates.sh beside the brief <round>_opencode_prompt.md runs as this round's own
#      gate. Results: DIR/gates/census.txt. --no-gates leaves this out.
#   --dry-run does step 1, prints the h2dispatch command, and stops (no key is read).
# Writes: DIR/ (changes.patch, status.txt, trajectory.txt, h2run.log, ...), as h2dispatch does.
# Defaults: --ref HEAD, --model nvidia/stepfun-ai/step-5-preview, --secs 10800.
#   --model basalt/glimmer only when the owner's request names Basalt (owner, 2026-12-24): it takes
#   the place of basalt/qwen4 there, not of the remote default, until it is proven better.
set -eu
K=$(cd "$(dirname "$0")/../.." && pwd)
H2DISPATCH=${H2DISPATCH:-$HOME/Work/Opencode/tools/h2/h2dispatch.sh}
SKILLS=${H2_SKILLS:-aros-development aros-architecture aros-audit karpathy-guidelines karpathy-llm-wiki}
task= out= ref=HEAD model=nvidia/stepfun-ai/step-5-preview secs=10800 maxc=4000000 dry=0 gates=1
die() { echo "h2_dispatch_launch: $*" >&2; exit 2; }
while [ $# -gt 0 ]; do
    case $1 in
        --task)    task=$2;  shift 2 ;;
        --out)     out=$2;   shift 2 ;;
        --ref)     ref=$2;   shift 2 ;;
        --model)   model=$2; shift 2 ;;
        --secs)    secs=$2;  shift 2 ;;
        --max-chars) maxc=$2; shift 2 ;;
        --no-gates) gates=0; shift ;;
        --dry-run) dry=1;    shift ;;
        --) shift; break ;;
        *) die "unknown option $1 (see the header)" ;;
    esac
done
[ -n "$task" ] && [ -n "$out" ] || die "--task and --out are required"
[ -r "$task" ] || die "no task file $task"
task=$(cd "$(dirname "$task")" && pwd)/$(basename "$task")
out=$(realpath -m "$out")
case $out/ in "$K"/build/*) ;; *) die "--out must be under $K/build/ (git-ignored, durable)";; esac
[ -x "$H2DISPATCH" ] || die "no h2dispatch.sh at $H2DISPATCH"
[ -d "$K/Docs" ] || die "no $K/Docs (aros-env.sh and the dispatch prompts live there)"
ref=$(git -C "$K" rev-parse --verify "$ref^{commit}") || die "bad --ref"

# the round's build directory: --harvest build/<round>, unless the caller named one
extra=("$@")
case " ${extra[*]-} " in
    *" --harvest "*) ;;
    *) round=$(sed -n 's/.*build\/\(m[0-9][0-9a-z.]*\)\/.*/\1/p' "$task" | head -1)
       [ -n "$round" ] || die "cannot find the round's build/<round>/ in $task; pass -- --harvest build/<round>"
       extra+=(--harvest "build/$round") ;;
esac

T=/tmp/opencode/h2tree-$(basename "$out")
rm -rf "$T" && mkdir -p "$T/skills"
cp "$K"/tools/h2/h2tree/*.md "$T/"
for s in $SKILLS; do
    [ -d "$HOME/.claude/skills/$s" ] || die "no skill $s in ~/.claude/skills"
    cp -r "$HOME/.claude/skills/$s" "$T/skills/"
done
# The AROS architecture guardrails are never optional, even with a custom H2_SKILLS (2026-12-22,
# after AROS PR #2868; Vulkan4AROS tools/archguard). h2dispatch.sh refuses an AROS run without a
# current copy.
if [ ! -d "$T/skills/aros-architecture" ]; then
    [ -d "$HOME/.claude/skills/aros-architecture" ] \
        || die "no aros-architecture skill in ~/.claude/skills (run Vulkan4AROS tools/archguard/install.sh)"
    cp -r "$HOME/.claude/skills/aros-architecture" "$T/skills/"
fi

cmd=("$H2DISPATCH" --repo "$K" --ref "$ref" --tree "$T" --task "$task" --out "$out" --copy Docs)
if [ "$dry" = 1 ]; then
    echo "h2_dispatch_launch: dry run; tree $T ($(ls "$T" | tr '\n' ' ')skills: $(ls "$T/skills" | tr '\n' ' '))"
    echo "would run: ${cmd[*]} ${extra[*]} [--env NVIDIA_API_KEY for nvidia/*] -- model=$model secs=$secs max=$maxc"
    exit 0
fi

envargs=()
case $model in
    nvidia/*)
        if [ -z "${NVIDIA_API_KEY:-}" ]; then
            db=${XDG_DATA_HOME:-$HOME/.local/share}/opencode/opencode.db
            if [ -r "$db" ] && command -v sqlite3 >/dev/null && command -v jq >/dev/null; then
                NVIDIA_API_KEY=$(sqlite3 -readonly "$db" \
                    "select value from credential where integration_id='nvidia' and active=1 order by time_updated desc limit 1;" \
                    2>/dev/null | jq -r '.key // empty' 2>/dev/null) || NVIDIA_API_KEY=
                [ -n "$NVIDIA_API_KEY" ] && echo "NVIDIA_API_KEY: from OpenCode's stored credential"
            fi
        fi
        if [ -z "${NVIDIA_API_KEY:-}" ]; then
            read -r -s -p "NVIDIA_API_KEY (not echoed): " NVIDIA_API_KEY; echo
        fi
        [ -n "$NVIDIA_API_KEY" ] || die "no NVIDIA_API_KEY; stopping"
        export NVIDIA_API_KEY
        envargs=(--env NVIDIA_API_KEY)
        ;;
    basalt/*)
        # a local Basalt server (OpenAI-compatible) must already be serving the model
        BASALT_URL=${BASALT_URL:-http://127.0.0.1:8080}
        curl -sf "$BASALT_URL/health" >/dev/null \
            || die "no Basalt server at $BASALT_URL (start, in a terminal of its own: bash ~/Work/projects/Vulkan4Aros/scripts/basalt_serve.sh LOGFILE)"
        # Basalt answers under any name, so a server left from another model would do the work unnoticed
        curl -sf "$BASALT_URL/v1/models" | grep -q "\"${model#basalt/}\"" \
            || die "the server at $BASALT_URL does not serve ${model#basalt/} (start: BASALT_MODEL=${model#basalt/} bash ~/Work/projects/Vulkan4Aros/scripts/basalt_serve.sh LOGFILE)"
        OPENCODE_CONFIG=${H2_BASALT_CONFIG:-$K/tools/h2/opencode-basalt.json}
        [ -r "$OPENCODE_CONFIG" ] || die "no OpenCode provider config $OPENCODE_CONFIG"
        case $OPENCODE_CONFIG in *[[:space:]]*) die "the config path must have no spaces";; esac
        echo "OPENCODE_CONFIG: $OPENCODE_CONFIG (Basalt at $BASALT_URL)"
        export OPENCODE_CONFIG
        envargs=(--env OPENCODE_CONFIG)
        ;;
esac

echo "h2_dispatch_launch: ref $ref, model $model, tree $T, out $out"
cd "$(dirname "$H2DISPATCH")/../.."
rc=0
"${cmd[@]}" "${envargs[@]}" "${extra[@]}" -- "model=$model" "secs=$secs" "max=$maxc" || rc=$?
unset NVIDIA_API_KEY
{
    echo "h2_dispatch_launch stop report, $(date -Is)"
    echo "h2dispatch exit: $rc (h2run: 0 done, 5 timed out, 10 bad tree/arguments, 20 server error)"
    echo; echo "== h2run.log (last 5 lines)"
    tail -n 5 "$out/h2run.log" 2>/dev/null || echo "(no h2run.log)"
    echo; echo "== changes.patch files"
    grep '^diff --git' "$out/changes.patch" 2>/dev/null | sed 's/^diff --git a\///; s/ b\/.*//' | grep . || echo "(none)"
    echo; echo "== archguard on changes.patch, with the run's report"
    if [ -s "$out/changes.patch" ]; then
        find "$out/harvest" -name 'report*.md' -exec cat {} + > "$out/report_text.md" 2>/dev/null || true
        python3 -I "$HOME/.claude/skills/aros-architecture/archguard.py" "$out/changes.patch" \
            --report "$out/report_text.md" || true
    else
        echo "(no patch)"
    fi
    echo; echo "== trajectory.txt: $(wc -c 2>/dev/null < "$out/trajectory.txt" || echo 0) bytes; last 80 lines"
    tail -n 80 "$out/trajectory.txt" 2>/dev/null || echo "(no trajectory)"
    if [ -n "${BASALT_LOG:-}" ] && [ -r "$BASALT_LOG" ]; then
        echo; echo "== Basalt completions in $BASALT_LOG: $(grep -c ' done ' "$BASALT_LOG") total," \
            "$(grep -c 'end=length' "$BASALT_LOG") cut at the output cap; last 10"
        grep ' done ' "$BASALT_LOG" | tail -n 10
    fi
} > "$out/stop_report.txt" 2>&1
grep -E '^\[(ERROR|SUMMARY)\]' "$out/stop_report.txt" || true
echo "h2_dispatch_launch: exit $rc; stop report in $out/stop_report.txt"
if [ $gates = 1 ] && [ -s "$out/changes.patch" ]; then
    own=${task%_opencode_prompt.md}_gates.sh
    [ -f "$own" ] && own=(--extra "$own") || own=()
    H2DISPATCH=$H2DISPATCH "$K/tools/gates.sh" --ref "$ref" --patch "$out/changes.patch" --out "$out/gates" "${own[@]}" \
        || echo "h2_dispatch_launch: gates did not all pass; see $out/gates/"
fi
exit $rc
