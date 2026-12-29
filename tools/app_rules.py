#!/usr/bin/env python3
"""Rules of the program as a whole (pausing, saving, trophies, typed words, player file, drums), run in the emulator.

  python tools/app_rules.py
"""
import struct
from concurrent.futures import ProcessPoolExecutor
CAN_PAUSE, MAY_HOLD, RUNS, WON, PRELOAD, TRIM, WORD, TYPED = 0x454080, 0x4567C0, 0x40C280, 0x459940, 0x45AF40, 0x463D20, 0x52ACE0, 0x52AE10

def world(level=6, **more):
    from world import World
    return World(level=level, **more)
def string(m, text):
    a = m.alloc(0x1C); m.write(a + 4, text.encode()[:15] + b"\0"); m.put(a + 0x14, len(text), 15); return a
def ranges(numbers):
    out = []
    for n in numbers:
        if out and out[-1][1] == n - 1: out[-1][1] = n
        else: out.append([n, n])
    return " ".join(str(a) if a == b else f"{a}-{b}" for a, b in out) or "none"

def by_mode(_):
    m = world(); state = {k: [] for k in ("cannot pause", "a dialog does not hold the board", "not a running level")}
    m.put(m.app + 0x874, 0); m.put(m.board + 0x5618, -1); m.put(m.app + 0x91C, 3); count = m.u32(m.app + 0x35C)
    for mode in range(73):
        m.put(m.app + 0x918, mode); m.put(m.app + 0x35C, 0)
        if not m.call(CAN_PAUSE, ecx=m.app) & 255: state["cannot pause"].append(mode)
        m.put(m.app + 0x35C, 2)  # two dialogs open: no look at which
        if not m.call(MAY_HOLD, ebx=m.app) & 255: state["a dialog does not hold the board"].append(mode)
        if not m.call(RUNS, eax=m.board) & 255: state["not a running level"].append(mode)
    return "; ".join(f"{k}: modes {ranges(v)}" for k, v in state.items()) + f" (dialogs open at the start: {count})"
def pausing(_):
    m = world(); m.put(m.app + 0x874, 0); m.put(m.board + 0x5618, -1); ask = lambda: m.call(CAN_PAUSE, ecx=m.app) & 255; out = [f"plain {ask()}"]
    for name, at, value, back in (("dialog open", m.app + 0x340, 1, 0), ("level ending", m.board + 0x5618, 0, -1), ("shopkeeper there", m.app + 0x964, 1, 0)): m.put(at, value); out.append(f"{name} {ask()}"); m.put(at, back)
    chooser = m.alloc(0x100); m.put(m.app + 0x874, chooser); out.append(f"seed chooser, 0x65 clear {ask()}"); m.write(chooser + 0x65, b"\1"); out.append(f"0x65 set {ask()}"); return ", ".join(out)
def trophies(_):
    m = world(); need = {}
    for mode in range(1, 73):
        for n in range(12):
            m.put(m.user + 0x58 + 4 * mode, n)
            if m.call(WON, eax=mode, ecx=m.app) & 255: need.setdefault(n, []).append(mode); break
        else: need.setdefault("never", []).append(mode)
    return "; ".join(f"{k}: modes {ranges(v)}" for k, v in need.items())
def preload(level):
    out = []
    for done in (0, 1): m = world(level, rounds=done); n = m.call(PRELOAD, eax=m.app); out.append(f"adventures finished {done}: {n} = 68 x {n // 68}")
    return ", ".join(out)
def trim(_):
    m = world(1); out = []
    for text in ("  ab  cd ", "a", "   ", " a b"):
        field, dialog, to = m.alloc(0x200), m.alloc(0x200), m.alloc(0x1C); m.write(field + 0xA4, m.read(string(m, text), 0x1C)); m.put(dialog + 0x194, field); m.call(TRIM, dialog, to)
        out.append(f"{text!r} -> {m.read(to + 4, m.u32(to + 0x14)).decode()!r}")
    return ", ".join(out)
def typed(_):
    m = world(1); out = []
    for keys in ("abcd", "ABCD", "XXABCDABCD", "ABXCD", "ABABCD"):  # key codes: letters are capitals
        o = m.alloc(0x40); m.call(WORD, o, edi=string(m, "abcd")); out.append(f"{keys} " + "".join(str(m.call(TYPED, o, ord(k)) & 255) for k in keys))
    return "word abcd, answer after each key: " + ", ".join(out)

def player_file(_):  # the original writes a filled record, tools/userfile.py reads it, the original reads it back
    import random, userfile
    from emulate import IMPORTS
    m = world(1); u = m.user; rng = random.Random(5); files = []; END = 0x6480
    m.write(u + 0x24, rng.randbytes(END - 0x24)); m.put(u + 0x20, 3); m.put(u + 0x37C, 7); m.put(u + 0x4848, 3); m.write(m.app + 0xA14, b"\1")
    for at, n in ((0x24, 42), (0x380, 2), (0x646C, 20)): m.write(u + at, bytes(rng.randrange(2) for _ in range(n)))  # flags are 0 or 1
    def store(x): files.append(x.read(x.arg(1), x.arg(2))); x.ret(1, 12)
    def fread(x): x.write(x.arg(0), files[-1]); x.ret(x.arg(2))
    m.replace(0x5D3390, store); m.replace(0x6A134B, fread); m.import_(next(a for a, n in IMPORTS.items() if n == "CreateDirectoryA"), lambda x: x.ret(1, 8))
    for at, value in ((0x6A0FA1, 0x1234), (0x6A102F, 0), (0x6A1671, 0)): m.replace(at, lambda x, v=value: x.ret(v))  # fopen, fclose, fseek
    m.replace(0x6A1893, lambda x: x.ret(len(files[-1])))  # ftell
    m.call(0x470430, u); data = files[-1]; r = userfile.player(data); old = m.read(u, END); g = lambda form, at: list(struct.unpack_from("<" + form, old, at))
    pairs = [[v for i in range(9) for v in g("i", 0x4870 + 72 * k + 4 * i) + g("i", 0x484C + 72 * k + 4 * i)] for k in range(3)]
    same = {"numbers": list(r["numbers_0x50"]) + list(r["records_0x5c"]) + list(r["purchases_0x1ec"]) + list(r["numbers_0x32c"]) == g("3i", 0x50) + g("100i", 0x5C) + g("80i", 0x1EC) + g("21i", 0x32C),
            "plants": b"".join(r["garden_plants"]) == old[0x388:0x388 + 7 * 88], "pairs of flags": [list(p) for p in r["flag_pairs"]] == [[old[0x24 + i], old[0x39 + i]] for i in range(21)],
            "0x381, 0x380": (r["flag_0x381"], r["flag_0x380"]) == (old[0x381], old[0x380]), "heads (choice, colour)": [list(h) for h in r["heads"]] == pairs, "20 flags": bytes(r["flags_0x646c"]) == old[0x646C:0x6480]}
    new = m.alloc(0x6500); m.put(new + 0x18, 15); m.put(new + 0x20, 3); at = m.alloc(len(data)); m.write(at, data); name = string(m, "")
    m.replace(0x5D3760, lambda x: x.ret(1, 12)); m.replace(0x63CE80, lambda x: x.ret(len(data))); m.replace(0x63CE30, lambda x: x.ret(at)); m.replace(0x470B40, lambda x: x.ret(0, 4))  # Steam's achievements left out
    m.call(0x470120, new, ecx=name); got = m.read(new, END); parts = ((0x24, 42), (0x50, 0x330), (0x380, 2), (0x388, 7 * 88), (0x4848, 4 + 3 * 72), (0x646C, 20))
    return f"{len(data)} bytes, read to the end; as in memory: {same}; read back by the original alike: {all(got[a:a + n] == old[a:a + n] for a, n in parts)}"
def drums(tune):  # how loud the copies are: twelve zombies for 2,000 updates, then none; a row of the score is taken as ten updates
    m = world(1); music, it, vt, slot = m.alloc(0x50), m.alloc(4), m.alloc(0x80), 0x0EFF0800; m.put(it, vt); m.put(vt + 0x38, slot)
    m.put(music, m.app, it, tune, 1, 2, 3 if tune == 1 else -1, -1); now = [0]; loud = {}; out = []; last = None
    m.replace(slot, lambda x: (loud.__setitem__(x.arg(0), struct.unpack("<d", x.read(x.esp + 8, 8))[0]), x.ret(0, 12)))
    m.replace(0x0062db90, lambda x: x.ret((now[0] // 10 % 64 * 4 << 16) | now[0] // 640, 4)); m.replace(0x40C050, lambda x: x.ret(12 if now[0] < 2000 else 0))
    m.replace(0x460E80, lambda x: x.ret(0, 4)); table = m.alloc(0x100); m.put(0x731D84, table); m.put(table + 0x50, slot + 16); m.replace(slot + 16, lambda x: x.ret(0, 12))
    for now[0] in range(5000):
        m.call(0x461410, esi=music); look = (m.i32(music + 0x24), {k: "off" if v <= 0 else "full" if v >= 1 else "part" for k, v in loud.items()})
        if look != last: out.append(f"{now[0]} state {look[0]} " + " ".join(f"copy {k} {v}" for k, v in look[1].items())); last = look
    return "; ".join(out)

CASES = [("by mode", by_mode, [0]), ("pausing", pausing, [0]), ("times won or rounds needed for a trophy", trophies, [0]), ("progress units for animations, level", preload, [1, 10, 50]), ("name", trim, [0]), ("typed", typed, [0]), ("player file", player_file, [0]), ("drums, tune", drums, [1, 2])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:160]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg if len(CASES[i][2]) > 1 else ''}: {text}")
