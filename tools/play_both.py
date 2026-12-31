#!/usr/bin/env python3
"""Whole levels twice in the emulator, once as the original and once with all our functions (src/pvzre) in place of its own, as Detours does it in the game.
After every few updates all memory of both must be the same, byte by byte.

  python tools/play_both.py [some] [updates] [--only=7,15,mode26]    levels 1 to 50 and modes 1 to 72; some = eight of them, --only = these; 4000 updates each if not said otherwise
"""
import collections, os, struct, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
from unicorn import UC_HOOK_CODE
import emulate, emutest
from emutest import Dll, functions
STEP = 20
def prepare(what, ours):
    from world import World
    m = World(mode=what[1]) if isinstance(what, tuple) else World(level=what); dll = Dll(); dll.load(m); m.calls = collections.Counter()
    if ours:
        for address, entry in dll.entries.items():
            if address in m.stand_ins: continue  # absent in the emulator
            m.write(address, b"\xe9" + struct.pack("<i", entry - address - 5))
            at = dll.bodies.get(address, entry); m.u.hook_add(UC_HOOK_CODE, lambda u, a, n, x: m.calls.update((x,)), address, at, at)  # counted in ours: they call each other without the way over the original's address
        emutest.SPECS.update(functions()); dll.stand_ins(m); m.u.ctl_flush_tb()  # what the emulator has a stand-in for (music) is not run by ours either
    m.begin()
    if not isinstance(what, tuple):
        for c, k in ((0, 1), (1, 0), (2, 5), (3, 8), (4, 3), (5, 17)):
            for r in range(5):
                if m.u32(m.board + 0x180 + 4 * (6 * c + r)) == 1 and what <= 40: m.add_plant(c, r, k)  # ordinary ground only
    return m
def state(m): return m.read(0x71F000, 0xC8000), m.read(emulate.HEAP, m.top - emulate.HEAP)
def play(what, updates):
    try: return played(what, updates)
    except Exception as e: return str(what), False, 0, f"stops: {e}", collections.Counter()
def played(what, updates):
    start = time.time(); a, b = prepare(what, False), prepare(what, True); done = 0; name = f"mode {what[1]}" if isinstance(what, tuple) else f"level {what}"
    while True:
        x, y = state(a), state(b)
        if x != y or a.top != b.top:
            at = [f"{base + i:#x}" for base, p, q in zip((0x71F000, emulate.HEAP), x, y) if p != q for i in [i for i, (u, v) in enumerate(zip(p, q)) if u != v][:4]]
            return name, False, done, f"differs at update {done} or up to {STEP} before: {', '.join(at) or 'size of the heap'}; board {a.board:#x}", b.calls
        if done >= updates or a.lost: return name, True, done, f"{time.time() - start:.0f} s", b.calls
        why = []
        for m in (a, b):
            try: m.step(STEP); why.append("")
            except RuntimeError as e: why.append(str(e)[:120])
        if why[0] and why[1]: return name, True, done, f"both stop: {why[0]}", b.calls
        if any(why): return name, False, done, f"only one stops: {why}", b.calls
        done += STEP
        if done % 1000 < STEP and done < updates: print(f"     {name}: {done} of {updates} updates, {time.time() - start:.0f} s", flush=True)  # hours otherwise pass without a word
def main():
    if any(x.startswith("-") and not x.startswith("--only=") for x in sys.argv[1:]): print(__doc__); return 2  # not a whole run of hours by mistake
    updates = next((int(a) for a in sys.argv[1:] if a.isdigit()), 4000); todo = [1, 7, 15, 24, 35, 45, 50, ("mode", 26)] if "some" in sys.argv else [*range(1, 51), *(("mode", i) for i in range(1, 73))]
    only = next((a[7:].split(",") for a in sys.argv[1:] if a.startswith("--only=")), None); todo = [("mode", int(x[4:])) if x.startswith("mode") else int(x) for x in only] if only else todo
    good = 0; calls = collections.Counter(); total = 0
    with ProcessPoolExecutor(int(os.environ.get("PVZRE_JOBS", 14))) as pool:
        for f in as_completed([pool.submit(play, w, updates) for w in todo]):
            name, ok, done, why, c = f.result(); good += ok; calls += c; total += done
            print(f"{'ok  ' if ok else 'FAIL'} {name}, {done} updates: {why}", flush=True)
    names = {a: v[0] for a, v in functions().items()}; idle = [n for a, n in names.items() if not calls[a]]
    print(f"{good} of {len(todo)} the same as the original, {total:,} updates, {sum(calls.values()):,} calls of {len(names) - len(idle)} of our {len(names)} functions"); print("never called: " + (", ".join(idle) or "none"))
    return good != len(todo)
if __name__ == "__main__": sys.exit(main())
