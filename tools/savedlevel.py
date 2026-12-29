#!/usr/bin/env python3
"""Reader for saved levels (userdata/game<player>_<mode>.dat); format in re/saved_level.md.

  python tools/savedlevel.py <file>     summary
"""
import struct, sys
MARK = 0xFEEDDEAD
POOLS = (("zombies", 0x168), ("plants", 0x14C), ("projectiles", 0x94), ("coins", 0xD8), ("mowers", 0x48), ("grid", 0xEC),
         ("systems", 0x2C), ("emitters", 0xB0), ("particles", 0xA0), ("animations", 0xA0), ("trails", 0xEC), ("attachments", 0x30C))
PARTS = (("0x150", 0x4C), ("0x154", 0x2C), ("0x158", 0x31C), ("seeds", 0x350), ("challenge", 0xBC), ("music", 0x4C))

def read(data, tracks):
    """tracks: animation type -> number of tracks (the file does not say how many pictures follow an animation)"""
    at = 0
    def num():
        nonlocal at
        v = struct.unpack_from("<i", data, at)[0]; at += 4; return v
    def block(size):
        nonlocal at
        n = num()
        if n != size: raise ValueError(f"block of {n} bytes at {at - 4:#x}, expected {size}")
        b = data[at:at + n]; at += n; return b
    mark, version, build = struct.unpack("<3I", block(12))
    if mark != MARK or version != 2: raise ValueError("not a saved level of version 2")
    out = {"build": build, "board": block(0x565C), "pools": {}, "links": []}
    for name, size in POOLS:
        free, used, live = num(), num(), num(); blob = block(size * used)
        recs = [blob[i * size:(i + 1) * size] for i in range(used)]
        id_at = size - 8 if name == "coins" else size - 4
        alive = [r for r in recs if struct.unpack_from("<I", r, id_at)[0] >> 16]
        if len(alive) != live: raise ValueError(f"{name}: {live} live by the header, {len(alive)} by the ids")
        out["pools"][name] = {"free": free, "records": recs, "alive": alive}
    for s in out["pools"]["systems"]["alive"]:
        link = {"system": num(), "emitters": []}; ids = [struct.unpack("<I", block(4))[0] for _ in range(num())]
        for i in ids:
            index, picture = num(), num(); link["emitters"].append((i, index, picture, [struct.unpack("<I", block(4))[0] for _ in range(num())]))
        out["links"].append(link)
    for a in out["pools"]["animations"]["alive"]:
        kind = num(); n = tracks(kind); out["links"].append({"animation": kind, "tracks": block(0x60 * n) if n else b"", "pictures": [num() for _ in range(n)]})
    for t in out["pools"]["trails"]["alive"]: out["links"].append({"trail": num()})
    out["parts"] = {name: block(size) for name, size in PARTS}
    if num() & 0xFFFFFFFF != MARK: raise ValueError("end mark missing")
    out["rest"] = len(data) - at; return out

if __name__ == "__main__":
    from world import animation
    s = read(open(sys.argv[1], "rb").read(), lambda k: len(animation(k)[1])); print({n: len(p["alive"]) for n, p in s["pools"].items()}, "left over:", s["rest"])
