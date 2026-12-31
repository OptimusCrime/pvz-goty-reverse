#!/usr/bin/env python3
"""Do today's libraries unpack every picture, sound and packed definition of the user's main.pak like the original's? Checksums only; nothing unpacked is kept.

  python tools/build.py unpack_check        first (cmake/Libraries.cmake fetches png, jpeg, zlib and Tremor)
  python tools/unpack_original.py           then, once: the original's side in the emulator
  python tools/check_unpacking.py [part of a name]
"""
import collections, csv, hashlib, os, pathlib, struct, subprocess, sys
import pak
from unpack_original import LIST
ROOT = pathlib.Path(__file__).resolve().parent.parent
PROGRAM = ROOT / "build" / os.environ.get("PVZRE_BUILD", "libraries") / "bin/Release/unpack_check.exe"
KINDS = (".png", ".jpg", ".ogg", "iled")  # "iled": the .compiled definitions; gif is read by our own code

def main():
    part = sys.argv[1].lower() if len(sys.argv) > 1 else ""; original = {r[0]: r[1:] for r in csv.reader(open(LIST, encoding="utf-8"))}; same, different, missing = collections.Counter(), [], collections.Counter()
    with subprocess.Popen([str(PROGRAM)], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as p:
        for name, body, _ in pak.entries():
            kind = name[-4:].lower()
            if kind not in KINDS or part not in name.lower(): continue
            if name not in original or original[name][0].startswith("stopped") or original[name][3] != hashlib.sha256(body).hexdigest()[:16]: missing[kind] += 1; continue
            p.stdin.write(kind.encode() + struct.pack("<I", len(body)) + body); p.stdin.flush(); first, second, length = struct.unpack("<3I", p.stdout.read(12)); data = p.stdout.read(length)
            today = (hashlib.sha256(data).hexdigest() if length else "nothing", str(first), str(second))
            if today == tuple(original[name][:3]): same[kind] += 1
            else: different.append((name, original[name][:3], today, length))
        p.stdin.close()
    for kind in KINDS: print(f"{kind}: {same[kind]:,} the same, {sum(d[0][-4:].lower() == kind for d in different)} different, {missing[kind]} not unpacked by the original yet")
    for name, a, b, length in different[:20]: print(f"  {name}: original {a[0][:12]} {a[1]} {a[2]}, today {b[0][:12]} {b[1]} {b[2]}, {length:,} bytes")
    return bool(different or sum(missing.values()))
if __name__ == "__main__": sys.exit(main())
