#!/usr/bin/env python3
"""All pictures of the archive as pixels, read by the original's own readers in the emulator, for tools/scene.py. Written to analysis/pictures/, never to the repository.

  python tools/scene_pictures.py          reads what is not there yet
"""
import struct, sys, time, zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from framework_rules import machine, string
from pak import entries
from pixel_rules import Files
STORE = Path(__file__).resolve().parent.parent / "analysis" / "pictures"; ENDS = (".tga", ".jpg", ".gif", ".jp2", ".j2k", ".png")
def stem(n): return n.lower().rsplit(".", 1)[0]
def place(name): return STORE / (name.lower().replace("/", "\\").replace("\\", "+") + ".bin")
def files():
    """Files by the name they are asked for: a picture with its separate alpha is one."""
    all_ = {n.lower(): b for n, b, _ in entries() if n.lower().endswith(ENDS)}; groups = {}
    names = {stem(n) for n in all_}
    for n, b in all_.items():
        folder, _, last = stem(n).rpartition("\\"); alpha = last[1:] if last.startswith("_") else last[:-1] if last.endswith("_") else None
        if alpha: groups.setdefault(folder + "\\" + alpha, {})[n] = b  # also when it is all there is: then the picture is white with this alpha
        if last.endswith("_"): groups.setdefault(folder + "\\" + last, {})[n] = b  # by its own name too, as two pictures of the list want it
        if not alpha or folder + "\\" + alpha not in names: groups.setdefault(folder + "\\" + last, {})[n] = b
    return groups
def read(job):
    name, parts = job; m = machine(); Files(m, parts)
    try:
        a = m.call(0x6370E0, string(m, name), 1, limit=0) & 0xFFFFFFFF
        if not a: return name, None, "no picture"
        w, h = m.u32(a + 4), m.u32(a + 8); return name, (w, h, m.read(m.u32(a + 0xC), 4 * w * h)), ""
    except Exception as e: return name, None, str(e)[:150]
def get(name):
    """Width, height, has clear parts, has half clear parts, pixels."""
    p = place(name)
    if not p.exists(): return None
    b = p.read_bytes(); w, h, clear, half = struct.unpack_from("<IIBB", b); return w, h, clear, half, zlib.decompress(b[10:])
if __name__ == "__main__":
    STORE.mkdir(parents=True, exist_ok=True); jobs = [(n, p) for n, p in files().items() if not place(n).exists()]; print(len(jobs), "to read"); t = time.time(); bad = []; done = pixels = 0
    if len(sys.argv) > 1: jobs = jobs[::int(sys.argv[1])]
    with ProcessPoolExecutor(12) as pool:
        for name, got, why in pool.map(read, jobs, chunksize=4):
            if got is None: bad.append((name, why)); continue
            w, h, b = got; alpha = set(b[3::4]); place(name).write_bytes(struct.pack("<IIBB", w, h, 0 in alpha, any(0 < v < 255 for v in alpha)) + zlib.compress(b, 1)); done += 1; pixels += w * h
    print(f"{done} read, {pixels:,} pixels, {time.time() - t:.0f} s; not read: {len(bad)} {bad[:5]}")
