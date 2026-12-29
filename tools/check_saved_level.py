#!/usr/bin/env python3
"""The original saves an emulated battle; our reader reads it; the original loads it back and both copies play on alike."""
import sys
from world import World, animation
from check_waves import seed
import savedlevel
bad = 0
def check(what, ok, more=""):
    global bad; bad += not ok; print("ok  " if ok else "DIFF", what, more if not ok else "")
def capture(m, out):
    """Stand-ins for writing and reading a whole file (0x5d3730, 0x5d3760): name, buffer object."""
    def store(x):
        b = x.arg(1); start = x.u32(b + 0x10); out.append(x.read(start, (x.i32(b + 0x1C) + 7) // 8)); x.ret(1, 8)
    def fetch(x):
        b = x.arg(1); a = x.alloc(len(out[-1]) + 16); x.write(a, out[-1]); x.put(b + 0x10, a, a + len(out[-1]), a + len(out[-1])); x.put(b + 0x1C, 8 * len(out[-1]), 0, 0); x.ret(1, 12)
    m.replace(0x5D3730, store); m.replace(0x5D3760, fetch)
    m.write(m.app + 0xA14, b"\1")  # no copy to the cloud
def state(m):
    """Everything but the ids: the pools' id counters are not saved, so new records get other ids after a load."""
    pick = lambda recs, size, spans: [b"".join(m.read(a + lo, hi - lo) for lo, hi in spans) for a in recs]
    return (pick(m.zombies(), 0x168, ((8, 0x94), (0x98, 0x110))), pick(m.plants(), 0x14C, ((8, 0x90), (0x140, 0x148))), pick(m.projectiles(), 0x94, ((8, 0x7C), (0x80, 0x88))), pick(m.coins(), 0xD8, ((8, 0x60), (0x64, 0xD0))), m.read(m.board + 0x5550, 0x100))

m = World(level=14); files = []; capture(m, files)
for column, row, kind in ((0, 0, 0), (0, 1, 5), (0, 2, 7), (0, 3, 1), (1, 1, 32), (1, 4, 39), (3, 2, 3), (2, 0, 26)): m.add_plant(column, row, kind)
for row, kind in enumerate((0, 2, 5, 4, 7)): m.add_zombie(kind, row)
m.step(900); name = m.alloc(32)
check("the original saves", m.call(0x4906F0, m.board, name, limit=400_000_000) & 0xFF == 1 and len(files) == 1)
data = files[0]; s = savedlevel.read(data, lambda k: len(animation(k)[1]))
check("our reader reads every byte", s["rest"] == 0, s["rest"]); print("     ", len(data), "bytes;", {n: len(p["alive"]) for n, p in s["pools"].items()})
check("build number", s["build"] == m.u32(0x7327D0)); check("board bytes", s["board"] == m.read(m.board + 0x17C, 0x565C))
check("records", all([a for a in s["pools"][n]["alive"] if not a[gone]] == [m.read(a, z) for a in r] for n, r, z, gone in (("zombies", m.zombies(), 0x168, 0xEC), ("plants", m.plants(), 0x14C, 0x141), ("projectiles", m.projectiles(), 0x94, 0x50), ("coins", m.coins(), 0xD8, 0x38))))
w = World(level=14); capture(w, files)  # a fresh level of the same player
for k in m.loaded: w.load(k)
check("the original loads it into a fresh level", w.call(0x4905D0, w.board, name, limit=400_000_000) & 0xFF == 1)
check("same state after loading", state(m) == state(w))
seed(m, 77); seed(w, 77); same = 0
for n in range(1500):
    m.step(); w.step()
    if state(m) != state(w): break
    same += 1
check("both play on alike for 1,500 updates", same == 1500, f"first difference after {same}")
print("PASS" if not bad else f"{bad} DIFFERENT"); sys.exit(bool(bad))
