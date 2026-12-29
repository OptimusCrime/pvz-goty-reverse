#!/usr/bin/env python3
"""Copy the game image embedded in the wrapper to analysis/ for static analysis.

Input is only read. The result has a .bin name on purpose: it is a data file for
the disassembler, not a way to start the game without its wrapper.
"""
import hashlib, math, collections, pathlib, struct
ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "Plants Vs Zombies" / "PlantsVsZombies.exe"
TARGET = ROOT / "analysis" / "game_image.bin"
SHA256 = "868f8e2bab0d6a7ef8afc4c5960c608eccef82bd086bd6e0c0e2670199a5ca45"
OFFSET = 0x1A71A2

def main():
    data = SOURCE.read_bytes()
    if hashlib.sha256(data).hexdigest() != SHA256:
        raise SystemExit("unexpected build of PlantsVsZombies.exe")
    img = data[OFFSET:]
    pe = struct.unpack_from("<I", img, 0x3C)[0]
    count, stamp = struct.unpack_from("<HI", img, pe + 6)
    optsize = struct.unpack_from("<H", img, pe + 20)[0]
    opt = pe + 24
    entry, = struct.unpack_from("<I", img, opt + 16)
    base, = struct.unpack_from("<I", img, opt + 28)
    print(f"timestamp {stamp:#x} linker {img[opt+2]}.{img[opt+3]} base {base:#x} entry {base+entry:#x}")
    end = 0
    for i in range(count):
        o = opt + optsize + 40 * i
        vs, va, rs, rp = struct.unpack_from("<4I", img, o + 8)
        body = img[rp:rp + rs]
        ent = -sum(v/len(body)*math.log2(v/len(body)) for v in collections.Counter(body).values()) if body else 0
        print(f"{img[o:o+8].rstrip(bytes(1)).decode():8} va {base+va:#x} vsize {vs:#x} raw {rp:#x}+{rs:#x} entropy {ent:.2f}")
        end = max(end, rp + rs)
        if va <= entry < va + vs:
            print("  entry bytes", img[rp+entry-va:rp+entry-va+24].hex(" "))
    print(f"image {end:#x} bytes, {len(img)-end:#x} bytes follow it")
    TARGET.parent.mkdir(exist_ok=True)
    TARGET.write_bytes(img[:end])
    print("wrote", TARGET, hashlib.sha256(img[:end]).hexdigest())

if __name__ == "__main__":
    main()
