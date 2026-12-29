#!/usr/bin/env python3
"""Second round for ways_play.py: the last enemy against its note, lessons and packets of the first levels, letters that fly in, the tree's picture, the garden's tools.
One line per claim: note, sentence | what was measured | agrees / DIFFERS. "(code)" behind a sentence: the expectation was read from the program, the note had nothing.
Ends with 1 when a claim differs or could not be run.

  python tools/ways_play2.py [part of a claim's name ...] [--time]
"""
import struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import world
from brief import ROWS
from more_rules import floats, runs
from ways_board import Play, Garden, at, byte, grid, listen, pops, words
from ways_play import ADDRESS, Ink, f_, owned, pots, real, st0
CLAIMS = []; ROWS_FONT = "0x72F2EC"  # the font of style 15
def world_float(v): return struct.unpack("<I", struct.pack("<f", v))[0]
def claim(note, text, weight=1): return lambda f: CLAIMS.append((note, text, weight, f)) or f

# The last enemy
KINDS = [2, 4, 7, 3, 15, 21, 12, 22, 18, 5, 6, 23]
class Boss:
    """Level 50 (or mode 35) at the start of play: m the machine, z the enemy, b the board."""
    def __init__(p, level=50, mode=0, random=3): p.m = m = world.World(level=level, mode=mode, random=random); m.begin(); p.b = m.board; p.z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); [m.write(q + 0x141, b"\1") for q in m.plants()]; m.call(0x41F690, esi=m.board); p.log = []
    def get(p, o): return p.m.i32(p.z + o)
    def put(p, o, *v): p.m.put(p.z + o, *v)
    def tick(p, n=1): [p.m.call(0x54AC10, eax=p.z, seconds=20) for _ in range(n)]
    def others(p): return [a for a in p.m.zombies() if a != p.z]
    def counters(p, zombie=9999, arm=9999, stamp=9999, head=9999, wait=0, state=79, stage=0): p.put(0x28, state); p.put(0x114, zombie); p.put(0x134, arm, stamp, head); p.put(0x68, wait); p.put(0x12C, stage)
def span(v): return min(v), max(v)
@claim("boss.md Choice", "what comes first when several counters are at 0: change of stage, stamp, arm, head, zombie; with none it waits again 100 to 200; each sets its own counter: 5,500 to 6,500, 4,000 to 5,000, 4,000 to 5,000, 450 / 350 / 150 to 100 more", 3)
def choice():
    full = 40000; out = {}; sets = {}
    for name, health, kw in (("all at 0", full, dict(zombie=0, arm=0, stamp=0, head=0)), ("no stamp", full, dict(zombie=0, arm=0, head=0)), ("head and zombie", full, dict(zombie=0, head=0)), ("zombie", full, dict(zombie=0)), ("none", full, {}), ("still waiting", full, dict(zombie=0, wait=5)), ("new stage 1", full * 7 // 10, dict(zombie=0, arm=0, stamp=0, head=0)), ("new stage 2", full * 4 // 10, dict(zombie=0, arm=0, stamp=0, head=0)), ("stage 1 as before", full * 7 // 10, dict(zombie=0, head=0, stage=1))):
        p = Boss(); [p.m.add_plant(5, r, 3) for r in range(5)]; seen = set()
        for n in range(24): p.put(0xC8, health); p.counters(**kw); p.tick(); seen.add(p.get(0x28))
        out[name] = sorted(seen)
    p = Boss(); [p.m.add_plant(5, r, 3) for r in range(5)]
    for name, a, o, stage in (("stamp", 0x5499A0, 0x138, 0), ("bungees", 0x549C30, 0x134, 0), ("head", 0x549F00, 0x13C, 0), ("zombie, stage 0", 0x5497E0, 0x114, 0), ("zombie, stage 1", 0x5497E0, 0x114, 1), ("zombie, stage 2", 0x5497E0, 0x114, 2), ("wait", 0x5494B0, 0x68, 0)):
        v = []
        for _ in range(600): p.put(0x12C, stage); p.m.call(a, eax=p.z); v.append(p.get(o))
        sets[name] = span(v)
    limit = {"stamp": (5500, 6500), "bungees": (4000, 5000), "head": (4000, 5000), "zombie, stage 0": (450, 550), "zombie, stage 1": (350, 450), "zombie, stage 2": (150, 250), "wait": (100, 200)}
    return f"next states {out}; counters set in 600 draws {sets}", out == {"all at 0": [81], "no stamp": [82, 85], "head and zombie": [86], "zombie": [80], "none": [79], "still waiting": [79], "new stage 1": [82], "new stage 2": [85], "stage 1 as before": [86]} and all(limit[k][0] <= a <= limit[k][0] + 10 and limit[k][1] - 10 <= b <= limit[k][1] for k, (a, b) in sets.items())
@claim("boss.md Van", "aims at one of columns 0 to 2 and rows 0 to 3; flattens three columns and two rows, so never beyond column 4 (code); counters afterwards: 500, 5,000, from stage 1 4,000 for the stamp, at stage 2 6,500 for the arm", 2)
def van():
    p = Boss(); m = p.m; col, row = set(), set()
    for _ in range(300): m.call(0x549640, eax=p.z); col.add(p.get(0x80)); row.add(p.get(0x130))
    hit = {}; after = {}
    for c, r in ((0, 0), (2, 3), (1, 1)):
        p = Boss(); m = p.m; on = {(x, y): m.add_plant(x, y, 0) for x in range(6) for y in range(5)}; p.put(0x80, c); p.put(0x130, r); m.call(0x549700, edi=p.z); hit[c, r] = sorted(k for k, a in on.items() if byte(m, a + 0x142))
    for stage in (0, 1, 2): p = Boss(); p.counters(1, 2, 3, 4, stage=stage); p.m.call(0x549700, edi=p.z); after[stage] = [p.get(o) for o in (0x114, 0x13C, 0x138, 0x134)]
    return f"columns {sorted(col)}, rows {sorted(row)}; flattened by aim {hit}; counters (zombie, head, stamp, arm) by stage {after}", col == {0, 1, 2} and row == {0, 1, 2, 3} and all(v == sorted((x, y) for x in range(c, c + 3) for y in (r, r + 1)) for (c, r), v in hit.items()) and after == {0: [500, 5000, 3, 2], 1: [500, 5000, 4000, 2], 2: [500, 5000, 4000, 6500]}
@claim("boss.md Zombies it brings", "by age 0, 2, 4, then one of twelve; no 23 in the first row; at x 600", 2)
def brings():
    p = Boss(); m = p.m; got = {}; xs = set()
    for name, age, row, n in (("3,499", 3499, 2, 3), ("3,500", 3500, 2, 3), ("7,999", 7999, 2, 3), ("8,000", 8000, 2, 3), ("12,499", 12499, 2, 3), ("12,500", 12500, 2, 150), ("12,500, first row", 12500, 0, 150)):
        got[name] = set()
        for _ in range(n): old = set(m.zombies()); p.put(0x60, age); p.put(0x130, row); m.call(0x549930, esi=p.z); a = next(iter(q for q in m.zombies() if q not in old and m.i32(q + 0x24) != 20 and m.i32(q + 0x1C) == row)); got[name].add(m.i32(a + 0x24)); xs.add(round(m.f32(a + 0x2C))); [m.write(q + 0xEC, b"\1") for q in p.others()]; m.call(0x41F690, esi=m.board)
    got = {k: sorted(v) for k, v in got.items()}; return f"types by age {got}; x {xs}", [got[k] for k in ("3,499", "3,500", "7,999", "8,000", "12,499")] == [[0], [2], [2], [4], [4]] and got["12,500"] == sorted(KINDS) and got["12,500, first row"] == sorted(KINDS[:-1]) and xs == {600}
@claim("boss.md 82 to 84", "three type 20 on neighbouring columns, the first 0 to 2; the arm goes up when none is left or one of them is on its way up (state 8) (code); on its way up those held by butter are removed", 2)
def bungees():
    p = Boss(); m = p.m; col = set()
    for _ in range(200): m.call(0x549C30, eax=p.z); col.add(p.get(0x80))
    [m.add_plant(c, r, 0) for c in range(6) for r in range(5)]; p.put(0x80, 1); m.call(0x549D60, p.z); z = p.others(); three = sorted(m.i32(a + 0x80) for a in z if m.i32(a + 0x24) == 20); out = {}
    def gone(): return m.call(0x549EA0, eax=p.z) & 255
    out["three there"] = gone(); s = m.i32(z[0] + 0x28); m.put(z[0] + 0x28, 8); out["one going up"] = gone(); m.put(z[0] + 0x28, s); out["back"] = gone(); ids = [p.get(0xF4 + 4 * i) for i in range(3)]; p.put(0xF4, 0, 0, 0); out["none"] = gone(); p.put(0xF4, *ids); m.put(z[1] + 0xB0, 100); m.call(0x549E10, eax=p.z); state = p.get(0x28); return f"first column {sorted(col)}; columns of the three {three}; arm goes up: {out}; one held by butter: removed {[byte(m, a + 0xEC) for a in z]}, state {state}", col == {0, 1, 2} and three == [1, 2, 3] and out == {"three there": 0, "one going up": 1, "back": 0, "none": 1} and [byte(m, a + 0xEC) for a in z] == [0, 1, 0] and state == 84
@claim("objects_life.md The last enemy, looks", "smoke comes when the head goes down below half health, a third cloud below a tenth of the health (code; the note said a fifth), and ends when the head is up", 2)
def smoke():
    out = {}
    for name, full, health, on in (("half", 40000, 20000, 1), ("a fifth", 40000, 7999, 1), ("a tenth", 40000, 4000, 1), ("under a tenth", 40000, 3999, 1), ("under a tenth of 60,000", 60000, 5999, 1), ("ends", 40000, 100, 0)):
        p = Boss(); m = p.m; n = []; f = ADDRESS["Effects_AddParticles"]; m.replace(f, lambda x: (n.append(x.arg(3)), x.ret(0, pops(f)))); p.put(0xC8, health, full); m.call(0x54B660, p.z, on); out[name] = n
    went = {}
    for health in (20001, 20000, 19999):
        p = Boss(); m = p.m; n = []; m.replace(0x54B660, lambda x: (n.append(x.arg(1) & 255), x.ret(0, 8))); p.put(0xC8, health); m.call(0x549F00, eax=p.z); k = 0
        while p.get(0x28) == 86 and k < 900: m.step(); p.put(0xC8, health); k += 1
        went[health] = n, k
    return f"clouds by health {out}; (smoke, updates) while the head goes down {went}", [len(v) for v in out.values()] == [2, 2, 2, 3, 3, 0] and [v[0] for v in went.values()] == [[], [], [1]] and all(set(v) <= {0x3B} for v in out.values())
@claim("boss.md States", "87 is followed by 89 and 88 by 90 when their time is over; with health 1 the head leaves from 87 and 88 at once and falls from 79, not from 80 and 89; the ball's row is one of five, fire about every second time", 2)
def states():
    out = {}
    for name, state, wait, health in (("87 at 1", 87, 1, 40000), ("87 at 0", 87, 0, 40000), ("88 at 1", 88, 1, 40000), ("88 at 0", 88, 0, 40000), ("87, beaten", 87, 90, 1), ("88, beaten", 88, 90, 1), ("80, beaten", 80, 90, 1), ("89, beaten", 89, 90, 1), ("79, beaten", 79, 90, 1), ("79, health 2", 79, 90, 2)):
        p = Boss(); m = p.m; hit = []; m.replace(0x54B230, lambda x: (hit.append("others gone"), x.ret(0))); fell = []; f = ADDRESS["Zombie_PlayDeath"]; m.replace(f, lambda x: (fell.append("falls"), x.ret(0, pops(f)))); p.counters(state=state, wait=wait); p.put(0xC8, health); p.tick(); out[name] = p.get(0x28), hit + fell
    p = Boss(); m = p.m; rows, kinds = [], []
    for _ in range(200): m.call(0x549FA0, eax=p.z); rows.append(p.get(0x14C)); kinds.append(byte(m, p.z + 0x150))
    return f"{out}; ball rows {sorted(set(rows))}, fire {sum(kinds)} of 200", out == {"87 at 1": (87, []), "87 at 0": (89, []), "88 at 1": (88, []), "88 at 0": (90, []), "87, beaten": (90, ["others gone"]), "88, beaten": (90, ["others gone"]), "80, beaten": (80, []), "89, beaten": (89, []), "79, beaten": (79, ["falls"]), "79, health 2": (79, [])} and set(rows) == set(range(5)) and 70 < sum(kinds) < 130
@claim("boss.md Balls", "a type 20 plant melts an ice ball in its own row only, never fire; a type 14 puts out fire in any row, never ice", 1)
def balls():
    out = {}
    for name, kind, row, fire in (("20, its row, ice", 20, 2, 0), ("20, next row, ice", 20, 3, 0), ("20, its row, fire", 20, 2, 1), ("14, next row, fire", 14, 3, 1), ("14, its row, ice", 14, 2, 0)):
        p = Boss(); m = p.m; p.put(0x14C, 2); m.write(p.z + 0x150, bytes([fire])); m.call(0x54A5F0, eax=p.z); q = m.add_plant(3, row, kind); m.call(0x46C900, row, edi=q) if kind == 20 else m.call(0x46C870, edi=q); out[name] = int(p.get(0x140) == 0)
    return f"ball gone {out}", list(out.values()) == [1, 0, 0, 1, 0]

# Letters that fly in
def message(text, style=15):
    """A real font, the text put into the message directly."""
    p = real(Play, 9); m = p.m; a = m.u32(p.b + 0x158); m.write(a + 4, text + b"\0"); m.put(a + 0x8C, style); m.put(a + 0x290, 0x60); m.call(0x45F410, a, seconds=60); base = m.u32(m.u32(m.effects + 8)); return p, a, [base + 0xA0 * (m.u32(a + 0x90 + 4 * i) & 0xFFFF) for i in range(len(text))]
@claim("text.md Messages, style 15", "letters stand side by side, each line centred, lines one below the other; the leaving mark is their number and 100; only a break of its own makes a new line (code)", 3)
def letters():
    out = {}; ok = []
    for text in (b"ABCD", b"AB\nWWW", b"A\n\nB", b""):
        p, a, r = message(text); m = p.m; font = m.u32(int(ROWS_FONT, 16)); v = m.u32(font); wide = lambda c: m.call(m.u32(v + 0x20), c, ecx=font); high = m.call(m.u32(v + 0x18), ecx=font); got = [(round(m.f32(q + 0x2C), 1), round(m.f32(q + 0x38), 1)) for q in r]; want = []; y = 0
        for line in text.split(b"\n"):
            x = -sum(map(wide, line)) / 2
            for c in line: want.append((round(x, 1), y)); x += wide(c)
            want.append(None); y += high
        want = want[:-1]; ok.append(all(w is None or w == g for w, g in zip(want, got)) and m.i32(a + 0x294) == len(text) + 100); out[text] = got, m.i32(a + 0x294)
    return f"(places from the middle, leaving mark) {out}", all(ok)
@claim("text.md Messages, style 15", "half way through their animation they stand at one and a half times their distance from the middle (x 400), at its end in their places; at its very start nothing is drawn, as long as fewer updates have passed than the leaving mark; faint ones and those whose animation is gone are not drawn, and one missing letter ends the line (code)", 2)
def letters_drawn():
    out = {}
    for name, passed, time_, alpha, lost in (("begin", 0, 0.0, 255, None), ("half way", 10, .5, 255, None), ("there", 50, 1.0, 255, None), ("after the mark", 104, .5, 255, None), ("no alpha", 10, .5, 0, None), ("second gone", 10, .5, 255, 1)):
        p, a, r = message(b"ABCD"); m = p.m; f = ADDRESS["Reanim_TrackState"]; m.put(a + 0x84, 750, 750 - passed); [floats(m, q + 4, time_) for q in r]; lost is None or m.put(a + 0x90 + 4 * lost, 0x7FFF0000 + 5); got = []; f = 0x5201C0
        colour = m.alloc(16); m.put(colour, 9, 8, 7, alpha); font = m.u32(int(ROWS_FONT, 16)); m.replace(0x47A040, lambda x: (got.append(round(x.f32(x.edi), 1)), x.ret())); m.replace(f, lambda x: x.ret()); y = world_float(200.0)
        m.call(0x45F920, a, m.alloc(0x100), font, colour, y, seconds=20); home = [round(m.f32(q + 0x2C), 1) for q in r]; out[name] = got, home
    far = lambda k, n: all(abs(g - 400 - n * h) < .2 for g, h in zip(*out[k])) and len(out[k][0]) == 4
    return f"(x of the letters, places from the middle) {out}", far("half way", 1.5) and far("there", 1) and far("after the mark", 1) and out["begin"][0] == out["no alpha"][0] == [] and len(out["second gone"][0]) == 1

# The tree
@claim("board_small_parts.md The tree, drawing", "with food in hand over it 128 of white below height 18, 48 from there, the front 32; the bubble at three places by height (below 7, below 12, above); the number from height 50, the old one until 30 updates are left, up to a fifth larger between 55 and 20 left", 3)
def tree():
    out = {}; f = {n: ADDRESS[n] for n in ("Reanim_Draw", "Reanim_DrawAll", "Text_DrawWithTransform", "Board_HitTest", "Text_DrawWrapped")}; over = [0]; parts, big = [], []
    p = real(Play, 9, 50); m = p.m; m.put(m.app + 0x918, 50); m.put(m.app + 0x94C, m.user); t = m.alloc(0x100); m.put(t, m.app, p.b); m.put(t + 0x74, *(m.u32(p.ch + 0x74 + 4 * i) for i in range(7))); m.put(t + 0xB8, 5); r = m.u32(m.u32(m.effects + 8)) + 0xA0 * (m.u32(t + 0x74) & 0xFFFF); k = Ink(p); k.images()
    m.replace(f["Reanim_Draw"], lambda x: (parts.append(m.i32(r + 0x78) if byte(m, r + 0x7C) else 0), x.ret(0, 8))); m.replace(f["Reanim_DrawAll"], lambda x: x.ret()); m.replace(f["Text_DrawWrapped"], lambda x: x.ret(0, pops(f["Text_DrawWrapped"]))); m.replace(f["Text_DrawWithTransform"], lambda x: (big.append(round(x.f32(x.arg(2)), 3)), x.ret()))
    m.replace(f["Board_HitTest"], lambda x: (x.put(x.arg(3), 0, 0x15 if over[0] else 0), x.ret(over[0], 16)))
    def go(name, height, state=0, left=0, held=0, at_=0): m.put(m.user + 0x120, height); m.put(t + 0x54, state, left); p.grab(held); over[0] = at_; parts.clear(); big.clear(); m.call(0x4307A0, t, ecx=k.g, seconds=20); out[name] = parts[:], [e[2:4] for e in k.take()], big[:]
    go("small", 5); go("food, 17", 17, held=17, at_=1); go("food, 18", 18, held=17, at_=1); go("food, beside", 17, held=17); go("other tool", 17, held=9, at_=1)
    for h in (6, 7, 11, 12): go(f"speaks, {h}", h, 12)
    go("speaks by itself", 6, 14); go("49", 49); go("50", 50); go("grown to 50, 31 left", 50, 11, 31)
    for left in (56, 55, 48, 31, 30, 20, 10): go(f"grown to 60, {left} left", 60, 11, left)
    size = lambda left: round(1 + .2 * (1 - abs(1 - 2 * min(max((55 - left) / 35, 0), 1))), 3); go("grown to 50, 30 left", 50, 11, 30)
    return f"(light of the four parts, bubble, size of the number) {out}", [v[0] for k_, v in out.items() if "food" in k_] == [[0, 128, 0, 32], [0, 48, 0, 32], [0] * 4] and all(v[0] == [0] * 4 for k_, v in out.items() if "food" not in k_) and [out[f"speaks, {h}"][1] for h in (6, 7, 11, 12)] == [[(400, 152)], [(395, 60)], [(395, 60)], [(390, 52)]] and out["speaks by itself"][1] == [(400, 152)] and [k_ for k_, v in out.items() if not v[2] and "food" not in k_ and "speaks" not in k_] == ["small", "other tool", "49", "grown to 50, 31 left"] and all(abs(out[f"grown to 60, {l}" + " left"][2][0] - size(l)) < .002 for l in (56, 55, 48, 31, 30, 20, 10))

# Lessons and packets
@claim("tutorial.md Levels 3, 4, 6, 7", "the reminder about sun comes in the first adventure in these levels, from the fifth wave on, with fewer than three plants of type 1 and the second packet ready and payable, while no lesson runs; not when the mark 0x731c38 is set, which it sets itself", 2)
def third():
    out = {}
    def go(name, level=3, mode=0, rounds=0, wave=5, plants=2, ready=1, sun=500, lesson=0, once=0, kind=1):
        p = Play(level, mode); m = p.m; m.put(m.app + 0x918, mode); m.put(m.user + 0x58, rounds); p.set(0, 0); p.set(1, 1); p.flag(p.packet(1) + 0x48, ready); m.put(p.b + 0x5578, sun); [m.add_plant(c, 2, kind) for c in range(plants)]; m.put(p.b + 0x559C, lesson); m.put(p.b + 0x55A4, 0 if not lesson else 9); m.put(p.b + 0x5594, wave); p.flag(0x731C38, once); m.call(0x4179D0, p.b, seconds=20); out[name] = m.i32(p.b + 0x559C), m.i32(p.b + 0x55A4), byte(m, 0x731C38)
    [go(f"level {n}", n) for n in range(2, 9)]; go("mode 1", mode=1); go("later adventure", rounds=1); go("wave 4", wave=4); go("three", plants=3); go("three of type 9", plants=3, kind=9); go("not ready", ready=0); go("no sun", sun=0); go("a lesson runs", lesson=15); go("had it", once=1)
    return f"(lesson, time, had it) {out}", [k for k, v in out.items() if v == (9, 500, 1)] == ["level 3", "level 4", "level 6", "level 7", "three of type 9"] and out["a lesson runs"][0] == 15
@claim("playing.md Clicks, packet", "each reason for a refusal is said once a level; in level 1 only when the first advice of the level has been shown (0x55c0) (code); while letters fly it waits and cuts them short", 2)
def packet_once():
    out = {}
    def go(name, level, kind, sun, ready, first=1, flying=0):
        p = Play(level); m = p.m; p.set(0, kind); m.put(p.b + 0x5578, sun); p.flag(p.b + 0x55C0, first); p.flag(p.packet(0) + 0x48, ready); a = m.u32(p.b + 0x158); flying and (m.put(a + 0x290, 0, 50), m.put(a + 0x88, 900), m.put(a + 0x318, -1)); said = []
        for _ in range(2): m.put(p.b + 0x5604, -1); p.take(); said.append(p.advice)
        out[name] = said, m.i32(a + 0x88) if flying else None, m.i32(a + 0x318) if flying else None
    go("not ready", 1, 0, 500, 0); go("poor", 1, 0, 0, 1); go("not ready, first advice missing", 1, 0, 500, 0, 0); go("poor, first advice missing", 1, 0, 0, 1, 0); [go(k, 9, k, 5000, 1) for k in range(40, 48)]; go("not ready, letters", 1, 0, 500, 0, 1, 1); go("poor, letters", 1, 0, 0, 1, 1, 1); go("40, letters", 9, 40, 5000, 1, 1, 1)
    return f"(advice at two clicks, time of the letters, style waiting) {out}", all(v[0][0] > 0 and v[0][1] == -1 for k, v in out.items() if "missing" not in str(k)) and all(v[0] == [-1, -1] for k, v in out.items() if "missing" in str(k)) and all(v[1] == 151 and v[2] > 0 for k, v in out.items() if "letters" in str(k))
@claim("playing.md Clicks, packet", "mode 18: with a text on the screen the click leaves it, else it asks for the handle; the handle flashes at most twice more (code)", 1)
def packet_slots():
    out = {}
    for name, text, hints in (("no text, 5", 0, 5), ("a text, 5", 77, 5), ("no text, 1", 0, 1)): p = Play(9, 18); m = p.m; p.set(0, 0); a = m.u32(p.b + 0x158); m.put(a + 0x290, -1); m.put(a + 0x88, text); m.put(p.ch + 0x70, hints); p.take(); out[name] = m.i32(a + 0x88), m.i32(p.ch + 0x70), p.held
    return f"(time of the text, hint counter, in hand) {out}", out == {"no text, 5": (500, 2, 0), "a text, 5": (77, 2, 0), "no text, 1": (500, 1, 0)}

# The garden once more
@claim("garden_life.md Speed", "the plant's other animations (0x98, 0x9c, 0xa0) take over speed and moment of the body, only when the speed changes; missing ones are left out (code)", 2)
def speed():
    out = {}
    for name, fed, now, links in (("fed, three", 1, 12.0, 3), ("fed already", 1, 30.0, 3), ("no longer fed", 0, 30.0, 3), ("not fed", 0, 12.0, 3), ("none", 1, 12.0, 0)):
        p = Garden([(3, 0, 1, 1, 3)]); m = p.m; z = next(q for q in m.plants() if m.i32(q + 0x13C) == 0); base = m.u32(m.u32(m.effects + 8)); body = base + 0xA0 * (m.u32(z + 0x94) & 0xFFFF); more = []
        for i in range(3):
            if i < links: a = m.call(0x47C750, ecx=m.u32(m.effects + 8), eax=m.u32(m.effects + 8), edi=m.u32(m.effects + 8), esi=m.u32(m.effects + 8)) & 0xFFFFFFFF; more.append(a); floats(m, a + 4, .9, 1.0); m.put(z + 0x98 + 4 * i, m.u32(a + 0x9C))
            else: m.put(z + 0x98 + 4 * i, 0)
        floats(m, body + 4, .25, now); m.put(m.pots() + 0x48, m.now if fed else 0, 0); m.call(0x530540, z, eax=m.garden); out[name] = [(round(m.f32(a + 4), 2), round(m.f32(a + 8), 1)) for a in [body] + more]
    return f"(moment, speed) of body and the others {out}", all(len(set(out[k])) == 1 and out[k][0][1] != b for k, b in (("fed, three", 12.0), ("no longer fed", 30.0))) and all(out[k][0] == (.25, b) and out[k][1:] == [(.9, 1.0)] * 3 for k, b in (("fed already", 30.0), ("not fed", 12.0))) and out["none"][0][1] >= 25
@claim("garden_life.md Tools", "with the loaded wheelbarrow in hand the click sets its plant down; other tools beside a plant, on the lone pot or on what is no garden plant are put back, only the picked-up plant stays in hand (code)", 1)
def tool_left():
    out = {}
    for name, tool, load, own in (("loaded barrow", 16, 1, 1), ("empty barrow on a plant", 16, 0, 1), ("glove on a plant", 14, 0, 1), ("glove, no number", 14, 0, 0), ("glove beside", 14, 0, None), ("held 17 on a plant", 17, 0, 1)):
        p = real(Garden, [(0, 0, 1, 1, 3)] + ([(5, 2, 0, 0, 3)] if load else [])); m = p.m; m.put(p.b + 0x5564, 7); m.put(m.app + 0x970, -1); z = next(q for q in m.plants() if m.i32(q + 0x13C) == 0); p.grab(tool); spot = m.i32(z + 8) + 40, m.i32(z + 0xC) + 40; own == 0 and [m.put(q + 0x13C, -1) for q in m.plants()]
        if own is None: spot = 790, 595
        if load: spot = next((m.i32(a) + 40, m.i32(a + 4) + 40) for a in range(0x725120, 0x725320, 16) if (m.i32(a + 8), m.i32(a + 12)) == (4, 2))
        m.sounds.clear(); m.call(0x52DFF0, *spot, eax=tool, ecx=m.garden, seconds=30); out[name] = m.i32(p.hand + 0x30), [(m.i32(m.pots(i) + 4), m.i32(m.pots(i) + 8), m.i32(m.pots(i) + 12)) for i in range(1 + load)]
    return f"(in hand after, places of the plants) {out}", out["loaded barrow"] == (0, [(0, 1, 1), (0, 4, 2)]) and out["empty barrow on a plant"][1][0][0] == 2 and out["glove on a plant"][0] == 3 and [out[k][0] for k in ("empty barrow on a plant", "glove, no number", "glove beside", "held 17 on a plant")] == [0, 0, 0, 17]

@claim("tutorial.md and text.md", "a typed word refused while letters fly: its line waits in style 13 and the flying ones are cut to 101 updates more than 0x294; without letters it comes at once for 500 (code)", 1)
def typed():
    out = {}
    for n in (6, 7, 8):
        for flying in (0, 1):
            p = Play(9); m = p.m; base = m.app + 0x9B0; [m.put(base + 4 * i, 0x1000 + i) for i in range(10)]; m.replace(0x52AE10, lambda w: w.ret(int(w.arg(0) == 0x1000 + n), 8)); m.put(m.app + 0x91C, 3); m.put(m.user + 0x120, 0); a = m.u32(p.b + 0x158); m.put(a + 0x290, 0 if flying else -1, 50); m.put(a + 0x88, 900 if flying else 0); m.put(a + 0x318, -1); m.call(0x41EA90, edx=p.b, ecx=65); out[n, flying] = m.i32(a + 0x88), m.i32(a + 0x318), byte(m, p.b + 0x5776 + n)
    return f"(time, waiting style, look on) by word and letters {out}", all(v == ((151, 13, 0) if k[1] else (500, -1, 0)) for k, v in out.items())
@claim("plant_life.md Drawing", "flat: the picture stands 60 below the plant's place, for type 33 45, for type 35 70 (code)", 1)
def flat():
    out = {}
    for kind in (0, 33, 35):
        for state in (0, 1): p = Play(9); m = p.m; q = m.add_plant(3, 2, kind); m.write(q + 0x142, bytes([state])); y = []; k = Ink(p); k.on("Graphics_SetScale", lambda x: ()); k.on("Plant_DrawShadow", lambda x: (y.append(f_(x, 3)),)); k.on("Reanim_Draw", lambda x: ()); m.replace(ADDRESS["PlantImage_Draw"], lambda x: (y.append(f_(x, 3)), x.ret())); m.call(0x46BEE0, q, k.g); out.setdefault(kind, []).append(y[0])
    return f"(place of the flat picture, after that of the standing one) {out}", [round(b - a) for a, b in out.values()] == [60, 45, 70]
@claim("almanac.md Almanac", "a plant's text higher than its box: the slider comes with the box and the text's height, one step is 85 hundredths of the box's share (code)", 1)
def slider():
    out = {}; calls = []
    for tall in (20, 100, 170, 400):
        m = real(lambda: world.World()); s = m.alloc(0xA00); g = Ink(type("P", (), {"m": m})()).g; seen = []; stub = m.alloc(16); w = m.alloc(16); vt = m.alloc(0x200); m.put(w, vt); m.put(s + 0x190, m.app); m.put(s + 0x1A4, w)
        for o, n in ((0x7C, 4), (0x80, 8), (0x120, 8), (0x124, 8), (0x144, 16)):
            a = m.alloc(16); m.put(vt + o, a); m.replace(a, lambda x, o=o, n=n: (seen.append((o, [x.arg(i) for i in range(n // 4)])), x.ret(0, n)))
        m.replace(0x5282D0, lambda x: (calls.append(x.arg(0)), x.ret(tall if len(calls) % 2 == 0 else 20, pops(0x5282D0)))); m.call(0x402930, s, g, seconds=60); step = next((struct.unpack("<d", struct.pack("<2I", *v))[0] for o, v in seen if o == 0x120), None); out[tall] = [v[0] for o, v in seen if o == 0x7C], step and round(step, 2), m.i32(s + 0x828), m.i32(s + 0x850)
    return f"{len(calls)} texts measured; (slider on, step, box, text) by height {out}", all(v[0] == [int(v[3] > v[2])] and (v[1] is None or abs(v[1] - 85 * v[2] / v[3]) < .1) for v in out.values()) and len({v[0][0] for v in out.values()}) == 2

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, "agrees" if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"could not run: {type(e).__name__} {str(e)[:260]} at line {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_play2' in t.filename]}", "?", time.time() - start
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not (names := [a for a in sys.argv[1:] if a != "--time"]) or any(a in c[3].__name__ for a in names)]
    with ProcessPoolExecutor(5) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("DIFFERS", "differ"), ("?", "without a result"))))
    sys.exit(any(done[i][2] != "agrees" for i in wanted))
