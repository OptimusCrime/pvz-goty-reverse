#!/usr/bin/env python3
"""Damaged saved levels given to the original: files cut short, wrong header values, wrong counts and lengths. One line per claim.

  python tools/ways_saved.py [part of a check's name ...]
"""
import io, struct, sys
from concurrent.futures import ProcessPoolExecutor
from contextlib import redirect_stdout
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def capture(m, out):
    def store(x): b = x.arg(1); start = x.u32(b + 0x10); out.append(x.read(start, (x.i32(b + 0x1C) + 7) // 8)); x.ret(1, 8)
    def fetch(x):
        b = x.arg(1); a = x.alloc(len(out[-1]) + 16); x.write(a, out[-1]); x.put(b + 0x10, a, a + len(out[-1]), a + len(out[-1])); x.put(b + 0x1C, 8 * len(out[-1]), 0, 0); x.ret(1, 12)
    m.replace(0x5D3730, store); m.replace(0x5D3760, fetch); m.write(m.app + 0xA14, b"\\1")
def saved():
    """A small battle, saved by the original; and the places of its parts."""
    from world import World
    m = World(level=14); files = []; capture(m, files); [m.add_plant(c, r, k) for c, r, k in ((0, 0, 0), (0, 1, 5), (1, 1, 32))]; [m.add_zombie(k, r) for r, k in enumerate((0, 2, 5))]
    m.step(300); m.call(0x4906F0, m.board, m.alloc(32), limit=400_000_000); return files[0], list(m.loaded)
def load(data, kinds, level=14, mode=None):
    """What the original makes of it: 1 taken, 0 refused, or what stopped it."""
    from world import World
    w = World(level=level); capture(w, [data]); [w.load(k) for k in kinds]
    if mode is not None: w.put(w.app + 0x918, mode)
    try: return w.call(0x4905D0, w.board, w.alloc(32), limit=60_000_000) & 0xFF
    except Exception as e: return str(e).split(", callers")[0].replace("0x4905d0: ", "")
def places(data):
    """Offsets of the header, the board's block, and each pool's three numbers and block."""
    import savedlevel
    at = {"header": 0, "board": 16}; p = 20 + 0x565C
    for name, size in savedlevel.POOLS: used = struct.unpack_from("<I", data, p + 4)[0]; at[name] = p; p += 16 + size * used
    at["links"] = p; return at
def put(data, at, value): return data[:at] + struct.pack("<I", value & 0xFFFFFFFF) + data[at + 4:]
def job(a): return load(*a)
def several(jobs):
    with ProcessPoolExecutor(8) as pool: return list(pool.map(job, jobs, chunksize=4))
@claim("saved_level.md Damaged files", "a file that ends too early is refused, wherever it ends; more bytes at the end do no harm")
def cut():
    data, kinds = saved(); at = [len(data) * i // 160 for i in range(160)] + [len(data) - 1]; got = several([(data[:n], kinds) for n in at] + [(data + b"more", kinds), (data, kinds)])
    return f"{len(at)} files cut short: {sorted(set(map(str, got[:-2])))}; longer, whole: {got[-2:]}", got == [0] * len(at) + [1, 1]
@claim("saved_level.md Damaged files", "refused too: another mark, version or build, a wrong length of a block, too many records in a pool, an unknown type or number of tracks of an animation")
def refused():
    data, kinds = saved(); at = places(data); cases = {"mark": (4, 1), "version": (8, 3), "build": (12, 5), "length of the header": (0, 11), "of the board": (16, 5), "of a pool": (at["plants"] + 12, 7), "one record more": (at["plants"] + 4, 4), "number of an animation": (at["links"], 2), "unknown one": (at["links"], 5000), "end mark": (len(data) - 4, 1)}
    got = dict(zip(cases, several([(put(data, *c), kinds) for c in cases.values()]))); return f"{got}", set(got.values()) == {0}
@claim("saved_level.md Damaged files", "not looked at: the free place and the number alive of a pool, numbers of pictures; a number of records below 0 stops the program, as the refusal clears that much memory")
def taken():
    data, kinds = saved(); at = places(data); pictures = at["links"] + 8 + struct.unpack_from("<I", data, at["links"] + 4)[0]
    cases = {"free place": (at["zombies"], 3000), "number alive": (at["zombies"] + 8, 3000), "picture 0": (pictures, 0), "picture 99999": (pictures, 99999), "records -1": (at["zombies"] + 4, -1)}
    got = dict(zip(cases, several([(put(data, *c), kinds) for c in cases.values()]))); return f"{got}", list(got.values())[:4] == [1] * 4 and "touches" in str(got["records -1"])
@claim("saved_level.md Damaged files", "in the adventure refused when the player is at another level, in other modes not")
def level():
    data, kinds = saved(); got = several([(data, kinds, 14), (data, kinds, 15), (data, kinds, 15, 1)]); return f"level 14, 15, 15 with mode 1: {got}", got == [1, 0, 1]
@claim("saved_level.md Damaged files", "a refused file is deleted without a word and the level begins anew; a good one stays, with the dialog to go on")
def after():
    from framework_rules import string
    from world import World
    out = {}
    for name, there, good in (("none", 0, 0), ("damaged", 1, 0), ("good", 1, 1)):
        m = World(level=14); steps = []; m.import_(0x6D548C, lambda x: x.ret(0)); m.put(0x731CDC, m.app)
        def named(x): x.write(x.arg(0), x.read(string(x, "a"), 0x1C)); x.ret(x.arg(0))
        m.replace(0x45C970, lambda x: (x.write(x.edx, x.read(string(x, "a"), 0x1C)), x.ret(x.edx))); m.replace(0x607010, named); m.replace(0x460E10, lambda x: x.ret(0)); m.replace(0x5D3EC0, lambda x: x.ret(there, 4))
        for a, what, value, pop in ((0x454260, "board", 0, 0), (0x40C2C0, "load", good, 0), (0x453FF0, "board away", 0, 0), (0x455040, "dialog", 0, 0), (0x4545E0, "new level", 0, 0), (0x5D3FC0, "delete", 1, 4)):
            m.replace(a, lambda x, what=what, value=value, pop=pop: (steps.append(what), x.ret(value, pop)))
        m.call(0x4541D0, 0, 1, esi=m.app, ecx=m.app, limit=20_000_000); out[name] = steps
    return f"steps {out}", out["damaged"][:4] == ["board", "load", "board away", "delete"] and out["damaged"][-1] == "new level" and out["good"] == ["board", "load", "dialog"] and out["none"][-1] == "new level"

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]; done = [run(i) for i in wanted]
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
