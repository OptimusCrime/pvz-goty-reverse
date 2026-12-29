#!/usr/bin/env python3
"""Packets, bank, belt, player list and small sums of the drawing code, run in the emulator with the drawing itself replaced.

  python tools/draw_rules.py
"""
import struct
from concurrent.futures import ProcessPoolExecutor
DRAW, PLANT, IN_BANK, CELL = 0x495D30, 0x4959B0, 0x4968B0, 0x520CA0
ADD, REMOVE, MOVE, REFRESH = 0x4980E0, 0x498150, 0x4982F0, 0x498340

def world(level=1, **more):
    from world import World
    m = World(level=level, **more); m.bank = m.u32(m.board + 0x15C); return m
def flt(v): return round(struct.unpack("<f", struct.pack("<I", v))[0], 3)
def canvas(m):  # copies keep offset, scale and colour; nothing is drawn
    g = m.alloc(0x80); m.put(g + 0x10, 1.0, 1.0); m.put(g + 0x28, 800, 600)
    m.replace(0x59E6C0, lambda x: (x.write(x.ecx, x.read(x.arg(0), 0x60)), x.ret(x.ecx, 4))); m.replace(0x59E8C0, lambda x: x.ret())
    return g
def string(m, text):
    a = m.alloc(0x1C); m.write(a + 4, text.encode()[:15] + b"\0"); m.put(a + 0x14, len(text), 15); return a
def told(m, a): n, room = m.u32(a + 0x14), m.u32(a + 0x18); return m.read(a + 4 if room < 16 else m.u32(a + 4), n).decode("latin1")
def packet(m, i=0): return m.bank + 0x28 + 0x50 * i

def pictures(_):  # background cell and place of the plant for every kind
    m = world(); g = canvas(m); cells, places = {}, {}; seen = []
    m.replace(CELL, lambda x: (seen.append(("cell", x.arg(3), x.arg(4))), x.ret())); m.replace(PLANT, lambda x: (seen.append(("plant", *[flt(x.arg(i)) for i in range(1, 6)])), x.ret()))
    for kind in range(76):
        seen.clear(); m.call(DRAW, g, 0, 0, kind, -1, 0, 255, 0, 0)
        cells.setdefault(next(s[1] for s in seen if s[0] == "cell"), []).append(kind); places.setdefault(next((s[1:] for s in seen if s[0] == "plant"), "none"), []).append(kind)
    return "\n".join([f"  background {c}: {k}" for c, k in sorted(cells.items())] + [f"  plant {p}: {k}" for p, k in sorted(places.items(), key=lambda i: i[1])])

def looks(_):  # what the bank asks for: grey, shaded share, price or not
    out = []; base = dict(kind=0, waited=0, wait=750, ready=1, sun=1000, state=3)
    def one(name, level=6, mode=0, **more):
        v = {**base, **more}; m = world(level, mode=mode); g = canvas(m); p = packet(m); seen = []
        m.replace(DRAW, lambda x: (seen.append((flt(x.arg(1)), flt(x.arg(2)), x.arg(3), flt(x.arg(5)), x.arg(6), x.arg(7) & 255)), x.ret()))
        m.put(p + 0x24, v["waited"], v["wait"]); m.put(p + 0x34, v["kind"], -1); m.write(p + 0x48, bytes([v["ready"]])); m.put(m.board + 0x5578, v["sun"]); m.put(m.app + 0x91C, v["state"])
        if "reel" in v: m.put(p + 0x3C, 5, 3, v["reel"])
        m.call(IN_BANK, p, g); out.append(f"  {name}: " + "; ".join(f"at ({a:g}, {b:g}) type {k} shade {s:g} grey {c} price {d}" for a, b, k, s, c, d in seen))
    one("ready, enough sun"); one("ready, 99 sun, price 100", sun=99); one("a third waited", ready=0, waited=250); one("not ready, wait 0", ready=0, wait=0); one("not ready, before play", ready=0, waited=250, state=2)
    one("type 40, no 7 on the lawn", kind=40, sun=9000); one("belt, no sun", level=10, sun=0); one("mode 18, no sun", mode=18, sun=0); one("mode 20, not ready", mode=20, ready=0, waited=250); one("mode 24, not ready", mode=24, ready=0, waited=250); one("reel at 0.25", mode=18, reel=0.25)
    return "\n".join(out)

def belt(_):
    m = world(10); b = m.bank; row = lambda: [(m.i32(packet(m, i) + 0x34), m.i32(packet(m, i) + 0x30)) for i in range(m.u32(b + 0x24)) if m.i32(packet(m, i) + 0x34) >= 0]; out = [f"slots {m.u32(b + 0x24)}"]
    for i in range(10): m.put(packet(m, i) + 0x34, -1)
    for k in (3, 5, 7): m.call(ADD, k, -1, eax=b)
    out.append(f"three added at once (type, way to go) {row()}")
    def moves(n):
        for _ in range(n): m.call(MOVE, esi=b)
    m.put(b + 0x34C, 0); moves(3); a = row(); moves(1); out.append(f"after 3 updates {a[0][1]}, after 4 {row()[0][1]}"); moves(396); out.append(f"after 400 {row()}")
    moves(2000); out.append(f"in the end {row()}"); m.call(REMOVE, edx=0, esi=b); out.append(f"first taken {row()}")
    for k in range(20): m.call(ADD, k, -1, eax=b)
    out.append(f"twenty more added: {len(row())} on the belt"); return "\n".join("  " + o for o in out)

def bank(_):
    out = []
    for bought in range(5):
        m = world(6, rounds=1); m.put(m.user + 0x1EC + 4 * 21, bought); m.replace(0x5A12C0, lambda x: x.ret(446)); m.call(REFRESH, esi=m.bank); n = m.u32(m.bank + 0x24); out.append(f"{n} slots +{m.i32(m.bank + 0x10) - 446}, x {[m.i32(packet(m, i) + 8) for i in range(n)]}")
    return "\n".join("  " + o for o in out)

def money(_):
    m = world(); names = {"[CURRENCY_SYMBOL]": "S", "[CURRENCY_STRING]": "{CURRENCY_SYMBOL}{AMOUNT}"}; out = []
    def translate(x):
        t = b""; a = x.ecx
        while (c := x.read(a, 1)) != b"\0": t += c; a += 1
        t = names.get(t.decode(), t.decode()); to = x.esi; p = x.text(t); x.write(to + 4, x.read(p, len(t) + 1)) if len(t) < 16 else x.put(to + 4, p); x.put(to + 0x14, len(t), max(len(t), 15)); x.ret(to)
    m.replace(0x527D50, translate); m.replace(0x606380, lambda x: (x.write(x.arg(0), x.read(string(x, f"{x.i32(x.esp + 8):,}"), 0x1C)), x.ret(x.arg(0))))
    for n in (0, 5, 100, 99999, -3): to = m.alloc(0x1C); m.put(to + 0x18, 15); m.call(0x45B6F0, to, n); out.append(f"{n} -> {told(m, to)}")
    return ", ".join(out)

def offsets(_):  # how the garden moves a plant's picture
    from emulate import Machine
    m = Machine(); at = m.alloc(16); code = m.alloc(64); groups = {}
    for kind in range(53):
        v = []
        for size in (1.0, 0.5):  # push size; mov eax, kind; call; fstp [at]; ret
            c = b"\x68" + struct.pack("<f", size) + b"\xb8" + struct.pack("<I", kind); c += b"\xe8" + struct.pack("<i", 0x52E3B0 - (code + len(c) + 5)) + b"\xd9\x1d" + struct.pack("<I", at) + b"\xc3"
            m.write(code, c); m.u.ctl_flush_tb(); m.call(code); v.append(round(m.f32(at), 2))
        groups.setdefault(tuple(v), []).append(kind)
    return "\n".join(f"  full size {a:g}, half size {b:g}: {k}" for (a, b), k in sorted(groups.items(), key=lambda i: i[1]))

def players(_):  # names in the list; loading and deleting files left out
    m = world(); l = m.alloc(0x40); m.call(0x471BF0, l); m.replace(0x470120, lambda x: x.ret(0, 4)); m.replace(0x470860, lambda x: x.ret()); out = []
    names = lambda: " ".join(f"{told(m, r)}={m.u32(r + 0x20)}" for r in (m.call(0x472F20, n, edi=l) for n in range(m.u32(l + 0x20)))) or "empty"
    for i, name in enumerate(("mia", "Bob", "anna", "Zoe", "BOB")):
        record, number = m.alloc(0x6500), m.alloc(4); m.put(record + 0x18, 15); m.put(number, i + 1); m.call(0x4731F0, l, string(m, name), record, number); out.append(f"+{name}: {names()}")
    for name in ("ANNA", "nobody"): got = m.call(0x472B00, eax=string(m, name), ebx=l) & 255; out.append(f"-{name} ({got}): {names()}")
    return "\n".join("  " + o for o in out)

def level_names(_):
    from emulate import Machine
    m = Machine(); out = []; m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, f"{x.arg(2)}-{x.arg(3)}"), 0x1C)), x.ret(x.arg(0))))
    for n in (0, 1, 10, 11, 50, 51, 60, 61, 75): to = m.alloc(0x1C); m.put(to + 0x18, 15); m.call(0x458EC0, ecx=n, esi=to); out.append(f"{n}: {told(m, to)}")
    return ", ".join(out)

CASES = [("packet pictures", pictures), ("packets in the bank", looks), ("belt", belt), ("bank", bank), ("money", money), ("garden plants", offsets), ("players", players), ("level names", level_names)]
def run(i):
    try: return i, CASES[i][1](0)
    except Exception as e: return i, "not run: " + str(e)[:200]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for i, text in pool.map(run, range(len(CASES))): print(f"{CASES[i][0]}:" + ("\n" if text.startswith("  ") else " ") + text)
