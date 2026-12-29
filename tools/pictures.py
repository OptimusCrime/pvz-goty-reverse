#!/usr/bin/env python3
"""Runs the generated loaders of all resource groups and compares what they ask for with the list in the archive: each name once, each into a variable of its own.

  python tools/pictures.py           checks, in numbers
  python tools/pictures.py write     also writes analysis/variables.csv (variable, name, kind, group), which dump.py reads
"""
import collections, csv, re, struct, sys
import xml.etree.ElementTree as ET
from framework_rules import machine, string, told
from pixel_rules import archive
from brief import IMG, MD, ROWS, offset
KIND = {0x40: "Image", 0x44: "Sound", 0x48: "Font"}; VARIABLES = range(0x72E000, 0x732000)
def listed():
    """Group to {name: kind}, from properties/resources.xml."""
    out = {}
    for group in ET.fromstring(next(iter(archive(lambda n, b: n.endswith("resources.xml")).values())).decode("latin1")).iter("Resources"):
        names = out.setdefault(group.get("id"), {}); start = ""
        for e in group:
            if e.tag == "SetDefaults": start = e.get("idprefix", "")
            elif e.tag in KIND.values(): names[start + e.get("id")] = e.tag
    return out
def loaded(group):
    """What the original asks for when this group is loaded: (name, kind, variable that got it), and its answer."""
    m = machine(); o, t = m.alloc(0x40), m.alloc(0x80); m.put(o, t); got = []
    before = m.read(VARIABLES[0], len(VARIABLES))
    def ask(kind):
        def act(x):
            pop, at = (8, 1) if kind == "Image" else (4, 0); got.append((told(x, x.arg(at)), kind)); n = 0x50000000 + len(got)
            if kind == "Image": x.put(x.arg(0), n); x.ret(x.arg(0), pop)
            else: x.ret(n, pop)
        return act
    for n, (k, kind) in enumerate(KIND.items()): m.put(t + k, 0x0EFF0800 + 16 * n); m.replace(0x0EFF0800 + 16 * n, ask(kind))
    m.replace(0x5BC1E0, lambda x: x.ret(x.u32(x.ecx))); m.replace(0x5BC080, lambda x: x.ret(0)); answer = m.call(0x47C7D0, o, m.text(group), limit=50_000_000) & 0xFF
    now = m.read(VARIABLES[0], len(VARIABLES)); where = collections.defaultdict(list)
    for i in range(0, len(now), 4):
        v = struct.unpack_from("<I", now, i)[0]
        if 0x50000000 < v <= 0x50000000 + len(got): where[v - 0x50000001].append(VARIABLES[0] + i)
    return [(name, kind, where[i]) for i, (name, kind) in enumerate(got)], answer
def unused(rows):
    """Names whose variable no code outside the loaders and no table but the full one (0x725990) mentions, whose text no other code mentions, and that no definition file names."""
    import zlib
    var = {v: n for v, n, _, _ in rows}; loaders = [(a, a + int(r["size"])) for a, r in ROWS.items() if r["name"].startswith("Resources_Load_")]; used = set(); texts = {}
    code = IMG[offset(0x401000):offset(0x6D4000)]; data = IMG[offset(0x6D5000):offset(0x72CFFC)]
    for n in var.values(): at = data.find(b"\0" + n.encode() + b"\0"); texts[0x6D5001 + at if at >= 0 else -1] = n
    for i in range(len(code) - 3):
        v = int.from_bytes(code[i:i + 4], "little")
        if (v in var or v in texts) and not any(a <= 0x401000 + i < b for a, b in loaders): used.add(var.get(v) or texts[v])
    for i in range(0, len(data) - 3, 4):
        v = int.from_bytes(data[i:i + 4], "little"); a = 0x6D5000 + i
        if v in var and not 0x725990 <= a < 0x725990 + 4 * len(var): used.add(var[v])
    for n, d in archive(lambda n, b: n.startswith("compiled")).items(): used |= {x.decode() for x in re.findall(rb"(?:IMAGE|SOUND)_[A-Z0-9_]+", zlib.decompress(d[8:]) if d[:4] == b"\xd4\xfe\xad\xde" else d)}
    return [r for r in rows if r[1] not in used]
if __name__ == "__main__":
    groups = listed(); rows = []; seen = collections.Counter()
    for g, names in groups.items():
        got, answer = loaded(g); ask = [n for n, _, _ in got]; good = set(ask) == set(names) and len(ask) == len(set(ask)) and all(names[n] == k for n, k, _ in got if n in names) and all(len(w) == 1 for _, _, w in got)
        if not good: print(f"group {g}: list {len(names)}, asked {len(ask)}, answer {answer}; only listed {sorted(set(names) - set(ask))[:3]}, only asked {sorted(set(ask) - set(names))[:3]}, variables {collections.Counter(len(w) for _, _, w in got)}")
        seen["groups"] += 1; seen["right"] += good and answer == 1; seen["names"] += len(ask); rows += [(w[0], n, k, g) for n, k, w in got if w]
    shared = [v for v, c in collections.Counter(r[0] for r in rows).items() if c > 1]
    print(f"{seen['groups']} groups, {seen['right']} as listed: {seen['names']} names, {len(rows)} variables, {len(shared)} shared; unknown group: answer {loaded('NoSuch')[1]}")
    if "write" in sys.argv:
        with open("analysis/variables.csv", "w", newline="", encoding="utf-8") as f: csv.writer(f).writerows([("variable", "name", "kind", "group"), *((hex(v), *r) for v, *r in sorted(rows))])
    lost = unused(rows); print(f"loaded but used nowhere: {len(lost)}: " + ", ".join(f"{k} {c}" for k, c in sorted(collections.Counter(f"{k} in {g}" for _, _, k, g in lost).items())))
    if "unused" in sys.argv: print(*(n for _, n, _, _ in lost), sep="\n")
    print("PASS" if seen["right"] == seen["groups"] and not shared else "DIFFERENT")
