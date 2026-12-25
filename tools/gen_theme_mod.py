#!/usr/bin/env python3
"""Makes data/music/theme.mod, the theme of the splash screen (D306).

    python3 -I tools/gen_theme_mod.py data/music/theme.mod

An original tune in the manner of the Amiga modules of the early nineties: four channels, 125
beats a minute, a drum loop, a jumping bass, chords in one sample, chords as fast arpeggios
(0xy), and a detuned lead with slides, vibrato and its own echo. Every sample is synthesised
here and every note is written here; no third-party data. Always the same bytes.

    channel 1 bass, 2 drums, 3 chords and arpeggios, 4 lead
    orders: the start (2 bars), the tune twice, the middle part, a groove, a rest, and round again
"""
import math
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_ending_mod import RATE, Pattern, clip, pack  # noqa: E402

HIGH = 2 * RATE        # bytes a second at C-3, where the drums play
(KICK, SNARE, HAT, OPEN, CRASH, TOM, BASS, LEAD, STAB_MIN, STAB_MAJ, STR_MIN, STR_MAJ, PLUCK, BELL) = range(1, 15)


class Noise:
    def __init__(self, seed):
        self.s = seed

    def __call__(self):
        self.s = (self.s * 1103515245 + 12345) & 0x7FFFFFFF
        return (self.s >> 15) / 32768.0 - 1.0


def finish(v, peak=124):
    """Scaled to the peak, with a short end so that it does not click."""
    top = max(abs(x) for x in v)
    n = len(v)
    return bytes(clip(x * peak / top * min(1.0, (n - i) / 96)) for i, x in enumerate(v))


def kick():
    v, ph = [], 0.0
    for i in range(3584):
        t = i / HIGH
        ph += 2 * math.pi * (48 + 190 * math.exp(-t * 38)) / HIGH
        v.append(math.tanh(2.2 * math.sin(ph) * math.exp(-t * 13)) + 0.5 * math.exp(-t * 900))
    return finish(v)


def snare():
    n, v, low = Noise(7), [], 0.0
    for i in range(3584):
        t = i / HIGH
        x = n()
        low += 0.55 * (x - low)
        body = math.sin(2 * math.pi * 190 * t) + 0.6 * math.sin(2 * math.pi * 285 * t)
        v.append(math.tanh(1.3 * (0.9 * body * math.exp(-t * 30) + 1.1 * (0.5 * x + 0.5 * low) * math.exp(-t * 17))))
    return finish(v)


def cymbal(size, decay, seed):
    n, v, a, b = Noise(seed), [], 0.0, 0.0
    for i in range(size):
        t = i / HIGH
        x = n() + 0.4 * sum(1 if math.sin(2 * math.pi * f * t) > 0 else -1 for f in (3170, 4210, 5330, 6470)) / 2
        a, b = x, x - a - 0.35 * b                    # high pass
        v.append(b * math.exp(-t * decay))
    return finish(v, 110)


def tom():
    v, ph = [], 0.0
    for i in range(4096):
        t = i / HIGH
        ph += 2 * math.pi * (95 + 90 * math.exp(-t * 16)) / HIGH
        v.append(math.tanh(1.6 * math.sin(ph) * math.exp(-t * 10)))
    return finish(v)


def saw(phase, bright, top):
    """A saw of so many partials; bright 0..1 is how far the filter is open."""
    return sum(math.sin(phase * k) / k * min(1.0, max(0.0, bright * top - k + 1)) for k in range(1, top + 1))


def bass():
    v = []
    for i in range(6144):                             # 64 bytes a wave, the filter closing
        t = i / RATE
        ph = 2 * math.pi * i / 64
        v.append(math.tanh(1.5 * (saw(ph, 0.12 + 0.88 * math.exp(-t * 9), 22) + 0.5 * math.sin(ph))) * math.exp(-t * 2.4) * min(1, i / 12))
    return finish(v)


def lead():
    """1024 bytes of attack, then a loop in which two saws and a square drift apart and meet."""
    loop, v = 4096, []
    for i in range(1024 + loop):
        a, b, c = (2 * math.pi * i * w / loop for w in (128, 129, 127))
        sq = sum(math.sin(a * k) / k for k in (1, 3, 5, 7))
        v.append((saw(a, 1, 12) + 0.8 * saw(b, 1, 12) + 0.5 * saw(c, 1, 9) + 0.5 * sq) * min(1.0, 0.25 + i / 160))
    top = max(abs(x) for x in v)
    return bytes(clip(118 * x / top) for x in v)


def chord(ratios, stab):
    """A chord in one sample, 64 bytes a wave: a stab that dies away, or strings that go round."""
    loop, v = 5120, []
    n = 7168 if stab else loop + 2048
    for i in range(n):
        t, x = i / HIGH, 0.0
        for r in ratios:
            for w, level in ((r, 1.0), (r + 1, 0.7)):
                x += level * saw(2 * math.pi * i * w / loop, 0.15 + 0.85 * math.exp(-t * 7) if stab else 0.45, 16 if stab else 14)
        v.append(x * (math.exp(-t * 6.5) * min(1, i / 10) if stab else min(1.0, i / 1900)))
    if stab:
        return finish(v)
    top = max(abs(x) for x in v)
    return bytes(clip(112 * x / top) for x in v)


def pluck():
    v = []
    for i in range(5120):
        t = i / RATE
        ph = 2 * math.pi * i / 32
        v.append(sum(math.sin(ph * k) / k for k in (1, 3, 5, 7)) * math.exp(-t * 4.5) * min(1, i / 8))
    return finish(v)


def bell():
    v = []
    for i in range(10240):                            # one wave bends another
        t = i / RATE
        ph = 2 * math.pi * i / 32
        v.append(math.sin(ph + 2.4 * math.exp(-t * 5) * math.sin(3.5 * ph)) * math.exp(-t * 3.2) * min(1, i / 8))
    return finish(v)


def samples():
    minor, major = (80, 96, 120), (80, 100, 120)
    return [("kick", kick(), 40, 0, 0), ("snare", snare(), 39, 0, 0), ("hat", cymbal(1024, 90, 3), 19, 0, 0),
            ("open hat", cymbal(4096, 15, 5), 20, 0, 0), ("crash", cymbal(16384, 4, 11), 32, 0, 0), ("tom", tom(), 38, 0, 0),
            ("bass", bass(), 17, 0, 0), ("lead", lead(), 31, 1024, 4096),
            ("stab minor", chord(minor, True), 25, 0, 0), ("stab major", chord(major, True), 25, 0, 0),
            ("strings minor", chord(minor, False), 23, 2048, 5120), ("strings major", chord(major, False), 23, 2048, 5120),
            ("pluck", pluck(), 22, 0, 0), ("bell", bell(), 31, 0, 0)]


# bass root, chord root, minor
CHORD = {"Am": ("A-1", "A-2", True), "G": ("G-1", "G-2", False), "F": ("F-1", "F-2", False),
         "E": ("E-1", "E-2", False), "C": ("C-2", "C-3", False), "Dm": ("D-2", "D-2", True)}


def octave(name, by):
    return name[:2] + str(int(name[2]) + by)


def drums(p, at, kind="beat"):
    k = {"beat": {0: KICK, 2: HAT, 3: HAT, 4: SNARE, 6: HAT, 7: KICK, 8: HAT, 10: KICK, 11: HAT, 12: SNARE, 14: OPEN},
         "fill": {0: KICK, 2: HAT, 4: SNARE, 6: KICK, 7: HAT, 8: SNARE, 10: SNARE, 11: SNARE, 12: TOM, 13: TOM, 14: TOM, 15: TOM},
         "hats": {0: HAT, 2: HAT, 4: OPEN, 6: HAT, 8: HAT, 10: HAT, 12: OPEN, 14: HAT}}[kind]
    for r, s in k.items():
        if s == TOM:
            p.note(at + r, 1, TOM, ("G-3", "E-3", "C-3", "A-2")[r - 12])
        else:
            p.note(at + r, 1, s, "C-3")


def crash(p, at):
    p.d[(at * 16) + 4:(at * 16) + 8] = bytes(4)
    p.note(at, 1, CRASH, "C-3")


def roll(p, at):
    for r in range(16):
        p.note(at + r, 1, SNARE, "C-3", 8 + r * 5 // 2)


def bassline(p, at, name, last=None):
    root = CHORD[name][0]
    for r, o in ((0, 0), (2, 0), (4, 1), (6, 0), (7, 0), (8, 0), (10, 1), (12, 0), (14, 1)):
        n = octave(root, o) if int(root[2]) + o < 4 else root
        p.note(at + r, 0, BASS, n)
    if last:                                          # a step into the next bar
        p.d[(at + 14) * 16:(at + 14) * 16 + 4] = bytes(4)
        p.note(at + 14, 0, BASS, last)


def stabs(p, at, name, rows=(0, 3, 6, 10, 13)):
    _, root, minor = CHORD[name]
    for r in rows:
        p.note(at + r, 2, STAB_MIN if minor else STAB_MAJ, root)


def arps(p, at, name):
    """The chord as an arpeggio, three notes in every three ticks."""
    _, root, minor = CHORD[name]
    root = octave(root, -1) if root == "C-3" else root
    for r in range(0, 16, 2):
        n = octave(root, 1) if r in (6, 12) and root[0] in "EFD" else root
        p.note(at + r, 2, PLUCK, n)
        p.fx(at + r, 2, 0, 0x37 if minor else 0x47)
        p.fx(at + r + 1, 2, 0, 0x37 if minor else 0x47)


def strings(p, at, name):
    _, root, minor = CHORD[name]
    p.note(at, 2, STR_MIN if minor else STR_MAJ, root)


def melody(p, at, notes, sample=LEAD, echo=True):
    """(row, note, length, how): "" plain, "v" vibrato after the start, "s" slides from the last."""
    for r, n, length, how in notes:
        if how == "s":
            p.note(at + r, 3, sample, n)
            p.fx(at + r, 3, 0x3, 0x18)
            for i in range(1, min(length, 3)):
                p.fx(at + r + i, 3, 0x3, 0)
        else:
            p.note(at + r, 3, sample, n)
        if how == "v":
            for i in range(2, length):
                p.fx(at + r + i, 3, 0x4, 0x63 if i == 2 else 0)
        if echo and sample == LEAD and how != "s":    # the note lets go, and comes back softly
            e = at + r + length
            if r + length < 16 and not any(p.d[e * 16 + 12:e * 16 + 16]) and not any(at + r < at + q[0] <= e for q in notes):
                p.note(e, 3, sample, n, 11)
                if r + length < 14 and not any(p.d[(e + 1) * 16 + 12:(e + 3) * 16]) and not any(e - at < q[0] <= e + 2 - at for q in notes):
                    p.fx(e + 2, 3, 0xC, 0)


# The credits' tune begins with the same steps, slower and in major (gen_ending_mod.py).
TUNE = [("Am", [(0, "A-2", 3, ""), (3, "C-3", 3, ""), (6, "E-3", 4, "v"), (10, "D-3", 2, ""), (12, "C-3", 2, ""), (14, "B-2", 2, "")]),
        ("G", [(0, "D-3", 3, ""), (3, "B-2", 3, ""), (6, "G-2", 3, ""), (10, "B-2", 2, ""), (12, "D-3", 4, "v")]),
        ("F", [(0, "C-3", 3, ""), (3, "A-2", 3, ""), (6, "F-2", 3, ""), (10, "A-2", 2, ""), (12, "C-3", 2, ""), (14, "D-3", 2, "")]),
        ("G", [(0, "B-2", 3, ""), (4, "D-3", 3, ""), (8, "G-3", 6, "v"), (14, "D-3", 2, "s")])]
TUNE2 = TUNE[:2] + [("F", [(0, "C-3", 3, ""), (3, "D-3", 3, ""), (6, "F-3", 4, "v"), (10, "E-3", 2, ""), (12, "D-3", 2, ""), (14, "C-3", 2, "")]),
                    ("E", [(0, "B-2", 2, ""), (2, "C-3", 2, ""), (4, "D-3", 2, ""), (6, "E-3", 2, ""), (8, "G#3", 4, "v"), (12, "E-3", 3, "s")])]
MIDDLE = [("F", [(0, "A-2", 2, ""), (2, "C-3", 2, ""), (4, "F-3", 4, "v"), (8, "E-3", 2, ""), (10, "F-3", 2, ""), (12, "C-3", 3, "")]),
          ("G", [(0, "D-3", 4, ""), (4, "G-3", 6, "v"), (10, "F-3", 2, ""), (12, "D-3", 3, "")]),
          ("Am", [(0, "E-3", 6, "v"), (6, "C-3", 2, ""), (8, "A-2", 3, ""), (12, "C-3", 3, "")]),
          ("C", [(0, "G-2", 3, ""), (4, "C-3", 3, ""), (8, "E-3", 3, ""), (12, "G-3", 4, "")])]
MIDDLE2 = [("F", [(0, "A-3", 4, "v"), (4, "G-3", 2, ""), (6, "F-3", 2, ""), (8, "C-3", 3, ""), (12, "F-3", 3, "")]),
           ("G", [(0, "G-3", 6, "v"), (6, "D-3", 2, ""), (8, "B-2", 3, ""), (12, "D-3", 3, "")]),
           ("E", [(0, "E-3", 4, ""), (4, "G#3", 4, ""), (8, "B-3", 8, "v")]),
           ("E", [(0, "A-3", 4, "s"), (4, "G#3", 4, "s"), (8, "E-3", 7, "v")])]


def full(part, chords, last_kind="beat", first_crash=True, steps=("G-1", "F-1", "G-1", None)):
    p = Pattern()
    for i, (c, notes) in enumerate(part):
        at = 16 * i
        drums(p, at, last_kind if i == 3 else "beat")
        bassline(p, at, c, steps[i])
        chords(p, at, c)
        melody(p, at, notes)
    if first_crash:
        crash(p, 0)
    return p


def start():
    p = Pattern()
    strings(p, 0, "Am")
    strings(p, 16, "G")
    p.note(0, 0, BASS, "A-1")
    p.note(8, 0, BASS, "A-1")
    p.note(16, 0, BASS, "G-1")
    p.note(24, 0, BASS, "E-1")
    crash(p, 0)
    for r, n in enumerate(("A-2", "E-2", "C-3", "A-2", "E-3", "C-3", "A-3", "E-3")):
        p.note(2 * r, 3, BELL, n)
    for r, n in enumerate(("G-2", "D-2", "B-2", "G-2", "D-3", "B-2", "G-3", "B-3")):
        p.note(16 + 2 * r, 3, BELL, n)
    roll(p, 16)
    p.fx(31, 0, 0xD, 0)
    return p


def groove():
    """Bass, drums and arpeggios; bells answer."""
    p = Pattern()
    for i, c in enumerate(("Am", "Am", "Dm", "E")):
        at = 16 * i
        drums(p, at, "fill" if i == 3 else "beat")
        bassline(p, at, c)
        arps(p, at, c)
    for r, n in ((4, "E-3"), (6, "D-3"), (7, "C-3"), (10, "A-2"), (20, "E-3"), (22, "G-3"), (23, "E-3"), (26, "C-3"),
                 (36, "F-3"), (38, "E-3"), (39, "D-3"), (42, "A-2"), (48, "B-2"), (52, "E-3"), (56, "G#3")):
        p.note(r, 3, BELL, n)
    crash(p, 0)
    return p


def rest():
    """The drums stop; strings, and the tune on bells; then a roll into the tune."""
    p = Pattern()
    for i, c in enumerate(("F", "G", "Am", "E")):
        strings(p, 16 * i, c)
        p.note(16 * i, 0, BASS, CHORD[c][0])
        p.note(16 * i + 8, 0, BASS, CHORD[c][0])
        if i in (1, 2):
            drums(p, 16 * i, "hats")
    for r, n in ((0, "A-2"), (3, "C-3"), (6, "F-3"), (10, "E-3"), (12, "C-3"), (16, "D-3"), (19, "B-2"), (22, "G-2"),
                 (28, "B-2"), (32, "C-3"), (35, "E-3"), (38, "A-3"), (42, "G-3"), (44, "E-3"), (48, "E-3"), (52, "G#3"), (56, "B-3")):
        p.note(r, 3, BELL, n)
    crash(p, 0)
    roll(p, 48)
    return p


def build():
    pats = [start(), full(TUNE, stabs), full(TUNE2, stabs, "fill", False, ("G-1", "F-1", "E-1", None)),
            full(MIDDLE, arps, steps=("F-1", "G-1", "B-1", None)), full(MIDDLE2, arps, "fill", steps=("F-1", "F-1", "E-1", None)),
            groove(), rest()]
    return pack(b"kitty: core theme", samples(), pats, (0, 1, 2, 3, 4, 5, 6), 1)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: gen_theme_mod.py OUT")
    with open(sys.argv[1], "wb") as f:
        f.write(build())
