#!/usr/bin/env python3
"""The film of the credits, run and drawn by the original in the emulator with its real animations (tools/scene.py), against re/credits_and_board_details.md. Needs tools/scene_pictures.py and tools/pictures.py write once.

  python tools/ways_film.py [names]
"""
import struct, sys
from concurrent.futures import ProcessPoolExecutor
from unicorn import UC_HOOK_CODE
from scene import ALL, Log, rich, shown
from ways_scenes import CLAIMS, claim
CLAIMS.clear(); NOTE = "credits_and_board_details.md Credits"
ENDS = {0: 400, 1: 384, 2: 330}  # frames of the animations 120 to 122
def begin(scene=0, frame=0):
    """The credits after their loading, set to a frame of a scene; the record of the credits comes with it."""
    m = shown(0x454870, before=rich, **ALL)(); m.draw(); m.go(1); c = m.u32(m.app + 0x87C)
    if scene or frame: m.call(0x43BDF0, struct.unpack("<I", struct.pack("<f", frame))[0], eax=c, edi=scene, seconds=20)
    return m, c
def frame(m, c): r = m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + (m.u32(c + 0xB4) & 0xFFFF) * 0xA0; return m.f32(r + 4) * (m.u32(m.u32(m.u32(r + 0xC)) + 8) - 1)
every = lambda a, b, n: [a + n * i for i in range(int((b - a) / n) + 1)]
BURSTS = {0: every(128, 142, 2), 1: [111.5, 115.5, *every(119.5, 127.5, 2), *every(131.5, 243.5, 4), 342], 2: [111, 115, 119, 121, 123, *every(219, 247, 4)]}
OTHER = {(0, 101): [136.5], (1, 102): [120], (2, 102): [120], (1, 104): [188], (1, 0): [332.75]}
PARTS = [(s, a, b) for s, cuts in ((0, (0, 60, 125, 160, 215, 270, 335)), (1, (0, 65, 128, 165, 200, 250, 315)), (2, (0, 65, 125, 190, 250))) for a, b in zip(cuts, (*cuts[1:], 999))]
def whole(r):
    seen = {}; steps = {}; loads = sum(x[3] for x in r)
    for s, n, events, _ in r:
        steps[s] = steps.get(s, 0) + n
        for kind, f in events: seen.setdefault((s, kind), []).append(f)
    want = {**{(s, 100): v for s, v in BURSTS.items()}, **OTHER}
    near = {k: len(v) == len(want.get(k, ())) and all(0 <= a - b < 0.1 for a, b in zip(sorted(v), want[k])) for k, v in seen.items()}
    text = f"{sum(map(len, seen.values()))} systems of {len(seen)} kinds and scenes at the frames of the note: {all(near.values()) and set(near) == set(want)}; scenes of {steps} updates; {loads} files read meanwhile"
    return text, all(near.values()) and set(near) == set(want) and all(abs(steps[s] - (ENDS[s]) * 100 / 7) < 12 for s in steps) and not loads
@claim(NOTE, "particle systems of the whole film come at the frames of the note; a scene ends when its animation is over, 7 frames a second; nothing is read from the archive after the beginning", PARTS, whole)
def film(part):
    s, a, b = part; m, c = begin(s, a); events, reads = [], []
    h = [m.u.hook_add(UC_HOOK_CODE, lambda *_: events.append((m.u32(m.esp + 0x10), round(frame(m, c), 2))), begin=0x5271E0, end=0x5271E0), m.u.hook_add(UC_HOOK_CODE, lambda *_: reads.append(1), begin=0x448DA0, end=0x448DA0)]; m.u.ctl_flush_tb(); n = 0
    while m.u32(c + 0xAC) == s and frame(m, c) < b: m.call(0x43A9C0, c, seconds=5); n += 1
    return s, n, events, len(reads)
SHOTS = {(0, 180): "", (0, 230): "water", (0, 280): "", (0, 320): "water house", (1, 20): "day", (1, 60): "day night", (1, 150): "", (1, 210): "water machine fog", (1, 300): "", (2, 20): "day", (2, 45): "day night", (2, 90): "day night pool"}
PIECE = {"pool": "water", "pool_night": "water", "background3_gameover_mask": "house", "credits_fogmachine": "machine", "fog_software": "fog", "fog": "fog"}
def things(r):
    out = {}
    for (s, f), names in r:
        got = {PIECE[n] for n in names if n in PIECE}
        if "credits_box" in names: got = {k for k, n in (("day", "background1"), ("night", "background2"), ("pool", "background3")) if n in names}
        out[s, f] = " ".join(sorted(got))
    wrong = {k: v for k, v in out.items() if v != " ".join(sorted(SHOTS[k].split()))}
    return f"{len(out)} pictures at moments of the table, other than told: {wrong}", not wrong
@claim(NOTE + ": the picture", "what is drawn besides the animation, by frame: water, house, smoke machine, fog, and by day, night and pool in the windows", tuple(SHOTS), things)
def moment(part):
    m, c = begin(*part); m.draw()
    for _ in range(3): m.call(0x43A9C0, c, seconds=5)
    log = Log(m); m.draw(); log.stop(); names = []
    for _, a, eax, ecx in log.list: names += [log.who[v].split("\\")[-1].lower() for v in (*a, eax, ecx) if v in log.who][:1]
    return part, sorted(set(names))
OTHERS = {4, 5, 7, *range(13, 19), 21, 22, 29, 57, 74}
@claim(NOTE + ": loading", "the first update after the first picture loads animations 120 to 139 and 14 others; before it none of them", (0,), lambda r: (f"{len(r[0][1])} animations, before {len(r[0][0])}", r[0][1] == {*range(120, 140), *OTHERS} and not r[0][0]))
def loading(_):
    m = shown(0x454870, before=rich, **ALL)(); got = []; m.u.hook_add(UC_HOOK_CODE, lambda *_: got.append(m.u32(m.esp + 4)), begin=0x47B660, end=0x47B660); m.u.ctl_flush_tb(); m.draw(); before = set(got); m.go(1); return before, set(got)
def paused(r):
    a, b, d = r[0]; return f"200 updates of a clock that stands: {a} steps, 200 that goes on: {b}; song told a place {d} times", a <= 1 and 195 <= b <= 201 and not d
@claim("screens.md Credits", "the time comes from the system's clock, not from the song; the song is told its place only when a scene is begun late", (0,), paused)
def clock(_):
    m, c = begin(); told = []; m.replace(0x460EE0, lambda x: (told.append(1), x.ret(0, 16))); steps = []; m.u.hook_add(UC_HOOK_CODE, lambda *_: steps.append(1), begin=0x43A9C0, end=0x43A9C0); m.u.ctl_flush_tb()
    for _ in range(200): m.call(0x54F640, ecx=m.mgr, seconds=5)
    a = len(steps); m.go(200); return a, len(steps) - a, len(told)
if __name__ == "__main__":
    import ways_scenes
    ways_scenes.main(8)
