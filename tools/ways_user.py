#!/usr/bin/env python3
"""Player files given to the original: random ones there and back, cut short at every byte, wrong counts, saving with a disk or cloud that fails. One line per claim.

  python tools/ways_user.py [part of a check's name ...]
"""
import random, struct, sys
from concurrent.futures import ProcessPoolExecutor
from emulate import IMPORTS
from framework_rules import string
from world import World
CLAIMS = []; END = 0x6480
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def imported(m, name, action): m.import_(next(a for a, n in IMPORTS.items() if n == name), action)
def filled(m, u, seed, plants, faces):
    """Every field of a record set to random values."""
    r = random.Random(seed); m.write(u + 0x24, bytes(END - 0x24)); m.write(u + 0x50, r.randbytes(0x330)); m.put(u + 0x37C, plants); m.put(u + 0x4848, faces); m.write(u + 0x388, r.randbytes(88 * plants)); m.write(u + 0x484C, r.randbytes(72 * faces))
    for at, n in ((0x24, 42), (0x380, 2), (0x646C, 20)): m.write(u + at, bytes(r.randrange(2) for _ in range(n)))
    m.put(u + 0x20, 3)
def written(m, u):
    """The file the original makes of a record."""
    out = []; m.write(m.app + 0xA14, b"\1"); m.replace(0x5D3390, lambda x: (out.append(x.read(x.arg(1), x.arg(2))), x.ret(1, 12))); imported(m, "CreateDirectoryA", lambda x: x.ret(1, 8)); disk(m, lambda: out[-1])
    m.call(0x470430, u, limit=50_000_000); return out[-1]
def disk(m, data, there=lambda: 1):
    m.replace(0x6A0FA1, lambda x: x.ret(0x1234 if there() else 0)); m.replace(0x6A102F, lambda x: x.ret(0)); m.replace(0x6A1671, lambda x: x.ret(0)); m.replace(0x6A1893, lambda x: x.ret(len(data()))); m.replace(0x6A134B, lambda x: (x.write(x.arg(0), data()), x.ret(x.arg(2))))
def thrown(m, log):
    """An error is thrown: go on where the original's own tables say (try blocks of 0x46e930, state 0, and of 0x470120, states 8 to 10)."""
    from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
    def act(x):
        at = x.u32(0)
        while at not in (0, 0xFFFFFFFF):
            handler, state, ebp = x.u32(at + 4), x.i32(at + 8), at + 0xC
            to = 0x4700D8 if handler == 0x6D0FC0 and state == 0 else 0x4703FE if handler == 0x6D126C and 8 <= state <= 10 else 0
            if to: log.append(f"caught at {to:#x}"); x.put(0, at); x.u.reg_write(UC_X86_REG_ESP, x.u32(ebp - 0x10)); x.u.reg_write(UC_X86_REG_EBP, ebp); x.put(ebp - 4, 0xFFFFFFFF if to == 0x4700D8 else 9); x.u.reg_write(UC_X86_REG_EIP, to); return
            at = x.u32(at)
        log.append("not caught"); x.bad = "not caught"; x.u.emu_stop()
    m.replace(0x6A7576, act)
def read(m, data, before=0xEE):
    """A record as the original reads it, and what happened on the way."""
    log = []; new = m.alloc(0x9000); m.write(new, bytes([before]) * 0x9000); m.write(new, bytes(0x24)); m.put(new + 0x18, 15); m.put(new + 0x20, 3); m.write(new + END, b"\1"); at = m.alloc(len(data) + 16); m.write(at, data); m.write(m.app + 0xA14, b"\1")
    m.replace(0x5D3760, lambda x: x.ret(1, 12)); m.replace(0x63CE80, lambda x: x.ret(len(data))); m.replace(0x63CE30, lambda x: x.ret(at)); m.replace(0x470B40, lambda x: x.ret(0, 4)); thrown(m, log)
    imported(m, "MessageBoxA", lambda x: (log.append("message"), x.ret(1, 16))); imported(m, "GetActiveWindow", lambda x: x.ret(0)); m.replace(0x523630, lambda x: (log.append("message"), x.ret(0)))
    def end(x): log.append("end"); x.bad = "ended"; x.u.emu_stop()
    m.replace(0x6A1EC4, end)
    try: m.call(0x470120, new, ecx=string(m, ""), limit=50_000_000); log.append("read")
    except RuntimeError as e: "ended" in str(e) or log.append(str(e)[:100])
    return m.read(new, 0x9000), log
def parts(plants, faces): return ((0x24, 42), (0x50, 0x330), (0x380, 2), (0x388, 88 * plants), (0x4848, 4 + 72 * faces), (0x646C, 20))
def round_trip(seed):
    m = World(level=1); r = random.Random(seed); n, k = [(0, 0), (200, 100), (1, 0), (0, 1)][seed] if seed < 4 else (r.randrange(201), r.randrange(101)); filled(m, m.user, seed, n, k); data = written(m, m.user); new, log = read(m, data); old = m.read(m.user, 0x6500)
    import userfile
    p = userfile.player(data); own = len(p["garden_plants"]) == n and len(p["heads"]) == k and b"".join(p["garden_plants"]) == old[0x388:0x388 + 88 * n]
    return (len(data), n, k), log == ["read"] and own and all(new[a:a + s] == old[a:a + s] for a, s in parts(n, k))
def sample(plants=2, faces=2): m = World(level=1); filled(m, m.user, 9, plants, faces); return written(m, m.user)
def cut_at(job):
    data, sizes = job; return [(n, *reversed(read(World(level=1), data[:n]))) for n in sizes]
def pool(f, jobs):
    with ProcessPoolExecutor(8) as p: return list(p.map(f, jobs))
@claim("user_file.md userN.dat", "twenty random records, from empty to 200 plants and 100 faces: written and read back alike, tools/userfile.py reads the same")
def there_and_back(): got = pool(round_trip, range(20)); return f"{sum(g for _, g in got)} of 20 alike; sizes {[s for s, _ in got][:4]}", all(g for _, g in got)
@claim("user_file.md Damaged files", "cut short at every single byte: below the end of the garden plants a message and the end; after it the player is taken, what is missing at 0, but faces that were counted and not read are never cleared")
def cut():
    data = sample(); end = 0x334 + 2 * 88; full = read(World(level=1), data)[0]; got = [g for part in pool(cut_at, [(data, range(i, len(data), 16)) for i in range(16)]) for g in part]
    first = all(log == (["message", "end"] if n < 0x334 else ["caught at 0x4703fe", "message", "end"]) for n, log, _ in got if n < end); second = all(log == ["caught at 0x4700d8", "read"] for n, log, _ in got if n >= end)
    start = next(new for n, _, new in got if n == end)
    def fits(n, new): return all(new[a] in (full[a], start[a]) for a in range(0x24, 0x8FF0)) and all(new[a] == full[a] for a in range(0x50, 0x388 + 176) if a not in (0x380, 0x381))
    kept = all(fits(n, new) for n, _, new in got if n >= end); some = next(new for n, _, new in got if n == 0x413)
    return f"{len(got)} files; stop before {end:#x}: {first}, taken from there: {second}; numbers and plants as in the whole file, what is missing at its start value: {kept}; cut behind the number of faces: {struct.unpack_from('<I', some, 0x4848)[0]} faces, left as the memory was: {set(some[0x484C:0x484C + 144]) == {0xEE}}", first and second and kept and set(some[0x484C:0x484C + 144]) == {0xEE} and not any(start[0x646C:END])
@claim("user_file.md Damaged files", "wrong counts are not checked: more than 200 plants run over the faces, more than 100 faces over the 20 flags and the memory behind the record; a negative count is none")
def counts():
    data = sample(0, 0); base = 0x334; out = {}
    for name, plants, faces in (("201 plants", 201, 0), ("-1 plants", -1, 0), ("101 faces", 0, 101), ("-1 faces", 0, -1)):
        n, k = max(plants, 0), max(faces, 0); d = data[:base - 4] + struct.pack("<i", plants) + b"\x11" * (88 * n) + data[base:base + 43] + struct.pack("<i", faces) + b"\x22" * (72 * k) + data[-21:]
        new, log = read(World(level=1), d); out[name] = log, struct.unpack_from("<I", new, 0x4848)[0], new[0x4848 + 4:0x4848 + 88 - 0].count(0x11), sum(b == 0x22 for b in new[0x646C + 20:0x6500])
    return f"steps, number of faces, bytes of plants in the first face, bytes of faces behind the flags {out}", all(v[0] == ["read"] for v in out.values()) and out["201 plants"][2] > 0 and out["101 faces"][3] > 0
@claim("user_file.md Saving", "saving on the disk: the file is read back; not to be opened, another size or any other byte: a message and the end of the program")
def saving():
    out = {}
    for name in ("good", "no file", "one byte short", "byte 0 wrong", "byte 5 wrong", "last byte wrong", "one before wrong", "two before wrong"):
        m = World(level=1); filled(m, m.user, 9, 1, 1); files = []; log = []; m.write(m.app + 0xA14, b"\1"); m.put(0x731CDC, m.app)
        def back():
            d = bytearray(files[-1]); at = {"byte 0 wrong": 0, "byte 5 wrong": 5, "last byte wrong": len(d) - 1, "one before wrong": len(d) - 2, "two before wrong": len(d) - 3}.get(name)
            if at is not None: d[at] ^= 1
            return bytes(d[:-1] if name == "one byte short" else d)
        m.replace(0x5D3390, lambda x: (files.append(x.read(x.arg(1), x.arg(2))), x.ret(1, 12))); imported(m, "CreateDirectoryA", lambda x: x.ret(1, 8)); disk(m, back, lambda: name != "no file"); imported(m, "GetActiveWindow", lambda x: x.ret(0))
        imported(m, "MessageBoxA", lambda x: (log.append("message"), x.ret(1, 16)))
        def end(x): log.append("end"); x.bad = "ended"; x.u.emu_stop()
        m.replace(0x6A1EC4, end)
        try: m.call(0x470430, m.user, limit=50_000_000); log.append("saved")
        except RuntimeError as e: "ended" in str(e) or log.append(str(e)[:100])
        out[name] = log
    return f"{out}", out.pop("good") == ["saved"] and all(v == ["message", "end"] for v in out.values())
@claim("user_file.md Cloud", "with a cloud that holds a file and app 0xa14 = 0 the player goes there and is not read back, a copy to userdata_backup whether the cloud took it or not; an empty cloud: to the disk, then the question; without the service the same, with 0xa14 = 1 only the disk")
def cloud():
    out = {}
    for name, store, held, off, takes in (("cloud", 1, 3, 0, 1), ("cloud refuses", 1, 3, 0, 0), ("empty cloud", 1, 0, 0, 1), ("cloud off", 1, 3, 1, 1), ("no cloud", 0, 0, 0, 1)):
        m = World(level=1); filled(m, m.user, 9, 1, 1); files = []; log = []; m.write(m.app + 0xA14, bytes([off])); m.put(0x731CDC, m.app); it, t = m.alloc(8), m.alloc(0x40); m.put(it, t); code = 0x0EFF0800; m.put(t, code); m.put(t + 0x10, code + 16)
        m.replace(code, lambda x: (log.append("to the cloud"), x.ret(takes, 12))); m.replace(code + 16, lambda x: x.ret(held)); m.import_(0x6D548C, lambda x: x.ret(it if store else 0))
        m.replace(0x5D3390, lambda x: (files.append(x.read(x.arg(1), x.arg(2))), log.append("to the disk"), x.ret(1, 12))); imported(m, "CreateDirectoryA", lambda x: x.ret(1, 8)); disk(m, lambda: files[-1]); m.replace(0x458A40, lambda x: (log.append("asks"), x.ret(0)))
        m.call(0x470430, m.user, limit=50_000_000); out[name] = log
    return f"{out}", out == {"cloud": ["to the cloud", "to the disk"], "cloud refuses": ["to the cloud", "to the disk"], "empty cloud": ["to the disk", "asks"], "cloud off": ["to the disk"], "no cloud": ["to the disk", "asks"]}

def run(i):
    try: got, good = CLAIMS[i][2](); return got, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]; done = [run(i) for i in wanted]
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
