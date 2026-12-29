#!/usr/bin/env python3
"""Second audit of claims in the notes that had only been read (the first: tools/audit_levels.py): garden, shop, screens, almanac, music, program, and drops and lawn rules left over.

  python tools/audit_rest.py [part of a note's name or of a check's name]
One line per claim: note, claim, what was measured, then "agrees", "DIFFERS" with what the note says, or "read again" where the expected value came from the code and not from the note.
"""
import struct, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from garden import START, garden, want
from more_rules import make, original, runs
from survey import IMG, offset
from zombie_rules import byte

def yes(v): return v & 0xFF != 0
def coins_made(m): made = []; m.spare = m.alloc(0xD8); m.replace(0x40FF90, lambda w: (made.append((w.arg(2), w.arg(0), w.arg(1))), w.ret(m.spare, 16))); return made
def table(m, pops, size=0x400):
    """A made-up table of virtual functions: every one returns 0 and takes the given number of bytes off the stack; calls are kept in m.asked."""
    vt, code = m.alloc(size), m.alloc(size * 4); m.asked = []
    for i in range(size // 4): m.put(vt + 4 * i, code + 16 * i); m.replace(code + 16 * i, lambda w, i=i: (w.asked.append((4 * i, w.arg(0))), w.ret(0, pops.get(4 * i, 0))))
    return vt
def modes(m, f, **regs):
    out = []
    for mode in range(73): m.put(m.app + 0x918, mode); yes(f()) and out.append(mode)
    m.put(m.app + 0x918, 0); return runs(out)
def levels(m, f):
    out = []
    for n in range(1, 51): m.put(m.user + 0x50, n); m.put(m.board + 0x5568, n); yes(f()) and out.append(n)
    return runs(out)

# rules.md
def own_kind():
    out = {}
    for kind, base in ((3, 3), (23, 23), (30, 30), (30, 3), (30, 47), (0, 0)):
        for bought in (1, 0):
            m = make(9); p = m.add_plant(3, 2, base); m.put(m.user + 0x260, bought); full = m.i32(p + 0x44); got = []
            for h in (full, full * 2 // 3 + 1, full * 2 // 3 - 1): m.put(p + 0x40, h); got.append(m.call(0x411520, m.board, 3, kind, eax=2))
            out[f"{kind} on {base}{'' if bought else ', not bought'}"] = got
    return out
def draw(m, points=1, step=10):
    """The drop drawn with every tenth of the 30,000 numbers; returns how many of them gave which coins, in units of the original's 30,000."""
    seen = Counter(); made = coins_made(m); at = [0]; m.replace(0x6052F0, lambda w: w.ret(at[0] if w.arg(0) == 30000 else 0))
    for at[0] in range(0, 30000, step): made.clear(); m.write(m.board + 0x5764, b"\0"); m.call(0x420960, 300, 200, points, edi=m.board); seen[tuple(k for k, *_ in made)] += step
    return seen
def fifth():
    a, b = (draw(make(1, mode, rounds=1)) for mode in (28, 27)); return {k[0]: abs(a[k] / b[k] - 5) < .3 for k in ((1,), (2,))}, a[(1,)] // 50 * 50
def hammer_suns():
    out = []
    for level, mode, points in ((15, 0, 1), (1, 30, 1), (15, 0, 3)):
        for sun in (200, 201, 350, 351, 500, 501): m = make(level, mode, rounds=1 if mode else 0); m.put(m.board + 0x5578, sun); out.append(draw(m, points, 50)[(4, 4, 4)])
    return out[:6], out[6:12] == out[:6], [a / b for a, b in zip(out[12:], out)]
def certain():
    out = []
    for wave, fell, money in ((5, 0, 0), (6, 0, 0), (6, 1, 0), (6, 0, 74)):
        m = make(11); made = coins_made(m); m.replace(0x6052F0, lambda w: w.ret(29999 % w.arg(0))); m.put(m.board + 0x5594, wave); m.write(m.board + 0x5764, bytes([fell])); m.put(m.user + 0x54, money); m.call(0x420960, 300, 200, 1, edi=m.board); out.append(len(made))
    return out
def start_waits():
    m = make(9); p = m.bank + 0x28; seen = Counter()
    for mode in range(73):
        m.put(m.app + 0x918, mode)
        for kind in range(48): m.call(0x4981D0, esi=p, edi=kind, edx=-1); seen[m.i32(p + 0x28)] += 1
    return sorted(seen)

# shop.md, screens.md, app_life.md
def after_award(level, mode=0, done=0, kind=0, held=0):
    m = make(9); m.put(m.app + 0x918, mode); m.put(m.user + 0x50, level); m.put(m.user + 0x58, done); vt = table(m, {0x124: 4, 0x12C: 4}); m.put(m.app, vt); s, shop = m.alloc(0x100), m.alloc(0x300); m.put(s + 0xB0, m.app); m.put(s + 0xB8, kind); m.put(shop, vt); went = []
    m.replace(0x45B570, lambda w: w.ret(0)); m.replace(0x454830, lambda w: w.ret()); m.replace(0x530DB0, lambda w: (went.append("lesson"), w.ret()))
    for a, name, pop, back in ((0x454A80, "store", 0, shop), (0x454EC0, "almanac", 0, shop), (0x454870, "credits", 0, 0), (0x454630, "menu", 0, 0)): m.replace(a, lambda w, name=name, pop=pop, back=back: (went.append(name), w.ret(back, pop)))
    for a, name, pop in ((0x49C0E0, "line", 4), (0x4541D0, "mode", 8), (0x454970, "list", 4), (0x454760, "award", 8)): m.replace(a, lambda w, name=name, pop=pop: (went.append(f"{name} {w.arg(0)}"), w.ret(0, pop)))
    m.call(0x40A310, s); return " ".join(went)
def award_ways(): return {n: after_award(n) for n in (14, 15, 25, 35, 42, 45)}
def adventure_button():
    """The hand has come up: what the menu does for (level, adventures, mark 0x36c, plants in the garden), one update before 450 and at it."""
    out = {}
    for level, done, mark, plants, clock in ((1, 0, 0, 0, 449), (1, 0, 0, 0, 450), (2, 0, 0, 0, 450), (35, 0, 1, 0, 450), (35, 0, 0, 0, 450), (36, 0, 1, 0, 450), (45, 0, 0, 0, 450), (45, 0, 0, 1, 450)):
        m = make(9); vt = table(m, {0x12C: 4}); s, shop = m.alloc(0x200), m.alloc(0x300); m.put(s, vt); m.put(shop, vt); m.put(s + 0xA4, m.app); m.put(s + 0x144, level); m.write(s + 0xE4, b"\1"); m.put(s + 0xE8, clock); m.put(m.app + 0x918, 0); m.put(m.user + 0x50, level); m.put(m.user + 0x58, done); m.put(m.user + 0x36C, mark); m.put(m.user + 0x37C, plants); went = []
        for a, pop in ((0x550990, 0), (0x44F780, 4), (0x454720, 0)): m.replace(a, lambda w, pop=pop: w.ret(0, pop))
        m.replace(0x52D400, lambda w: w.ret(0, 4)); m.replace(0x00454370, lambda w: w.ret(0)); m.replace(0x454A80, lambda w: w.ret(shop)); m.replace(0x530DB0, lambda w: (went.append("lesson"), w.ret()))
        for a, name, pop in ((0x49C0E0, "store", 4), (0x4541D0, "mode", 8)): m.replace(a, lambda w, name=name, pop=pop: (went.append(f"{name} {w.arg(0)}"), w.ret(0, pop)))
        try: m.call(0x44F950, ecx=s, limit=200_000)
        except (RuntimeError, OSError):
            if clock == 450: raise  # before that the rest of the menu is updated, which is not there
        out[(level, mark, plants, clock)] = " ".join(went)
    return out
def lesson_line():
    out = []
    for state in (0x19, 0):
        m = garden([]); vt = table(m, {0x12C: 4}); shop = m.alloc(0x300); m.put(shop, vt); m.put(m.board + 0x559C, state); said = []; m.replace(0x454A80, lambda w: w.ret(shop)); m.replace(0x49C0E0, lambda w: (said.append(w.arg(0)), w.ret(0, 4))); m.replace(0x530ED0, lambda w: w.ret())
        for a, pop in ((0x44CA40, 4), (0x460E10, 0), (0x461020, 4), (0x52E5A0, 0)): m.replace(a, lambda w, pop=pop: w.ret(0, pop))
        m.write(shop + 0x245, b"\1"); m.replace(0x453FF0, lambda w: w.ret()); m.replace(0x4541D0, lambda w: (said.append(f"mode {w.arg(0)}"), w.ret(0, 8))); m.call(0x530BF0, m.garden); out.append(said)
    return out
def after_level(level, done, new=0):
    m = make(9); m.put(m.board + 0x5568, level); m.put(m.user + 0x58, done); m.write(m.board + 0x5614, b"\1"); went = []
    m.replace(0x41F200, lambda w: w.ret(new, 4)); m.replace(0x4573E0, lambda w: w.ret(1)); m.replace(0x453FF0, lambda w: w.ret())
    for a, name, pop in ((0x4541D0, "next", 8), (0x454970, "list", 4), (0x454760, "award", 8)): m.replace(a, lambda w, name=name, pop=pop: (went.append(name if name == "next" else f"{name} {w.arg(0)}"), w.ret(0, pop)))
    m.call(0x4575C0, eax=m.app); return " ".join(went)
def ways():
    out = {}
    for name, done, new in (("first time", 0, 0), ("later", 2, 0), ("later, with an achievement", 2, 1)):
        seen = {}; [seen.setdefault(after_level(n, done, new), []).append(n) for n in range(1, 51 if done else 50)]; out[name] = {k: runs(v) for k, v in seen.items()}
    return out, after_level(50, 1)
def plants_known():
    m = make(1); own = []; known = lambda n, done=0: (m.put(m.user + 0x50, n), m.put(m.user + 0x58, done), m.call(0x459310, eax=m.app))[-1]; now = [known(n) for n in range(1, 51)]
    return runs([n for n in range(2, 51) if now[n - 1] == now[n - 2]]), now[0], now[49], known(1, 1)
def garden_shown():
    m = make(1); f = lambda: m.call(0x4598E0, eax=m.app); a = levels(m, f); m.put(m.user + 0x58, 1); return a, levels(m, f)
def kinds_of_level():
    m = make(9); out = []
    for f in (0x459170, 0x4591A0, 0x4591D0, 0x458F90, 0x459250): ask = lambda: m.call(f, ecx=m.app); m.put(m.app + 0x918, 0); a = levels(m, ask); m.put(m.user + 0x50, 9); out.append(f"{modes(m, ask)}, levels {a}")
    return out
def slot_and_46(): m = make(9); return [modes(m, lambda: m.call(f, eax=m.app)) for f in (0x4590C0, 0x459070)]
def tree_words():
    m = make(9); out = []
    for f, h in ((0x45BB30, 1000), (0x45BB50, 500), (0x45BB70, 100)): out.append([int(yes((m.put(m.user + 0x120, v), m.call(f, eax=m.app))[-1])) for v in (h - 1, h)])
    return out
def oldest():
    m = make(9); book = m.alloc(0x40); m.call(0x471BF0, book); gone = []; m.replace(0x470860, lambda w: (gone.append(w.i32(w.edi + 0x20)), w.ret(0, 0))); first = None
    for n in range(203):
        name = m.alloc(0x1C); text = f"p{n}".encode(); m.write(name + 4, text + b"\0"); m.put(name + 0x14, len(text), 15); p = m.call(0x473040, name, edi=book, limit=50_000_000) & 0xFFFFFFFF
        if n == 0: m.put(p + 0x1C, 9999)  # the first one is used again later
    return m.i32(book + 0x20), gone
def closes(n):
    m = make(9); m.put(m.app, table(m, {0x134: 4, 0x124: 4})); sun = m.i32(m.board + 0x5578); m.call(0x458590, n, ecx=m.app); return [a for f, a in m.asked if f == 0x134], m.i32(m.board + 0x5578) - sun
def left_over(): return {n: (closes(2000 + n)[0] or closes(3000 + n)[0], closes(2000 + n)[1]) for n in (6, 7, 15, 20, 21, 42)}
def far_number(): return closes(2000 + 20000)[0], closes(2000 + 20008)[0], closes(3000 + 10008)[0]
def slot_offers():
    from unicorn import UC_HOOK_CODE
    from intro import SETTERS
    seen = {}
    for owned, money in ((0, 75), (0, 74), (1, 500), (1, 499)):
        for level in range(12, 26):
            m = make(level); [m.call(f) for f in SETTERS]; intro = m.u32(m.board + 0x174); vt = table(m, {0x20: 4, 0xA4: 8, 0x10: 4, 0x24: 4, 0x28: 4}); done = []; m.put(m.user + 0x240, owned); m.put(m.user + 0x54, money); m.put(m.app + 0x91C, 2)
            for at in (0x874, 0x320): o = m.alloc(0x1000); m.put(o, vt); m.put(m.app + at, o); m.put(o + 0xB4, m.alloc(0x200)) if at == 0x874 else None
            for at in (0x15C, 0x160, 0x164): m.u32(m.board + at) or m.put(m.board + at, m.alloc(0x400))
            saved = m.u32(m.board); m.put(m.board, vt); m.replace(0x5A12E0, lambda x: x.ret(80)); m.replace(0x43F950, lambda x: x.ret(0, 4)); m.replace(0x43DB80, lambda x: x.ret(0, 4)); m.replace(0x43EC40, lambda x: x.ret())
            m.u.hook_add(UC_HOOK_CODE, lambda u, a, size, d: (done.append(a), u.emu_stop()), None, 0x43F638, 0x43F638)
            try: m.call(0x43EE90, intro, limit=3_000_000)
            except RuntimeError:
                if not done: raise
            line = m.i32(intro + 0x28); line in (1501, 1551) and seen.setdefault((owned, money, line), []).append(level)
    return {k: runs(v) for k, v in seen.items()}

def refusals():
    m = make(16); me = m.alloc(8); m.put(me, m.app, m.board); out = []
    for owned, f in ((0, 0x43EDD0), (1, 0x43EE30)): m.put(m.user + 0x240, owned); m.put(m.user + 0x54, 9000); out.append([int(yes((m.put(m.user + 0x33C, n), m.call(f, ecx=me))[-1])) for n in (0, 1, 2, 3)])
    return out

# level_end.md, credits_and_board_details.md
def no_flags(): m = make(9); f = lambda: not yes(m.call(0x41A910, edx=m.board)); a = levels(m, f); m.put(m.user + 0x50, 9); m.put(m.user + 0x58, 1); return modes(m, f), a, levels(m, f)
def drops():
    m = make(33); made = []; m.replace(0x459460, lambda w: (made.append((w.ebx, struct.unpack("<f", struct.pack("<I", w.arg(0)))[0], struct.unpack("<f", struct.pack("<I", w.arg(1)))[0], a := w.alloc(0xA0))), w.ret(a, 12))); out = []; waits = set()
    for _ in range(1500): m.put(m.challenge + 0xB4, 0); m.call(0x430090, edi=m.challenge); waits.add(m.i32(m.challenge + 0xB4))
    for k in range(3): part = made[k::3]; span = lambda v, n: (round(min(v), n), round(max(v), n)); out.append((part[0][0], span([p[2] / 10 for p in part], 0), span([m.f32(p[3] + 0x24) for p in part], 1), span([m.i32(p[3] + 0x54) for p in part], -1)))
    return out

# garden.md, garden_life.md
def wish(kind, place, age, grown=99999, watered=99999, need=0, met=10 ** 6, count=0):
    m = garden([(kind, place, 1, 0, age)], place=place); p = m.pots(); m.put(p + 0x40, m.now - grown, 0); m.put(p + 0x18, m.now - watered, 0); m.put(p + 0x28, count, 3, need); m.put(p + 0x38, m.now - met, 0); return want(m)
def night(): return [wish(8, 0, 0), wish(8, 0, 1), wish(8, 1, 1), wish(0, 0, 1), wish(0, 2, 0)]
def resting(): return [wish(0, 0, 1, grown=g) for g in (3599, 3600)]
def water_plants(): return [wish(16, 0, 0), wish(16, 3, 0), wish(16, 3, 1), wish(16, 0, 1), wish(16, 1, 2), wish(16, 0, 3, need=4, watered=60), wish(16, 3, 3, need=3, watered=60)]
def dave_hides():
    out = []
    for line in (-1, 2050):
        m = garden([]); m.put(m.app + 0x970, line); a, b = m.alloc(4), m.alloc(4); seen = set()
        for _ in range(1500): m.call(0x52BFC0, a, b, eax=m.garden); seen.add((m.i32(a), m.i32(b)))
        out.append((len(seen), len({c for c, _ in seen}), len({r for _, r in seen})))
    return out
def gifts(): m = garden([]); n = [0]; m.replace(0x6052F0, lambda w: (setattr(w, "size", w.arg(0)), w.ret(n[0]))); m.call(0x530E90); got = [(n.__setitem__(0, i), m.call(0x530E90))[-1] for i in range(m.size)]; return runs(got)
def lying():
    m = garden([(0, 0, i % 8, i // 8, 1) for i in range(31)]); full = lambda a: int(yes(m.call(0x52BF60, a, esi=m.garden))); out = [full(0), full(1)]; m.call(0x40FF90, 300, 300, 17, 0, ecx=m.board); return out + [full(0), full(1)]
def snail(*coins, goal=None):
    """Which of the coins (kind, distance, age) the snail turns to: they lie to its right and left."""
    m = garden([]); u = m.user; m.put(u + 0x23C, m.now - 10); m.put(u + 0x370, 1); m.put(u + 0x344, 400, 300); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden); s = [g for g in m.records(0x134, 0xEC, 0x20) if m.i32(g + 8) == 10][-1]
    f = lambda a, *v: m.write(a, struct.pack(f"<{len(v)}f", *v)); f(s + 0x24, 400, 300, 400, 300)
    for i, (kind, far, age) in enumerate(coins):
        c = m.call(0x40FF90, 300, 270, kind, 3, ecx=m.board) & 0xFFFFFFFF; at = 400 + far * (1 if i else -1); f(c + 0x24, at, 270); m.put(c + 0x48, 270); m.put(c + 0x54, age); goal == i and f(s + 0x2C, at, 300)
    m.call(0x52E730, m.garden, s); return int(m.f32(s + 0x2C) > 400)
def nearer(kind=1, age=0, goal=None): return max([0] + [d for d in range(0, 121, 1) if snail((1, 100, 0), (kind, 100 + d, age), goal=goal)])
def snail_likes(): return nearer(2), nearer(3)
def snail_old(): return nearer(age=6000), nearer(age=4500)
def snail_goal(): return nearer(goal=1), nearer(age=6000, goal=1), nearer(age=4500, goal=1)
def sign():
    out = []
    for done, item in ((0, None), (1, None), (0, 18), (0, 25), (0, 27), (0, 19)):
        m = garden([]); m.replace(0x45B570, lambda w: w.ret(0)); m.put(m.user + 0x58, done); item and m.put(m.user + 0x1EC + 4 * item, 1); out.append([int(yes(m.call(0x421730, eax=m.board, ecx=t))) for t in (12, 15)])
    return out

# almanac.md, screens_detail.md
def screen(level=50, done=1, page=1):
    m = make(9); s = m.alloc(0x200); m.write(s + 0x65, b"\1"); m.put(s + 0x190, m.app); m.put(s + 0x1A8, page); m.put(m.user + 0x50, level); m.put(m.user + 0x58, done); m.put(m.user + 0x1EC, *[1] * 9); return m, s
def plant_places():
    m, s = screen(); at = lambda px, py: m.call(0x4052F0, px, py, ebx=s); ok = [at(26 + 52 * (k % 8), 92 + 78 * (k // 8)) == k for k in range(48)]; one = at(20, 23), at(19, 23), at(25, 92); m.put(m.user + 0x1EC, 0); m.put(m.user + 0x20C, 0); return all(ok), one, at(26, 92 + 78 * 5), at(20, 23)
def zombie_places():
    m, s = screen(page=2); m.put(m.user + 0x58, 2); at = lambda px, py: m.call(0x405540, s, ebx=px, esi=py); return [k for k in range(26) if at(*((192, 486) if k == 25 else (22 + 85 * (k % 5), 86 + 80 * (k // 5)))) != k]
def zombie_cards():
    m, s = screen(1, 0, 2); out = {}; first = {k: struct.unpack_from("<i", IMG, offset(0x723B18 + 28 * k + 12))[0] for k in range(26)}
    for k in range(25):
        if k == 19: continue
        row = []
        for level, killed in ((first[k] - 1, 1), (first[k], 0), (first[k], 1), (first[k] + 1, 0)): m.put(m.user + 0x50, level); m.write(0x72EB18, bytes([killed]) * 26); row.append((m.call(0x4053C0, eax=s, edi=k) & 0xFF) * 10 + (m.call(0x4054C0, eax=s, ecx=k) & 0xFF))
        out.setdefault(tuple(row), []).append(k)
    return {k: runs(v) for k, v in out.items()}
def face_parts():
    m = make(9); face, n = m.alloc(0x60), m.alloc(4); ok = {}; tables = {1: 0x7249F0, 2: 0x724540, 3: 0x724BD0, 4: 0x724180, 5: 0x723F00, 6: 0x724770, 7: 0x724E28, 8: 0x725058}
    for c, t in tables.items(): m.put(n, c); ok[c] = all((m.put(face + 0x24 + 4 * c, v), m.call(0x533DC0, eax=n, ecx=face))[-1] == t + 40 * (v - v // 17) for v in range(24)); m.put(face + 0x24 + 4 * c, -1); ok[c] &= m.call(0x533DC0, eax=n, ecx=face) == 0
    return all(ok.values())
def scrolled():
    m = make(9); s = m.alloc(0x100); out = []
    for start, f, args in ((None, 0x4018D0, (-1,)), (None, 0x401900, (0x28,)), (22, None, ())):
        m.put(m.app + 0xC4, 600); m.put(s + 0xA8, m.app); m.put(s + 0x44, 0); m.put(s + 0x4C, 20000); m.put(s + 0xAC, -1, 0, 1, 30)
        if f: m.call(f, *args, ecx=s)
        else: m.put(s + 0xB0, start)
        n = 0
        while m.i32(s + 0xB0) > 0 and n < 99: m.call(0x401940, ecx=s); n += 1
        out.append((-m.i32(s + 0x44), n))
    return out
def unlocks():
    m = make(9); s = m.alloc(0x200); m.put(s, table(m, {})); m.put(s + 0x1D8, m.app); m.put(s + 0x1E8, 1, 100, 3); m.replace(0x550990, lambda w: w.ret()); m.replace(0x433590, lambda w: w.ret()); far = 0; times = []; last = 1
    for n in range(1, 300):
        m.call(0x4332C0, ecx=s); now = m.i32(s + 0x1E8); far = max(far, abs(m.f32(s + 0x1F4)), abs(m.f32(s + 0x1F8)))
        if now != last: times.append(n); last = now
    return times, 1.5 < far <= 2, m.i32(s + 0x1F0)

# music.md
def bass(m): t = m.alloc(0x100); m.put(0x731D84, t); code = m.alloc(64); m.bass = []; m.put(t + 0xA4, code); m.put(t + 0xA8, code + 16); m.replace(code, lambda w: w.ret(0, 8)); m.replace(code + 16, lambda w: (w.bass.append((w.arg(1), w.arg(2))), w.ret(0, 12))); m.replace(0x460E80, lambda w: w.ret(1, 4)); return m
def tunes():
    m = bass(make(9)); music = m.alloc(0x60); m.put(music, m.app); out = {}; starts = []; m.replace(0x460EE0, lambda w: (starts.append((w.ebx, w.arg(1) & 0x7FFFFFFF, struct.unpack("<d", w.read(w.esp + 12, 8))[0])), w.ret(0, 16)))
    for t in range(1, 14): starts.clear(); m.call(0x461020, -1, eax=t, ecx=-1, esi=music); out[t] = " ".join(f"{c}@{o:x}{'' if v else ' silent'}" for c, o, v in starts)
    return out
def channels():
    m = bass(make(9)); music = m.alloc(0x60); m.put(music, m.app); out = {}
    for t, copies in ((1, (1, 2, 3)), (2, (1, 2)), (3, (1, 2, 3)), (4, (1, 2, 3)), (5, (1, 2, 3)), (9, (1,))):
        for c in copies: m.bass.clear(); m.call(0x4609A0, music, ecx=t, eax=c); out[f"{t}/{c}"] = runs([a - 0x100 for a, v in m.bass if v])
    return out
def level_tune(level, mode=0):
    m = make(level, mode, rounds=1 if mode else 0); original(m, 0x461910); music = m.alloc(0x60); m.put(music, m.app); got = []; m.replace(0x461020, lambda w: (got.append(w.eax), w.ret(0, 4))); m.replace(0x4618F0, lambda w: (got.append(w.edi), w.ret())); m.replace(0x460E10, lambda w: w.ret()); m.call(0x461910, eax=music); return got[-1] if got else "none"
def level_tunes():
    a, b = {}, {}; [a.setdefault(level_tune(n), []).append(n) for n in range(1, 51)]; [b.setdefault(level_tune(1, n), []).append(n) for n in (17, 25, 27, 29, 30, 33, 35, 43, 47, 48, 50, 51, 60, 61, 70)]; return {k: runs(v) for k, v in a.items()}, {k: runs(v) for k, v in b.items()}
def too_soon():
    m = make(9); s = m.alloc(0x5000); m.put(m.app + 0x4E4, 1000); out = []
    for ago in (9, 10): m.put(s + 5 * 0xA4 + 4, 1); m.put(s + 5 * 0xA4 + 0xC, 1000 - ago); out.append(m.call(0x523780, s, eax=5) & 0xFF)
    return out
def sound_flags(): f = lambda bit: runs([k for k in range(104) if struct.unpack_from("<I", IMG, offset(0x727198) + 0x34 * k + 0x30)[0] & bit]); return {b: f(b) for b in (1, 2, 4, 8, 16)}
def drums():
    out = []
    for state, counts in ((0, (9, 10)), (2, (4, 3))):
        for n in counts:
            m = make(9); music, it, vt, code = m.alloc(0x60), m.alloc(4), m.alloc(0x80), m.alloc(64); m.put(it, vt); m.put(vt + 0x38, code); m.replace(code, lambda w: w.ret(0, 12)); m.put(m.app + 0x3A8, it); m.put(music, m.app, it, 1, 1, 2, 3, -1); m.put(music + 0x24, state, 1 if state else 0)
            m.replace(0x62DB90, lambda w: w.ret(0, 4)); m.replace(0x40C050, lambda w, n=n: w.ret(n)); m.replace(0x460E80, lambda w: w.ret(0, 4)); m.call(0x461410, esi=music); out.append((m.i32(music + 0x24), m.i32(music + 0x28)))
    return out

A, AL, C, G, GL, IN, LE, MU, R, S, SD, H, D = "app_life almanac credits_and_board_details garden garden_life intro level_end music rules screens screens_detail shop dialogs".split()
AGAIN = "read again"
# note, claim in our words, expected, check[, AGAIN]
CASES = [
 (R, "3, 23 and 30 go over their own kind below two thirds of its health if bought; 30 over others, not 47 (whole, just above, just below)", {"3 on 3": [1, 1, 0], "3 on 3, not bought": [1, 1, 1], "23 on 23": [1, 1, 0], "23 on 23, not bought": [1, 1, 1], "30 on 30": [1, 1, 0], "30 on 30, not bought": [1, 1, 1], "30 on 3": [0, 0, 0], "30 on 3, not bought": [0, 0, 0], "30 on 47": [1, 1, 1], "30 on 47, not bought": [1, 1, 1], "0 on 0": [1, 1, 1], "0 on 0, not bought": [1, 1, 1]}, own_kind),
 (R, "mode 27: chances of coins 1 and 2 a fifth; coin 1 otherwise 2,250 of 30,000", ({1: True, 2: True}, 2250), fifth),
 (R, "hammer levels: three suns, per point 2,500 up to 200 sun, 1,200 up to 350, 600 up to 500, then 300 (of 30,000)", ([2500, 1200, 1200, 600, 600, 300], True, [3] * 6), hammer_suns),
 (R, "level 11: something falls for certain from wave 6 on, once, but no money near the price of the next purchase (wave 5, 6, 6 with a drop before, 6 with 740)", [0, 1, 0, 0], certain),
 (R, "no packet starts with the wait of 8,000", [0, 2000, 3500], start_waits, AGAIN),
 (H, "store's first line 301 at level 25, 601 at 35, 3,100 at 42; and leaving the award at 15 and 45 shows almanac and garden", {14: "mode 0", 15: "almanac mode 0", 25: "store line 301 mode 0", 35: "store line 601 mode 0", 42: "store line 3100 mode 0", 45: "mode 43 lesson"}, award_ways),
 (H, "the menu's adventure button opens the store with line 601 at level 35 while player 0x36c is set (level, mark, plants in the garden, clock); a new player gets mode 72, level 45 the garden while it has no plant", {(1, 0, 0, 449): "", (1, 0, 0, 450): "mode 72", (2, 0, 0, 450): "mode 0", (35, 1, 0, 450): "store 601 mode 0", (35, 0, 0, 450): "mode 0", (36, 1, 0, 450): "mode 0", (45, 0, 0, 450): "mode 43 lesson", (45, 0, 1, 450): "mode 0"}, adventure_button),
 (H, "the garden's lesson opens the store with line 2,600, only in state 0x19", [[2600, "mode 50"], ["mode 50"]], lesson_line),
 (S, "after a level: award each time at first, later only after 9, 19, 29, 39, 49 and 50, kind 3 for achievements; 50 kind 1 from the second time on", ({"first time": {"award 0": "1-49"}, "later": {"next": "1-8 10-18 20-28 30-38 40-48", "award 0": "9 19 29 39 49", "award 1": "50"}, "later, with an achievement": {"award 3": "1-8 10-18 20-28 30-38 40-48", "award 0": "9 19 29 39 49", "award 1": "50"}}, "award 0"), ways),
 (S, "plants known: one more per level won, not after the fourth and ninth of an area, 40 at most, 49 later", ("5 10 15 20 25 30 35 40 45 50", 1, 40, 49), plants_known),
 (SD, "garden in the menu from level 45, after a finished adventure always", ("45-50", "1-50"), garden_shown),
 (A, "storm 47 and level 40; bungee 48 and 45; belts 10, 20, 30; waves without end; no packets", ["47, levels 40", "48, levels 45", "none, levels 10 20 30", "18 20 22 24 35-36 40 71-72, levels 50", "19 30 43 49-60 71-72, levels 15 35"], kinds_of_level),
 (A, "mode 18 and mode 46 have their own questions", ["18", "46"], slot_and_46),
 (A, "tree at least 1,000, 500, 100", [[0, 1]] * 3, tree_words),
 (A, "at most 200 players: the one used longest ago goes", (200, [2, 3, 4]), oldest),
 (D, "leftover numbers: 20 closes and gives 100 sun; 6, 7, 15, 21 and 42 only close themselves (by yes or by no)", {6: ([6], 0), 7: ([7], 0), 15: ([15], 0), 20: ([20], 100), 21: ([21], 0), 42: ([42], 0)}, left_over),
 (D, "20,008 (yes) and 10,008 (no) close themselves and dialog 8 (answers yes to 20,000 and 20,008, no to 10,008)", ([20000], [20008, 8], [10008, 8]), far_number),
 (IN, "seventh slot offered in levels 13 to 24 but 15, 20, 21 with 750, eighth in 16 to 24 but 20, 21 with 5,000 (slots bought, money in tens, line)", {(0, 75, 1501): "13-14 16-19 22-24", (1, 500, 1551): "16-19 22-24"}, slot_offers),
 (IN, "after two refusals in all neither slot is offered any more (0 to 3 refusals)", [[1, 1, 0, 0]] * 2, refusals),
 (LE, "no flags on the meter in level 1 the first time, hammer levels, against the last enemy, modes 20, 23, 24, 49, 18 and zombie puzzles", ("18 20 23-24 30 35 49 61-70", "1 15 50", "15 50"), no_flags),
 (C, "drops of rain: animation, y in tens, size, strength", [(114, (9, 24), (.7, 1.2), (100, 200)), (113, (29, 41), (.7, 1.1), (50, 150)), (114, (45, 58), (.7, 1.2), (100, 200))], drops),
 (G, "a night plant in the first garden wants nothing once it has sprouted; nor does anything in the wheelbarrow (sprout, grown, grown among mushrooms, day plant, wheelbarrow)", ["water", "nothing", "water", "water", "nothing"], night),
 (G, "nothing for an hour after growing (3,599 and 3,600 s)", ["nothing", "water"], resting),
 (G, "water plants thirsty as sprouts only; grown plant food in the aquarium, elsewhere nothing; full grown a wish anywhere", ["water", "water", "plant food", "nothing", "nothing", "music", "spray"], water_plants),
 (G, "32 places for a new pot, 18 while the shopkeeper speaks (places, columns, rows)", [(32, 8, 4), (18, 6, 3)], dave_hides),
 (G, "gifts are types 0 to 39 without 33 and 38", "0-32 34-37 39", gifts),
 (GL, "for the shop and finds a pot lying on the ground counts as well (31 plants, then one lying; without and with the question)", [0, 0, 0, 1], lying),
 (G, "the snail counts gold 40 and diamonds 80 pixels nearer", (39, 79), snail_likes),
 (GL, "the age of a coin the snail is not heading for gains it nothing, at 6,000 and at 4,500", (0, 0), snail_old),
 (GL, "its present goal 20 pixels nearer, and older 40 more", (19, 59, 39), snail_goal),
 (GL, "the sign needs the first adventure finished, the arrow any second place (nothing, adventure, 18, 25, 27, wheelbarrow)", [[0, 0], [1, 0], [0, 1], [0, 1], [0, 1], [0, 0]], sign),
 (AL, "places of the plants: eight in a row, 52 x 78, from (26, 92), type 48 at (20, 23); type 40 only if bought", (True, (48, -1, -1), -1, -1), plant_places),
 (AL, "places of the zombies: five in a row, 85 x 80, from (22, 86), type 25 at (192, 486)", [], zombie_places),
 (AL, "zombie cards: place from its first level on, readable once that is passed or one was killed there; 9, 13, 24 at that level only after a kill (tens: place, ones: readable; level before, at it, at it with a kill, after)", {(0, 10, 11, 11): "0-8 10-12 14-18 20-23", (0, 0, 11, 11): "9 13 24"}, zombie_cards),
 (AL, "made-up face: part = n - n / 17 in the eight tables, -1 nothing", True, face_parts),
 (SD, "achievements: wheel and keys scroll 435 pixels, the button 231", [(435, 30), (435, 30), (231, 22)], scrolled),
 (SD, "a game just opened: 100 updates shaking by up to 2 pixels, 50 with the lock open", ([100, 150], True, -1), unlocks),
 (MU, "tunes: start position and copies", {1: "1@0 2@0 silent 3@0 silent", 2: "1@30 2@5c", 3: "1@5e 2@5e silent 3@5e silent", 4: "1@7d 2@7d silent 3@7d silent", 5: "1@b8 2@b8 silent 3@b8 silent", 6: "1@7a", 7: "1@98", 8: "1@dd", 9: "1@b1", 10: "1@a6", 11: "1@d4", 12: "1@9e", 13: "4@0"}, tunes),
 (MU, "channels of the copies", {"1/1": "0-23", "1/2": "24-26", "1/3": "27", "2/1": "0-29", "2/2": "0-29", "3/1": "0-17", "3/2": "18-28", "3/3": "18-24 29", "4/1": "0-15", "4/2": "16-22", "4/3": "23", "5/1": "0-17", "5/2": "18-20", "5/3": "21", "9/1": "0-29"}, channels),
 (MU, "tune of every level and of the special modes", ({1: "1-4 6-9", 10: "5 15 25 45", 11: "10 20 30", 2: "11-14 16-19", 3: "21-24 26-29", 4: "31-34 36-39", 9: "35", "none": "40", 5: "41-44 46-49", 12: "50"}, {10: "17 25 29-30 33 48", 11: "27", 12: "35", 8: "43 50", "none": "47", 9: "51 60-61 70"}), level_tunes),
 (MU, "a sound begun less than ten updates ago is not started again (9, 10)", [1, 0], too_soon),
 (MU, "kinds of sounds by flag", {1: "14 33 49", 2: "14 33 100", 4: "14 33 49 54 100", 8: "59", 16: "95-97"}, sound_flags),
 (MU, "drums: ten zombies start them with 400, from fewer than four on they end over 800 (state and time after 9, 10 and 4, 3 zombies)", [(0, 0), (1, 400), (2, 0), (3, 800)], drums),
]
SLOW = (slot_offers, oldest, fifth, level_tunes, ways, snail_old, snail_goal, snail_likes, hammer_suns, drops, dave_hides, own_kind)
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
