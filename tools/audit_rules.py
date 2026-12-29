#!/usr/bin/env python3
"""Audit of claims on rules, garden, shop, program, puzzles, starting and ending a level that had only been read, each also in a situation that could switch the rule off: the result the note leads one to expect, then the original's in the emulator.

  python tools/audit_rules.py [part of a note's name or a case's name]
One line per claim: note, claim, what was measured, "agrees", "DIFFERS" with what the note says, or "read again" where the expected value had to come from the code.
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from audit_levels import clear, item
from audit_rest import coins_made, table, yes
from garden import START, garden
from garden_rules import grid, money, quiet, shop, tree_world
from more_rules import floats, make, runs
from screen_rules import chooser
from zombie_rules import byte, place

AGAIN = "read again"
def told(m):
    """Achievements given, by number."""
    seen = []; m.replace(0x45BC00, lambda w: (seen.append(w.i32(w.ecx)), w.ret(0, 8))); return seen

# levels.md
def sun_ending():
    out = []
    for field in (0, 0x5624, 0x561C, 0x5618): m = make(6); made = coins_made(m); field and m.put(m.board + field, 1); m.put(m.board + 0x5550, 1); m.call(0x416F60, esi=m.board); out.append(len(made))
    return out
def sun_first():
    out = []
    for rounds in (0, 1):
        for plant in (0, 1): m = make(1, rounds=rounds, begin=True); clear(m); m.step(); made = coins_made(m); plant and m.add_plant(1, 2, 0); m.put(m.board + 0x5550, 1); m.call(0x416F60, esi=m.board); out.append(len(made))
    return out
def later_start():
    out = []
    for level, rounds in ((1, 0), (1, 1), (2, 0), (2, 1), (3, 1)): m = make(level, rounds=rounds, begin=True, still=False); out.append((sum(m.i32(m.board + 0x5F0 + 4 * r) != 0 for r in range(6)), m.i32(m.board + 0x5578), m.i32(m.board + 0x55B4)))
    return out
def round_waits():
    out = []
    for mode in (1, 7, 13):
        m = make(1, mode, rounds=1, begin=True); a = m.i32(m.board + 0x557C)
        for f, pop in ((0x410200, 0), (0x523A60, 4), (0x454B00, 0), (0x43EE90, 4)): m.replace(f, lambda w, pop=pop: w.ret(0, pop))
        m.put(m.challenge + 0x6C, 1); m.replace(ERASE, lambda w: w.ret(1, 4)); m.call(0x40E1C0, m.board, seconds=20); b = m.i32(m.board + 0x55B4); out.append((a, b))
    return out
def fogless():
    out = []
    for level, mode in ((31, 0), (39, 0), (40, 0), (1, 21), (1, 41), (1, 47), (1, 4)): m = make(level, mode, rounds=1 if mode else 0); out.append(int(yes(m.call(0x41FD20, edx=m.board))))
    return out
def swimmers(): m = make(1); return runs([k for k in range(34) if yes(m.call(0x546B30, eax=k))])
# rules.md
def by_mode():
    m = make(6); m.call(0x40F0C0, m.board); seen = told(m); by = {}
    for scene in (0, 1, 2, 4):
        m.put(m.board + 0x5564, scene); m.write(m.board + 0x5784, b"\0\0"); m.write(m.board + 0x5790, b"\1\0")
        for mode in range(1, 73): m.put(m.app + 0x918, mode); seen.clear(); m.call(0x41F200, m.board); got = [k for k in seen if k in (7, 9, 14, 15)]; got and by.setdefault((scene, *got), []).append(mode)
    return {k: runs(v) for k, v in by.items()}
def by_level():
    m = make(6); seen = told(m); out = []; m.put(m.board + 0x5564, 0); m.write(m.board + 0x5790, b"\1\0")
    for n in (4, 5, 6, 15, 35, 36): m.put(m.user + 0x50, n); m.put(m.board + 0x5568, n); seen.clear(); m.call(0x41F200, m.board); out.append(14 in seen)
    return out
def trophies():
    m = make(1); m.put(m.user + 0x5C, *([100] * 72)); out = []
    for rounds, missing in ((1, 0), (1, 20), (0, 0)): m.put(m.user + 0x58, rounds); m.put(m.user + 0x58 + 4 * 20, 0 if missing else 100); out.append(yes(m.call(0x45B510, eax=m.app)))
    return out
def nine_plants():
    out = []
    for have in (8, 7): m = shop(50, 1); money(m, 9000); [m.put(m.user + 0x1EC + 4 * n, 1) for n in range(have)]; seen = told(m); m.call(0x49B2C0, m.store, 8); out.append(seen[:])
    return out
def tree_award():
    out = []
    for h in (98, 99, 100): m = tree_world(h); t = m.u32(m.board + 0x178); seen = told(m); m.call(0x430F60, esi=t); out.append((m.i32(m.user + 0x120), seen[:]))
    return out
# garden_life.md
def looks():
    out = []; names = {0: "nothing", 1: "water", 3: "plant food", 4: "spray", 5: "music"}
    for need, asleep, served in ((1, 0, 0), (1, 0, 1), (0, 0, 0), (0, 1, 0), (0, 0, 1), (0, 1, 1), (2, 0, 0)):
        m = garden([(0, 0, 1, 1, 3)]); p = m.plants()[0]; m.replace(0x52D4A0, lambda w: w.ret(need)); m.replace(SERVED, lambda w: w.ret(served, 4)); m.write(p + 0x143, bytes([asleep])); m.call(0x52CFC0, m.garden, eax=p); out.append(m.i32(p + 0x3C))
    return out
def snail_clicked():
    out = []
    for held in (0, 9, 13):
        m = garden([(0, 0, 1, 1, 3)]); woke = []; m.replace(0x530AC0, lambda w: (woke.append(1), w.ret())); m.put(m.u32(m.board + 0x150) + 0x30, held); h = m.alloc(16); m.put(h, 0, 0x14); m.replace(0x52D5E0, lambda w: w.ret(0, 12)); m.call(0x5302A0, m.garden, 300, 300, 1, ecx=h); out.append(len(woke))
    return out
def one_meal():
    out = []
    for state, food in ((0, 0), (0xB, 0), (0xC, 0), (0, 1)): m = tree_world(5); t = m.u32(m.board + 0x178); m.put(t + 0x54, state); food and item(m, 9, 0, 0); out.append(int(yes(m.call(0x431820, edi=t))))
    return out
def snail_speed():
    m = garden([(0, 0, 1, 1, 3)]); g = item(m, 10, 0, 0); pool = m.u32(m.u32(m.u32(m.app + 0x940) + 8)); r = m.plants()[0]; m.put(g + 0x34, m.u32(r + 0x94)); at = pool + 0xA0 * (m.u32(r + 0x94) & 0xFFFF) + 8; out = []
    for ago in (3599, 3600):
        for state in (19, 21, 23, 25): m.put(m.user + 0x340, m.now - ago); m.put(g + 0xC, state); floats(m, at, 1); m.call(0x52EED0, eax=g, edi=m.garden); out.append(int(m.f32(at)))
    return out
# shop.md
def arrows():
    out = []
    for level, rounds in ((41, 0), (42, 0), (1, 1)): m = shop(level, rounds); s = m.store; vt = table(m, {0x94: 4}); bs = [m.alloc(0x100) for _ in range(3)]; [m.put(b, vt) for b in bs]; m.put(s + 0x170, *bs); m.call(0x49C020, esi=s, ebx=1); out.append([byte(m, b + 0x65) for b in bs])
    return out
def turning():
    out = []
    for level, way in ((44, 0x66), (44, 0x65), (45, 0x65), (50, 0x65)):
        m = shop(level, 0); s = m.store; app = m.u32(s + 0x16C); m.replace(0x49C020, lambda w: w.ret()); vt = table(m, {0xD8: 4}); m.put(m.app, vt); row = []
        for _ in range(4): m.put(s + 0x1B8, 0); m.call(0x49B050, way, ecx=s + 0xA0); row.append(m.i32(s + 0x1B0))
        out.append((row, m.i32(s + 0x1B8)))
    return out
def click_boxes():
    m = shop(50, 1); s = m.store; got = []; m.replace(0x49B2C0, lambda w: (got.append(w.arg(1)), w.ret(0, 8))); m.put(s + 0x180, 1000); m.write(s + 0x1BC, b"\1"); ask = lambda x, y: (got.clear(), m.call(0x49BE60, x, y, 1, ecx=s), len(got))[2]
    out = [[ask(*p) for p in ((422, 206), (471, 292), (421, 206), (472, 206), (422, 293), (372, 310), (421, 396), (371, 310), (372, 397))]]
    for field, v in ((0x1B8, 5), (0x180, 119)): old = m.i32(s + field); m.put(s + field, v); out.append(ask(430, 250)); m.put(s + field, old)
    return out
# app_life.md
def held():
    out = []
    for cash, choosing, holds in ((5, 0, 1), (0, 0, 1), (5, 1, 1), (5, 0, 0)):
        m = make(9, begin=True); quietened = []; m.replace(0x4567C0, lambda w: w.ret(holds)); [m.replace(a, lambda w: (quietened.append(1), w.ret(0, 4))) for a in (PAUSE_SOUND, PAUSE_MUSIC)]; m.put(m.user + 0x54, cash); m.put(m.app + 0x91C, 2 if choosing else 3); m.put(m.board + 0x560C, 0); m.write(m.board + 0x17C, b"\0"); m.call(0x456850, ecx=m.app); out.append((byte(m, m.board + 0x17C), m.i32(m.board + 0x560C) > 0, len(quietened)))
    return out
def saving():
    out = []
    for mode, state, field in ((0, 3, 0), (0, 3, 0x561C), (0, 3, 0x5618), (0, 2, 0), (43, 3, 0), (50, 3, 0), (22, 3, 0)):
        m = make(9); did = []; m.replace(0x40F740, lambda w: (did.append("coins"), w.ret(0, 4))); m.replace(0x45C970, lambda w: (w.put(w.edx + 0x14, 0, 15), w.ret(w.edx))); m.replace(FOLDER, lambda w: (did.append("saves"), w.u.emu_stop())); m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); field and m.put(m.board + field, 50)
        try: m.call(0x40C110, m.board)
        except Exception:
            if not did: raise
        out.append(did[0] if did else "nothing")
    return out
# puzzle_rules.md
def last_round():
    m = make(35); ask = lambda: int(yes(m.call(0x416DC0, edx=m.board))); out = []
    for r in range(3): m.put(m.challenge + 0x6C, r); out.append(ask())
    m.put(m.user + 0x58, 1); m.put(m.challenge + 0x6C, 0); out.append(ask()); last = []
    for mode in range(51, 61): m.put(m.app + 0x918, mode); ask() and last.append(mode)
    return out + [runs(last)]
def round_over():
    out = []
    for vase, zombie, headless, turned in ((0, 0, 0, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 1, 1, 0), (0, 1, 0, 1)):
        m = make(1, 51, begin=True); clear(m); m.step(); vase and item(m, 7, 5, 2, 3)
        if zombie: z = m.add_zombie(0, 2); m.write(z + 0xBA, bytes([1 - headless])); m.write(z + 0xB8, bytes([turned]))
        out.append(int(yes(m.call(0x42D2E0, edi=m.challenge))))
    return out
def cleared():
    m = make(1, 60, begin=True); clear(m); m.step(); took = []; m.replace(0x435DC0, lambda w: (took.append(w.i32(w.ecx + 0x58)), w.ret())); kinds = [m.call(0x40FF90, 300, 300, k, w, ecx=m.board) & 0xFFFFFFFF for k, w in ((4, 0), (1, 0), (16, 0), (17, 0), (1, 5), (8, 0))]; m.add_plant(1, 2, 0); m.add_zombie(0, 1); item(m, 7, 5, 2, 3); before = m.i32(m.challenge + 0x6C); m.call(0x42DA40, edi=m.challenge)
    return sorted(took), [byte(m, k + 0x38) for k in kinds], len(m.plants()), len(m.zombies()), len(m.records(0x134, 0xEC, 0x20)), m.i32(m.challenge + 0x6C) - before
# puzzles.md, minigames.md
def run_suns():
    m = make(1, 20, begin=True); m.step(200); made = coins_made(m); f = m.alloc(4 * 54); m.replace(0x4285B0, lambda w: w.ret(0, 4)); out = []
    for length, chain, points in ((3, 0, 0), (4, 0, 0), (5, 0, 0), (3, 2, 0), (3, 8, 0), (3, 0, 74)):
        m.put(f, *[100 + i for i in range(54)]); [m.put(f + 4 * (6 * c + 2), 3) for c in range(length)]; made.clear(); m.put(m.challenge + 0x50, chain); m.put(m.challenge + 0x60, points); m.put(m.bank + 0x24, 4); m.call(0x424FA0, m.challenge, eax=f); out.append(len([k for k, *_ in made if k == 4]))
    return out
def animals():
    out = []
    for plants, others, state in (([], [], 7), ([(6, 2)], [], 7), ([(6, 2)], [(6, 2)], 7), ([(7, 3)], [], 7), ([(6, 2)], [], 13)):
        m = make(1, 49, begin=True); clear(m); m.step(); [m.add_plant(c, r, 3) for c, r in plants]; g = item(m, 8, 5, 2, 6 if state == 7 else 13); far = item(m, 8, 0, 0, 6); [item(m, 8, c, r, 6) for c, r in others]; m.call(0x42FB60, m.challenge, g)
        out.append("a zombie" if byte(m, g + 0x20) else (m.i32(g + 0x10), m.i32(g + 0x14), m.i32(g + 0x18)) if m.i32(g + 0xC) != 12 else "caught")
    return out
def rustle():
    m = make(1, 49, begin=True); clear(m); m.step(); m.add_plant(5, 2, 3); kinds = {6: [], 13: []}; wait = []
    for state in (6, 13):
        g = item(m, 8, 5, 2, state)
        for _ in range(100):
            m.put(g + 0xC, state, 5, 2); m.put(g + 0x18, 1); m.call(0x42FF00, m.challenge, eax=g); kinds[state].append(m.i32(g + 0xC) == 7); m.i32(g + 0xC) == state and wait.append(m.i32(g + 0x18))
        m.write(g + 0x20, b"\1")
    return 30 < sum(kinds[6]) < 70, sum(kinds[13]), min(wait) >= 100, max(wait) <= 500
# level_end.md
def wave_sounds():
    m = make(9, begin=True); m.put(m.app, table(m, {0xD8: 4})); m.put(0x72F0CC, 111); m.put(0x72F598, 222); words = []; m.replace(ADD_REANIM, lambda w: (words.append(1), w.ret(m.spare, 12))); m.spare = m.alloc(0xA0); out = []
    def ask(wave, mode=0, level=12, done=0):
        m.put(m.app + 0x918, mode); m.put(m.user + 0x50, level); m.put(m.board + 0x5568, level); m.put(m.board + 0x557C, 20); m.put(m.challenge + 0x6C, done); m.put(m.board + 0x5594, wave); m.asked.clear(); words.clear(); m.call(0x4170F0, eax=m.board); return "".join({111: "first ", 222: "siren "}.get(a, "?") for i, a in m.asked if i == 0xD8) + ("words" if words else "")
    out = [ask(w).strip() for w in (0, 1, 9, 19)]; out += [ask(w, 30, 1).strip() for w in (9, 19)]; no = [mode for mode in range(16, 51) if "words" not in ask(19, mode, 1)]; m.put(m.board + 0x557C, 10); return out + [runs(no)] + [ask(19, 6, 1, d).strip() for d in (0, 4)]
def end_sound():
    out = []
    for level, mode, field in ((8, 0, 0x5618), (9, 0, 0x5618), (49, 0, 0x5618), (1, 22, 0x5618), (8, 0, 0x561C)):
        m = make(level, mode, rounds=1); m.put(m.app, table(m, {0xD8: 4})); m.put(0x72F170, 333); m.put(m.board + field, 302); m.replace(0x45EF20, lambda w: w.ret()); n = []
        for _ in range(3): m.asked.clear(); m.put(m.board + 0x5620, 500); m.call(0x40F3F0, m.board); n.append(int((0xD8, 333) in m.asked))
        out.append(n)
    return out
def ice_cut():
    out = []
    for mode, level in ((1, 1), (31, 1), (0, 9)): m = make(level, mode, rounds=1, begin=True); m.put(m.board + 0x63C, 900, 300, 501); m.call(0x40F860, ecx=m.board); out.append([m.i32(m.board + 0x63C + 4 * i) for i in range(3)])
    return out
# objects_life.md
def packet_flash():
    out = []
    for have, kind, level, cost_of in ((75, 4, 9, 0), (74, 4, 9, 0), (100, 4, 9, 0), (50, 6, 9, 0), (75, 4, 10, 0)):
        m = make(level, begin=True); clear(m); m.step(); [m.put(m.bank + 0x28 + 0x50 * i + 0x34, 0) for i in range(3)]; m.put(m.board + 0x5578, have); lit = []; m.replace(0x4957C0, lambda w: (lit.append(1), w.ret())); c = m.call(0x40FF90, 300, 300, kind, 0, ecx=m.board) & 0xFFFFFFFF; m.call(0x435DC0, ecx=c); out.append(int(bool(lit)))
    return out
def dive():
    """The one jump of 28 left out below is the change from the diving to the swimming picture and back, not a movement."""
    m = make(21); [m.write(a + 0x30, b"\1") for a in m.records(0x118, 0x48, 0x30)]; m.put(m.user + 0x244, 1, 1); m.call(0x40F0C0, m.board); a = next(a for a in m.records(0x118, 0x48, 0x30) if m.i32(a + 0x14) == 2); m.put(a + 0x2C, 2); depth = []
    while not byte(m, a + 0x30) and len(depth) < 600: m.step(); depth.append((m.f32(a + 8), m.f32(a + 0x38)))
    down = [x for x, d in depth if d < 0]; steps = {round(p[1] - q[1], 1) for p, q in zip(depth, depth[1:]) if q[1] < p[1]} - {28.0}; return min(d for _, d in depth), sorted(steps), 20 < down[0] < 32, 655 < down[-1] < 700
# seed_choice.md
def lawn_view():
    m, s = chooser(); vt = table(m, {0xA4: 8}); m.put(s, vt); m.put(m.board, vt); m.put(s + 0xD50, 1, 0); out = []
    for n in range(1, 700):
        if n == 400: m.call(0x494C60, ecx=s); out.append(m.i32(s + 0xD54))
        m.call(0x4932D0, s)
        if n in (100, 250, 399): out.append(m.i32(s + 0xD54))
        if m.i32(s + 0xD50) == 0: return out + [n - 399]
    return out
FOLDER, SERVED, PAUSE_SOUND, PAUSE_MUSIC, ADD_REANIM, ERASE = 0x605490, 0x52D300, 0x523A60, 0x461AD0, 0x459460, 0x5D3FC0
LV, R, GL, H, A, V, Z, G, E, O, S = "levels", "rules", "garden_life", "shop", "app_life", "puzzle_rules", "puzzles", "minigames", "level_end", "objects_life", "seed_choice"
CASES = [
 (LV, "no sun falls while the level is ending: playing, prize there, pause between rounds, fading", [1, 0, 0, 0], sun_ending),
 (LV, "no sun falls in level 1 of the first adventure before the first plant: first adventure without, with one; later adventure without, with one", [0, 1, 1, 1], sun_first),
 (LV, "rows, sun, first wave: levels 1 and 2 of the first adventure one row, 150 sun, and three rows, 5,000; later adventures five rows, 50, 1,800 (levels 1, 1 later, 2, 2 later, 3 later)", [(1, 150, 1800), (5, 50, 1800), (3, 50, 5000), (5, 50, 1800), (5, 50, 1800)], later_start),
 (LV, "waves a round (10, 20, 20 in modes 1, 7, 13) and 600 before the first of a later round", [(10, 600), (20, 600), (20, 600)], round_waits),
 (LV, "no fog in level 40 and modes 21 and 47 (levels 31, 39, 40, modes 21, 41, 47, 4)", [1, 1, 0, 0, 1, 0, 1], fogless),
 (LV, "types for water rows", "0-2 4 11 14 16 26-29 31 33", swimmers),
 (R, "7 (pool), 9 (roof), 14 (day), 15 (night) only in modes 1 to 15 and the zombie puzzles, 15 not there; not in vases", {(0, 14): "1-15 61-70", (1, 15): "1-15", (2, 7, 14): "1-15 61-70", (4, 9, 14): "1-15 61-70"}, by_mode),
 (R, "14 not in the levels of bowling, hammer and vases (4, 5, 6, 15, 35, 36)", [True, False, True, False, False, True], by_level),
 (R, "1: every trophy and a finished adventure (all; one missing; all, but in the first adventure)", [True, False, False], trophies),
 (R, "6: all of types 40 to 48 bought (the ninth; with another one missing)", [[6], []], nine_plants),
 (R, "18: tree of 100 (growing to 99, 100, 101)", [(99, []), (100, [18]), (101, [])], tree_award),
 (GL, "looks: 0 thirsty (also when served), 0x2b nothing, 0 asleep and nothing, 0x2d served, also asleep, 0x2c other wish", [0, 0, 0x2B, 0, 0x2D, 0x2D, 0x2C], looks),
 (GL, "the snail is woken by a click with an empty hand only (nothing, can, chocolate)", [1, 0, 0], snail_clicked),
 (GL, "tree: no food while one is under way (at rest, just grown, speaking, food there)", [1, 0, 1, 0], one_meal),
 (GL, "the snail's speed 12 within the hour after chocolate, else 6; asleep and waking (23, 25) unchanged", [12, 12, 1, 1, 6, 6, 1, 1], snail_speed),
 (H, "arrows from level 42 or in a later adventure (level 41, 42, 1 of a later adventure; leave, back, on)", [[1, 0, 0], [1, 1, 1], [1, 1, 1]], arrows),
 (H, "arrows skip hidden pages and go round, the trunk shakes 50 updates (level 44 on, back, 45 back, 50 back)", [([1, 0, 1, 0], 50), ([1, 0, 1, 0], 50), ([2, 1, 0, 2], 50), ([2, 1, 0, 2], 50)], turning),
 (H, "click box 50 x 87 at 422, 206 and 372, 310; nothing can be bought while the page turns or in the first 120 updates", [[1, 1, 0, 0, 0, 1, 1, 0, 0], 0, 0], click_boxes),
 (A, "a dialog holds the board; money stays visible if there is any; sound and music stop, not while choosing plants; one that does not hold changes nothing", [(1, True, 2), (1, False, 2), (1, True, 0), (0, False, 0)], held),
 (A, "a level is saved in play only (level; pause between rounds; ending: the coins are counted instead; while plants are chosen; modes 43, 50; mode 22)", ["saves", "saves", "coins", "nothing", "nothing", "nothing", "saves"], saving),
 (V, "last round: level 35 the third, also in a later adventure; modes 51 to 59 the first, 60 never", [0, 0, 1, 0, "51-59"], last_round),
 (V, "a round is over without closed vases and zombies that count (nothing, vase, zombie, headless, turned)", [1, 0, 0, 1, 1], round_over),
 (V, "between rounds coins are collected, plants, zombies and the rest go, 0x6c up by one (types collected; gone of types 4, 1, 16, 17, money in way 5, 8; plants, zombies, things left; rounds)", ([1, 4, 17], [0, 0, 1, 0, 0, 0], 0, 0, 0, 1), cleared, AGAIN),
 (Z, "suns per run: place in the chain + length - 3, two more from five, at most five; the run that brings the 75th point gives none", [1, 2, 5, 3, 5, 0], run_suns),
 (G, "an animal dug up flees to a neighbouring plant without another animal in 50 updates, else it is caught; the one in state 13 is a zombie (no plant, plant, plant with an animal, plant only aslant)", ["caught", (6, 2, 50), "caught", "caught", "a zombie"], animals),
 (G, "it looks out or rustles equally often, the zombie never looks out, 100 + random(401) after a rustle", (True, 0, True, True), rustle),
 (E, "sound of the first wave, siren with flags, words with the last wave; hammer only the last; no words in 31 and modes without end, nor before the last round", ["first", "", "siren", "siren words", "", "siren words", "18 20 22 24 31 35-36 40", "siren", "siren words"], wave_sounds),
 (E, "sound at 300 before the end, not in levels 9 to 49 and between rounds (level 8, 9, 49, mode 22, count between rounds)", [[0, 1, 0], [0, 0, 0], [0, 0, 0], [0, 1, 0], [0, 0, 0]], end_sound),
 (E, "ice cut to 500 between survival rounds only (mode 1, 31, level 9)", [[500, 300, 500], [900, 300, 501], [900, 300, 501]], ice_cut),
 (O, "a packet that waits only for its price flashes (cost 100: 75 and 25 yes, 74 no, 100 already no, 50 and 50 yes); not on a belt", [1, 0, 0, 1, 0], packet_flash, AGAIN),
 (O, "water mower: 28 deep, 2 per update, between x 26 and 660", (-28.0, [2.0], True, True), dive),
 (S, "looking at the lawn: waits at 250, after the click 100 updates back", [100, 250, 250, 251, 100], lawn_view),
]
SLOW = [later_start, round_waits, looks, rustle, animals, fogless, round_over, end_sound, packet_flash]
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
