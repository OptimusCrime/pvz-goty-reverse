#!/usr/bin/env python3
"""Decode compiled particles and trails with the program's own field tables (re/definitions.csv).

  python tools/compiled.py check    decode every file, compare with the readable ones
The comparison covers texts, names, whole numbers, flags, choices, list lengths and every
value over time: its keys (time, low, high) and which number stands for which curve name.
"""
import collections, re, struct, sys, zlib
import xml.etree.ElementTree as ET
from definitions import name, sizes, tables
from pak import entries
from survey import u32
TABLES = dict(tables()); SIZES = sizes(set(TABLES))
CURVE_NUMBERS = collections.defaultdict(set)  # curve name -> numbers seen in the compiled files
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

def leading(token):
    """Like the original reader: the number a word starts with; one file has '.3.8', which it read as .3."""
    return float(re.match(r"-?(?:\d+\.?\d*|\.\d+)", token).group())

def parse_curve(text):
    """The written form: keys of 'value' or '[low curve high]', each with an optional ',time in percent',
    and an optional curve name between keys. Times not given are spread evenly between their neighbours."""
    keys = []
    for part in re.finditer(r"\[([^\]]*)\](?:,([-\d.]+))?|(-?[\d.]+)(?:,([-\d.]+))?|([A-Za-z]+)", text):
        inner, time_a, single, time_b, word = part.groups()
        if word: keys[-1][3] = word; continue
        time = time_a or time_b; time = float(time) / 100 if time else None
        if single is not None: keys.append([time, float(single), float(single), "Linear", "Linear"]); continue
        bits = inner.split(); numbers = [leading(b) for b in bits if not b[0].isalpha()]; words = [b for b in bits if b[0].isalpha()]
        keys.append([time, numbers[0], numbers[-1], "Linear", words[0] if words else "Linear" if len(numbers) > 1 else "Constant"])
    if keys[0][0] is None: keys[0][0] = 0.0
    if keys[-1][0] is None: keys[-1][0] = 1.0
    i = 0
    while i < len(keys):
        if keys[i][0] is None:
            j = next(k for k in range(i, len(keys)) if keys[k][0] is not None); start = keys[i - 1][0]
            for k in range(i, j): keys[k][0] = start + (keys[j][0] - start) * (k - i + 1) / (j - i + 1)
            i = j
        i += 1
    return keys

def same_curve(text, stored, seen):
    keys = parse_curve(text)
    if len(keys) != len(stored): return False
    for k, s in zip(keys, stored):
        if any(abs(a - b) > 1e-5 * max(1, abs(a)) for a, b in zip(k[:3], s[:3])): return False
        for word, number in ((k[3], s[3]), (k[4], s[4])): seen[word].add(number)
    return True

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
            else: tally["curve"] += 1; same_curve(s, v, CURVE_NUMBERS) or bad.append((where, f, s, [tuple(round(x, 4) for x in q) for q in v]))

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
    print("curve numbers", {k: sorted(v) for k, v in CURVE_NUMBERS.items()})
    return bool(failed or bad or any(len(v) > 1 for v in CURVE_NUMBERS.values()))

if __name__ == "__main__":
    if sys.argv[1:] != ["check"]: raise SystemExit(__doc__)
    sys.exit(check())
