#!/usr/bin/env python3
"""Check the board and wave findings against the running game. Only reads its memory, changes nothing.

  python tools/watch.py          wait for a level, report once
  python tools/watch.py --test   try the report on made-up memory, without the game
"""
import ctypes as C, struct, sys, time
from ctypes import wintypes as W
APP, ENTRY = 0x731C50, 0x6A2B5A
POOLS = {"zombies": (0xA8, 0x168, 0x164, 1024), "plants": (0xC4, 0x14C, 0x148, 1024), "projectiles": (0xE0, 0x94, 0x90, 1024),
         "coins": (0xFC, 0xD8, 0xD0, 1024), "lawnmowers": (0x118, 0x48, 0x44, 32), "grid items": (0x134, 0xEC, 0xE8, 128)}

class Memory:
    def __init__(self, read): self.read = read
    def u32(self, a): return struct.unpack("<I", self.read(a, 4))[0]
    def i32s(self, a, n): return struct.unpack(f"<{n}i", self.read(a, 4 * n))

def attach():
    """The process whose code at the entry point is the game's."""
    from survey import IMG, offset
    want = IMG[offset(ENTRY):offset(ENTRY) + 16]
    k = C.WinDLL("kernel32", use_last_error=True); ps = C.WinDLL("psapi")
    k.OpenProcess.restype = W.HANDLE; k.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]; k.CloseHandle.argtypes = [W.HANDLE]
    k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
    ids = (W.DWORD * 4096)(); used = W.DWORD(); ps.EnumProcesses(ids, C.sizeof(ids), C.byref(used))
    for pid in ids[:used.value // 4]:
        h = k.OpenProcess(0x0410, False, pid)  # query and read only
        if not h: continue
        def read(a, n, h=h):
            buf = C.create_string_buffer(n); got = C.c_size_t()
            if not k.ReadProcessMemory(h, a, buf, n, C.byref(got)) or got.value != n: raise OSError(f"cannot read {a:#x}")
            return buf.raw
        try:
            if read(ENTRY, 16) == want: return pid, Memory(read)
        except OSError: pass
        k.CloseHandle(h)
    return None

def board_of(m):
    app = m.u32(APP); return (app, m.u32(app + 0x868)) if app else (0, 0)

def report(m, app, board):
    bad = 0
    def check(what, ok, detail=""):
        nonlocal bad; bad += not ok; print("ok   " if ok else "DIFF ", what, detail)
    check("board's table is the one found", m.u32(board) == 0x6ECC60); check("board points back to the application", m.u32(board + 0xA4) == app)
    for name, (head, size, id_at, room) in POOLS.items():
        block, used, capacity, _, live, _ = [x & 0xFFFFFFFF for x in m.i32s(board + head, 6)]
        ids = [m.u32(block + i * size + id_at) for i in range(min(used, room))]
        filled = [(i, v) for i, v in enumerate(ids) if v >> 16]
        check(f"{name}: room for {room}", capacity == room, capacity)
        check(f"{name}: ids with an upper half = live records", len(filled) == live, f"{len(filled)}, {live}")
        check(f"{name}: id's lower half = place", all(v & 0xFFFF == i for i, v in filled))
    waves, started, level, mode = m.u32(board + 0x557C), m.u32(board + 0x5594), m.u32(board + 0x5568), m.u32(app + 0x918)
    user = m.u32(app + 0x94C); rounds = m.u32(user + 0x58) if user else 0
    print("      mode", mode, "level", level, "adventures finished", rounds, "waves", waves, "started", started)
    if mode == 0 and rounds == 0 and 1 <= level <= 50 and level != 15:
        check("number of waves as in the table", waves == m.u32(0x72ACB8 + 4 * (level - 1)), waves)
    every = 10 if mode or rounds or waves >= 10 else waves
    for w in range(min(waves, 40)):
        plan = m.i32s(board + 0x6CC + w * 200, 50); plan = plan[:plan.index(-1)] if -1 in plan else plan
        cost = sum(m.u32(0x723B18 + t * 0x1C + 8) for t in plan)
        points = 2 * w // 5 + 1 if rounds and level != 5 else w // 3 + 1; big = bool(every) and w % every == every - 1 and not (level == 1 and not rounds and not mode)
        print(f"      wave {w}: {len(plan)} zombies, cost {cost}, rule {int(points * 2.5) if big else points}{' (big)' if big else ''}")
    return bad

def fake():
    mem = {}
    def put(a, *v):
        for i, x in enumerate(v): mem[a + 4 * i] = x & 0xFFFFFFFF
    put(APP, 0x1000); put(0x1868, 0x10000); put(0x194C, 0x2000); put(0x10000, 0x6ECC60); put(0x100A4, 0x1000); put(0x15568, 2); put(0x1557C, 6); put(0x72ACB8 + 4, 6)
    for i, (h, s, d, room) in enumerate(POOLS.values()): b = 0x100000 * (i + 1); put(0x10000 + h, b, 2, room, 2, 1, 7); put(b + d, 0x50000); put(b + s + d, 2)
    for w in range(6): put(0x10000 + 0x6CC + w * 200, 0, -1)
    put(0x723B20, 1)
    return Memory(lambda a, n: b"".join(struct.pack("<I", mem.get(a + i, 0)) for i in range(0, n, 4)))

if __name__ == "__main__":
    if sys.argv[1:] == ["--test"]:
        m = fake(); good = report(m, *board_of(m)); old = m.read
        m.read = lambda a, n: old(a, n) if a != 0x100A4 else bytes(4)  # a wrong pointer must be noticed
        wrong = report(m, *board_of(m)); print("PASS" if (good, wrong) == (0, 1) else f"FAIL {good} {wrong}"); sys.exit((good, wrong) != (0, 1))
    print("Waiting for the game and a level (Ctrl+C stops)."); found = None
    while True:
        found = found or attach()
        if found:
            try:
                app, board = board_of(found[1])
                if board and found[1].u32(board + 0x557C): break
            except OSError: found = None
        time.sleep(2)
    print("process", found[0]); sys.exit(bool(report(found[1], app, board)))
