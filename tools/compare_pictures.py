#!/usr/bin/env python3
"""Compares what two builds of the program of its own have drawn while they played the same recording back, point by point.

  python tools/play_recording.py <name> --pictures      once for each build (PVZRE_OWN_BUILD)
  python tools/compare_pictures.py <build> <other build> [name ...] [--png=<update>]
--png writes that picture of both builds, and where they differ, as png beside the second. All of them show the game: they stay in analysis/.
"""
import pathlib, struct, sys
from scene import png
PICTURES = pathlib.Path(__file__).resolve().parent.parent / "analysis/drawn"
HEADS = 54

def read(path): data = path.read_bytes(); width, height = struct.unpack_from("<ii", data, 18); return width, -height, data[HEADS:]
def difference(a, b):
    """The largest difference of a colour at every point, as far as the lines differ: {(x, y): difference}."""
    width, height, first = a; second = b[2]; off = {}
    for y in range(height):
        at = y * width * 4; one, two = first[at:at + width * 4], second[at:at + width * 4]
        if one != two: off |= {(x, y): most for x in range(width) if (most := max(abs(p - q) for p, q in zip(one[4 * x:4 * x + 3], two[4 * x:4 * x + 3])))}
    return off
def compared(first, second):
    """The names of the pictures that both have, and in words what differs."""
    names = sorted({p.stem for p in first.glob("*.bmp")} & {p.stem for p in second.glob("*.bmp")}, key=int); different = []
    for name in names:
        a, b = read(first / f"{name}.bmp"), read(second / f"{name}.bmp")
        if a[:2] != b[:2]: different.append(f"{name}: {a[:2]} and {b[:2]} large"); continue
        if off := difference(a, b): xs, ys = zip(*off); different.append(f"{name}: {len(off)} points, by up to {max(off.values())}; x {min(xs)} to {max(xs)}, y {min(ys)} to {max(ys)}")
    return names, different
def shown(first, second, name):
    a, b = read(first / f"{name}.bmp"), read(second / f"{name}.bmp"); off = difference(a, b); marks = bytearray(len(a[2]))
    for (x, y), most in off.items(): marks[4 * (y * a[0] + x):4 * (y * a[0] + x) + 3] = bytes([min(255, 64 + most * 4)] * 3)
    for what, data in (("first", a[2]), ("second", b[2]), ("off", bytes(marks))): png(second / f"{name}.{what}.png", a[0], a[1], data)
    print(second / f"{name}.second.png")

def main():
    words = [a for a in sys.argv[1:] if not a.startswith("--")]; one = next((a.split("=")[1] for a in sys.argv if a.startswith("--png=")), None)
    if len(words) < 2: print(__doc__); return 2
    first, second = PICTURES / words[0], PICTURES / words[1]; good = True
    for name in words[2:] or sorted(p.name for p in first.iterdir() if (second / p.name).is_dir()):
        if one: shown(first / name, second / name, one); continue
        names, different = compared(first / name, second / name); good &= bool(names) and not different
        print("\n       ".join([f"{'ok  ' if names and not different else 'FAIL'} {name}: {len(names)} pictures, {len(different)} different", *different[:8]]))
    return int(not good)
if __name__ == "__main__": sys.exit(main())
