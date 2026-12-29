#!/usr/bin/env python3
"""List or extract the user's own main.pak. Extracts only into analysis/ (ignored).

  python tools/pak.py list [substring]
  python tools/pak.py extract <substring>
"""
import os, pathlib, struct, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
PAK = pathlib.Path(os.environ.get("PVZRE_PAK") or ROOT / "Plants Vs Zombies" / "main.pak")  # the variable: for a second working copy
OUT = ROOT / "analysis" / "pak"

def entries():
    data = PAK.read_bytes().translate(bytes(i ^ 0xF7 for i in range(256)))
    magic, version = struct.unpack_from("<II", data)
    if magic != 0xBAC04AC0 or version != 0:
        raise SystemExit("not a pak of the known kind")
    at, index = 8, []
    while not data[at] & 0x80:
        n = data[at + 1]
        name = data[at + 2:at + 2 + n].decode("latin1")
        size, stamp = struct.unpack_from("<IQ", data, at + 2 + n)
        index.append((name, size, stamp)); at += n + 14
    at += 1
    for name, size, stamp in index:
        yield name, data[at:at + size], stamp
        at += size
    if at != len(data):
        raise SystemExit(f"index covers {at} of {len(data)} bytes")

if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in ("list", "extract") or (sys.argv[1] == "extract" and len(sys.argv) < 3):
        raise SystemExit(__doc__)
    wanted, count = (sys.argv[2].lower() if len(sys.argv) > 2 else ""), 0
    for name, body, _ in entries():
        if wanted not in name.lower(): continue
        count += 1
        if sys.argv[1] == "list":
            print(f"{len(body):9} {name}")
        else:
            target = (OUT / name.replace("\\", "/")).resolve()
            if OUT.resolve() not in target.parents: raise SystemExit(f"unsafe name {name!r}")
            target.parent.mkdir(parents=True, exist_ok=True); target.write_bytes(body)
    print(count, "files")
