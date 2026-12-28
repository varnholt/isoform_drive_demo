"""Writes song.yml for Sointu: 24 bars at 90 bpm = 64 s = four camera laps, played twice.
The second round starts with the echoes of the first still ringing, so it can repeat forever.
Notes are MIDI numbers; an oscillator transpose of 76 is concert pitch."""

import yaml

ids = iter(range(1, 999))
patch = []
tracks = []


def U(t, id=None, va=None, **p):
    u = {"type": t, "id": id or next(ids) + 1000, "parameters": p}
    if va:
        u["varargs"] = va
    return u


def env(a, d, s, r, g=128, st=0):
    return U("envelope", attack=a, decay=d, sustain=s, release=r, gain=g, stereo=st)


def osc(
    tr=76, det=64, gain=128, type=1, color=64, shape=64, phase=0, st=0, uni=0, lfo=0, id=None
):  # type 0 sine 1 saw/triangle 2 pulse
    return U(
        "oscillator",
        id,
        transpose=tr,
        detune=det,
        phase=phase,
        color=color,
        shape=shape,
        gain=gain,
        type=type,
        lfo=lfo,
        unison=uni,
        stereo=st,
    )


def flt(f, r, kind="low", st=0, id=None):
    return U(
        "filter",
        id,
        frequency=f,
        resonance=r,
        stereo=st,
        lowpass=+(kind == "low"),
        bandpass=+(kind == "band"),
        highpass=+(kind == "high"),
    )


def send(target, port, amount, pop=1, voice=0, st=0):
    return U("send", amount=amount, voice=voice, target=target, port=port, sendpop=pop, stereo=st)


def op(t, st=0, **p):
    return U(t, stereo=st, **p)


def dly(times, dry=128, fb=64, damp=64, pre=64, st=0):
    return U("delay", va=times, pregain=pre, dry=dry, feedback=fb, damp=damp, notetracking=0, stereo=st)


ROOM = [1116, 1188, 1276, 1356, 1422, 1492, 1556, 1618]
WIDE = ROOM + [t + 23 for t in ROOM]


def inst(name, units, *trk):
    patch.append({"name": name, "numvoices": len(trk) or 1, "units": units})
    for t in trk or [[[1] * 16] * 24]:
        assert len(t) == 24 and all(len(b) == 16 for b in t), name
        pats = []
        order = []
        for b in t:
            if b not in pats:
                pats.append(b)
            order.append(pats.index(b))
        tracks.append({"numvoices": 1, "order": order * 2, "patterns": pats})


def music(bus, room, pan=None):  # stereo sound to the ducked bus and to the hall
    return [op("push", 1), U("aux", gain=room, channel=2, stereo=1), U("aux", gain=bus, channel=4, stereo=1)]


def hits(s, note=60, hold=1):
    return [note if c == "x" else hold if c == "." else 0 for c in s]


S = [1] * 16
OFF = [0] * 16
DUCK = 900
NVOICES = 15
MASTER = NVOICES  # the last voice; far-away sends count voices from 1

# ---- drums
k1 = hits("x.....x.x.......")
k2 = hits("x.....x.x..x....")
kf = hits("x.....x.x.x.x...")
kick = ([k1, k2] * 3 + [k1, kf]) * 2 + [k1, k2] * 3 + [k1, hits("x.......x.......")]
inst(
    "kick",
    [
        env(0, 52, 0, 0),
        op("distort", drive=22),
        send(500, 0, 86),  # the pitch falls from a click to the thump
        env(0, 72, 0, 0),
        op("distort", drive=88),
        osc(48, type=0, id=500, color=128),
        op("mulp"),
        op("distort", drive=88),
        env(0, 73, 0, 0),
        send(DUCK, 0, 8, voice=MASTER),  # everything else makes room
        U("pan", panning=64, stereo=0),
        U("out", gain=116, stereo=1),
    ],
    kick,
)
sn = hits("0000x..00000x..0")
sf = hits("0000x..0000xx.x.")
fill = hits("0000x..0x.x.xxxx")
snare = ([sn] * 7 + [sf]) * 2 + [sn] * 7 + [fill]
inst(
    "snare",
    [
        env(0, 66, 0, 0),
        op("distort", drive=40),
        U("noise", shape=70, gain=110, stereo=0),
        op("mulp"),
        flt(92, 100),
        env(0, 63, 0, 0),
        osc(68, type=0, color=128, gain=110),
        op("mulp"),
        op("addp"),
        U("pan", panning=64, stereo=0),
        dly(WIDE, dry=110, fb=96, damp=40, pre=46, st=1),
        env(0, 0, 128, 61, st=1),
        op("mulp", 1),
        op("distort", 1, drive=84),  # the hall is cut off: the 80s snare
        U("outaux", outgain=122, auxgain=16, stereo=1),
    ],
    snare,
)
hh = hits("x.x.x.x.x.x.x.x.")
h16 = hits("x.xxx.xxx.xxx.xx")
inst(
    "hat",
    [
        env(0, 55, 0, 0),
        op("distort", drive=36),
        U("noise", shape=64, gain=128, stereo=0),
        op("mulp"),
        flt(108, 110, "high"),
        U("pan", panning=78, stereo=0),
        U("outaux", outgain=54, auxgain=7, stereo=1),
    ],
    [OFF] * 4 + [hh] * 4 + [hh] * 7 + [hh] + [h16] * 7 + [hits("x.x.x.x.00000000")],
)
oh = hits("00x.00x.00x.00x.")
inst(
    "open hat",
    [
        env(0, 67, 0, 56),
        op("distort", drive=40),
        U("noise", shape=64, gain=128, stereo=0),
        op("mulp"),
        flt(100, 100, "high"),
        U("pan", panning=52, stereo=0),
        U("outaux", outgain=40, auxgain=9, stereo=1),
    ],
    [OFF] * 8 + [oh] * 7 + [OFF] + [oh] * 7 + [OFF],
)
t0 = [1] * 16
inst(
    "tom",
    [
        env(0, 58, 0, 0),
        op("distort", drive=26),
        send(501, 0, 72),
        env(0, 76, 0, 0),
        osc(76, type=0, color=128, id=501),
        op("mulp"),
        op("distort", drive=80),
        U("pan", panning=50, stereo=0),
        U("outaux", outgain=88, auxgain=36, stereo=1),
    ],
    [t0] * 7
    + [[1] * 10 + [50, 1, 45, 1, 40, 1]]
    + [t0] * 7
    + [[1] * 10 + [50, 1, 45, 45, 40, 1]]
    + [t0] * 7
    + [[1] * 8 + [52, 1, 48, 1, 45, 43, 40, 38]],
)
inst(
    "crash",
    [
        env(0, 90, 0, 0, st=1),
        op("distort", 1, drive=30),
        U("noise", shape=64, gain=128, stereo=1),
        op("mulp", 1),
        flt(84, 90, "high", 1),
        U("outaux", outgain=32, auxgain=30, stereo=1),
    ],
    [[60] + [1] * 15 if b % 8 == 0 else S for b in range(24)],
)
inst(
    "riser",
    [
        env(90, 0, 128, 60),
        op("distort", drive=30),
        send(502, 0, 92, pop=0),
        U("noise", shape=64, gain=128, stereo=0),
        flt(40, 40, "band", id=502),
        op("mulp"),
        U("pan", panning=64, stereo=0),
        U("outaux", outgain=40, auxgain=50, stereo=1),
    ],
    [([60] + [1] * 15) if b % 8 == 7 else OFF for b in range(24)],
)

# ---- harmony: two bars each of Am F Dm, then Em and G
CH = [("A", 33), ("A", 33), ("F", 29), ("F", 29), ("D", 38), ("D", 38), ("E", 40), ("G", 31)]


def bassbar(r, last=0):
    R = r + 12
    return [r, 1, r, r, R, 1, r, 1, r, 1, r, r, R, 1, R if last else r, r]


inst(
    "bass",
    [
        env(0, 68, 30, 58),
        op("distort", drive=40),
        send(503, 0, 86),
        osc(76, det=70, gain=72, color=128),
        osc(76, det=56, gain=60, type=2, color=52),
        op("addp"),
        flt(26, 46, id=503),
        osc(76, type=0, color=128, gain=74),
        op("addp"),
        env(8, 76, 84, 54),
        op("mulp"),
        op("distort", drive=84),
        U("pan", panning=64, stereo=0),
        U("aux", gain=58, channel=4, stereo=1),
    ],
    [bassbar(r, i % 2) for i, (n, r) in enumerate(CH)] * 3,
)
ARP = {
    "A": [57, 60, 64, 69, 71],
    "F": [57, 60, 65, 69, 72],
    "D": [57, 62, 65, 69, 72],
    "E": [55, 59, 64, 67, 71],
    "G": [55, 59, 62, 67, 74],
}
seq = [0, 2, 3, 2, 4, 2, 3, 1, 0, 2, 3, 2, 4, 3, 2, 1]
arp = [[ARP[n][i] + 12 for i in seq] for n, _ in CH]
inst(
    "arp",
    [
        env(0, 64, 20, 60),
        op("distort", drive=36),
        send(504, 0, 94),
        osc(76, det=60, type=2, color=40, gain=70),
        osc(76, det=70, type=1, color=128, gain=60),
        op("addp"),
        flt(34, 60, id=504),
        env(20, 70, 30, 66),
        op("mulp"),
        U("pan", panning=64, stereo=0),
        dly(
            [22050, 14700], dry=100, fb=62, damp=52, pre=78, st=1
        ),  # echoes: three and two sixteenths apart left and right
    ]
    + music(28, 18),
    arp * 3,
)
PAD = {
    "A": [57, 60, 64, 71],
    "F": [57, 60, 64, 65],
    "D": [57, 60, 62, 65],
    "E": [55, 59, 62, 64],
    "G": [55, 59, 62, 67],
}


def fade(bars):  # let go two steps before the next chord
    return [b[:14] + [0, 0] if b[0] != 0 and bars[(i + 1) % 24][0] != 1 else b for i, b in enumerate(bars)]


def padv(v):
    return (
        [OFF] * 4
        + [[PAD[n][v]] + [1] * 15 if i % 2 == 0 or n in "G" else S for i, (n, _) in list(enumerate(CH))[4:]]
        + [[PAD[n][v]] + [1] * 15 if i % 2 == 0 or n == "G" else S for i, (n, _) in enumerate(CH)] * 2
    )


inst(
    "pad",
    [
        osc(76, det=74, color=128, gain=52, st=1, uni=1),
        osc(76, det=60, type=2, color=44, gain=26, st=1),
        op("addp", 1),
        env(80, 0, 128, 73, st=1),
        op("mulp", 1),  # the envelope last: the synth can only stack 8 numbers
        osc(46, type=0, color=128, lfo=1),
        send(505, 0, 70, st=0),
        flt(46, 90, st=1, id=505),
    ]
    + music(13, 16),
    *[fade(padv(v)) for v in range(4)],
)
MEL = [
    [(76, 6), (74, 2), (72, 4), (74, 4)],
    [(76, 12), (79, 4)],
    [(81, 6), (79, 2), (76, 8)],
    [(72, 8), (74, 4), (72, 4)],
    [(74, 6), (76, 2), (77, 8)],
    [(81, 6), (77, 2), (74, 8)],
    [(76, 6), (79, 2), (83, 8)],
    [(83, 4), (81, 4), (79, 4), (74, 4)],
]
mel = [sum([[n] + [1] * (l - 1) for n, l in b], []) for b in MEL]
inst(
    "lead",
    [
        osc(82, type=0, color=128, lfo=1),
        send(506, 1, 65, pop=0),
        send(507, 1, 65),  # vibrato
        osc(76, det=68, color=128, gain=70, id=506),
        osc(76, det=58, type=2, color=60, gain=56, id=507),
        op("addp"),
        env(56, 78, 70, 72),
        send(508, 0, 84, pop=0),
        op("xch"),
        flt(40, 78, id=508),
        op("mulp"),
        U("pan", panning=64, stereo=0),
        dly([14700, 22050], dry=112, fb=66, damp=60, pre=66, st=1),
    ]
    + music(48, 32),
    [OFF] * 8 + mel * 2,
)

# ---- everything comes together
patch.append(
    {
        "name": "master",
        "numvoices": 1,
        "units": [
            U("in", channel=4, stereo=1),
            U("gain", DUCK, gain=128, stereo=1),
            U("in", channel=2, stereo=1),
            flt(26, 128, "high", 1),
            dly([int(t * 1.13) for t in WIDE], dry=0, fb=112, damp=70, pre=34, st=1),
            op("addp", 1),
            U("in", channel=0, stereo=1),
            op("addp", 1),
            flt(7, 128, "high", 1),
            U("compressor", attack=60, release=76, invgain=100, threshold=60, ratio=60, stereo=1),
            op("mulp", 1),
            op("distort", 1, drive=68),
            op("clip", 1),
            U("out", gain=112, stereo=1),
        ],
    }
)
nv = sum(p["numvoices"] for p in patch)
assert nv == NVOICES, nv
import os

if os.getenv("SOLO"):  # one instrument alone, before the final compressor
    for p in patch[:-1]:
        if p["name"] not in os.getenv("SOLO").split(","):
            p["units"] = [U("loadval", value=64, stereo=0), op("pop")]
if os.getenv("RAW"):
    m = patch[-1]["units"]
    i = [u["type"] for u in m].index("compressor")
    patch[-1]["units"] = m[:i] + [U("out", gain=128, stereo=1)]
song = {"bpm": 90, "rowsperbeat": 4, "score": {"rowsperpattern": 16, "length": 48, "tracks": tracks}, "patch": patch}
if os.getenv("RAW"):
    song["score"]["length"] = 24
    for t in tracks:
        t["order"] = t["order"][:24]
yaml.safe_dump(song, open(os.getenv("OUT", "song") + ".yml", "w"), sort_keys=False, default_flow_style=None, width=250)
