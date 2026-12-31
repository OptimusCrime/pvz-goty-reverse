#!/usr/bin/env python3
"""The original's own readers unpack every picture, sound and packed definition of the user's main.pak in the emulator; kept are only size and checksum of each, in analysis/unpacked.csv (ignored by git).

  python tools/unpack_original.py [part of a name]     PVZRE_JOBS: workers (6); what is in the list already is not done again

What the program of its own unpacks with today's libraries is compared with it (tools/check_unpacking.py, docs/own_program.md).
"""
import csv, hashlib, os, pathlib, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import pak
from emulate import Machine
ROOT = pathlib.Path(__file__).resolve().parent.parent
LIST = ROOT / "analysis/unpacked.csv"
READERS = {".png": 0x6320F0, ".jpg": 0x636770, ".gif": 0x632590, ".ogg": 0, "iled": 0x637C10}  # the last four letters of a name; "iled" are the .compiled definitions
PICTURE_FILE = {"open": 0x631DC0, "close": 0x631E80, "seek": 0x631EE0, "tell": 0x631F30, "read": 0x631F70}
SOUND_FILE = {"read": 0x6280A0, "seek": 0x628F20, "close": 0x627FB0, "tell": 0x628060}  # handed to the library by DSoundManager_OpenVorbis
OGG_OPEN, OGG_INFO, OGG_LENGTH, OGG_READ, OGG_RECORD, ALL = 0x628F50, 0x647E10, 0x6478A0, 0x647E80, 0x12C, 0xFFFFFFFF
MALLOC, CALLOC, REALLOC, CRT_FREE = 0x6A6F1F, 0x6A6E90, 0x6A67C4, 0x6A53BD
GETENV = 0x6A74F3  # the jpeg library looks for JPEGMEM
ERROR_CODE = 0x6AC2F6, 0x6AC36F  # what the C library keeps for each thread: the ogg library sets the error code to 0
PIECE = 0x10000

def machine(body):
    """A machine whose files are all this one."""
    m = Machine(); state = {"at": 0}; handle = m.alloc(16); sizes = {}
    def give(x, n): a = x.alloc(max(n, 1)); sizes[a] = n; return a
    def again(x):
        old, n = x.arg(0), x.arg(1); new = give(x, n)
        if old: x.write(new, x.read(old, min(n, sizes[old])))
        x.ret(new)
    def read(x):
        size, count = x.arg(1), x.arg(2); n = min(count, (len(body) - state["at"]) // size) if size else 0
        if n: x.write(x.arg(0), body[state["at"]:state["at"] + n * size])
        state["at"] += n * size; x.ret(n)
    def seek(x, origin):
        far = struct.unpack("<i", struct.pack("<I", x.arg(1)))[0]; state["at"] = far + (0, state["at"], len(body))[x.arg(origin)]; x.ret(0)
    m.replace(MALLOC, lambda x: x.ret(give(x, x.arg(0)))); m.replace(CALLOC, lambda x: x.ret(give(x, x.arg(0) * x.arg(1)))); m.replace(REALLOC, again); m.replace(CRT_FREE, lambda x: x.ret(0))
    thread = m.alloc(0x240); [m.replace(way, lambda x: x.ret(thread)) for way in ERROR_CODE]; m.replace(GETENV, lambda x: x.ret(0)); m.replace(PICTURE_FILE["open"], lambda x: x.ret(handle))
    for files, origin in ((PICTURE_FILE, 2), (SOUND_FILE, 3)):  # a sound's distance has 64 bits
        m.replace(files["read"], read); m.replace(files["close"], lambda x: x.ret(0)); m.replace(files["tell"], lambda x: x.ret(state["at"])); m.replace(files["seek"], lambda x, origin=origin: seek(x, origin))
    return m, handle

def picture(m, reader):
    path = m.alloc(0x1C); found = m.call(reader, path, seconds=600)
    if not found: return "nothing", 0, 0
    width, height, pixels = m.u32(found + 4), m.u32(found + 8), m.u32(found + 12); return hashlib.sha256(m.read(pixels, 4 * width * height)).hexdigest(), width, height

def sound(m, handle):
    """Read in the same pieces the check reads: which the library gives in one go does not matter, their sum does."""
    record, part, room = m.alloc(OGG_RECORD), m.alloc(4), m.alloc(PIECE)
    if m.call(OGG_OPEN, handle, record, 0, 0, seconds=600) < 0: return "nothing", 0, 0
    info = m.call(OGG_INFO, record, ALL); channels, rate = m.u32(info + 4), m.u32(info + 8); total = hashlib.sha256()
    while (n := m.call(OGG_READ, record, room, PIECE, part, seconds=600)) > 0: total.update(m.read(room, n))
    return total.hexdigest(), channels, rate

def definition(m, reader, body):
    """A mark, the length and what zlib packed."""
    length = struct.unpack_from("<I", body, 4)[0]; to, size, packed = m.alloc(length), m.alloc(4), m.alloc(len(body)); m.put(size, length); m.write(packed, body[8:])
    answer = m.call(reader, to, size, packed, len(body) - 8, seconds=600); return hashlib.sha256(m.read(to, length)).hexdigest(), answer, m.u32(size)

def unpack(job):
    name, body = job; start = time.time(); kind = name[-4:].lower()
    try: m, handle = machine(body); found = sound(m, handle) if kind == ".ogg" else definition(m, READERS[kind], body) if kind == "iled" else picture(m, READERS[kind])
    except Exception as e: found = f"stopped: {type(e).__name__} {str(e)[:120]}", 0, 0
    return (name, *found, hashlib.sha256(body).hexdigest()[:16]), time.time() - start

def main():
    part = sys.argv[1].lower() if len(sys.argv) > 1 else ""; done = {r[0]: r for r in csv.reader(open(LIST, encoding="utf-8"))} if LIST.exists() else {}
    jobs = [(n, b) for n, b, _ in pak.entries() if n[-4:].lower() in READERS and part in n.lower() and (n not in done or done[n][1].startswith("stopped"))]; jobs.sort(key=lambda j: -len(j[1])); start = time.time(); slow = []
    with ProcessPoolExecutor(int(os.environ.get("PVZRE_JOBS", 6))) as pool:
        for row, seconds in pool.map(unpack, jobs): done[row[0]] = row; slow.append((round(seconds, 1), row[0])); row[1].startswith(("stopped", "nothing")) and print(row[0], row[1], flush=True)
    with open(LIST, "w", encoding="utf-8", newline="") as f: csv.writer(f).writerows(done[n] for n in sorted(done))
    print(f"{len(jobs)} unpacked in {time.time() - start:.0f} s, {len(done)} in the list; slowest {sorted(slow)[-3:]}")
if __name__ == "__main__": main()
