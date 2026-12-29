#!/usr/bin/env python3
"""Decode compiled particles and trails with the program's own field tables (re/definitions.csv).

  python tools/compiled.py check    decode every file, compare with the readable ones
The comparison covers texts, names, whole numbers, flags, choices, list lengths and every
value written as one plain number. Values written as curves are decoded but only counted.
"""
import collections, re, struct, sys, zlib
import xml.etree.ElementTree as ET
from definitions import name, sizes, tables
from pak import entries
from survey import u32
TABLES = dict(tables()); SIZES = sizes(set(TABLES))
EMITTERS, TRAIL = 0x725944, 0x725430

def names(va):
    """A choice's or flag set's names: pairs of number and name."""
    out = {}
    while name(u32(va + 4)): out[name(u32(va + 4))] = u32(va); va += 8
    return out

def record_of(p):
    """A list's description points to a header (table, size, constructor)."""
    return u32(p), u32(p + 4)

class Reader:
    def __init__(self, data): self.d, self.at = data, 4
    def take(self, n):
        if self.at + n > len(self.d): raise ValueError("past the end")
        self.at += n; return self.d[self.at - n:self.at]
    def number(self): return struct.unpack("<I", self.take(4))[0]
    def text(self): return self.take(self.number()).decode("latin1")
    def fields(self, table, raw):
        out = {}
        for field, at, kind, more in TABLES[table]:
            if kind == 1: out[field] = struct.unpack_from("<i", raw, at)[0]
            elif kind == 2: out[field] = struct.unpack_from("<f", raw, at)[0]
            elif kind in (4, 8): out[field] = struct.unpack_from("<I", raw, at)[0]
            elif kind in (3, 9, 10): out[field] = self.text()
            elif kind == 7: out[field] = [struct.unpack("<fffII", self.take(20)) for _ in range(self.number())]
            elif kind == 6:
                count = struct.unpack_from("<I", raw, at + 4)[0]; sub, size = record_of(more)
                if self.number() != size: raise ValueError(f"record size of {field}")
                raws = [self.take(size) for _ in range(count)]
                out[field] = [self.fields(sub, r) for r in raws]
            else: raise ValueError(f"type {kind}")
        return out

def decode(blob, table):
    r = Reader(zlib.decompress(blob[8:])); out = r.fields(table, r.take(SIZES[table]))
    if r.at != len(r.d): raise ValueError(f"{len(r.d) - r.at} bytes left over")
    return out

def compare(rec, nodes, table, tally, where, bad):
    by = collections.defaultdict(list); flags = collections.Counter()
    kinds = {f.lower(): (f, k, m) for f, _, k, m in TABLES[table]}
    flag_field = next(((f, names(m)) for f, _, k, m in TABLES[table] if k == 8), None)
    for n in nodes:
        if flag_field and n.tag in flag_field[1]:
            tally["flag"] += 1
            if (rec[flag_field[0]] >> flag_field[1][n.tag] & 1) != int(n.text): bad.append((where, n.tag))
        elif n.tag.lower() in kinds: by[n.tag.lower()].append(n)
        else: tally["unknown tag " + n.tag] += 1
    for tag, ns in by.items():
        f, k, m = kinds[tag]; v = rec[f]; s = (ns[-1].text or "").strip()
        if k == 6:
            tally["list"] += 1
            if len(v) != len(ns): bad.append((where, f, len(v), len(ns))); continue
            for i, (a, b) in enumerate(zip(v, ns)): compare(a, list(b), record_of(m)[0], tally, f"{where}/{f}{i}", bad)
        elif k in (3, 9, 10): tally["text"] += 1; v.strip().lower() == s.lower() or bad.append((where, f))
        elif k == 1: tally["whole"] += 1; v == int(s) or bad.append((where, f, v, s))
        elif k == 4: tally["choice"] += 1; v == names(m).get(s) or bad.append((where, f, v, s))
        elif k == 7:
            if re.fullmatch(r"-?[\d.]+", s):
                tally["plain value"] += 1
                e = struct.unpack("<f", struct.pack("<f", float(s)))[0]
                (len(v) == 1 and abs(v[0][1] - e) < 1e-5 * max(1, abs(e)) and v[0][1] == v[0][2]) or bad.append((where, f, v[:2], s))
            else: tally["curve, not compared"] += 1

def check():
    files = {n.lower(): b for n, b, _ in entries()}; tally, bad, failed, done = collections.Counter(), [], [], 0
    for n in sorted(x for x in files if x.startswith("compiled\\particles")):
        table = TRAIL if n.endswith(".trail.compiled") else EMITTERS
        try: rec = decode(files[n], table); done += 1
        except Exception as e: failed.append((n.split("\\")[-1], repr(e))); continue
        text = re.sub(r"<\?xml.*?\?>", "", files[n[9:-9]].decode("latin1").lstrip("\xef\xbb\xbf"))
        try: nodes = list(ET.fromstring("<r>" + text + "</r>"))
        except ET.ParseError as e: failed.append((n.split("\\")[-1], f"readable file: {e}")); continue
        if len(nodes) == 1 and nodes[0].tag not in {f for f, *_ in TABLES[table]}: nodes = list(nodes[0])
        compare(rec, nodes, table, tally, n.split("\\")[-1], bad)
    print(done, "files decoded to the last byte;", len(failed), "problems", failed[:6]); print(dict(tally)); print(len(bad), "differences", bad[:12])
    return bool(failed or bad)

if __name__ == "__main__":
    if sys.argv[1:] != ["check"]: raise SystemExit(__doc__)
    sys.exit(check())
