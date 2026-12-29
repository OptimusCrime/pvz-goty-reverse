#!/usr/bin/env python3
"""Claims about drawing, effects, dialogs, screens, credits and the small pieces under them that had only been read from the code, each run in the emulator.
One line per claim: note and claim in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note leaves the point open, the expected value was read from the code, so the run confirms only that reading.

  python tools/audit_drawing.py [part of a check's name ...] [--time]
"""
import math, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_fight import flag, world
from audit_framework import born, byte, emitter, plain, poses, table, tracks
from framework_rules import Widgets, f64, halves, machine, string, told
CLAIMS = []; WHITE = 0x7AACA8
def claim(note, text, weight=1, again=False): return lambda f: CLAIMS.append((note, text, weight, f, again)) or f
def ints(m, a, n=4): return tuple(m.i32(a + 4 * i) for i in range(n))
def floats(m, a, n): return tuple(round(m.f32(a + 4 * i), 3) for i in range(n))
def flt(v): return round(struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0], 3)
def sheet(m, w, h, columns=1, rows=1): p = m.alloc(0x80); m.put(p + 0x24, w, h, rows, columns); return p
def ground(m, x=0.0, y=0.0):
    g = m.alloc(0x100); m.put(g + 8, x, y, 1.0, 1.0); m.put(g + 0x20, 0, 0, 800, 600); m.put(g + 0x30, 255, 255, 255, 255); return g
def note(m, address, log, what, pop, value=0): m.replace(address, lambda x: (log.append(what(x)), x.ret(value, pop)))
def three_d(m, on): m.replace(0x5E0E00, lambda x: x.ret(int(on)))
def quiet(m, *pairs):
    for a, pop in pairs: m.replace(a, lambda x, pop=pop: x.ret(x.ecx, pop))
def letters(m, width=10, ascent=12, height=20, drawn=None):
    """A font of our own: ascent, width of any text, height, and the call that draws."""
    f = m.alloc(0x40); m.put(f, table(m, {1: (0, ascent), 2: (0, ascent), 3: (0, height), 4: (0, height), 5: (0, height), 6: (0, height), 7: (1, (lambda x: width(x) if callable(width) else width)), 8: (1, 7), 10: (6, (lambda x: drawn(x) if drawn else 0))})); return f

# Pictures, triangles, matrices
@claim("drawing.md Batch", "drawn when 256 triangles are in it, or when picture or mode changes")
def d_batch():
    out = {}
    for name, count, other, mode in (("253 in it", 253, 0, 0), ("254 in it", 254, 0, 0), ("other picture", 6, 1, 0), ("other mode", 6, 0, 1), ("empty, other picture", 0, 1, 0)):
        m = machine(); three_d(m, True); a, b = sheet(m, 64, 32), sheet(m, 64, 32); box, clip, col, mat, batch = (m.alloc(n) for n in (16, 16, 16, 36, 0x3C10)); m.put(box, 16, 8, 20, 10); m.put(clip, 0, 0, 800, 600); m.put(col, 255, 255, 255, 255)
        m.put(mat, 1.0, 0.0, 100.0, 0.0, 1.0, 50.0, 0.0, 0.0, 1.0); m.put(batch, b if other else a); m.put(batch + 0x3C04, count, 0); got = []
        m.replace(0x44A8A0, lambda x: (got.append(x.i32(x.esi + 0x3C04)), x.put(x.esi + 0x3C04, 0), x.ret(0, 4))); m.call(0x44A9C0, 0, a, mat, col, mode, box, eax=clip, edi=batch); out[name] = (got, m.i32(batch + 0x3C04))
    return f"two triangles added: (triangles drawn, left in it) {out}", list(out.values()) == [([], 255), ([256], 0), ([6], 2), ([6], 2), ([], 2)]
def pixels(rows):
    m = machine(); h, w = len(rows), len(rows[0]); p = sheet(m, w, h); bits = m.alloc(4 * w * h); m.put(bits, *[v & 0xFFFFFFFF for r in rows for v in r]); m.put(p, table(m, {26: (0, 0)})); m.put(p + 0x38, bits); flag(m, p + 0x51, 1); return m, p, bits
@claim("drawing.md 0x5210d0", "an invisible pixel gets the average colour of its visible neighbours above and below, not of those beside it, alpha stays 0")
def d_edges():
    out = {}; a, b, c = 0xFF0A0A0A, 0xFF1E1E1E, 0xFF64503C
    for name, rows in (("above and below", ((0, a, 0), (0, 0, 0), (0, b, 0))), ("corners", ((a, 0, 0), (0, 0, 0), (0, 0, b))), ("left and right only", ((0, 0, 0), (a, 0, b), (0, 0, 0))), ("left, right and above", ((0, c, 0), (a, 0, b), (0, 0, 0)))):
        m, p, bits = pixels(rows); m.call(0x5210D0, edi=p); out[name] = f"{m.u32(bits + 16):08x}"
    return f"middle pixel of 3 x 3, neighbours 0a, 1e (above: 64503c): {out}", out == {"above and below": "00141414", "corners": "00141414", "left and right only": "00000000", "left, right and above": "0064503c"}
def placed(f, *args, cell=True, **regs):
    m = machine(); g = ground(m, 3.0, 4.0); p = sheet(m, 60, 40, 3, 2); got = []; m.replace(0x520A40, lambda x: (got.append((floats(x, x.arg(0), 9), ints(x, x.ebx))), x.ret()))
    m.call(f, *((p,) if cell else ()), *args, esi=g, **({} if cell else {"edi": p})); a, part = got[0]; return a[2], a[5], a[0], a[4], part
@claim("drawing.md 0x520ca0, 0x520bc0", "a cell scaled from its corner; about its middle")
def d_cell():
    a, b = placed(0x520CA0, 100.0, 50.0, 1, 1, 2.0, 3.0), placed(0x520BC0, 100.0, 50.0, 1, 2.0, 3.0)
    return f"cell 20 x 20 at 100, 50, scale 2 and 3, canvas shifted by 3, 4: (middle x, y, scales, part) from the corner {a}, about the middle {b}", a == (123, 84, 2, 3, (20, 20, 20, 20)) and b == (113, 64, 2, 3, (20, 0, 20, 20))
@claim("drawing.md 0x520d90, 0x520e60", "the whole picture scaled from its corner; about its middle")
def d_whole():
    a, b = (placed(f, 100.0, 50.0, 2.0, 3.0, cell=False) for f in (0x520D90, 0x520E60))
    return f"picture 60 x 40 at 100, 50, scale 2 and 3, canvas shifted by 3, 4: from the corner {a}, about the middle {b}", a == (163, 114, 2, 3, (0, 0, 60, 40)) and b == (133, 74, 2, 3, (0, 0, 60, 40))
@claim("drawing.md 0x5214c0", "one value alone multiplied: a x b / 255 without the rest, at most 255")
def d_one():
    m = machine(); bad = 0
    for a in range(0, 256, 5):
        for b in range(0, 256, 3): bad += m.call(0x5214C0, a, eax=b) != a * b // 255
    big = [m.call(0x5214C0, a, eax=b) for a, b in ((255, 300), (-5, 100))]; return f"4,472 pairs: {bad} differ; 255 x 300 gives {big[0]}, -5 x 100 gives {big[1]}", bad == 0 and big == [255, 0]
@claim("drawing.md Filter 2", "white, alpha as before")
def d_white(): m, p, bits = pixels(((0x00123456, 0x80FF0000), (0xFF000000, 0x01FFFFFF))); m.call(0x44B880, esi=p); v = [f"{m.u32(bits + 4 * i):08x}" for i in range(4)]; return f"00123456 80ff0000 ff000000 01ffffff become {v}", v == ["00ffffff", "80ffffff", "ffffffff", "01ffffff"]
def pool(on, night):
    m = machine(); three_d(m, on); e = m.alloc(0x20); m.put(e + 8, m.alloc(0x100)); g = ground(m); names = {}; draws, nets = [], []
    for a, n in ((0x72F198, "one"), (0x72EB54, "other"), (0x72F1CC, "a"), (0x72F244, "b"), (0x72EF68, "c"), (0x72F6D8, "d")): p = sheet(m, 735, 280); m.put(a, p); names[p] = n
    note(m, 0x59F180, draws, lambda x: (names.get(x.arg(0)), x.arg(1), x.arg(2)), 12)
    if on:
        dev, chain, top, screen = m.alloc(8), m.alloc(0x40), m.alloc(0x40), m.alloc(0x80); m.put(dev, table(m, {37: (4, 0)})); m.put(chain + 0x20, dev); m.put(top + 0x30, chain); m.put(screen + 0x6C, top); m.put(g + 4, screen); quiet(m, (0x471170, 0)); m.replace(0x567F30, lambda x: x.ret(0))
        note(m, 0x59FA30, nets, lambda x: [(x.f32(x.arg(1) + 20 * i), x.f32(x.arg(1) + 20 * i + 4), x.u32(x.arg(1) + 20 * i + 16)) for i in range(3 * x.arg(2))], 12)
    m.call(0x4712B0, e, g, night); return draws, nets
@claim("drawing.md Water", "without 3D one still picture at (34, 278), another at night")
def d_still(): a, b = pool(False, 0)[0], pool(False, 1)[0]; return f"day {a}, night {b}", [v[1:] for v in a + b] == [(34, 278)] * 2 and a[0][0] != b[0][0]
@claim("drawing.md Water", "patches of light: alpha 48 at night, by day 192 on one half and 128 on the other, 32 at the left, right and top edge", 2)
def d_patches():
    out = {}; good = True
    for night in (0, 1):
        points = {(round((x - 45) / (704 / 15)), round((y - 288) / 30)): c >> 24 for x, y, c in pool(True, night)[1][2]}
        edge = {n: sorted({points[p] for p in points if test(*p)}) for n, test in (("top", lambda x, y: y == 0 and 0 < x < 15), ("bottom", lambda x, y: y == 5 and 0 < x < 15), ("left", lambda x, y: x == 0), ("right", lambda x, y: x == 15))}
        inner = {v: sorted({x for (x, y), c in points.items() if c == v and 0 < x < 15 and 0 < y < 5}) for v in sorted({c for (x, y), c in points.items() if 0 < x < 15 and 0 < y < 5})}
        out["night" if night else "day"] = (edge, {v: f"columns {c[0]} to {c[-1]}" for v, c in inner.items()}); good &= all(v == [32] for n, v in edge.items() if n != "bottom") and edge["bottom"] == list(inner) and list(inner) == ([48] if night else [128, 192])
    return f"alpha at the net's points: {out}", good
@claim("drawing.md 0x471170", "light: the mean shows only from 128 up and is strongest at 160", 2)
def d_light():
    m = machine(); e = m.alloc(0x20); p = sheet(m, 128, 64); bits = m.alloc(4 * 128 * 64); m.put(p + 0x38, bits); m.put(e + 4, p); out = {}
    for v in (0, 127, 128, 131, 159, 160, 161, 200, 255): m.replace(0x471090, lambda x, v=v: x.ret(v, 4)); m.call(0x471170, eax=e); out[v] = m.u32(bits) >> 24
    return f"alpha by mean: {out}", out[127] == 0 and out[131] > 0 and max(out, key=out.get) == 160


# Packets, bank, talk, garden
def packet(kind, mode=0, share=0.0, price=0, now=0, level=6, width=9):
    m = world(level, mode); g = ground(m); cells, clips, prices = [], [], []; quiet(m, (0x4959B0, 0)); m.put(0x72EF74, letters(m, width, 12, 20, lambda x: (prices.append((x.i32(x.esp + 8), x.i32(x.esp + 12), told(x, x.arg(3)))), 0)[1])); m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, x.read(x.arg(1), 16).split(b'\0')[0].decode().replace('%d', str(x.i32(x.esp + 12)))), 0x1C)), x.ret(x.arg(0))))
    m.replace(0x520CA0, lambda x: (cells.append((x.i32(x.esi + 0x30), ints(x, x.esi + 0x20))), x.ret())); m.replace(0x59E6C0, lambda x: (x.write(x.ecx, x.read(x.arg(0), 0x60)), x.ret(x.ecx, 4))); m.replace(0x59E8C0, lambda x: x.ret())
    note(m, 0x59FBE0, clips, lambda x: tuple(x.i32(x.esp + 4 + 4 * i) for i in range(4)), 16); m.call(0x495D30, g, 0.0, 0.0, kind, -1, share, 128 if share else 255, price, now); return cells, clips, prices
@claim("drawing_details.md Shade", "the whole packet at grey 128, then its upper part again at grey 64, 68 x share + 2 high", 3)
def k_shade():
    out = {}
    for s in (0.0, .25, .5, 1.0): cells, clips, _ = packet(3, share=s); out[s] = ([c[0] for c in cells], clips)
    return f"share: (greys in order, cut) {out}", out == {0.0: ([255], []), .25: ([128, 64], [(0, 0, 50, 19)]), .5: ([128, 64], [(0, 0, 50, 36)]), 1.0: ([128, 64], [(0, 0, 50, 70)])}
@claim("drawing_details.md Price", "right edge 32 from the left, below 54; plus sign for 40 to 47 whose price rises in endless rounds, where the price of now is not asked for", 3)
def k_price():
    out = {name: packet(k, mode, price=1, now=n, width=9)[2] for name, k, mode, n in (("type 1", 1, 0, 0), ("40, endless", 40, 13, 0), ("40, endless, now", 40, 13, 1), ("40, usual", 40, 1, 0), ("1, endless", 1, 13, 0))}
    return f"text 9 wide, ascent 12: (x, y, text) {out}", all(v[0][:2] == (23, 66) for v in out.values()) and [v[0][2][-1:] == "+" for v in out.values()] == [False, True, False, False, False]
def bank(level, **more):
    m = world(level); g = ground(m); b = m.u32(m.board + 0x15C); m.put(m.app + 0x91C, 3); log = []; names = {}
    for a, n in ((0x72F214, "frame"), (0x72EE40, "band"), (0x72F618, "board")): p = sheet(m, 446, 87); m.put(a, p); names[p] = n
    m.put(b + 0x24, 0); note(m, 0x59F180, log, lambda x: (names.get(x.arg(0), "?"), x.arg(1), x.arg(2)), 12); note(m, 0x5A03E0, log, lambda x: (names.get(x.arg(0), "?"), x.arg(1), x.arg(2), x.arg(3), x.arg(4)), 20); note(m, 0x59FB10, log, lambda x: ("cut",) + tuple(x.arg(i) for i in range(4)), 16)
    note(m, 0x59F2C0, log, lambda x: ("part",), 16); quiet(m, (0x59FAC0, 0), (0x59EA70, 4), (0x59EA50, 4)); return m, g, b, log
@claim("drawing_details.md Belt", "six pictures, one more every 4th update; cut off outside x 90 to 591")
def k_belt():
    m, g, b, log = bank(10); v = []; cut = None
    for n in range(0, 28): log.clear(); m.put(b + 0x34C, n); m.call(0x497CD0, b, esi=g); v.append(next(l[4] for l in log if l[0] == "band")); cut = next(l for l in log if l[0] == "cut")
    return f"picture by count 0 to 27: {v}; {cut}", v == [n // 4 % 6 for n in range(28)] and cut[1] == 90 and cut[1] + cut[3] == 591
@claim("drawing_details.md Bubble", "over the lawn (285, 20), shop (105, -58) with another picture, mode 71 (415, 90); text 233 x 144 at +25, +6; the line below at +139, +140, missing in mode 71 and with the sign for no click", 3)
def k_bubble():
    out = {}
    for name, mode, shop, text in (("lawn", 0, 0, "abc"), ("shop", 0, 1, "abc"), ("71", 71, 0, "abc"), ("no click", 0, 0, "a{NO_CLICK}")):
        m = world(6); m.put(m.app + 0x918, mode); g = ground(m); log = []; names = {}
        fx = m.u32(m.app + 0x940); pool_ = m.u32(m.u32(fx + 8)); m.put(m.app + 0x960, 0x10000); m.put(pool_ + 0x9C, 0x10000); m.put(m.app + 0x988, 1)
        for a, n in ((0x72F6F0, "bubble"), (0x72ECC0, "shop bubble")): p = sheet(m, 290, 160); m.put(a, p); names[p] = n
        t = string(m, text); m.write(m.app + 0x974, m.read(t, 0x1C)); m.put(m.app, table(m, {73: (1, shop)})); m.put(0x72EF74, letters(m)); note(m, 0x59F180, log, lambda x: (names[x.arg(0)], x.i32(x.esp + 8), x.i32(x.esp + 12)), 12)
        m.replace(0x5287C0, lambda x: (log.append(ints(x, x.ebx)), x.ret())); m.replace(0x520040, lambda x: (log.append(("line", x.ecx, x.esi)), x.ret())); quiet(m, (0x47ADF0, 0)); m.call(0x45ABB0, g, ecx=m.app); out[name] = list(log)
    x = {"lawn": (285, 20), "shop": (105, -58), "71": (415, 90), "no click": (285, 20)}
    return f"{out}", all(v[0][1:] == x[k] and v[1] == (x[k][0] + 25, x[k][1] + 6, 233, 144) and (len(v) == 2) == (k in ("71", "no click")) and (len(v) == 2 or v[2][1:] == (x[k][0] + 139, (x[k][1] + 140) & 0xFFFFFFFF)) for k, v in out.items()) and out["shop"][0][0] != out["lawn"][0][0] == out["71"][0][0]
def reanim(m, i): return m.u32(m.u32(m.effects + 8)) + (i & 0xFFFF) * 0xA0
@claim("drawing_details.md Portal", "x 80 x column - 6, y of the row - 65; the second kind 4 further left and 25 lower; the unused branch for a moved one leaves out the 4 and 25", 3)
def o_portal():
    out = {}
    for kind in (4, 5):
        m = world(6); g = m.call(0x421DC0, esi=m.board + 0x134) & 0xFFFFFFFF; m.put(g, m.app, m.board, kind); m.put(g + 0x10, 3, 2); m.put(g + 0x34, 0, 0); y = m.call(0x4202F0, eax=2, ebx=m.board, ecx=0); m.call(0x452DA0, eax=g); i = m.u32(g + 0x34); r = reanim(m, i); a = (m.i32(r), m.f32(r + 0x2C) - 240, m.f32(r + 0x38) - y)
        m.put(g + 0x10, 5); m.call(0x452DA0, eax=g); again = m.u32(g + 0x34) == i, m.f32(r + 0x2C) - 400, m.f32(r + 0x38) - y; flag(m, g + 0x20, 1); m.call(0x41F690, esi=m.board); n = m.call(0x421DC0, esi=m.board + 0x134) & 0xFFFFFFFF; out[kind] = (a, *again, n == g, m.u32(n + 0x34))
    return f"kind: ((animation, x - 80 x column, y - row), same one when called again for column 5, its x and y then, record used again by the next, animation it begins with) {out}", [v[0][1:] for v in out.values()] == [(-6, -65), (-10, -40)] and all(v[1] for v in out.values()) and [v[2:4] for v in out.values()] == [(-6, -65), (-6, -65)]
@claim("drawing_details.md 0x47aba0", "the track, moved to the middle of its picture, then the animation's own matrix, less half a pixel")
def o_place():
    m = machine(); a, rec = tracks(m, ("body", [(10, 20, 0, 0, 2, 3, 0, 1), (30, 40, 0, 0, 2, 3, 0, 1)])); p = sheet(m, 40, 60, 2, 1); d = m.u32(a + 0xC); f = m.u32(m.u32(d) + 4); [m.put(f + 0x2C * i + 0x20, p) for i in (0, 1)]; m.put(a + 0x24, 2.0, 0.0, 100.0, 0.0, 1.0, 200.0, 0.0, 0.0, 1.0); m.put(a + 4, .5); o = m.alloc(36)
    m.call(0x47ABA0, a, o, eax=0); v = floats(m, o, 6); want = (4, 0, 100 + 2 * (20 + 2 * 10) - .5, 0, 3, 200 + 30 + 3 * 30 - .5); return f"half way from 10, 20 to 30, 40, scale 2 and 3, cell 20 x 60, own scale 2 and 1 at 100, 200: {v}, by the rule {want}", all(abs(x - y) < .01 for x, y in zip(v, want))
@claim("drawing_details.md Free spots", "at 1.7 times the size, only in the aquarium and with 3, 5 or 16 in hand; not where a plant stands", 3)
def g_free():
    m = world(6, 0); m.put(m.board + 0x5564, 8); z = m.alloc(0x40); m.put(z, m.app, m.board, 3); g = ground(m); log = []; m.replace(0x5200F0, lambda x: (log.append((flt(x.arg(3)), flt(x.arg(4)))), x.ret())); hand = m.u32(m.board + 0x150); held = []
    for k in range(25): log.clear(); m.put(hand + 0x30, k); m.call(0x52FF60, z, g); log and held.append(k)
    m.put(hand + 0x30, 3); log.clear(); m.call(0x52FF60, z, g); n = len(log); size = set(log); where = []
    for k in range(4): log.clear(); m.put(z + 8, k); m.call(0x52FF60, z, g); log and where.append(k)
    return f"shown with {held} in hand, in garden {where}; {n} spots, sizes {sorted(size)}", held == [3, 5, 16] and where == [3] and size == {(1.7, 1.7)}
@claim("drawing_details.md 0x52ccf0", "is any plant thirsty: other wishes do not count")
def g_thirst():
    m = world(6); z = m.alloc(0x40); m.put(z, m.app); out = {}; base = m.user + 0x388
    for wishes in ((), (0, 0), (2, 3, 4), (0, 1), (3, 0, 1)): m.put(m.user + 0x37C, len(wishes)); m.replace(0x52D4A0, lambda x, w=wishes: x.ret(w[(x.esi - base) // 0x58])); out[wishes] = m.call(0x52CCF0, z) & 255
    return f"wishes (1 water): answer {out}", list(out.values()) == [0, 0, 0, 1, 1]
@claim("drawing_details.md Snail", "12 pictures a second within the hour after chocolate, else 6", 2)
def g_snail():
    m = world(6); z = m.alloc(0x40); m.put(z, m.app); g = m.alloc(0x60); r = reanim(m, 0); m.put(g + 0x34, 0x10000); m.replace(0x6A05C2, lambda x: x.ret(100000)); out = {}
    for state in (0x12, 0x13, 0x14, 0x15, 0x16, 0x17):
        v = []
        for ago in (0, 3599, 3600): m.put(m.user + 0x340, 100000 - ago); m.put(g + 0xC, state); m.put(r + 8, 1.0); m.call(0x52EED0, eax=g, edi=z); v.append(m.f32(r + 8))
        out[state] = v
    return f"rate 0, 3,599 and 3,600 s after it, by state: {out} (1 = left as it was)", all(out[s] == [12, 12, 6] for s in range(0x13, 0x17))
@claim("drawing_details.md Wish", "bubble 50 right of the plant, in it one of four pictures")
def g_wish():
    m = world(6); z = m.alloc(0x40); m.put(z, m.app); p = m.alloc(0x14C); g = ground(m); log = []; m.put(p + 0x13C, 0); names = {}; out = {}
    for a, n in ((0x72F7F4, "bubble"), (0x72F05C, "tool"), (0x72F5A0, "player")): q = sheet(m, 40, 40); m.put(a, q); names[q] = n
    note(m, 0x59F180, log, lambda x: (names[x.arg(0)], x.arg(1), x.arg(2)), 12); note(m, 0x5A03E0, log, lambda x: (names[x.arg(0)], x.arg(1), x.arg(2), x.arg(3)), 20)
    for w in range(5): log.clear(); m.replace(0x52D4A0, lambda x, w=w: x.ret(w)); m.call(0x530A00, eax=p, ecx=z, edi=g); out[w] = list(log)
    return f"by wish: {out}", out[0] == [] and all(out[w][0] == ("bubble", 50, 0) and len(out[w]) == 2 for w in range(1, 5)) and len({out[w][1] for w in range(1, 5)}) == 4
@claim("drawing_details.md Bank", "sun centred at (38, 78), never below 0, red for 10 of 20 updates while 0x5590 runs", 2)
def k_sun():
    m, g, b, log = bank(6); got = []; m.put(0x72EDE4, letters(m, 20, drawn=lambda x: (got.append((x.i32(x.esp + 8), x.i32(x.esp + 12), told(x, x.arg(3)), ints(x, x.arg(4), 3))), 0)[1])); out = []; red = []
    m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, str(x.i32(x.esp + 12))), 0x1C)), x.ret(x.arg(0))))
    for sun, left in ((-5, 0), (75, 0), *((75, n) for n in range(1, 41))): got.clear(); m.put(m.board + 0x5578, sun); m.put(m.board + 0x5590, left); m.call(0x497CD0, b, esi=g); left or out.append(got[0]); left and got[0][3][0] == 255 and red.append(left)
    return f"-5 and 75, text 20 wide: {out}; red with {red} left", [o[:3] for o in out] == [(28, 78, "0"), (28, 78, "75")] and red == [n for n in range(1, 41) if n % 20 < 10]

@claim("drawing_details.md Mode 72", "at 10 the pool scene; 5,890 to 11,890 the board slides from 100 to -100; 5,900 particles 81 and a sound; 10,690 a sound; from 10,890 the music fades in 250; 13,890 the adventure starts", 3)
def u_open():
    m = world(1, 72); [m.call(START + 16 * i) for i in range(5)]; i, music, log = m.alloc(0x60), m.alloc(0x60), []; now = [0]; say = lambda what: lambda x: (log.append((now[0], what(x))), 0)[1]; xs = {}
    m.put(i, m.app, m.board); m.put(m.app + 0x95C, music); m.put(music + 8, 5); m.put(m.app, table(m, {54: (1, say(lambda x: "sound"))})); m.put(m.board, table(m, {41: (2, lambda x: xs.update({now[0]: x.i32(x.esp + 4)}) or 0)}))
    note(m, 0x442100, log, lambda x: (now[0], "pool"), 0); note(m, 0x5271E0, log, lambda x: (now[0], f"particles {x.arg(3)}"), 16); note(m, 0x4541D0, log, lambda x: (now[0], f"mode {x.arg(0)}"), 8)
    for t in range(0, 14010, 10):
        now[0] = t; m.put(i + 8, t); m.put(music + 0x44, 0, 0); m.call(0x4458E0, eax=i)
        if m.i32(music + 0x44): log.append((t, f"music fades in {m.i32(music + 0x44)}"))
    first = max(t for t, x in xs.items() if x == xs[0]); last = min(t for t, x in xs.items() if x == xs[14000]); return f"{log}; board from {xs[0]} (to {first}) to {xs[14000]} (from {last})", log == [(10, "pool"), (5900, "particles 81"), (5900, "sound"), (10690, "sound"), (10890, "music fades in 250"), (13890, "mode 0")] and (xs[0], xs[14000]) == (100, -100) and 5890 <= first < 6400 and 11400 < last <= 11890
START = 0x6d2ac0

# What hangs on what
@claim("effects.md EmitterType", "Circle: at the launch angle, EmitterRadius away; Box: anywhere in it; BoxPath: on its edge at EmitterPath; CirclePath: at EmitterPath, angle outwards; CircleEvenSpacing: shared evenly", 2)
def e_places():
    m = plain(); near = lambda e, i=0, n=1: (lambda v: [round(q, 1) + 0.0 for q in (v[0] - 100, v[1] - 200, *v[2:])])(born(m, e, i, n)[1]); span = lambda low, high: [(0, low, high, 1, 1)]
    circle = [near(emitter(m, 0, x54=50, x9C=300, xA4=a)) for a in (90, 180)]; box = [near(emitter(m, 1, x6C=span(-20, 20), x74=span(-10, 10)))[:2] for _ in range(200)]; edge = {p: near(emitter(m, 2, x6C=span(-20, 20), x74=span(-10, 10), x8C=p))[:2] for p in (.0001, .1, .25, .5, .6, .75, .95)}
    path = [near(emitter(m, 3, x54=50, x9C=300, x8C=p)) for p in (.25, .5)]; even = [near(emitter(m, 4, x54=50, x9C=300), i, 4) for i in range(4)]; xs, ys = zip(*box); rim = lambda x, y: abs(abs(x) - 20) < .2 and abs(y) <= 10.1 or abs(abs(y) - 10) < .2 and abs(x) <= 20.1
    return f"radius 50, speed 3, one update done, angles 90 and 180: {circle}; box 40 x 20: x {min(xs)} to {max(xs)}, y {min(ys)} to {max(ys)}; its edge by path {edge}; circle at path 0.25 and 0.5 {path}; four evenly {even}", circle == [[53, 0, 3, 0], [0, -53, 0, -3]] and min(xs) < -18 and max(xs) > 18 and min(ys) < -9 and max(ys) > 9 and max(map(abs, xs)) <= 20 and max(map(abs, ys)) <= 10 and all(rim(*v) for v in edge.values()) and edge[.5] == [20, 10] and path == circle and even == [[0, 53, 0, 3], [53, 0, 3, 0], [0, -53, 0, -3], [-53, 0, -3, 0]]
@claim("effects.md Attachments", "what hangs on something ends with it (0x406ae0) or loses its mark and goes on alone (0x4069a0)", 2)
def e_ends():
    out = {}
    for f in (0x406AE0, 0x4069A0):
        m = plain(); m.call(0x459460, 1.0, 2.0, 0, eax=m.app, ebx=4); fx = m.u32(m.effects + 8); r = next(a for a in range(m.u32(fx), m.u32(fx) + 0xA0 * 1024, 0xA0) if m.u32(a + 0x9C) >> 16); flag(m, r + 0x64, 1)
        inner, outer = m.alloc(4), m.alloc(4); m.call(0x407050, 2, m.u32(r + 0x9C), 0.0, 0.0, ebx=inner); m.call(0x407050, 3, m.u32(inner), 0.0, 0.0, ebx=outer); at = lambda h: m.u32(m.u32(m.u32(0x731C48) + 12)) + (h & 0xFFFF) * 0x30C; i, o = at(m.u32(inner)), at(m.u32(outer))
        m.call(f, ecx=o); out[hex(f)] = (byte(m, r + 0x14), byte(m, r + 0x64), byte(m, i + 0x304), byte(m, o + 0x304))
    return f"an animation in an attachment in another: (animation gone, still marked, inner and outer attachment gone) {out}", out["0x406ae0"][0] == 1 and out["0x406ae0"][2:] == (1, 1) and out["0x4069a0"] == (0, 0, 1, 1)

# Before a level
def runs(v):
    out = []
    for n in v:
        if out and out[-1][1] == n - 1: out[-1][1] = n
        else: out.append([n, n])
    return " ".join(f"{a}-{b}" if b > a else str(a) for a, b in out) or "none"
def asked(f):
    m = world(1); w = m.alloc(16); m.put(w, m.app, m.board); r = {}
    for what, values in (("levels", range(1, 51)), ("modes", range(1, 73))):
        r[what] = []
        for n in values: m.put(m.user + 0x50, n if what == "levels" else 60); m.put(m.board + 0x5568, n if what == "levels" else 60); m.put(m.app + 0x918, 0 if what == "levels" else n); f(m, w) and r[what].append(n)
    return r["levels"], r["modes"]
NO_STREET = ([5, 15, 35], [17, 23, 30, 33, 42, 43, 46, *range(49, 72)])
@claim("intro.md Timetable", "no street: levels 5, 15 and 35, modes 17, 23, 30, 33, 42, 43, 46, 49 to 71", 2)
def i_street(): v = asked(lambda m, w: m.call(0x43ECF0, eax=w) & 255); return f"levels {runs(v[0])}, modes {runs(v[1])}", v == NO_STREET
@claim("intro.md 0x40f180", "a street but no choice: levels 1 to 7 of the first adventure, 10, 20, 25, 30, 40, 45, 50, modes 18 to 21, 24 to 27, 35, 47, 48, 72", 2)
def i_choice():
    v = asked(lambda m, w: not m.call(0x40F180, edi=m.board) & 255); street = [[n for n in a if n not in b] for a, b in zip(v, NO_STREET)]; m = world(3); m.put(m.user + 0x58, 1); later = [n for n in range(1, 9) if (m.put(m.board + 0x5568, n), m.put(m.user + 0x50, n), m.call(0x40F180, edi=m.board) & 255)[2]]
    return f"no choice though there is a street: levels {runs(street[0])}, modes {runs(street[1])}; a choice in a second adventure's levels 1 to 8: {runs(later)}", street == [[1, 2, 3, 4, 6, 7, 10, 20, 25, 30, 40, 45, 50], [18, 19, 20, 21, 24, 25, 26, 27, 35, 47, 48, 72]] and set(NO_STREET[0]) <= set(v[0]) and set(NO_STREET[1]) <= set(v[1])
@claim("intro.md 0x43d910", "types 12, 23 and 32 need more room: 12 only the last column, 23 and 32 also the three places before and above (the note does not say which)", 1, True)
def i_room():
    m = world(1); w = m.alloc(16); m.put(w, m.app, m.board); out = {}; grid = m.alloc(25)
    ask = lambda k: [(c, r) for c in range(5) for r in range(5) if m.call(0x43D910, grid, edi=k, esi=c, ebx=r, ecx=w) & 255]
    for k in (0, 12, 23, 32): m.write(grid, bytes(25)); a = ask(k); m.write(grid + 2 * 5 + 2, b"\1"); out[k] = (a, sorted(set(a) - set(ask(k))))
    show = {k: f"{len(a)} places, columns {sorted({c for c, _ in a})}, rows {sorted({r for _, r in a})}; lost with (2, 2) taken {b}" for k, (a, b) in out.items()}
    return f"{show}", {c for c, _ in out[12][0]} == {4} and out[0][1] == [(2, 2)] and all(out[k][1] == [(2, 2), (2, 3), (3, 2), (3, 3)] for k in (23, 32))

# Dialogs
@claim("dialogs.md Size", "width of the heading plus borders plus extra, rounded up to whole tiles, at least three pieces of the frame")
def l_size():
    m = machine(); d = m.alloc(0x200); got = []; out = {}; m.put(d, table(m, {40: (4, lambda x: (got.append((x.i32(x.esp + 12), x.i32(x.esp + 16))), 0)[1])})); m.put(d + 0x138, 36, 35, 46, 36)
    for a, w, h in ((0x72EFB8, 100, 90), (0x72F1C4, 50, 80), (0x72EDB4, 110, 90), (0x72F3F8, 100, 70), (0x72F4CC, 100, 40), (0x72EFBC, 100, 100)): m.put(a, sheet(m, w, h))
    for title, extra in ((100, 0), (178, 0), (179, 0), (228, 0), (229, 0), (100, 128), (100, 129)): got.clear(); m.put(d + 0xD0, 1); m.put(d + 0x114, letters(m, title)); m.call(0x45D0C0, extra, 0, 0, esi=d); out[title, extra] = got[0][0]
    return f"ends 100 and 110, middle 50 wide, borders 82: (heading, extra): width {out}", out == {k: 260 + 50 * max(0, -(-(sum(k) + 82 - 260) // 50)) for k in out}
@claim("dialogs.md Keys", "Space, Enter, Y and 0x79 give 1000, Esc, N and 0x6e 1001 if there is a second button; kind 3 has no keys")
def l_keys():
    out = {}
    for name, kind, second in (("two buttons", 1, 1), ("one", 4, 0), ("kind 3", 3, 1)):
        m = machine(); d = m.alloc(0x200); m.put(d + 0x158, 1); m.put(d + 0x158, kind); m.put(d + 0x180, second); got = []; note(m, 0x55CAE0, got, lambda x: x.arg(0), 4); v = {}
        for k in range(256): got.clear(); m.call(0x45D520, k, ecx=d); got and v.setdefault(got[0], []).append(f"{k:02x}")
        out[name] = v
    return f"key codes by answer {out}", out["two buttons"] == {1000: ["0d", "20", "59", "79"], 1001: ["1b", "4e", "6e"]} and out["one"] == {1000: ["0d", "20", "59", "79"]} and out["kind 3"] == {}
@claim("dialogs.md Options", "the music slider sets the volume directly, the sound slider times 0.65; a click only when the sound slider is let go")
def l_sliders():
    m = machine(); d, app, s = m.alloc(0x40), m.alloc(0x900), m.alloc(0x100); log = []; act = lambda n: lambda x: (log.append((n, round(f64(x, x.esp + 4), 3))), 0)[1]; m.put(app, table(m, {60: (2, act("music")), 61: (2, act("sound")), 54: (1, lambda x: (log.append("click"), 0)[1])})); m.put(d + 8, app, 0, s); m.replace(0x523C30, lambda x: x.ret()); out = {}
    for name, i, held in (("music", 4, 0), ("music, held", 4, 1), ("sound", 5, 0), ("sound, held", 5, 1), ("other", 6, 0)): log.clear(); flag(m, s + 0xBC, held); m.call(0x463240, i, *halves(.8), ecx=d); out[name] = list(log)
    return f"moved to 0.8: {out}", list(out.values()) == [[("music", .8)], [("music", .8)], [("sound", .52), "click"], [("sound", .52)], []]
@claim("dialogs.md Picture button", "the hit area is the whole rectangle or, with 0x164, four corners at 0x168")
def l_picture():
    m = machine(); b = m.alloc(0x200); m.put(b + 0x40, 0, 0, 100, 100); m.put(b + 0x168, 50.0, 0.0, 100.0, 50.0, 50.0, 100.0, 0.0, 50.0); ask = lambda x, y: m.call(0x44D0E0, x, y, ecx=b) & 255; at = ((50, 50), (5, 5), (95, 95), (90, 50), (75, 20)); a = [ask(*p) for p in at]; flag(m, b + 0x164, 1); c = [ask(*p) for p in at]
    return f"a square on its point in 100 x 100, at {at}: without {a}, with {c}", a == [1] * 5 and c == [1, 0, 0, 1, 0]
@claim("dialogs.md Name", "letters, digits and blank; the first letter typed becomes a capital, once")
def l_name():
    m = machine(); ok = "".join(chr(c) for c in range(1, 128) if m.call(0x463CF0, 0, c, ecx=m.alloc(8)) & 255); f = m.alloc(0x200); out = {}
    for typed in ("abc", "1 ab", "ABc"): flag(m, f + 0x150, 1); got = []; note(m, 0x558E80, got, lambda x: chr(x.arg(0) & 255), 4); [m.call(0x45C7E0, ord(c), ecx=f) for c in typed]; out[typed] = "".join(got)
    return f"taken: {ok!r}; typed and written {out}", ok == " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz" and out == {"abc": "Abc", "1 ab": "1 Ab", "ABc": "ABc"}
@claim("dialogs.md Tooltips", "wrap width = heading or warning less 30, at least 100")
def l_tip():
    out = {}
    for head, warning in ((50, 40), (129, 0), (131, 90), (200, 0), (90, 260), (200, 260)):
        m = machine(); t = m.alloc(0x80); [m.write(t + o, m.read(string(m, s), 0x1C)) for o, s in ((0, "h"), (0x1C, ""), (0x38, "w"))]; size = lambda x, h=head, w=warning: h if told(x, x.arg(0)) == "h" else w; m.put(0x72ECF0, letters(m, size)); m.put(0x72EF74, letters(m, size)); m.call(0x528E00, ecx=t); out[head, warning] = m.i32(t + 0x70)
    return f"(heading, warning): width {out}", out == {k: max(100, max(k) - 30) for k in out}
@claim("dialogs.md Stone button", "left end, middle repeated, right end; pressed it has pictures of its own, all moves 1 right and the text also 1 down")
def l_stone():
    m = machine(); g = ground(m); names = {}; out = {}; log = []
    for a, n, w in ((0x72ECA8, "left", 30), (0x72F590, "middle", 20), (0x72EC4C, "right", 30), (0x72EE10, "LEFT", 30), (0x72F664, "MIDDLE", 20), (0x72F528, "RIGHT", 30)): p = sheet(m, w, 46); m.put(a, p); names[p] = n
    f = letters(m, 40, 12, 20); m.put(0x72F830, f); m.put(0x72EC38, f); quiet(m, (0x59EA50, 4), (0x59EA70, 4)); note(m, 0x59F180, log, lambda x: (names[x.arg(0)], x.arg(1), x.arg(2)), 12); note(m, 0x59F130, log, lambda x: ("text", x.arg(1), x.arg(2)), 12)
    for pressed in (0, 1): log.clear(); m.call(0x44BF50, 120, 46, pressed, 0, string(m, "a"), ecx=100, eax=200, edi=g); out[pressed] = list(log)
    a, b = out[0], out[1]; return f"120 wide at 100, 200: free {a}; pressed {b}", [v[:2] for v in a[:-1]] == [("left", 100), ("middle", 130), ("middle", 150), ("middle", 170), ("right", 190)] and all(q[0] == p[0].upper() and q[1:] == (p[1] + 1, p[2]) for p, q in zip(a[:-1], b)) and b[-1][1:] == (a[-1][1] + 1, a[-1][2] + 1)
@claim("dialogs.md Answers", "20 closes and gives 100 sun (yes only); 7, 15, 21, 42 only close; 5 ends the program", 2)
def l_answers():
    out = {}
    for n in (5, 6, 7, 15, 20, 21, 42):
        for name, base in (("yes", 2000), ("no", 3000)):
            m = world(6); log = []; m.put(m.app, table(m, {77: (1, lambda x: (log.append(f"closes {x.arg(0)}"), 0)[1]), 42: (0, lambda x: (log.append("ends"), 0)[1])})); m.put(m.board + 0x5578, 50); m.call(0x458590, base + n, ecx=m.app); s = m.i32(m.board + 0x5578); out[n, name] = log + ([f"sun {s - 50:+}"] if s != 50 else [])
    text = {f"{n} {w}": ", ".join(v) or "nothing" for (n, w), v in out.items()}; return f"{text}", out[20, "yes"] == ["closes 20", "sun +100"] and out[20, "no"] == ["closes 20"] and all(out[n, "yes"] == [f"closes {n}"] for n in (7, 15, 21, 42)) and out[5, "no"] == ["closes 5", "ends"] and out[5, "yes"] == [] == out[6, "yes"]

# Screens and credits
@claim("screens_detail.md Achievements", "wheel, Up and Down start with 30 (435 pixels in all), the button with 22 (231) and changes between down and up")
def s_scroll():
    m = machine(); app, s = m.alloc(0x900), m.alloc(0x100); m.put(app + 0xC4, 600); out = {}
    def go(f, *a):
        m.call(f, *a, ecx=s); v = [m.i32(s + 0x44)]
        while m.i32(s + 0xB0) > 0 and len(v) < 99: m.call(0x401940, ecx=s); v.append(m.i32(s + 0x44))
        return v[-1] - v[0], v[1] - v[0], len(v) - 1
    m.put(s + 0xA8, app); m.put(s + 0x4C, 17000); m.put(s + 0x44, -3000); m.put(s + 0xB4, 1, 30, 0, 710, 470, 60, 60); m.put(s + 0xAC, -1)
    for name, f, a in (("wheel up", 0x4018D0, (1,)), ("wheel down", 0x4018D0, (-1,)), ("Up", 0x401900, (0x26,)), ("Down", 0x401900, (0x28,)), ("button", 0x4017C0, None), ("button again", 0x4017C0, None)): m.put(s + 0xC4, 470); out[name] = go(f, *(a if a else (720, 480 - m.i32(s + 0x44), 1)))
    return f"(way, first step, updates) {out}", [abs(v[0]) for v in out.values()] == [435] * 4 + [231] * 2 and [v[0] > 0 for v in out.values()] == [True, False, True, False, False, True]
@claim("screens_detail.md Entering for a player", "gives 0 adventure finished, 1 all trophies, 6 types 40 to 48 all owned, 10 second adventure far enough, 18 tree at least 100")
def s_given():
    out = {}; all_eight = set(range(40, 48))
    for name, done, level, won, tree, owned in (("nothing", 0, 9, 0, 99, set()), ("adventure", 1, 39, 0, 0, set()), ("level 40", 1, 40, 0, 0, set()), ("twice", 2, 1, 0, 0, set()), ("trophies", 0, 9, 1, 0, set()), ("tree 100", 0, 9, 0, 100, set()), ("40 to 47", 0, 9, 0, 0, all_eight), ("40 to 48", 0, 9, 0, 0, all_eight | {48}), ("41 to 48", 0, 9, 0, 0, all_eight - {40} | {48})):
        m = world(level); s = m.alloc(0x200); m.put(s + 0xA4, m.app); m.put(m.user + 0x50, level); m.put(m.user + 0x58, done); m.put(m.user + 0x120, tree); m.put(m.user + 0x1EC, int(40 in owned)); got = []; m.replace(0x45B510, lambda x: x.ret(won)); m.replace(0x459360, lambda x: x.ret(int(x.edi in owned)))
        note(m, 0x45BC00, got, lambda x: x.u32(x.ecx), 8); m.call(0x44EED0, s); out[name] = sorted(got)
    return f"given {out}", list(out.values()) == [[], [0], [0, 10], [0, 10], [1], [18], [], [6], []]
@claim("screens_detail.md Credits", "only Space, Enter and Esc pause")
def c_keys():
    m = machine(); s = m.alloc(0x200); got = []; note(m, 0x43C210, got, lambda x: 1, 4); keys = [f"{k:02x}" for k in range(256) if (got.clear(), m.call(0x43C320, k, ecx=s), len(got))[2]]; flag(m, s + 0xF9, 1); got.clear(); m.call(0x43C320, 0x20, ecx=s); return f"key codes {keys}; while it is paused: {len(got)}", keys == ["0d", "1b", "20"] and not got
@claim("credits_and_board_details.md Tongues", "only on a track whose number leaves 1 when divided by four does animation 123 keep its tongue")
def c_tongue():
    m = plain(); out = {}
    for kind in (123, 122):
        a, rec = tracks(m, ("body", poses(0)), ("Anim_Tongue", poses(0))); m.put(a, kind); v = []
        for n in range(10): m.put(rec + 0x48, 0); m.put(rec + 0xA8, 0); m.call(0x43BD00, a, n, ecx=m.app); m.i32(rec + 0xA8) == 0 and v.append(n); m.i32(rec + 0x48) and v.append("body hidden")
        out[kind] = v
    return f"kept on tracks 0 to 9, by animation: {out}", out == {123: [1, 5, 9], 122: list(range(10))}
@claim("credits_and_board_details.md Names", "left column to x 350, right one 380 to 780, the taller counts; with ^ a heading centred on 380, 29 high, the right one not used", 1)
def c_names():
    m = machine(); g = ground(m); log = []; m.put(0x72EF94, letters(m, 60, 12, 20, lambda x: (log.append(("heading", x.i32(x.esp + 8), x.i32(x.esp + 12), told(x, x.arg(3)))), 0)[1])); out = {}
    for name, a, b, high in (("left taller", "abc", "de", (40, 30)), ("right taller", "abc", "de", (30, 50)), ("heading", "^abc", "de", (40, 90))):
        log.clear(); r = iter(high); m.replace(0x5282D0, lambda x: (log.append((*ints(x, x.arg(2)), told(x, x.arg(1)))), x.ret(next(r)))); end = m.call(0x43C660, g, 0, edx=string(m, a), ebx=100, ecx=string(m, b)); out[name] = (end - 100, list(log))
    return f"at y 100: (height, drawn) {out}", [v[0] for v in out.values()] == [40, 50, 29] and [l[:3] for l in out["left taller"][1]] == [(0, 100, 350), (380, 100, 400)] and len(out["heading"][1]) == 1 and out["heading"][1][0][1] == 350
@claim("credits_and_board_details.md Rays", "two triangles round the point, corners on an ellipse with half axes 600 and 200, added, white at half strength, only with 3D", 1)
def c_rays():
    m = machine(); m.put(0x731CDC, m.alloc(0x900)); g = ground(m); p = sheet(m, 8, 8); got = []; m.put(p, table(m, {14: (12, lambda x: (got.append((x.arg(2), x.arg(5), [(round(x.f32(x.arg(1) + 20 * i)), round(x.f32(x.arg(1) + 20 * i + 4)), hex(x.u32(x.arg(1) + 20 * i + 16)), *(round(x.f32(x.arg(1) + 20 * i + o)) for o in (8, 12))) for i in range(6)])), 0)[1])})); m.put(g + 4, p); m.put(0x72F5A8, sheet(m, 8, 8)); m.put(0x72F5A8, p); out = {}
    for on, turn in ((0, 0.0), (1, 0.0), (1, math.pi / 2)): three_d(m, on); got.clear(); m.call(0x4391B0, 600.0, 450.0, turn, edi=g); out[on, round(turn, 2)] = got[0] if got else None
    a, b = out[1, 0.0], out[1, 1.57]; pts = lambda v: [c[:2] for c in v[2]]; return f"(3D, angle): (triangles, mode, corners x y colour u v) {out}", out[0, 0.0] is None and a[0] == 2 and {c[:2] for c in a[2]} == {(1200, 450), (600, 650), (0, 450), (600, 250)} == set(pts(b)) and all(int(c[2], 16) == 0x80FFFFFF for c in a[2]) and a[1] == 1
@claim("credits_and_board_details.md Rain", "first layer 5 down and 1 left per update, 9 x 7 pictures of 100; second 1.5 times as large, 4.5 down, 0.9 left; only with 3D", 2)
def c_rain():
    m = world(1); c = m.u32(m.board + 0x178); g = ground(m); a, b = [], []; m.put(0x72F01C, sheet(m, 100, 100)); m.put(m.app + 0x91C, 3); note(m, 0x59F180, a, lambda x: (x.i32(x.esp + 8), x.i32(x.esp + 12)), 12); m.replace(0x520D90, lambda x: (b.append(tuple(flt(x.arg(i)) for i in range(4))), x.ret())); v = []
    for t in range(1000, 1019): m.put(m.board + 0x5584, t); three_d(m, 1); a.clear(); b.clear(); m.call(0x42A690, c, eax=g); v.append((min(a), min(b)[:2], len(a), len(b), b[0][2:]))
    a.clear(); b.clear(); three_d(m, 0); m.call(0x42A690, c, eax=g); step = lambda k, i: [round(q[k][i] - p[k][i], 1) for p, q in zip(v, v[1:])]; mean = lambda s, big: round(sum(d for d in s if abs(d) < big) / max(1, sum(abs(d) < big for d in s)), 2)
    x1, y1, x2, y2 = mean(step(0, 0), 50), mean(step(0, 1), 50), mean(step(1, 0), 50), mean(step(1, 1), 50); return f"first layer {x1}, {y1} per update, {v[0][2]} pictures; second {x2}, {y2}, {v[0][3]} pictures, scale {v[0][4]}; without 3D {len(a) + len(b)}", (x1, y1) == (-1, 5) and v[0][2] == v[0][3] == 63 and v[0][4] == (1.5, 1.5) and abs(x2 + .93) < .08 and abs(y2 - 4.55) < .1 and not a + b
@claim("credits_and_board_details.md Lightning", "the white lasts half as long as the light: 75 updates, 150 for state 6", 3)
def c_white():
    m = world(mode=47); c = m.u32(m.board + 0x178); g = ground(m); log = []; out = {}; note(m, 0x59EA70, log, lambda x: ints(x, x.arg(0)), 4); quiet(m, (0x59EB80, 16), (0x41D920, 4), (0x41D7E0, 4))
    for state, top in ((5, 299), (6, 299), (7, 149)):
        seen = [t for t in range(top, 0, -1) if (log.clear(), m.put(c + 0x54, state, t), m.call(0x42A980, c, eax=g), any(q[0] == 255 and q[3] > 0 for q in log))[3]]; out[state] = [f"{b} to {a}" for a, b in ([int(n) for n in r.split("-")] for r in runs(sorted(seen)).split())]
    return f"seen with time left, by state: {out}", out == {5: ["150 to 76", "299 to 226"], 6: ["299 to 152"], 7: ["149 to 76"]}
@claim("credits_and_board_details.md Advert", "times in braces, one for the pause (0x441d90), one for the length (0x441ea0); without one 100")
def c_times():
    m = machine(); i = m.alloc(0x60); out = {}
    for t in ("a{DELAY_250}b{TIME_75}", "a{TIME_75}", "a"): m.replace(0x4595F0, lambda x, t=t: (x.write(x.arg(0), x.read(string(x, t), 0x1C)), x.ret(x.arg(0), 8))); out[t] = (m.call(0x441D90, edi=i), m.call(0x441EA0, edi=i))
    return f"(pause, length) {out}", list(out.values()) == [(250, 75), (100, 75), (100, 100)]

# Small pieces of the framework
@claim("framework_textures.md Colour", "black with alpha 255; from a number with alpha beside it; to a number; equal means all four parts")
def f_colour():
    m = machine(); a, b, c = (m.alloc(16) for _ in range(3)); m.call(0x567C90, ecx=a); m.call(0x567D40, 0x99102030, 77, ecx=b); m.call(0x567D40, 0x102030, 78, ecx=c); n = m.call(0x567E40, ecx=b) & 0xFFFFFFFF; ask = lambda f, p, q: m.call(f, p, q) & 255; v = [ask(0x567E70, b, b), ask(0x567E70, b, c), ask(0x567ED0, b, b), ask(0x567ED0, b, c)]
    return f"new {ints(m, a)}; 99102030 beside 77 {ints(m, b)}, as a number {n:08x}; equal and not equal, alone and with another alpha {v}", ints(m, a) == (0, 0, 0, 255) and ints(m, b) == (16, 32, 48, 77) and n == 0x4D102030 and v == [1, 0, 0, 1]
@claim("framework_textures.md 0x59fcc0, 0x59fc90", "scale about a point, the shift is added to it; shift is added up")
def f_scale(): m = machine(); g = ground(m, 5.0, 6.0); m.call(0x59FCC0, 2.0, 3.0, 10.0, 20.0, ecx=g); a = floats(m, g + 8, 6); m.call(0x59FC90, 1, -2, ecx=g); return f"shift 5, 6, scale 2, 3 about 10, 20: (shift, scale, point) {a}, then shifted by 1, -2: {floats(m, g + 8, 2)}", a == (5, 6, 2, 3, 15, 26) and floats(m, g + 8, 2) == (6, 4)
@claim("framework_textures.md 0x5a10c0", "a copy of a picture takes size, cells and times, not the name")
def f_copy():
    m = machine(); a, b, t = m.alloc(0x80), m.alloc(0x80), m.alloc(0x40); m.put(a + 0x24, 60, 40, 2, 3, t); m.write(a + 8, m.read(string(m, "abc"), 0x1C)); m.put(t, 2, 7); m.call(0x5A10C0, a, ecx=b); n = m.u32(b + 0x34); return f"size and cells {ints(m, b + 0x24)}, name {told(m, b + 8)!r}, times of its own {n not in (0, t)} with the first two numbers {ints(m, n, 2)}", ints(m, b + 0x24) == (60, 40, 2, 3) and told(m, b + 8) == "" and n not in (0, t) and ints(m, n, 2) == (2, 7)
@claim("framework_textures.md 0x5a03a0", "a cell by number, row by row")
def f_number():
    m = machine(); g, p, got = ground(m), sheet(m, 60, 40, 3, 2), []; note(m, 0x5A03E0, got, lambda x: (x.arg(3), x.arg(4)), 20); [m.call(0x5A03A0, p, 5, 6, n, ecx=g) for n in range(6)]; return f"3 columns, 2 rows: (column, row) of 0 to 5 {got}", got == [(0, 0), (1, 0), (2, 0), (0, 1), (1, 1), (2, 1)]
@claim("framework_textures.md 0x5a0890", "a piece of a text, at most to a given end")
def f_piece():
    m = machine(); got = []; m.replace(0x5A0470, lambda x: (got.append((x.i32(x.esp + 4 + 24), x.i32(x.esp + 4 + 28))), x.ret(7, 36))); out = {}
    for start, n, end in ((2, 5, 20), (2, 5, 7), (2, 5, 6), (6, 5, 6), (9, 5, 6)): got.clear(); r = m.call(0x5A0890, ground(m), 0, 0, 0, 0, 0, 0, start, n, 0, end); out[start, n, end] = (got[0] if got else None, r)
    return f"(from, letters, end): (from and letters written, width) {out}", list(out.values()) == [((2, 5), 7), ((2, 5), 7), ((2, 4), 7), (None, -1), (None, -1)]
@claim("framework_small.md 0x54e6a0, 0x54e6e0", "topmost widget at a point; the other the same but none if it is disabled")
def f_find():
    w = Widgets(); m = w.m; a = w.make("A", 0, 0, 90, 90); b = w.make("B", 20, 20, 20, 20); s = m.alloc(4), m.alloc(4); ask = lambda f, x, y: w.names.get(m.call(f, x, y, *s, ecx=w.mgr) & 0xFFFFFFFF, "none"); v = [ask(0x54E6E0, 25, 25)]; flag(m, b + 0x66, 1); v += [ask(0x54E6A0, 25, 25), ask(0x54E6E0, 25, 25), ask(0x54E6E0, 5, 5)]
    return f"B over A: {v[0]}; B disabled: {v[1]}, {v[2]}; beside it {v[3]}", v == ["B", "B", "none", "A"]
@claim("framework.md Tab", "with Ctrl held it goes to the widget at the manager's 0x64, not to the focus")
def f_tab():
    w = Widgets(); m = w.m; a, b = w.make("A", 0, 0, 9, 9), w.make("B", 20, 20, 9, 9); m.put(w.mgr + 0xA0, a); out = []; w.said()
    for key, ctrl, other in ((9, 0, b), (9, 1, b), (9, 1, 0), (65, 1, b)): m.put(w.mgr + 0x64, other); flag(m, w.mgr + 0x12D, ctrl); m.call(0x54FE20, key, ecx=w.mgr); out.append(w.said())
    return f"Tab; Tab with Ctrl; the same with 0x64 empty; another letter with Ctrl: {out}", [v[:1] if v != "nothing" else v for v in out] == ["A", "B", "nothing", "A"]
@claim("framework_textures.md Shared picture", "its own one comes first; copying takes both without owning, assigning the shared one only")
def f_shared():
    m = machine(); e, own, a, b, c, pic = (m.alloc(0x40) for _ in range(6)); m.put(e, pic, 5); m.put(a, e, own); flag(m, a + 8, 1); m.call(0x5BBFB0, a, ecx=b); n = m.i32(e + 4); v = [m.u32(b) == e, m.u32(b + 4) == own, byte(m, b + 8)]; m.call(0x5BC130, a, ecx=c); w = [m.u32(c) == e, m.u32(c + 4) == own, byte(m, c + 8)]; first = m.call(0x5BC200, ecx=a) == own
    return f"(shared, own, owns it) of a copy {v}, count 5 to {n}; after assigning {w}, count {m.i32(e + 4)}; the own one is given: {first}", v == [True, True, 0] and w == [True, False, 0] and (n, m.i32(e + 4)) == (6, 7) and first
@claim("framework_textures.md Font", "below the line = height - ascent, line = height + extra; the bare font has width 0")
def f_font(): m = machine(); f = m.alloc(0x20); m.put(f + 4, 12, 3, 20, 5); v = m.call(0x59E4A0, ecx=f), m.call(0x59E4E0, ecx=f), m.call(0x59E500, 0, ecx=f); return f"ascent 12, padding 3, height 20, extra 5: below {v[0]}, line {v[1]}, width {v[2]}", v == (8, 25, 0)

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, ("read again" if CLAIMS[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:160]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f, _ = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
