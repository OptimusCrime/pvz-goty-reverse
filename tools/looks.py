#!/usr/bin/env python3
"""Compares what two runs of the same recording kept of each update (--look of tools/session.py and tools/play_recording.py): level, its mode's part, zombies, plants, mowers, field by field.

  python tools/looks.py <one.look> <other.look> [lines]
The names come from the offsets that src/pvzre/game/records.h has beside its fields. Addresses differ from run to run; whatever looks like one in both is left out.
"""
import pathlib, re, struct, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent; HEADER = (ROOT / "src/pvzre/game/records.h").read_text(encoding="utf-8")
def fields(record):
    body = re.search(rf"^struct {record}\b[^;{{]*\{{(.*?)^\}};", HEADER, re.S | re.M)[1]
    return sorted((int(m[2], 16), m[1], "float" in m[0]) for m in re.finditer(r"^\s*[\w:<>*\s,]+?[\s*&](\w+)(?:\[[^;]*)?;\s*// (0x[0-9a-f]+)", body, re.M))
BOARD, CHALLENGE, PARTS = 0x57D8, 0xBC, ("Zombie", "Plant", "Mower")  # sizes as records.h asserts them
def frames(data, board, challenge):
    at, out = 0, {}
    while at + 4 <= len(data):
        update, = struct.unpack_from("<I", data, at); at += 4; parts = [("Board", 0, data[at:at + board])]; at += board; parts.append(("Challenge", 0, data[at:at + challenge])); at += challenge
        for kind in PARTS:
            count, size = struct.unpack_from("<II", data, at); at += 8; parts += [(kind, i, data[at + i * size:at + (i + 1) * size]) for i in range(count)]; at += count * size
        out[update] = parts
    return out
def is_address(a, b): return all(0x200000 <= v < 0x80000000 and v & 3 == 0 for v in (a, b)) and abs(a - b) > 0x100
def shown(v, real): return f"{struct.unpack('<f', struct.pack('<I', v))[0]!r} ({v:08x})" if real else f"{v} ({v:x})"
def main():
    a, b = (frames(pathlib.Path(p).read_bytes(), BOARD, CHALLENGE) for p in sys.argv[1:3]); most = int(sys.argv[3]) if len(sys.argv) > 3 else 40; told = 0; names = {k: fields(k) for k in ("Board", "Challenge", *PARTS)}
    for update in sorted(set(a) & set(b)):
        if len(a[update]) != len(b[update]): print(f"update {update}: {len(a[update])} and {len(b[update])} records"); told += 1
        for (kind, i, x), (_, _, y) in zip(a[update], b[update]):
            for at in range(0, min(len(x), len(y)) - 3, 4):
                v, w = (struct.unpack_from("<I", r, at)[0] for r in (x, y))
                if v == w or is_address(v, w): continue
                known = [f for f in names[kind] if f[0] <= at]; name, real = (f"{known[-1][1]}+{at - known[-1][0]:x}" if at > known[-1][0] else known[-1][1], known[-1][2]) if known else ("?", False)
                print(f"update {update}: {kind} {i} {at:#x} {name}: {shown(v, real)}, {shown(w, real)}"); told += 1
                if told >= most: return 1
    if not told: print(f"{len(set(a) & set(b))} updates, no difference")
    return bool(told)
if __name__ == "__main__": sys.exit(main())
