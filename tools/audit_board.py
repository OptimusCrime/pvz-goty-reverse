#!/usr/bin/env python3
"""Audit of claims on the board, pick-ups, waves, plant choice, special modes and the end of a level that had only been read: the result the note leads one to expect, then the original's in the emulator.

  python tools/audit_board.py [part of a note's name or a case's name]
One line per claim: note, claim, what was measured, "agrees", "DIFFERS" with what the note says, or "read again" where the expected value had to come from the code.
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from audit_levels import clear, gone, item, weighted
from audit_rest import coins_made, table, yes
from more_rules import floats, items, make, runs
from screen_rules import ASK, FILL, UPGRADE, WARNINGS, chooser
from zombie_rules import byte, place

AGAIN = "read again"
coin = lambda m, kind, way=0, x=300, y=300: m.call(0x40FF90, x, y, kind, way, ecx=m.board) & 0xFFFFFFFF
mowers = lambda m: m.records(0x118, 0x48, 0x30)
def shot(m, kind): return m.call(0x410BA0, 300, 200, 400000, 2, kind, eax=m.board) & 0xFFFFFFFF

# board_small_parts.md
def present():
    m = make(1, 61); by = {}
    for mode in range(51, 71): m.put(m.app + 0x918, mode); due = [r + 1 for r in range(30) if (m.put(m.challenge + 0x6C, r), yes(m.call(0x42D520, edx=m.challenge)))[1]]; by.setdefault(runs(due), []).append(mode)
    return {k: runs(v) for k, v in by.items()}
def repair():
    m = make(1, 20, begin=True); out = []; slot = m.bank + 0x28 + 0x50 * 4 + 0x48
    for count in (4, 5):
        for hole in (0, 1): m.put(m.bank + 0x24, count); m.write(slot, b"\0"); m.write(m.challenge + 0x14 + 7, bytes([hole])); m.call(0x424920, eax=m.challenge); out.append(byte(m, slot))
    return out
def shovel():
    out = []
    for level, mode in ((35, 0), (1, 51)): m = make(level, mode, begin=True); m.write(m.board + 0x55EE, b"\0"); m.call(0x42D150, ecx=m.challenge); out.append(byte(m, m.board + 0x55EE))
    return out
def button():
    m = make(1, 31, begin=True); out = []; vt = table(m, {0xC: 16, 0x10: 4}); b = m.alloc(0x200); m.put(b, vt); m.put(m.board + 0x164, b); placed = []; m.replace(m.u32(vt + 0xC), lambda w: (placed.append([w.arg(i) for i in range(4)]), w.ret(0, 16)))
    for rounds, playing, pause in ((0, 0, 0), (2, 0, 0), (0, 10, 0), (2, 0, 100)): placed.clear(); m.write(b + 0x105, b"\1"); m.put(m.challenge + 0x54, playing); m.put(m.challenge + 0x6C, rounds); m.put(m.board + 0x561C, pause); m.call(0x430320, esi=m.challenge); out.append(tuple(placed[0][:3]) if placed else None)
    return out
# seed_choice.md
def asked(level, mode=0, later=0, chosen=(), rounds=0, there=()):
    m, s = chooser(level=level, mode=mode, rounds=rounds); m.put(m.app + 0x91C, 2); m.put(m.u32(m.board + 0x178) + 0x6C, later); seen = []; [m.add_plant(3, 2, k) for k in there]
    for i in chosen: m.put(s + 0xBC + 60 * i + 0x24, 1)
    m.replace(ASK, lambda w: (seen.append(bytes(w.read(w.arg(3), 60)).split(b"\0")[0].decode().replace("[SEED_CHOOSER_", "").replace("_WARNING]", "").lower()), w.ret(1000, 0x1C))); m.replace(FILL, lambda w: w.ret(0, 4)); m.replace(UPGRADE, lambda w: w.ret(1, 8)); m.call(WARNINGS, esi=s); return seen
def sun_later(): return [len(asked(1, 1, r)) for r in (0, 2)]
def pool_later(): return [len(asked(1, 3, r, (1,))) for r in (0, 2)]
def roof_later(): return [len(asked(1, 5, r, (1,), 1)) for r in (0, 2)]
def flyers(): return [len(asked(33, chosen=(1, 16), there=t)) for t in ((), (0,), (43,), (26,))]
def lawn_back():
    m, s = chooser(); out = []
    for state in (1, 0):
        for t in (100, 101, 250, 251): m.put(s + 0xD50, state, t); m.call(0x494C60, ecx=s); out.append(m.i32(s + 0xD54))
    return out
def knows():
    m = make(1); out = []
    for f in (0x459890, 0x4598B0):
        n = [k for k in range(1, 51) if (m.put(m.user + 0x50, k), yes(m.call(f, eax=m.app)))[1]]; out.append(n[0]); m.put(m.user + 0x50, 1); m.put(m.user + 0x58, 1); out.append(yes(m.call(f, eax=m.app))); m.put(m.user + 0x58, 0)
    m.put(m.user + 0x374, 1); return out + [yes(m.call(0x4598B0, eax=m.app))]
# pickups.md, objects_life.md
def lies(mode, state=0, kind=4):
    m = make(9 if not mode else 1, mode, begin=True); clear(m); m.step(); m.put(m.challenge + 0x54, state); m.put(m.board + 0x5550, 1 << 30); c = coin(m, kind, 7)
    for n in range(1, 2500):
        m.step()
        if byte(m, c + 0x38): return n
    return "never"
def coin_stays(): return lies(0), lies(0, kind=3) - lies(0)
def coin_stand(): return [lies(31, s) for s in (10, 0)]
def picked_itself():
    m = make(9); out = []
    for kind in (4, 1): c = coin(m, kind, 5); n = next(n for n in range(1, 300) if (m.step(), byte(m, c + 0x50))[1]); out.append(n)
    return out
def lying_times():
    m = make(9); c = coin(m, 1); by = {}; ask = lambda k: (m.put(c + 0x58, k), m.call(0x436DA0, ecx=c))[1]
    for k in range(1, 28): by.setdefault(ask(k), []).append(k)
    out = [{k: runs(v) for k, v in sorted(by.items())}]; m.write(c + 0xC9, b"\1"); out.append(ask(1)); m.write(c + 0xC9, b"\0"); m.put(m.app + 0x918, 43); out += [ask(1), ask(3)]; packet = []
    for mode in range(73): m.put(m.app + 0x918, mode); ask(16) == 1500 and packet.append(mode)
    m.put(m.app + 0x918, 0); m.put(m.user + 0x50, 35); return out + [runs(packet), ask(16)]
def marked():
    out = []
    for level, rounds, dropped in ((11, 0, 0), (11, 0, 1), (11, 1, 0), (12, 0, 0)): m = make(level, rounds=rounds); c = coin(m, 1); m.write(m.board + 0x5764, bytes([dropped])); out.append(runs([k for k in range(1, 28) if (m.put(c + 0x58, k), yes(m.call(0x436D30, ecx=c)))[1]]))
    return out
def count_again():
    m = make(9); out = []
    for k in range(1, 28):
        c = coin(m, k); m.put(m.board + 0x5788, 9); m.put(c + 0x3C, 1); m.call(0x434800, eax=c); m.i32(m.board + 0x5788) or out.append(k)
    return runs(out)
def goals():
    out = []
    for kind in (4, 1, 25):
        m = make(9); c = coin(m, kind, 0, 400, 300); m.replace(0x455530, lambda w: w.ret(0, 0x1C)); m.call(0x435DC0, ecx=c); at = None
        for _ in range(300):
            m.step()
            if byte(m, c + 0x38): break
            at = m.f32(c + 0x24), m.f32(c + 0x28)
        goal = {4: (15, 0), 1: (39, 558), 25: (35, 487)}[kind]; out.append(max(abs(a - b) for a, b in zip(at, goal)) < 16)
    return out
def spare():
    out = []
    for field, v in ((0, 0), (0x5624, 1), (0x561C, 100), (0x5618, 100)):
        m = make(9); m.call(0x40F0C0, m.board); m.put(m.board + 0x620, 2); field and m.put(m.board + field, v); m.call(0x45EF20, eax=mowers(m)[2]); out.append((m.i32(m.board + 0x620), len(mowers(m))))
    return out
def flat():
    m = make(9); m.call(0x40F0C0, m.board); a = mowers(m)[2]; m.call(0x45F0C0, ecx=a); z = m.add_zombie(0, 2); place(m, z, 0); n = 0
    while not byte(m, a + 0x30) and n < 700: m.step(); n += 1
    return n, byte(m, z + 0xEC)
def speeds():
    out = []
    for level, bought in ((9, 0), (21, 1)):
        m = make(level); gone(m, (mowers(m), 0x30)); m.put(m.user + 0x244, bought, bought); m.call(0x40F0C0, m.board); a = next(a for a in mowers(m) if m.i32(a + 0x14) == 2); m.put(a + 0x2C, 2); floats(m, a + 8, 300); m.step(3); p = m.f32(a + 8); m.step(); out.append(round(m.f32(a + 8) - p, 2)); last = 0
        while not byte(m, a + 0x30): last = m.f32(a + 8); m.step()
        out.append(last <= 800 < last + out[-1])
    return out
def boxes():
    m = make(9); r = m.alloc(16); out = {}
    for k in range(14): s = shot(m, k); m.put(s + 8, 300, 200, 40, 30); m.put(s + 0x5C, k); m.call(0x476C10, esi=s, ecx=r); v = [m.i32(r + 4 * i) for i in range(4)]; out.setdefault((v[0] - 300, v[1] - 200, v[2], v[3]), []).append(k)
    return {k: runs(v) for k, v in out.items()}
def torch():
    m = make(9); out = []; s = shot(m, 0); kind = lambda: m.i32(s + 0x5C); m.call(0x476D00, s, eax=3); out.append(kind()); s = shot(m, 1); m.call(0x476E50, eax=s, ebx=3); out.append(kind()); m.call(0x476D00, s, eax=3); out.append(kind()); m.call(0x476D00, s, eax=4); out.append(kind()); return out
def gift():
    m = make(45, rounds=1); c = coin(m, 17, 7); m.call(0x435DC0, ecx=c); fades = None
    for n in range(1, 400):
        m.step(); fades = fades or (n if m.i32(c + 0x3C) else None)
        if byte(m, c + 0x38): break
    return fades, n
# waves.md
def big():
    out = []
    for level, mode, rounds in ((1, 0, 0), (1, 0, 1), (3, 0, 0), (12, 0, 0), (3, 0, 1), (1, 16, 1)): m = make(level, mode, rounds=rounds); out.append((m.i32(m.board + 0x557C), runs([w for w in range(m.i32(m.board + 0x557C)) if yes(m.call(0x40C560, w, edx=m.board))])))
    return out
def early():
    out = []
    for passed, health, left in ((400, 270, 2000), (401, 270, 2000), (401, 271, 2000), (900, 270, 201), (900, 270, 150)):
        m = make(12, begin=True); clear(m); m.step(); m.put(m.board + 0x5594, 3); z = m.add_zombie(0, 2, 2); m.put(z + 0xC8, health); m.put(m.board + 0x55AC, 270); m.put(m.board + 0x55B4, left + 1, left + passed); m.call(0x40C560, 0, edx=m.board); m.step(); out.append(m.i32(m.board + 0x55B4))
    return out
def pause():
    out = []
    for wave in (8, 9):
        m = make(12, begin=True); clear(m); m.put(m.board + 0x5594, wave); m.put(m.board + 0x55B4, 7, 2000); row = []
        for _ in range(4): m.step(); row.append(m.i32(m.board + 0x55BC))
        out.append([v for v in row if v][:1])
    return out
# board_life.md
def killed():
    m = make(9); clear(m); m.step(); zs = [m.add_zombie(0, r) for r in range(5)] + [m.add_zombie(23, 2)]; [place(m, z, 300) for z in zs]; far = m.add_zombie(0, 2); place(m, far, 700)
    ladders = {(c, r): item(m, 3, c, r) for c in range(7) for r in range(5)}; n = m.call(0x421460, m.board, 2, 340, 330, 150, 1, 0, 0x7F); m.step(); dead = [i for i, z in enumerate(zs + [far]) if byte(m, z + 0xEC) or m.i32(z + 0x28) in (1, 2, 3)]; went = [k for k, g in ladders.items() if byte(m, g + 0x20)]
    return n, dead, (min(went), max(went), len(went)) if went else None
def last_graves():
    out = []
    for mode in (1, 2, 7, 12):
        row = []
        for have in (7, 8, 11, 12):
            m = make(1, mode, rounds=1); clear(m); m.step(); [item(m, 1, 4 + i % 5, i // 5) for i in range(have)]; m.put(m.board + 0x5594, m.i32(m.board + 0x557C) - 1); m.call(0x42A350, ecx=m.challenge); row.append(len(items(m, 1)) - have)
        out.append(row)
    return out
def grave_columns():
    m = make(1, 45); clear(m); m.step(); [m.call(0x42A210, m.challenge, eax=m.challenge, ecx=m.challenge, esi=m.challenge, edi=m.challenge) for _ in range(25)]; return runs({m.i32(g + 0x10) for g in items(m, 1)})
# level_end.md
def last_one():
    out = []; ready = lambda m: m.put(m.board + 0x5594, m.i32(m.board + 0x557C))
    def one(m, other=None, own=0):
        made = coins_made(m); z = m.add_zombie(0, 2); m.put(z + 0x6C, own); m.write(z + 0xBA, b"\0"); other and other(m); m.call(0x544900, z); return any(t > 6 for t, *_ in made)
    def second(wave, head=1): return lambda m: (lambda y: (m.put(y + 0x6C, wave), m.write(y + 0xBA, bytes([head]))))(m.add_zombie(0, 1))
    for other in (None, second(3), second(3, 0), second(-2), second(-3)): m = make(9); clear(m); m.step(); ready(m); out.append(one(m, other))
    for own in (-2, -3): m = make(9); clear(m); m.step(); ready(m); out.append(one(m, own=own))
    m = make(9); clear(m); m.step(); m.put(m.board + 0x5594, m.i32(m.board + 0x557C) - 1); out.append(one(m))
    for left in (1, 0): m = make(15); clear(m); m.step(); ready(m); m.put(m.board + 0x55B4, left); out.append(one(m))
    return out
def taken():
    m = make(9); took = []; m.replace(0x435DC0, lambda w: (took.append(1), w.ret())); out = []
    for way in (0, 5): out.append(runs([k for k in range(1, 28) if (took.clear(), m.call(0x435D60, esi=coin(m, k, way)), took)[2]]))
    return out
def third_round():
    m = make(35, begin=True); m.replace(ENTER, lambda w: w.ret()); m.replace(SAY, lambda w: w.ret(0, 4)); m.put(m.challenge + 0x6C, 1); m.put(m.board + 0x561C, 500); out = []
    for n in range(1, 211):
        m.step()
        if n in (199, 200): out.append(m.i32(m.board + 0x561C))
    return out
def paying():
    out = []
    for rounds in (0, 1): m = make(1, rounds=rounds); out.append(runs([n for n in range(1, 51) if (m.put(m.board + 0x5568, n), yes(m.call(0x420E70, edx=m.board)))[1]]))
    return out
# minigames.md
def hammer(level, mode):
    m = make(level, mode, begin=True); last = m.i32(m.board + 0x557C); waits, fast = [], 0
    for _ in range(60): clear(m); m.call(0x41F690, esi=m.board); m.put(m.board + 0x5594, last - 1); m.put(m.board + 0x55B4, 1500); [item(m, 1, c, r) for c in (4, 6) for r in range(3)]; m.put(m.challenge + 0x58, 1); m.call(0x429B50, m.challenge); waits.append(m.i32(m.challenge + 0x58)); fast = max([fast, *(m.f32(z + 0x34) for z in m.zombies())])
    return last, min(waits), max(waits), round(fast, 1)
def groups(job): n, a, b, f = hammer(*job); return f"{n} waves, pause {'30-60 or a little more' if a <= 45 and b <= 75 else f'{a}-{b}'}, speed up to {f:.0f}"
def hammer_30(): return groups((1, 30))
def hammer_15(): return groups((15, 0))
def types():
    out = {}
    for rounds in (0, 2):
        for mode in (1, 5, 6, 15, 22, 36, 30, 25):
            m = make(1, mode, rounds=rounds); m.write(m.board + 0x54EC, bytes(34)); m.call(0x4293C0, esi=m.challenge); out.setdefault(runs([k for k in range(34) if byte(m, m.board + 0x54EC + k)]), []).append((rounds, mode))
    return out
def gate_places():
    m = make(1, 26, begin=True); g = items(m, 4) + items(m, 5); seen = []; m.replace(0x51F8B0, lambda w: (seen.append([(w.i32(w.arg(0) + 12 * i), w.i32(w.arg(0) + 12 * i + 4)) for i in range(w.edi)]), w.ret(w.arg(0)))); m.call(0x42AF70, m.challenge, m.alloc(8), m.alloc(8)); places = seen[0]; rows = {r for _, r in places}
    return runs({c for c, _ in places}), len(rows), len(places) == 10 * len(rows) - sum(m.i32(a + 0x14) in rows for a in g)
def big_suns():
    out = []
    for mode in (0, 37): m = make(6 if not mode else 1, mode); made = coins_made(m); m.put(m.board + 0x5550, 1); m.call(0x416F60, esi=m.board); out.append([k for k, *_ in made])
    return out
def pictures():
    out = []
    for mode in (22, 36, 40):
        m = make(1, mode); clear(m); m.step(); at = {22: 0x72ABE0, 36: 0x72AA30, 40: 0x72AB08}[mode]; want = [(c, r, m.i32(at + 4 * (9 * r + c))) for r in range(6) for c in range(9)]; want = [v for v in want if v[2] != -1]; ends = []; m.replace(0x4285B0, lambda w: (ends.append(1), w.ret(0, 4)))
        for c, r, k in want[:-1]: m.add_plant(c, r, k)
        m.call(0x428800, m.challenge); a = len(ends); c, r, k = want[-1]; m.add_plant(c, r, 0); m.call(0x428800, m.challenge); b = len(ends); [m.write(p + 0x141, b"\1") for p in m.plants() if m.i32(p + 0x24) == 0]; m.add_plant(c, r, k); m.call(0x428800, m.challenge); out.append((a, b, len(ends)))
    return out
# puzzles.md
def belt_waits():
    out = {}
    for level, mode in ((10, 0), (50, 0), (1, 35), (1, 26), (1, 46), (1, 21), (1, 27)):
        m = make(level, mode, begin=True); weighted(m); row = []
        for n in (0, 4, 5, 6, 7, 8, 9): [m.put(m.bank + 0x5C + 0x50 * s, 3 if s < n else -1) for s in range(10)]; m.put(m.challenge + 0x68, -1); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); row.append(m.i32(m.challenge + 0x5C))
        out[f"m{mode}" if mode else f"L{level}"] = row
    return out
def pads():
    out = []
    for level, mode, kind, numbers in ((30, 0, 16, (0, 17, 18)), (45, 0, 33, (0, 34, 35)), (1, 27, 33, (34, 35, 44, 45))):
        row = []
        for n in numbers:
            m = make(level, mode, begin=True); clear(m); m.step(); seen = weighted(m); free = [(c, r) for c in range(9) for r in ((2, 3) if kind == 16 else range(5))]; [m.add_plant(*free[i], kind) for i in range(n)]
            for s in range(10): m.put(m.bank + 0x5C + 0x50 * s, -1)
            m.put(m.challenge + 0x68, -1); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); row.append(seen[-1].get(kind) == 1)
        out.append(row)
    return out
def fish():
    out = []
    for health, age, state in ((150, 100, 0), (151, 100, 0), (150, 14, 0), (150, 15, 0)):
        m = make(1, 23, begin=True); clear(m); m.step(); z = m.add_zombie(11, 0); place(m, z, 300); floats(m, z + 0x30, 200); m.put(z + 0xC8, health); g = item(m, 6, 0, 0); m.put(g + 0x18, age); floats(m, g + 0x24, 340, 230); m.call(0x53D810, eax=z); out.append(m.i32(z + 0xC8))
    return out
def first_hole():
    m = make(1, 20, begin=True); m.step(200); out = []
    for n in (0, 4): m.put(m.bank + 0x24, n); m.call(0x4280E0, m.challenge, ecx=m.plants()[n]); out.append(m.i32(m.bank + 0x24))
    return out
def hint():
    m = make(1, 20, begin=True); lit = lambda: sum(m.i32(p + 0xBC) > 0 for p in m.plants()); rest = None
    for n in range(1, 2600):
        m.step(); rest = rest or (n if m.i32(m.challenge + 0x54) == 0 else None)
        if lit(): return n - rest + 1, lit()
    return "none"
# data_details.md
def edges():
    m = make(1); a, b = m.alloc(16), m.alloc(16); m.put(a, 100, 100, 50, 50); return [m.call(0x478800, eax=a, ecx=(m.put(b, *v), b)[1]) & 255 for v in ((150, 100, 9, 9), (149, 149, 9, 9), (100, 150, 9, 9), (90, 100, 10, 9), (91, 91, 10, 10))]
def pots():
    m = make(1); a = m.alloc(0x58); seen = set(), set()
    for _ in range(80): m.call(0x470EB0, 7, esi=a); seen[0].add(m.i32(a + 0x2C)); seen[1].add(m.i32(a + 0x10))
    return runs(seen[0]), runs(seen[1]), m.i32(a)
ENTER, SAY = 0x4599D0, 0x459C70
B, S, P, O, W, L, E, G, Z, D = "board_small_parts", "seed_choice", "pickups", "objects_life", "waves", "board_life", "level_end", "minigames", "puzzles", "data_details"
CASES = [
 (B, "a present is due every third round in mode 70, every tenth in 60, every round elsewhere", {"1-30": "51-59 61-69", "10 20 30": "60", "3 6 9 12 15 18 21 24 27 30": "70"}, present),
 (B, "the repair packet is there while there is a hole, only with five packets (four without, with a hole; five the same)", [0, 0, 0, 1], repair),
 (B, "the shovel advice comes in level 35 only", [1, 0], shovel),
 (B, "last stand's button at (300, 559) 210 wide before the first round, at (270, 559) 257 wide later; not while it plays, nor in the pause", [(300, 559, 210), (270, 559, 257), None, None], button),
 (S, "survival without a sun maker: question in the first round, not in a later one", [1, 0], sun_later),
 (S, "survival on the pool without 16, 19, 24: question in the first round, not in a later one", [1, 0], pool_later),
 (S, "survival on the roof without 33: question in the first round and in a later one", [1, 1], roof_later),
 (S, "level 33 without 26, 27, 43: question with an empty lawn, with a type 0, a 43, a 26 standing (not for the last two)", [1, 1, 0, 0], flyers),
 (S, "a click while looking at the lawn sets the timer to 251 between 100 and 250 (exact limits read again), not in the other state", [100, 251, 251, 251, 100, 101, 250, 251], lawn_back, AGAIN),
 (S, "almanac from level 15, store from level 25 or by 0x374; both in level 1 of a later adventure", [15, True, 25, True, True], knows),
 (P, "a sun stays 750 at rest and fades for 15; type 3 stays 750 longer", (765, 750), coin_stays),
 (P, "in last stand a sun ages while a round plays, not while building", [765, "never"], coin_stand),
 (P, "way 5 is picked up by itself after 80 updates, sun and money", [80, 80], picked_itself),
 (P, "one of types 1 and 2 that fades away starts the count again, no other type", "1-2", count_again),
 (P, "while there are mowers in reserve one comes in for a used one, not when the level is won or ends (reserve, mowers)", [(1, 5), (2, 4), (2, 4), (2, 4)], spare),
 (P, "mowers go 3.33 per update, those for water 2.5, and are gone past x 800", [3.33, True, 2.5, True], speeds),
 (O, "a flattened mower lies 500 updates and takes no part", (500, 0), flat),
 (O, "lying time 1,500 for 3, 17, 23 and marked ones, 750 for others; 6,000 for all in the garden; packets 1,500 in the vase modes, mode 18 and level 35", [{750: "1-2 4-16 18-22 24-27", 1500: "3 17 23"}, 1500, 6000, 6000, "18 51-60", 1500], lying_times),
 (O, "marked: those shown in the middle and 25 to 27; 1 and 2 only in level 11 of the first round until one was dropped", ["1-2 7-15 18-22 24-27", "7-15 18-22 24-27", "7-15 18-22 24-27", "7-15 18-22 24-27"], marked),
 (O, "sun flies to 15, 0, money to 39, 558, trophies to 35, 487", [True, True, True], goals),
 (O, "a plant for the garden shines 200 updates, then fades for 15", (200, 215), gift),
 (O, "shots' boxes (left, top, width, height for a picture of 40 x 30)", {(-15, 0, 55, 30): "0-1 13", (0, 0, 40, 30): "2 4 7 9-10 12", (20, 0, 60, 30): "3 5", (0, 0, 30, 30): "6", (-25, 0, 65, 30): "8", (-95, -100, 230, 230): "11"}, boxes),
 (O, "a torch makes 0 into 6, 1 into 0; the same column does not work twice, the next one does", [6, 0, 0, 6], torch),
 (W, "big waves: every 10th; first adventure under 10 waves the last; never in level 1 the first time (waves, indices)", [(4, 'none'), (20, '9 19'), (8, '7'), (20, '9 19'), (20, '9 19'), (20, '9 19')], big),
 (W, "more than 400 passed and health at or below the threshold cut the time to 200, a shorter time stays", [2000, 200, 2000, 200, 150], early),
 (W, "the pause of 750 begins before a big wave only", [[], [750]], pause),
 (L, "killed in a circle: rows one up and down, not one beyond the reach, only the dead are counted; ladders within one column and row", (3, [1, 2, 3], ((2, 1), (4, 3), 9)), killed),
 (L, "survival's last wave: one more grave at night only, under 8 in modes 1 to 5, under 12 in the others (with 7, 8, 11, 12)", [[0, 0, 0, 0], [1, 0, 0, 0], [1, 1, 1, 0], [1, 1, 1, 0]], last_graves),
 (L, "new graves of the waves stand in columns 4 to 8", "4-8", grave_columns),
 (E, "reward: alone yes; other with a head no, without yes, other at -2 and -3 counts too, so no; itself at -2 and -3 no; a wave left no; hammer level with time left no, without yes", [True, False, True, False, False, False, False, False, False, True], last_one),
 (E, "picked up at the end: money, sun, 17, 23, 25 to 27; money in way 5 not", ["1-6 17 23 25-27", "4-6 17 23 25-27"], taken),
 (E, "between the rounds of level 35 the count goes from 300 to 100: after 199 and 200 updates", [301, 100], third_round),
 (E, "mowers left pay from level 11 on in the first adventure, always in later ones", ["11-50", "1-50"], paying),
 (G, "hammer, mode 30: the pause between groups has fallen to 30-60 before the last wave, speed up to 3", "12 waves, pause 30-60 or a little more, speed up to 3", hammer_30),
 (G, "hammer, level 15: does not get as far", "8 waves, pause 62-124, speed up to 2", hammer_15),
 (G, "types allowed: modes 1 to 5 0 and 2, 6 to 15 and those without a list 0, 2, 4; from the second adventure on 19 as well, not in 30 and 25, which has its own list", {'0 2': [(0, 1), (0, 5)], '0 2 4': [(0, 6), (0, 15), (0, 22), (0, 36), (0, 30), (2, 30)], '0 2 7 11': [(0, 25), (2, 25)], '0 2 19': [(2, 1), (2, 5)], '0 2 4 19': [(2, 6), (2, 15), (2, 22), (2, 36)]}, types, AGAIN),
 (G, "a gate's new place is any free square of columns 0 to 9 outside the rows of the pair", ("0-9", 3, True), gate_places),
 (G, "mode 37 lets fall type 6 instead of 4", [[4], [6]], big_suns),
 (G, "pictures: no end with one missing, none with a wrong plant there, end with the right one", [(0, 0, 1)] * 3, pictures),
 (Z, "belt waits with 0, 4, 5, 6, 7, 8, 9 packets and their factors", {k: [int(v * f) for v in (400, 400, 425, 425, 500, 500, 1000)] for k, f in (("L10", 1), ("L50", .875), ("m35", .875), ("m26", 1.5), ("m46", 1.5), ("m21", 2), ("m27", 3))}, belt_waits),
 (Z, "weight 1 for type 16 with 18, for 33 with 35, in mode 27 with 45, not with one fewer", [[False, False, True], [False, False, True], [False, False, False, True]], pads),
 (Z, "aquarium: from health 150 down they eat, 200 more up to the maximum of 300; food of 14 updates not yet, of 15", [300, 151, 150, 300], fish),
 (Z, "match three: a hole brings the fifth packet once the first run has opened four, none before that (packets after a hole with 0 and with 4)", [0, 5], first_hole),
 (Z, "match three: 1,500 updates without a move light up the three plants of a possible one", (1500, 3), hint),
 (D, "rectangles that only meet at an edge do not overlap", [0, 1, 0, 0, 1], edges),
 (D, "a new pot plant wants 3 to 5 waterings and faces one of two ways", ("3-5", "0-1", 7), pots),
]
SLOW = [hint, hammer_30, hammer_15, pads, belt_waits, coin_stand, coin_stays]
def run(i):
    note, claim, expected, f, *how = CASES[i]
    try: got = f()
    except Exception as e: return i, f"{note}: {claim}: could not be measured, {type(e).__name__} {str(e)[:200]}"
    return i, f"{note}: {claim}: {got}: " + ((how[0] if how else "agrees") if got == expected else f"DIFFERS, the note says {expected}")

if __name__ == "__main__":
    name = lambda i: CASES[i][0] + " " + CASES[i][3].__name__; jobs = [i for i in range(len(CASES)) if len(sys.argv) < 2 or any(a in name(i) for a in sys.argv[1:])]
    with ProcessPoolExecutor(4) as pool:
        started = {i: pool.submit(run, i) for i in sorted(jobs, key=lambda i: SLOW.index(CASES[i][3]) if CASES[i][3] in SLOW else 99)}; texts = [started[i].result()[1] for i in jobs]
    print(*texts, sep="\n"); print(f"{len(jobs)} claims, {sum(t.endswith(': agrees') for t in texts)} agree, {sum(t.endswith(AGAIN) for t in texts)} read again")
