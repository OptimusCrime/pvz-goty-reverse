#!/usr/bin/env python3
"""Pictures drawn on a surface or in memory: plain, mirrored, added, stretched and turned, every colour layout, run in the
emulator on made-up pictures and compared pixel by pixel with the rules as stated here in Python.

  python tools/blit_rules.py
"""
import math, random, struct, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from framework_rules import halves
from pixel_rules import FREE_CODE, argb
from texture_rules import Card, Seen, FORMATS, far, low, wide, screen_pixel, mirror_rule
OVER, OVER_MIRROR, ADD, ADD_MIRROR, TURN_MEMORY, TURN, STRETCH = 0x57BF40, 0x5824E0, 0x5865C0, 0x588420, 0x5B34D0, 0x58A850, 0x596790
RED_ON_TOP = 0x731CCA  # set by 0x562600: blue mask < green mask < red mask
FORMATS["32 bits blue first"] = (32, 0xFF, 0xFF00, 0xFF0000)
WHITE, GREY, FAINT, MIXED, SHEER = (255,) * 4, (200, 200, 200, 255), (160, 160, 160, 90), (200, 100, 255, 255), (30, 255, 120, 140)
COLOURS = {"white": WHITE, "grey": GREY, "grey half clear": FAINT, "coloured": MIXED, "coloured half clear": SHEER}
M32 = 0xFFFFFFFF
single = lambda v: struct.unpack("<f", struct.pack("<f", v))[0]
word = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
def quotient(a, b): q = abs(a) // abs(b); return q if (a < 0) == (b < 0) else -q
def top_red(kind): _, r, g, b = FORMATS[kind]; return b < g < r

# --- the rules --------------------------------------------------------------------------------------------------------
def spread(kind):
    """The mask of a 16-bit pixel doubled to 32 bits with room between the colours, where such a block exists."""
    bits, _, g, _ = FORMATS[kind]; return {0x7E0: 0x7E0F81F, 0x3E0: 0x3E07C1F}.get(g) if bits == 16 else None
double = lambda v, k: (v & 0xFFFF | v << 16) & k
fold = lambda v: (v >> 16 | v) & 0xFFFF
def packed(p, k): return (p & 0xFC00) << 11 | p >> 8 & 0xF800 | p >> 3 & 31 if k == 0x7E0F81F else (p & 0xF800) << 10 | p >> 9 & 0x7C00 | p >> 3 & 31
def native(p, masks): a, s = screen_pixel(p, masks); return a << 24 | sum(v << low(k) for v, k in zip(s, masks))
def raw_rule(d, p, kind):
    """The short way for pictures that change often: raw colours, white only."""
    bits, *masks = FORMATS[kind]; a, *c = argb(p); k = spread(kind)
    if top_red(kind) and k: g = double(d, k); return fold((((packed(p, k) - g) * (a >> 3) & M32) >> 5) + g & k)
    if top_red(kind) and bits == 32: return sum(((((p & k) - (d & k)) * a & M32) >> 8) + (d & k) & k for k in (0xFF00FF, 0xFF00))
    share = (lambda v, k: v * a * k >> 8) if bits == 16 else (lambda v, k: (v * a >> 8) * k)
    return sum((share(v, k) + (d & k) * (256 - a) + (k >> 1) & M32) >> 8 & k for v, k in zip(c, masks))
def over_rule(d, p, kind, colour, state):
    bits, *masks = FORMATS[kind]; s = native(p, masks); a = p >> 24; k = spread(kind); cut = 0xFFFF if bits == 16 else M32
    if colour == WHITE:
        if not a and state[0]: return d
        if a == 255 or not state[1]: return s & cut
        if k: return fold((double(d, k) * (256 - a >> 3) >> 5) & k) + s & cut
        return sum((d & m) * (256 - a) >> 8 & m for m in masks) + s & cut
    if not a: return d
    ca = colour[3]; c = [v * ca // 255 for v in colour[:3]]; solid = a == 255 and ca == 255; t = 0 if solid else 256 - a * ca // 255
    if k and c[0] == c[1] == c[2]: return fold(double(d, k) * (t >> 3) + double(s, k) * (c[0] >> 3) >> 5 & k)
    return sum((d & m) * t + (s & m) * v >> 8 & m for m, v in zip(masks, c))
def add_rule(d, p, kind, colour):
    """No upper byte is left; a pixel black after its alpha is left out."""
    _, *masks = FORMATS[kind]; _, s = screen_pixel(p, masks)
    if not any(s): return d
    return sum(min((1 << wide(m)) - 1, ((d & m) >> low(m)) + (v if colour == WHITE else v * (k * colour[3] // 255) >> 8)) << low(m) for m, v, k in zip(masks, s, colour))
def box(x, y, src, clip, angle, cx, cy):
    """The turned picture's corners, cut to the clip: left, top, width, height."""
    co, si = single(math.cos(single(angle))), single(math.sin(single(angle))); xs, ys = [], []
    for u, v in ((0, 0), (0, src[3]), (src[2], 0), (src[2], src[3])): u, v = single(u - cx), single(v - cy); xs.append(single(u * co + cx + v * si + x)); ys.append(single(v * co + cy - u * si + y))
    l, t = max(min(xs), clip[0]), max(min(ys), clip[1]); return l, t, min(max(xs), clip[0] + clip[2]) - l, min(max(ys), clip[1] + clip[3]) - t
def stretch_of(at, step, size, i0, i1, first):
    """Part of a row whose place in the source is allowed; None if there is none."""
    end = size << 16
    if step <= -1:
        if at < 0: return None
        return max(i0, quotient(end - 0x27FFF - at, step)), min(i1, quotient(first - at, step))
    if step >= 1:
        if at >> 16 >= size - 1: return None
        return max(i0, quotient(0x10000 - at, step)), min(i1, quotient(end - 0x17FFF - at, step))
    return None if at < 0 or at >= size - 1 << 16 else (i0, i1)
def turned_places(x, y, src, clip, angle, cx, cy):
    """For every pixel drawn: its place, that of the four source pixels, and how much each counts of 65536."""
    l, t, w, h = box(x, y, src, clip, angle, cx, cy)
    if w <= 0 or h <= 0: return
    co, si = math.cos(angle), math.sin(angle); du, dv = int(co * 65536), int(si * 65536); j = 0
    while j < h:
        px, py = single(int(l) - cx - x), single(int(t) + j - cy - y); u, v = int((px * co - py * si + cx) * 65536), int((py * co + px * si + cy) * 65536)
        r = stretch_of(u, du, src[2], 0, int(w - 1), 0x7FFF); r = r and stretch_of(v, dv, src[3], *r, 0)
        for i in range(r[0], r[1] + 1) if r else ():
            a, b = u + i * du, v + i * dv; f, g = (a & 0xFFFE) + 1, (b & 0xFFFE) + 1; n = 65536
            yield int(l) + i, int(t) + j, (a >> 16) + src[0], (b >> 16) + src[1], [(n - f) * (n - g) >> 16, (n - g) * f >> 16, (n - f) * g >> 16, f * g >> 16]
        j += 1
def mixed(four, parts, colour):
    """Alpha and colours of the four together, each colour already times alpha, up to 65535."""
    w = [(p >> 24) * k >> 16 for p, k in zip(four, parts)]
    if colour is not None: w = [v * colour >> 8 for v in w]
    return sum(w), [sum((p >> k & 255) * v for p, v in zip(four, w)) for k in (16, 8, 0)]
def turn_memory_rule(d, four, parts, colour, added):
    white = colour == WHITE; a, s = mixed(four, parts, None if white or added else colour[3])
    if not a: return d
    da, *dc = argb(d)
    if added: s = [v >> 8 if white else ((v >> 8) * c >> 8 if i == 0 else v * c >> 16) for i, (v, c) in enumerate(zip(s, [v * colour[3] // 255 for v in colour[:3]]))]; r, g, b = (min(255, v + k) for v, k in zip(s, dc)); return da << 24 | r << 16 | g << 8 | b
    if not white: s = [(v * (c + 1) >> 16 if i == 0 else (v >> 8) * (c + 1) >> 8) << 8 for i, (v, c) in enumerate(zip(s, colour))]  # red is cut only once
    if a > 250: return 0xFF000000 | sum((v >> 8) << k for v, k in zip(s, (16, 8, 0)))
    s = [v & 0xFF00 for v in s]; n = 256 - ((256 - a) * (256 - da) >> 8)
    return n - 1 << 24 | sum(((256 - a) * (v * da >> 8) + e) // n << k for v, e, k in zip(dc, s, (16, 8, 0)))
def turn_rule(d, four, parts, kind, colour, added):
    bits, *masks = FORMATS[kind]; white = colour == WHITE; a, s = mixed(four, parts, None if white or added else colour[3]); k = spread(kind); t = 256 - a
    if added: c = [v * colour[3] // 255 for v in colour[:3]]; return sum(min((1 << wide(m)) - 1, ((d & m) >> low(m)) + ((v >> 16 - wide(m)) * f >> 8 if i == 0 else v * f >> 24 - wide(m))) << low(m) for i, (m, v, f) in enumerate(zip(masks, s, c)))
    if white and top_red(kind) and k: return fold((double(d, k) * (t >> 3) >> 5 & k) + packed(sum((v >> 8) << e for v, e in zip(s, (16, 8, 0))), k))
    if not white: s = [(v * (c + 1) if i < 2 else (v >> 8) * (c + 1) << 8) >> 8 for i, (v, c) in enumerate(zip(s, colour))]  # blue is cut once more
    out = 0
    for m, v in zip(masks, s): out |= ((d & m) * t >> 8 & m) + (v >> 16 - wide(m) << low(m))
    return out & (0xFFFF if bits == 16 else M32)

# --- running the original ---------------------------------------------------------------------------------------------
def source(r, n, state, row=0):
    """Pixels in runs of alike ones: solid, black, clear and half clear, as far as the state allows them."""
    kinds = ["solid", "black"] + ["clear"] * state[0] + ["half", "half", "black half"] * state[1]; px = []
    while len(px) < n:
        k = r.choice(kinds); a = 0 if k == "clear" else None if "half" in k else 255
        px += [(r.randrange(1, 255) if a is None else a) << 24 | (0 if "black" in k else r.choice((r.getrandbits(24), 0xFFFFFF, 0x010101))) for _ in range(r.choice((1, 2, 5, row or 9)))]
    return px[:n]
def given(q, r, w, h, state, numbers, row=0):
    s = source(r, 256 if numbers else w * h, state, row)
    if numbers: t = [min(255, r.randrange(256)) for _ in range(w * h)]; image = q.by_number(w, h, s, t); s = [s[i] for i in t]
    else: image = q.picture(w, h, s)
    q.m.write(image + 0x50, bytes((1, *state))); return image, s
def ground(q, r, n, k, kind): bits = FORMATS[kind][0]; d = [r.getrandbits(bits) if i % 7 else (0, (1 << bits) - 1)[i % 2] for i in range(n * k)]; a, now = q.ground(n, k, d, kind); q.m.write(RED_ON_TOP, bytes([top_red(kind)])); return a, now, d
def compare(tally, label, got, want):
    bad = [i for i, (a, b) in enumerate(zip(got, want)) if a != b]; tally[label, "pixels"] += len(want)
    if bad: tally[label, "differ"] += len(bad); tally.setdefault((label, "first"), f"at {bad[0]}: {got[bad[0]]:x}, by our rule {want[bad[0]]:x}")
STATES = ((0, 0), (1, 0), (1, 1))
PLACES = ((14, 11, (2, 1, 9, 8), 3, 4), (10, 9, (0, 0, 10, 9), 0, 0), (12, 10, (2, 3, 10, 7), 10, 13))
def straight(at, kind, seen):
    """0x57bf40, 0x5824e0, 0x5865c0, 0x588420: they do not cut, so the places lie inside and on the edges."""
    r = random.Random(at + len(kind)); tally = Counter(); n = 20
    for numbers in (0, 1):
        for name, colour in COLOURS.items():
            for state in STATES:
                for often in (0, 1) if at == OVER and colour == WHITE else (0,):
                    q = Card(); seen.watch(q.m)
                    for w, h, (sx, sy, sw, sh), x, y in PLACES + (((600, 2, (0, 0, 600, 2), 0, 0),) if name in ("white", "coloured") else ()):
                        nn = 600 if w == 600 else n; image, s = given(q, r, w, h, state, numbers, 400 if w == 600 else 0); q.m.write(image + 0x53, bytes([often])); a, now, d = ground(q, r, nn, n if nn == n else 2, kind); want = list(d)
                        q.m.call(at, image, x, y, q.ints(sx, sy, sw, sh), q.ints(*colour), ecx=a, limit=0)
                        for j in range(sh):
                            for i in range(sw):
                                k = (y + j) * nn + x + (sw - 1 - i if at in (OVER_MIRROR, ADD_MIRROR) else i); p = s[(sy + j) * w + sx + i]
                                want[k] = add_rule(d[k], p, kind, colour) if at in (ADD, ADD_MIRROR) else raw_rule(d[k], p, kind) if often else over_rule(d[k], p, kind, colour, state if at == OVER else (1, 1))
                        compare(tally, kind + (", changing often" if often else ""), now(), want)
    return tally
ANGLES = (0, math.pi / 2, math.pi, -math.pi / 2, .5, 2.2, -1.3, 4., 1e-6)
def turned(at, kind, seen):
    """0x5b34d0 in memory and 0x58a850 on a surface, with the clip cutting on each side, all sides and not at all."""
    r = random.Random(at + len(kind)); tally = Counter(); n = 24; cases = 0
    for numbers in (0, 1):
        for name, colour in COLOURS.items():
            for added in (0, 1):
                q = Card(); seen.watch(q.m)
                for i, angle in enumerate(ANGLES):
                    for clip in ((0, 0, n, n), ((8, 0, n - 8, n), (0, 9, n, n - 9), (0, 0, 12, n), (0, 0, n, 11), (7, 8, 9, 7), (13, 0, n - 13, n), (0, 14, n, n - 14))[(i + cases) % 7]):
                        cases += 1; w, h = 13, 11; image, s = given(q, r, w, h, STATES[cases % 3], numbers); src = (0, 0, w, h) if cases % 2 else (2, 1, 9, 8); x, y = r.randrange(16, 40) / 4, r.randrange(16, 40) / 4; cx, cy = (src[2] / 2, src[3] / 2) if cases % 3 else (1.25, 6.5)
                        if at == TURN: a, now, d = ground(q, r, n, n, kind)
                        else: d = source(r, n * n, (1, 1)); a = q.picture(n, n, d); now = lambda: q.pixels(a)
                        q.m.call(at, image, word(x), word(y), q.ints(*src), q.ints(*clip), q.ints(*colour), added, *halves(angle), word(cx), word(cy), ecx=a, limit=0); want = list(d)
                        for i_, j, u, v, parts in turned_places(x, y, src, clip, angle, cx, cy):
                            u += (v - src[1]) * w + src[1] * (src[2] if at == TURN_MEMORY else w); four = [s[k] if k < len(s) else 0 for k in (u, u + 1, u + w, u + w + 1)]; k = j * n + i_; tally[kind, "drawn"] += 1
                            want[k] = turn_memory_rule(d[k], four, parts, colour, added) if at == TURN_MEMORY else turn_rule(d[k], four, parts, kind, colour, added)
                        compare(tally, kind + (", added" if added else ""), now(), want)
    return tally
def stretched(at, kind, seen):
    r = random.Random(at + len(kind)); tally = Counter(); n = 20
    for numbers in (0, 1):
        for colour in COLOURS.values():
            for added in (0, 1):
                q = Card(); seen.watch(q.m)
                for (w, h, tw, th, x, y), src in (((8, 8, 16, 16, 0, 0), (0, 0, 8, 8)), ((13, 9, 7, 5, 3, 2), (1, 2, 11, 6)), ((6, 6, 15, 11, -4, -3), (0, 0, 6, 6)), ((10, 7, 12, 14, 9, 8), (3, 1, 7, 5)), ((9, 9, 5, 5, 30, 2), (0, 0, 9, 9))):
                    image, s = given(q, r, w, h, (1, 1), numbers); a, now, d = ground(q, r, n, n, kind); want = list(d); x0, x1, y0, y1 = max(x, 0), min(x + tw, n), max(y, 0), min(y + th, n)
                    q.m.call(at, image, q.ints(x, y, tw, th), q.ints(*src), q.ints(0, 0, n, n), q.ints(*colour), added, 1, ecx=a, limit=0)
                    if x0 < x1 and y0 < y1:
                        fx, fy = src[2] / tw, src[3] / th; l, t = (x0 - x) * fx + src[0], (y0 - y) * fy + src[1]; wide_, high = (x1 - x - tw) * fx + src[2] + src[0] - l, (y1 - y - th) * fy + src[3] + src[1] - t; du, dv = int(wide_ * 65536 / (x1 - x0)), int(high * 65536 / (y1 - y0))
                        for j in range(y1 - y0):
                            for i in range(x1 - x0): k = (y0 + j) * n + x0 + i; want[k] = mirror_rule(d[k], s[(int(t * 65536) + j * dv >> 16) * w + (int(l * 65536) + i * du >> 16)], FORMATS[kind][1:], colour, added); want[k] |= (s[(int(t * 65536) + j * dv >> 16) * w + (int(l * 65536) + i * du >> 16)] & 0xFF000000) * (kind == '32 bits blue first' and colour == WHITE and not added)
                    compare(tally, kind, now(), want)
    return tally
def exactness(at, kind, seen):
    """How far each way is from the exact mixture, and what solid white becomes."""
    r = random.Random(7); masks = FORMATS[kind][1:]; q = Card(); seen.watch(q.m); out = []; full = sum(masks); exact = lambda d, p, c, added: [min(255, v * al * k / 255 + ((d & m) >> low(m)) * 255 / ((1 << wide(m)) - 1) * (1 if added else 1 - al)) for v, k, m in zip(argb(p)[1:], c, masks) for al in ((p >> 24) * c[3] / 65025,)]
    for text, fn, colour, often in (("over", OVER, WHITE, 0), ("changing often", OVER, WHITE, 1), ("over in grey", OVER, FAINT, 0), ("over in colour", OVER, SHEER, 0), ("added", ADD, WHITE, 0), ("added in colour", ADD, SHEER, 0)):
        image, s = given(q, r, 40, 40, (1, 1), 0); q.m.write(image + 0x53, bytes([often])); a, now, d = ground(q, r, 40, 40, kind); q.m.call(fn, image, 0, 0, q.ints(0, 0, 40, 40), q.ints(*colour), ecx=a, limit=0); out.append(f"{text} {max(far(g, exact(e, p, colour, fn == ADD), masks) for g, e, p in zip(now(), d, s)):.1f}")
    white = []
    for text, fn, colour, often in (("changing often", OVER, WHITE, 1), ("in grey 254", OVER, (254,) * 3 + (255,), 0), ("turned by nothing", TURN, WHITE, 0)):
        image = q.picture(8, 8, [M32] * 64); q.m.write(image + 0x53, bytes([often])); a, now = q.ground(8, 8, [0] * 64, kind); q.m.write(RED_ON_TOP, bytes([top_red(kind)])); args = (q.ints(0, 0, 8, 8), *((q.ints(0, 0, 8, 8),) if fn == TURN else ()), q.ints(*colour), *((0, *halves(0.), word(4.), word(4.)) if fn == TURN else ()))
        q.m.call(fn, image, *((word(0.), word(0.)) if fn == TURN else (0, 0)), *args, ecx=a, limit=0); g = now(); lit = [i for i, p in enumerate(g) if p]; white.append(f"{text} {g[27]:x}" + (f" in columns {min(i % 8 for i in lit)} to {max(i % 8 for i in lit)}, rows {lit[0] // 8} to {lit[-1] // 8}" if fn == TURN else ""))
    return f"{kind}: off from the exact sum by at most, in steps of the format: " + ", ".join(out) + f"; solid white of {full:x} on black becomes: " + ", ".join(white)
def by_directdraw(at, kind, seen):
    """What is handed on when the source lies on a surface too."""
    out = []
    for clear, own, other, locked in ((0, 0, 0, 0), (1, 1, 1, 1), (0, 0, 1, 0)):
        q = Card(); m = q.m; seen.watch(m); s = [0xFF000000 | i * 0x050301 for i in range(48)]; image, _ = q.ground(8, 6, s, kind); a, now = q.ground(16, 12, [0] * 192, kind); m.put(image + 0x38, q.ints(*s)); m.write(image + 0x50, bytes((1, clear, 0))); m.write(image + 0x76, bytes([other])); m.write(a + 0x76, bytes([own])); log = []; vt = m.u32(m.u32(a + 0x70)); four = lambda x, p: [x.i32(p + 4 * i) for i in range(4)]
        for slot, fn in ((5, lambda x: (log.append(f"{four(x, x.arg(3))} to {four(x, x.arg(1))} switches {x.arg(4):x}"), x.ret(0, 24))),) + (((32, lambda x: (log.append("unlocked"), x.ret(0, 8))), (25, lambda x: (log.append("locked"), x.ret(0, 20)))) if locked else ()): m.put(vt + 4 * slot, FREE_CODE + 0x400 + 16 * slot); m.replace(FREE_CODE + 0x400 + 16 * slot, fn)
        m.put(a + 0x7C, locked)
        if at == OVER: m.call(at, image, 3, 2, q.ints(1, 1, 6, 4), q.ints(*WHITE), ecx=a, limit=0)
        else: m.call(at, image, q.ints(-4, 2, 12, 8), q.ints(0, 0, 8, 6), q.ints(0, 0, 16, 12), q.ints(*WHITE), 0, 1, ecx=a, limit=0)
        g = now(); out.append(f"{'clear pixels, ' if clear else ''}in the card's memory: ground {own}, source {other}{', locked before' if locked else ''}: " + (", ".join(log) or f"copied here, {sum(p != 0 for p in g)} pixels"))
    return "; ".join(out)
def smooth(at, kind, seen):
    """Smoothed stretching goes through a picture in memory; compared with the memory's own stretching, then drawn by our rule."""
    r = random.Random(9); tally = Counter(); n = 20
    for colour in COLOURS.values():
        for added in (0, 1):
            for w, h, tw, th, x, y in ((8, 8, 16, 16, 2, 1), (13, 9, 7, 5, 3, 2), (6, 6, 15, 11, -4, -3), (10, 7, 12, 14, 9, 8)):
                q = Card(); m = q.m; seen.watch(m); image, s = given(q, r, w, h, (1, 1), 0); a, now, d = ground(q, r, n, n, kind); x0, x1, y0, y1 = max(x, 0), min(x + tw, n), max(y, 0), min(y + th, n); k = [(x0 - x) * w / tw, (y0 - y) * h / th, (x1 - x0) * w / tw, (y1 - y0) * h / th]
                part = q.picture(x1 - x0, y1 - y0, [0] * ((x1 - x0) * (y1 - y0))); m.call(0x5B7B80, image, q.ints(0, 0, x1 - x0, y1 - y0), q.ints(*(e for v in k for e in halves(v))), q.ints(*WHITE), 0, ecx=part, limit=0); mid = q.pixels(part)
                m.call(at, image, q.ints(x, y, tw, th), q.ints(0, 0, w, h), q.ints(0, 0, n, n), q.ints(*colour), added, 0, ecx=a, limit=0); want = list(d)
                for i, p in enumerate(mid): e = (y0 + i // (x1 - x0)) * n + x0 + i % (x1 - x0); want[e] = add_rule(d[e], p, kind, colour) if added else over_rule(d[e], p, kind, colour, (1, 1))
                compare(tally, kind + ", smoothed", now(), want)
    return tally
def beside(at, kind, seen):
    """A ground that itself has half clear pixels is turned upon in memory."""
    r = random.Random(3); q = Card(); m = q.m; seen.watch(m); image, s = given(q, r, 9, 9, (1, 1), 0); d = source(r, 256, (1, 1)); a, now = q.ground(16, 16, [0] * 256, kind); b = q.picture(16, 16, d); p = m.alloc(1028); m.write(p, m.read(m.u32(b + 0x38), 1028)); m.put(a + 0x38, p); m.write(a + 0x50, bytes((1, 1, 1)))
    for at_, to in ((TURN, a), (TURN_MEMORY, b)): m.call(at_, image, word(3.), word(4.), q.ints(0, 0, 9, 9), q.ints(0, 0, 16, 16), q.ints(*WHITE), 0, *halves(.7), word(4.5), word(4.5), ecx=to, limit=0)
    return f"a ground with half clear pixels: the same as in memory {m.read(p, 1024) == m.read(m.u32(b + 0x38), 1024)}, its surface untouched {not any(now())}"
WORK = {OVER: ("over", straight), OVER_MIRROR: ("over, mirrored", straight), ADD: ("added", straight), ADD_MIRROR: ("added, mirrored", straight), TURN_MEMORY: ("turned in memory", turned), TURN: ("turned on a surface", turned), STRETCH: ("stretched to the nearest pixel", stretched)}
EXTRA = [(OVER, k, exactness) for k in FORMATS] + [(OVER, '32 bits', by_directdraw), (STRETCH, '32 bits', by_directdraw), (TURN, '565', beside)] + [(STRETCH, k, smooth) for k in ('32 bits', '565', '444')]
CASES = [(TURN, k) for k in FORMATS] + [(TURN_MEMORY, "memory")] + [(at, k) for at in (OVER, OVER_MIRROR, ADD, ADD_MIRROR, STRETCH) for k in FORMATS] + EXTRA
def run(case):
    at, kind = case[:2]; seen = Seen(at)
    try: tally = (case[2] if len(case) > 2 else WORK[at][1])(at, kind, seen)
    except Exception as e: tally = Counter(); tally[kind, "first"] = f"not run: {type(e).__name__} {str(e)[:300]}"
    return at, tally, seen.done

if __name__ == "__main__":
    cases = [c for c in CASES if len(sys.argv) < 2 or c[0] == int(sys.argv[1], 16)]; found = {at: (Counter(), Seen(at)) for at, *_ in cases}; told = []
    with ProcessPoolExecutor(4) as pool:
        for at, tally, done in pool.map(run, cases):
            found[at][1].done |= done
            if isinstance(tally, str): told.append(f"{WORK[at][0]}, {tally}"); continue
            for k, v in tally.items():
                if isinstance(v, int): found[at][0][k] += v
                else: found[at][0].setdefault(k, v)
    for at, (tally, seen) in found.items():
        labels = list(dict.fromkeys(k for k, _ in tally)); print(f"{WORK[at][0]} ({at:#x}): " + "; ".join(f"{k}: {tally[k, 'pixels']} pixels, {tally[k, 'differ']} differ" + (f" {tally[k, 'first']}" if tally[k, "first"] else "") for k in labels) + "; " + seen.text(), flush=True)
    print("\n".join(told))
