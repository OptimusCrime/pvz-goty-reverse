#!/usr/bin/env python3
"""Compares the checksums that pvzre.dll writes for every update (src/pvzre/replay/trace.h, docs/replaying.md).

  python tools/trace.py <one> <other>    where two runs of the same recorded session part, and in what
  python tools/trace.py --test           levels in the emulator: the same at another place in memory, and noticed when a single thing is changed
"""
import pathlib, struct, sys
FIELDS = ("update", "mode", "sun", "random", "board", "challenge", "zombies", "plants", "projectiles", "coins", "mowers", "gridItems"); SIZE = 4 * len(FIELDS)
def rows(data): return [dict(zip(FIELDS, struct.unpack_from(f"<{len(FIELDS)}I", data, i))) for i in range(0, len(data) - SIZE + 1, SIZE)]
def compare(a, b):
    """The first difference as a line, or None."""
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y: return f"row {i}, update {x['update']} (mode {x['mode']}): {', '.join(f for f in FIELDS if x[f] != y[f])}"
def align(a, b):
    """Both from the first update that both have: the DLL joins the game a little after its start."""
    if not a or not b: return [], []
    first = max(a[0]["update"], b[0]["update"]); return [r for r in a if r["update"] >= first], [r for r in b if r["update"] >= first]
def test():
    import emulate, pefile
    from emutest import DLL, AT, Dll
    entry = AT + next(e.address for e in pefile.PE(str(DLL)).DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_trace"); plain = emulate.Machine.__init__; good = True
    def world(level, mode, shift):
        from world import World
        def moved(s): plain(s); s.top += shift
        emulate.Machine.__init__ = moved
        try: m = World(level=level, mode=mode)
        finally: emulate.Machine.__init__ = plain
        m.begin(); Dll().load(m); m.row = m.alloc(SIZE)
        for r in range(5):
            if level < 20: m.add_plant(0, r, 1); m.add_plant(1, r, 0)
        return m
    def play(level, mode, shift, change=None):
        m = world(level, mode, shift); out = b""
        for i in range(60):
            if change and i == 30: change(m)
            m.step(25); m.call(entry, m.app, m.row); out += m.read(m.row, SIZE)
        return rows(out)
    for level, mode in ((8, 0), (35, 0), (12, 18), (12, 51)):
        a, b = play(level, mode, 0), play(level, mode, 0x54320); c = play(level, mode, 0, lambda m: m.call(0x6052F0, 10)); d = play(level, mode, 0, lambda m: m.put(m.board + 0x5578, m.i32(m.board + 0x5578) + 1))
        same, one, sun = compare(a, b), compare(a, c), compare(a, d); ok = same is None and one is not None and one.startswith("row 30") and "random" in one and sun is not None and sun.startswith("row 30") and "sun" in sun; good &= ok
        print(f"{'ok  ' if ok else 'FAIL'} level {level}, mode {mode}: moved in memory: {same or 'no difference'}; one random number more: {one}; one sun more: {sun}")
    x = [dict.fromkeys(FIELDS, 0) | {"update": i} for i in range(9)]; ok = compare(*align(x, x[3:])) is None and len(align(x, x[3:])[0]) == 6; good &= ok; print(f"{'ok  ' if ok else 'FAIL'} joined later: compared from the same update on")
    return not good
def main():
    if "--test" in sys.argv: return test()
    a, b = (rows(pathlib.Path(p).read_bytes()) for p in sys.argv[1:3]); a, b = align(a, b); d = compare(a, b); print(f"{len(a):,} and {len(b):,} updates; " + (f"first difference in {d}" if d else f"the first {min(len(a), len(b)):,} are the same")); return d is not None or not a
if __name__ == "__main__": sys.exit(main())
