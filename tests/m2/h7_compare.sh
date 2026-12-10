#!/usr/bin/env bash
# h7_compare.sh <linux_hashes> <aros_hashes> — H7: the two platforms' hash sets
# must be equal, case for case (D99), and their stamps must agree on head and
# tree (D102). A case present on one side only is a FAIL, never a skip.
#
#   tests/m2/h7_compare.sh build/m2/h7/linux.txt build/m2/h7/aros.txt
#
# Each input is a file of STAMP lines and `HASH <suite>.<case> <16 hex>` lines
# (a directory of such files is accepted too). Prints one GATE H7.<case> line
# per case plus a census, and exits non-zero on any FAIL.
set -u

LIN=${1:-}
ARO=${2:-}
# scratch files live under the round's build dir (third addendum), never /tmp
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
SCRATCH="${KITTY_M2_DIR:-$REPO/build/m2}"
mkdir -p "$SCRATCH" || { echo "h7_compare: cannot create $SCRATCH" >&2; exit 2; }
if [ -z "$LIN" ] || [ -z "$ARO" ]; then
    echo "usage: h7_compare.sh <linux_hashes> <aros_hashes>" >&2
    exit 2
fi

collect() { # collect <file-or-dir> -> "case hex" lines on stdout, sorted by case
    if [ -d "$1" ]; then
        for f in $(ls "$1"/*.hash "$1"/hash_*.txt 2>/dev/null | sort); do
            sed -n 's/^HASH \([^ ]*\) \([0-9a-f]*\)$/\1 \2/p' "$f"
        done
    else
        sed -n 's/^HASH \([^ ]*\) \([0-9a-f]*\)$/\1 \2/p' "$1"
    fi | sort -k1,1
}

stamp_of() {
    if [ -d "$1" ]; then
        for f in $(ls "$1"/*.hash 2>/dev/null | sort | head -1); do
            sed -n 's/^STAMP //p' "$f"; return
        done
    else
        sed -n 's/^STAMP //p' "$1" | head -1
    fi
}

fail=0
pass=0
blocked=0

# ---- stamps (D102): head and tree must match across platforms ---------------
sl=$(stamp_of "$LIN" | sed -n 's/.*head=\([^ ]*\).*/\1/p')
sa=$(stamp_of "$ARO" | sed -n 's/.*head=\([^ ]*\).*/\1/p')
tl=$(stamp_of "$LIN" | sed -n 's/.*tree=\([^ ]*\).*/\1/p')
ta=$(stamp_of "$ARO" | sed -n 's/.*tree=\([^ ]*\).*/\1/p')
if [ -n "$sl" ] && [ -n "$sa" ]; then
    if [ "$sl" = "$sa" ]; then echo "GATE H7.stamp.head PASS $sl"; pass=$((pass+1));
    else echo "GATE H7.stamp.head FAIL linux=$sl aros=$sa"; fail=$((fail+1)); fi
else
    echo "GATE H7.stamp.head BLOCKED a stamp line is missing on one side"; blocked=$((blocked+1))
fi
if [ -n "$tl" ] && [ -n "$ta" ]; then
    if [ "$tl" = "$ta" ]; then echo "GATE H7.stamp.tree PASS $tl"; pass=$((pass+1));
    else echo "GATE H7.stamp.tree FAIL linux=$tl aros=$ta"; fail=$((fail+1)); fi
else
    echo "GATE H7.stamp.tree BLOCKED a stamp line is missing on one side"; blocked=$((blocked+1))
fi

# ---- the hash sets, case for case -------------------------------------------
L=$(collect "$LIN")
A=$(collect "$ARO")
if [ -z "$L" ]; then
    echo "GATE H7.set BLOCKED no HASH lines on the linux side"; blocked=$((blocked+1))
    echo "CENSUS h7 pass=$pass fails=$fail blocked=$blocked"
    [ $fail -eq 0 ] || exit 1
    exit 2
fi
if [ -z "$A" ]; then
    echo "GATE H7.set BLOCKED no HASH lines on the aros side"; blocked=$((blocked+1))
    echo "CENSUS h7 pass=$pass fails=$fail blocked=$blocked"
    [ $fail -eq 0 ] || exit 1
    exit 2
fi

# join on the case name; a case on one side only is a FAIL (D99)
cut -d' ' -f1 <(echo "$L") > "$SCRATCH/h7-lin.$$"
cut -d' ' -f1 <(echo "$A") > "$SCRATCH/h7-aro.$$"
for c in $(cat "$SCRATCH/h7-lin.$$" "$SCRATCH/h7-aro.$$" | sort -u); do
    lv=$(echo "$L" | awk -v c="$c" '$1==c{print $2; exit}')
    av=$(echo "$A" | awk -v c="$c" '$1==c{print $2; exit}')
    if [ -z "$lv" ] || [ -z "$av" ]; then
        echo "GATE H7.$c FAIL present on one side only (linux=${lv:-none} aros=${av:-none})"
        fail=$((fail+1))
    elif [ "$lv" = "$av" ]; then
        echo "GATE H7.$c PASS $lv"
        pass=$((pass+1))
    else
        echo "GATE H7.$c FAIL linux=$lv aros=$av"
        fail=$((fail+1))
    fi
done
rm -f "$SCRATCH/h7-lin.$$" "$SCRATCH/h7-aro.$$"

echo "CENSUS h7 pass=$pass fails=$fail blocked=$blocked"
[ $fail -eq 0 ] || exit 1
echo "H7 PASS"
exit 0