#!/usr/bin/env python3
"""Decode compiled animations (re/file_formats.md) and check them against the readable ones.

  python tools/reanim.py check          every value of every file in main.pak
  python tools/reanim.py info <name>    counts for one file
"""
import re, struct, sys, zlib
from pak import entries
FIELDS = ("x", "y", "kx", "ky", "sx", "sy", "f", "a")
TEXTS = ("i", "font", "text")
MISSING = -10000.0

def decode(blob):
    magic, size = struct.unpack_from("<II", blob)
    data = zlib.decompress(blob[8:])
    if magic != 0xDEADFED4 or len(data) != size: raise ValueError("header")
    schema, _, count, fps, _, record = struct.unpack_from("<IIIfII", data)
    if schema != 0xB393B4C0 or record != 12: raise ValueError("schema")
    at = 24
    lengths = [struct.unpack_from("<III", data, at + 12 * i)[2] for i in range(count)]
    at += 12 * count
    def text():
        nonlocal at
        n, = struct.unpack_from("<I", data, at); at += 4 + n
        return data[at - n:at].decode("latin1")
    tracks = []
    for n in lengths:
        name = text()
        size, = struct.unpack_from("<I", data, at); at += 4
        if size != 0x2C: raise ValueError("frame size")
        numbers = [struct.unpack_from("<8f", data, at + size * i) for i in range(n)]; at += size * n
        tracks.append((name, [(v, tuple(text() for _ in TEXTS)) for v in numbers]))
    if at != len(data): raise ValueError(f"{len(data) - at} bytes left over")
    return fps, tracks

def readable(blob):
    s = blob.decode("latin1"); tag = lambda t, x: (re.findall(rf"<{t}>(.*?)</{t}>", x, re.S) or [None])[0]
    tracks = []
    for t in re.findall(r"<track>(.*?)</track>", s, re.S):
        frames = [([tag(f, x) for f in FIELDS], [tag(f, x) for f in TEXTS]) for x in re.findall(r"<t>(.*?)</t>", t, re.S)]
        tracks.append((tag("name", t), frames))
    return float(tag("fps", s)), tracks

def check():
    files = {n.lower(): b for n, b, _ in entries()}
    good = values = 0; problems = []
    for name in sorted(n for n in files if n.startswith("compiled\\reanim\\")):
        try:
            fps, a = decode(files[name]); fps2, b = readable(files[name[9:-9]])
            bad = int(fps != fps2) + int([t[0] for t in a] != [t[0] for t in b]) + sum(len(x[1]) != len(y[1]) for x, y in zip(a, b))
            for (_, x), (_, y) in zip(a, b):
                for (v, s), (v2, s2) in zip(x, y):
                    values += 11
                    bad += sum(p != struct.unpack("<f", struct.pack("<f", float(q) if q is not None else MISSING))[0] for p, q in zip(v, v2))
                    bad += sum(p != (q or "") for p, q in zip(s, s2))
            good += not bad
            if bad: problems.append((name.split("\\")[-1], bad))
        except Exception as e: problems.append((name.split("\\")[-1], repr(e)))
    print(f"{good} files identical, {values:,} values compared, {len(problems)} with differences", problems[:8])
    return bool(problems)

if __name__ == "__main__":
    if sys.argv[1:] == ["check"]: sys.exit(check())
    if len(sys.argv) == 3 and sys.argv[1] == "info":
        blob = next(b for n, b, _ in entries() if n.lower() == f"compiled\\reanim\\{sys.argv[2].lower()}.reanim.compiled")
        fps, tracks = decode(blob); print(fps, "frames per second", [(n, len(f)) for n, f in tracks])
    else: raise SystemExit(__doc__)
