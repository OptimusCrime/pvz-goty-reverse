#!/usr/bin/env python3
"""Do we build the same global objects as the original's C library does from its list before the program begins? Both in the emulator, from the same memory; every byte outside heap and stack must agree.

  python tools/check_globals.py     PVZRE_BUILD chooses the build. What we leave out on purpose: src/pvzre/framework/app/start_globals.cpp
"""
import struct, sys
import pefile
from emulate import IMPORTS, Machine
from check_library import FIRST_LETTERS, FIRST_LOCALE, THREAD_BLOCK
from emutest import AT, DLL, Dll
LIST, LIST_END = 0x6D5498, 0x6D6714
LEFT_OUT = {0x6D3720: "marks nobody reads", 0x6D36F0: "stopwatch nobody reads", 0x6D40F0: "crash report", 0x6D4210: "HTTP transfer", 0x6D4350: "list of lost memory", 0x6D4400: "language of the library", 0x6D4430: "language of the library", 0x6D4560: "licence client"}
WINDOWS = {"OpenFileMappingA": (3, 0), "CreateFileMappingA": (6, 0), "OpenMutexA": (3, 0), "CreateMutexA": (3, 0), "GetCurrentProcessId": (0, 77)}  # arguments, answer: nobody else shares pictures
AT_END, MALLOC, CHECKED = 0x6A2083, 0x6A6F1F, (0x71F000, 0x7E7000)

def machine():
    m = Machine(); m.replace(AT_END, lambda x: x.ret(0)); m.replace(MALLOC, lambda x: x.ret(x.alloc(max(x.arg(0), 1))))
    thread = m.alloc(0x240); m.put(thread + 0x14, 1); m.put(thread + 0x68, m.u32(FIRST_LETTERS), m.u32(FIRST_LOCALE), 1); [m.replace(way, lambda x: x.ret(thread)) for way in THREAD_BLOCK]
    for slot, name in IMPORTS.items():
        if name in WINDOWS: m.import_(slot, lambda x, name=name: x.ret(WINDOWS[name][1], 4 * WINDOWS[name][0]))
        if name == "MapViewOfFile": m.import_(slot, lambda x: x.ret(x.alloc(0x1000), 20))
        if name in ("UnmapViewOfFile", "CloseHandle"): m.import_(slot, lambda x: x.ret(1, 4))
    return m

def main():
    pe = pefile.PE(str(DLL)); ours = next(AT + e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_build_globals"); todo = [a for a in struct.iter_unpack("<I", machine().read(LIST, LIST_END - LIST)) if a[0]]
    a, b = machine(), machine(); before = a.read(CHECKED[0], CHECKED[1] - CHECKED[0]); built = 0
    for (entry,) in todo:
        if entry not in LEFT_OUT: a.call(entry); built += 1
    dll = Dll(); dll.load(b); dll.stand_ins(b); b.call(ours)
    x, y = a.read(CHECKED[0], len(before)), b.read(CHECKED[0], len(before)); heap = lambda v: 0x10000000 <= v < 0x14000000; same = {}; different = []; pointers = 0
    def alike(v, w):
        """The same number, or two pointers to rooms with the same in them; these may lead back to themselves."""
        if v == w: return True
        if not (heap(v) and heap(w)): return False
        if v in same: return same[v] == w
        same[v] = w; return all(alike(a.u32(v + k), b.u32(w + k)) for k in range(0, 16, 4))
    for i in range(0, len(before), 4):
        v, w = struct.unpack_from("<I", x, i)[0], struct.unpack_from("<I", y, i)[0]
        if v == w: continue
        if alike(v, w): pointers += 1; continue  # room of its own, with the same in it
        different.append((CHECKED[0] + i, v, w))
    changed = sum(x[i:i + 4] != before[i:i + 4] for i in range(0, len(before), 4)); print(f"{built} of {len(todo)} entries, {changed:,} words written by the original, {pointers} pointers to room elsewhere with the same in it, {len(different)} different; left out: {', '.join(sorted(set(LEFT_OUT.values())))}")
    for place, v, w in different[:20]: print(f"  {place:#x}: original {v:#x}, ours {w:#x}")
    return bool(different)
if __name__ == "__main__": sys.exit(main())
