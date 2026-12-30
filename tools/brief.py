#!/usr/bin/env python3
"""Short facts about functions, to see what they are for without reading them: callers, callees, texts, fields, constants.

  python tools/brief.py <address> [...]
Known names are shown; texts are only printed, never stored.
"""
import collections, csv, json, os, pathlib, re, sys
from calls import MD, ROWS
from survey import IMG, offset
RE = pathlib.Path(__file__).resolve().parent.parent / "re"
CALLS = {int(a, 16): t for a, t in json.load(open("analysis/calls.json")).items()}
UP = collections.defaultdict(list)
for a, t in CALLS.items():
    for x in t: UP[x].append(a)
KNOWN = {0x918: "app.mode", 0x91C: "app.state", 0x868: "app.board", 0x94C: "app.player", 0x940: "app.effects", 0x95C: "app.music", 0x874: "app.0x874", 0x5564: "scene", 0x5568: "level", 0x5578: "sun", 0x557C: "waves", 0x5594: "wave", 0x55B4: "countdown", 0x178: "board.challenge", 0x174: "board.intro", 0x148: "board.0x148", 0x9E5: "sound off", 0x884: "app.sounds"}
def by_copy():
    """For the tools that go by the kind of a container's copy (Map_Erase_5c6560): the names say that kind again, not what our source calls it (re/container_copies.csv)."""
    for r in csv.DictReader((RE / "container_copies.csv").read_text(encoding="utf-8").splitlines()): ROWS[int(r["address"], 16)]["name"] = r["copy"]
def name(a): r = ROWS.get(a); return f"{a:x}" + (":" + r["name"] if r and not r["name"].startswith("sub_") else "")
def text(v):
    try: o = offset(v)
    except Exception: return None
    if not o or not 0 < o < len(IMG): return None
    e = IMG.find(b"\0", o, o + 80); s = IMG[o:e] if e > 0 else b""
    return s.decode("latin1") if len(s) > 2 and all(32 <= c < 127 for c in s) else None
def brief(a):
    r = ROWS[a]; fields, consts, texts, globs, virt = (collections.Counter() for _ in range(5))
    for i in MD.disasm(IMG[offset(a):offset(a) + int(r["size"])], a):
        for d in re.findall(r"\[(?!esp|ebp - )[a-z]{3}[^\]]*?\+ (0x[0-9a-f]+)\]", i.op_str): fields[int(d, 16)] += 1
        for d in re.findall(r"\[(0x7[0-9a-f]{5})\]", i.op_str): globs[int(d, 16)] += 1
        for d in re.findall(r"(?<![+\[*-] )(?<!\[)\b(0x[0-9a-f]+)\b(?!\])", i.op_str):
            v = int(d, 16)
            if 0x6D5000 <= v < 0x760000:
                s = text(v)
                if s: texts[s] += 1
            elif i.mnemonic == "cmp" and v < 0x10000: consts[v] += 1
        if i.mnemonic == "call" and "[" in i.op_str or i.mnemonic == "call" and not i.op_str.startswith("0x"): virt[i.op_str] += 1
    print(f"{name(a)} size {r['size']} {r['status']} {r['notes'][:80]}\n  from", " ".join(name(x) for x in UP[a][:7]), "\n  calls", " ".join(dict.fromkeys(name(x) for x in CALLS.get(a, [])[:60])))
    top = lambda c, n, f: " ".join(f"{f(k)}{'*' + str(v) if v > 1 else ''}" for k, v in c.most_common(n))
    if fields: print("  fields", top(fields, 22, lambda k: KNOWN.get(k, hex(k))))
    if consts: print("  compares", top(consts, 18, hex))
    if globs: print("  globals", top(globs, 10, hex))
    if texts: print("  texts", " | ".join(s[:60] for s, _ in texts.most_common(14)))
if __name__ == "__main__":
    for a in sys.argv[1:]: brief(int(a, 16))
