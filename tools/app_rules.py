#!/usr/bin/env python3
"""Rules of the program as a whole (pausing, saving, trophies, typed words), run in the emulator.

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

CASES = [("by mode", by_mode, [0]), ("pausing", pausing, [0]), ("times won or rounds needed for a trophy", trophies, [0]), ("progress units for animations, level", preload, [1, 10, 50]), ("name", trim, [0]), ("typed", typed, [0])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:160]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg if len(CASES[i][2]) > 1 else ''}: {text}")
