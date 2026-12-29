#!/usr/bin/env python3
"""The observer's address list, and its log with names.

  python tools/probes.py              a small list for a first run: the functions the checks in tools/follow.py rest on, and the main steps
  python tools/probes.py documented   every documented function of the game's code
  python tools/probes.py all          every function of the game's code
  python tools/probes.py report       read observer.log: which of them were called, how often, and which were not
Left out: functions too short for a hook, and those that jump back into their own first five bytes, which the hook replaces.
"""
import csv, re, sys
from inventory import RE
from calls import MD
from survey import IMG, offset
BIN = RE.parent / "build/x86/bin/Release"
STEPS = [0x4577A0, 0x419190, 0x449F40, 0x4541D0, 0x4545E0, 0x454320, 0x4575C0, 0x411290, 0x4102A0, 0x40FF90, 0x53F850, 0x469550, 0x5462A0, 0x435DC0, 0x453FF0, 0x40C110]
rows = {int(r["address"], 16): r for r in csv.DictReader((RE / "functions.csv").open(encoding="utf-8")) if r["category"] == "game"}

def hookable(a):
    got = 0; size = int(rows[a]["size"])
    if size < 16: return False
    for x in MD.disasm(IMG[offset(a):offset(a) + size], a):
        if got < 5 and x.mnemonic in ("ret", "jmp") and x.address + x.size - a < 5: return False
        got = x.address + x.size - a
        if x.mnemonic[0] == "j" and re.fullmatch(r"0x[0-9a-f]+", x.op_str) and a < int(x.op_str, 16) < a + 5: return False
    return True

def write(which):
    from follow import Follower
    first = set(STEPS) | {a for v in Follower.CHECKS.values() for a in v}
    want = [a for a in rows if which == "all" or which == "documented" and rows[a]["status"] in ("documented", "observed") or which == "first" and a in first]
    use = [a for a in sorted(want) if hookable(a)]; left = [a for a in want if a not in set(use)]
    (BIN / "probes.txt").write_text("".join(f"{a:08x}\n" for a in use)); print(len(use), "addresses ->", BIN / "probes.txt")
    if left: print("left out:", *(f"{a:x}:{rows[a]['name']}" for a in left[:12]), "..." if len(left) > 12 else "")

def report():
    calls = {}
    for line in (BIN / "observer.log").read_text().splitlines():
        if m := re.fullmatch(r"calls ([0-9a-f]+) (-?\d+)", line): calls[int(m[1], 16)] = int(m[2]) & 0xFFFFFFFF
        else: print(line)
    for a, n in sorted(calls.items(), key=lambda x: -x[1]): print(f"{n:10} {a:x} {rows[a]['name'] if a in rows else '?'}")
    never = [int(l, 16) for l in (BIN / "probes.txt").read_text().split() if int(l, 16) not in calls]; print(len(never), "never called:", *(f"{a:x}:{rows[a]['name']}" for a in never if a in rows))

if __name__ == "__main__": report() if sys.argv[1:] == ["report"] else write(sys.argv[1] if len(sys.argv) > 1 else "first")
