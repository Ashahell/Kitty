#!/usr/bin/env python3
"""Makes data/music/ending.mod, the music of the story around the last room (D304).

    python3 -I tools/gen_ending_mod.py data/music/ending.mod

An original piece: every sample is synthesised here and every note is written here, no
third-party data. Always the same bytes. One tick of the module is one tick of the game (20 ms).
The game starts a scene at an order, and tests/t-modplay.cpp holds the times:

    order 0, 1  the swarm, round and round; one channel falls silent per clone, 4 first
    order 2     the README
    order 3     the Contribs arrive, one channel per bar (448 ticks)
    order 4     the warm reboot: a note per region, the dark, a chime per line
    order 5-7   the credits, the last chord at tick 880
    order 8     silence
"""
import math
import sys

NAMES = ["C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"]
PERIODS = [856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
           428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
           214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113]
RATE = 8287.0     # bytes a second at C-2; a 32-byte wave sounds as middle C there
BASS, PAD_MIN, PAD_MAJ, LEAD, ARP, KICK, HAT, BELL = range(1, 9)


def clip(v):
    return max(-127, min(127, int(round(v)))) & 0xFF


def tone(n, cycle, partials, decay, attack=24):
    """A wave that dies away: (multiple, level) partials over a cycle of so many bytes."""
    out = bytearray()
    for i in range(n):
        env = math.exp(-i / (decay * RATE)) * min(1.0, i / attack) * min(1.0, (n - i) / 256)
        out.append(clip(120 * env * sum(a * math.sin(2 * math.pi * m * i / cycle) for m, a in partials)))
    return bytes(out)


def chord(ratios):
    """An attack, then a loop of 2560 bytes that holds a whole number of every wave."""
    out = bytearray()
    for i in range(2560 * 2):
        v = sum(math.sin(2 * math.pi * r * i / 2560) + 0.35 * math.sin(4 * math.pi * r * i / 2560) for r in ratios)
        out.append(clip(30 * v * min(1.0, i / 2000)))
    return bytes(out)


def kick():
    out, phase = bytearray(), 0.0
    for i in range(2048):
        phase += 2 * math.pi * (45 + 150 * math.exp(-i / 200)) / RATE
        out.append(clip(125 * math.sin(phase) * math.exp(-i / 600) * min(1.0, (2048 - i) / 128)))
    return bytes(out)


def hat():
    out, seed, last = bytearray(), 1, 0
    for i in range(800):
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        v = (seed >> 16) % 200 - 100
        out.append(clip((v - last) * 0.6 * math.exp(-i / 150)))
        last = v
    return bytes(out)


SAMPLES = [   # name, data, volume, loop start, loop length
    ("bass", tone(6144, 64, [(1, .7), (2, .25), (3, .12)], .30), 34, 0, 0),
    ("minor", chord((80, 96, 120)), 20, 2560, 2560),
    ("major", chord((80, 100, 120)), 20, 2560, 2560),
    ("lead", tone(9216, 32, [(1, .6), (2, .22), (3, .14), (5, .05)], .38), 28, 0, 0),
    ("arp", tone(4096, 32, [(1, .5), (3, .25), (5, .12)], .12, 8), 24, 0, 0),
    ("kick", kick(), 40, 0, 0),
    ("hat", hat(), 14, 0, 0),
    ("bell", tone(12288, 32, [(1, .5), (2, .2), (4, .18), (5.4, .1)], .45, 8), 28, 0, 0),
]


class Pattern:
    def __init__(self):
        self.d = bytearray(1024)

    def note(self, row, ch, sample, name, volume=None):
        p = PERIODS[(int(name[2]) - 1) * 12 + NAMES.index(name[:2])]
        o = row * 16 + ch * 4
        self.d[o] = (sample & 0xF0) | (p >> 8)
        self.d[o + 1] = p & 0xFF
        self.d[o + 2] = (sample & 15) << 4 | (self.d[o + 2] & 15)
        if volume is not None:
            self.fx(row, ch, 0xC, volume)

    def fx(self, row, ch, effect, param):
        o = row * 16 + ch * 4
        assert self.d[o + 2] & 15 == 0, (row, ch)
        self.d[o + 2] |= effect
        self.d[o + 3] = param


# root, pad, the arpeggio's three notes
CHORD = {"C": ("C-2", PAD_MAJ, ("C-2", "E-2", "G-2")), "G": ("G-1", PAD_MAJ, ("B-1", "D-2", "G-2")),
         "Am": ("A-1", PAD_MIN, ("A-1", "C-2", "E-2")), "F": ("F-1", PAD_MAJ, ("A-1", "C-2", "F-2")),
         "E": ("E-1", PAD_MAJ, ("B-1", "E-2", "G#2"))}


def bar(p, at, name, tune, bass=(0, 6, 8, 14), parts="bpal", drums=True):
    """Sixteen rows: bass left, pad right, arpeggio with drums right, tune left."""
    root, pad, arp = CHORD[name]
    if "b" in parts:
        for r in bass:
            p.note(at + r, 0, BASS, root)
    if "p" in parts:
        p.note(at, 1, pad, root)
    if "a" in parts:
        for i in range(8):
            r = at + 2 * i
            if drums and i in (0, 4):
                p.note(r, 2, KICK, "C-2")
            else:
                p.note(r, 2, ARP, arp[(0, 1, 2, 1)[i % 4]])
            if drums and i % 2:
                p.note(r + 1, 2, HAT, "C-3")
    if "l" in parts:
        for r, n in tune:
            p.note(at + r, 3, LEAD, n)


def quiet(p, row):
    for ch in range(4):
        p.fx(row, ch, 0xC, 0)


def swarm():
    a, b = Pattern(), Pattern()
    beat = (0, 3, 8, 11)                                   # a heart
    for i, (c, t) in enumerate((("Am", [(0, "A-2"), (6, "C-3"), (8, "B-2")]), ("Am", [(0, "A-2"), (6, "E-2")]),
                                ("F", [(0, "A-2"), (6, "C-3"), (8, "A-2")]), ("E", [(0, "G#2"), (8, "B-2")]))):
        bar(a, 16 * i, c, t, beat)
    for i, (c, t) in enumerate((("Am", [(0, "C-3"), (6, "B-2"), (8, "A-2")]), ("F", [(0, "C-3"), (6, "A-2"), (8, "F-2")]),
                                ("Am", [(0, "E-2"), (6, "A-2"), (8, "C-3")]), ("E", [(0, "B-2"), (8, "G#2")]))):
        bar(b, 16 * i, c, t, beat)
    b.fx(63, 3, 0xB, 0)
    return a, b


def readme():
    p = Pattern()
    for r, n in ((0, "E-2"), (8, "G-2"), (16, "C-3"), (32, "D-3"), (40, "B-2"), (48, "G-2")):
        p.note(r, 3, BELL, n, 20)
    for r, n in ((0, "C-2"), (16, "A-1"), (32, "G-1"), (48, "G-1")):
        p.note(r, 1, BELL, n, 14)
    p.fx(63, 0, 0xB, 2)
    return p


def contribs():
    p = Pattern()
    p.fx(0, 3, 0xF, 7)
    for i, (c, t, parts) in enumerate((("F", [], "b"), ("G", [], "bp"), ("Am", [], "bpa"),
                                       ("G", [(0, "B-2"), (4, "C-3"), (8, "D-3"), (12, "G-2")], "bpal"))):
        bar(p, 16 * i, c, t, parts=parts)
    p.fx(63, 0, 0xB, 8)
    return p


def reboot():
    p = Pattern()
    p.fx(0, 3, 0xF, 5)                                     # 5 rows of 5 ticks: the first region at 25
    p.note(0, 1, PAD_MIN, "A-1")
    p.fx(5, 2, 0xF, 6)                                     # rows of 12 ticks, two by two
    for r, n in ((5, "C-2"), (7, "E-2"), (9, "G-2"), (11, "C-3")):
        p.note(r, 3, ARP, n, 40)
    p.fx(11, 2, 0xF, 29)                                   # to the dark at 90
    p.fx(12, 1, 0xC, 0)
    p.note(12, 0, KICK, "C-1", 60)
    p.fx(12, 2, 0xF, 20)                                   # a row per line of text, from 110
    for i, n in enumerate(("C-2", "E-2", "G-2", "A-2", "B-2", "C-3", "E-3")):
        p.note(13 + i, 3, BELL, n)
    p.note(18, 0, BASS, "G-1")
    p.note(19, 0, BASS, "C-2")
    p.note(19, 1, PAD_MAJ, "C-2")
    p.fx(23, 0, 0xB, 8)
    return p


def credits():
    song = (("C", [(0, "E-2"), (4, "G-2"), (8, "C-3"), (12, "B-2")]), ("G", [(0, "D-3"), (6, "B-2"), (8, "G-2")]),
            ("Am", [(0, "C-3"), (4, "B-2"), (8, "A-2"), (12, "E-2")]), ("F", [(0, "F-2"), (4, "A-2"), (8, "C-3"), (12, "A-2")]),
            ("C", [(0, "G-2"), (4, "E-2"), (8, "G-2"), (12, "C-3")]), ("G", [(0, "B-2"), (4, "D-3"), (8, "G-2")]),
            ("F", [(0, "A-2"), (4, "C-3"), (8, "F-3"), (12, "E-3")]), ("G", [(0, "D-3"), (8, "B-2"), (12, "G-2")]),
            ("Am", [(0, "C-3"), (4, "E-3"), (8, "A-2"), (12, "C-3")]), ("F", [(0, "A-2"), (4, "C-3"), (8, "D-3"), (12, "C-3")]),
            ("G", [(0, "B-2"), (4, "C-3"), (8, "D-3"), (12, "B-2")]))
    pats = [Pattern(), Pattern(), Pattern()]
    pats[0].fx(0, 1, 0xF, 5)
    for i, (c, t) in enumerate(song):
        bar(pats[i // 4], 16 * (i % 4), c, t, drums=i > 0)
    end = pats[2]
    end.note(48, 0, BASS, "C-2")
    end.note(48, 1, PAD_MAJ, "C-2")
    end.note(48, 2, BELL, "E-2")
    end.note(48, 3, BELL, "C-3")
    return pats


def silence():
    p = Pattern()
    quiet(p, 0)
    p.fx(1, 0, 0xB, 8)
    return p


def pack(title, samples, pats, orders, restart):
    """The file: samples as (name, data, volume, loop start, loop length), all even."""
    out = bytearray(title.ljust(20, b"\0"))
    for i in range(31):
        name, data, volume, start, loop = samples[i] if i < len(samples) else ("", b"", 0, 0, 0)
        assert len(data) % 2 == 0
        out += name.encode().ljust(22, b"\0") + (len(data) // 2).to_bytes(2, "big") + bytes((0, volume))
        out += (start // 2).to_bytes(2, "big") + ((loop or 2) // 2).to_bytes(2, "big")
    out += bytes((len(orders), restart)) + bytes(orders).ljust(128, b"\0") + b"M.K."
    for p in pats:
        out += p.d
    for s in samples:
        out += s[1]
    return bytes(out)


def build():
    pats = [*swarm(), readme(), contribs(), reboot(), *credits(), silence()]
    return pack(b"kitty: the ending", SAMPLES, pats, range(len(pats)), 8)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: gen_ending_mod.py OUT")
    with open(sys.argv[1], "wb") as f:
        f.write(build())
