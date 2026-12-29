#!/usr/bin/env python3
"""Check the notes against the function list: links, addresses in the code, function names and csv files mentioned.

  python tools/check_notes.py
"""
import bisect, csv, glob, os, re, sys
F = {int(r["address"], 16): r for r in csv.DictReader(open("re/functions.csv", encoding="utf-8"))}; STARTS = sorted(F); NAMES = {r["name"] for r in F.values()}
LAST = max(STARTS); FAMILIES = {n.split("_")[0] for n in NAMES if "_" in n} - {"sub"}; bad = 0; seen = 0

def inside(a):
    i = bisect.bisect_right(STARTS, a) - 1; return i >= 0 and a < STARTS[i] + int(F[STARTS[i]]["size"])
def report(path, n, what): global bad; bad += 1; print(f"{path}:{n}: {what}")

for path in sorted(glob.glob("re/*.md")) + ["LOGBOOK.md", "CLAUDE.md"]:
    path = path.replace("\\", "/")
    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        for link in re.findall(r"\]\(([^)#]+)\)", line):
            if "://" not in link and not os.path.exists(os.path.join(os.path.dirname(path), link)): report(path, n, f"no file {link}")
        for name in re.findall(r"`((?:re|tools|docs)/[\w./]+)`", line):
            if not os.path.exists(name): report(path, n, f"no file {name}")
        for a in re.findall(r"0x([0-9a-f]{6})\b", line):
            a = int(a, 16); seen += 1
            if 0x401000 <= a <= LAST and a not in F and not inside(a): report(path, n, f"{a:#x} is in no function")
        for name in re.findall(r"\b([A-Z]\w+_[A-Z]\w+)\b", line):
            if name.split("_")[0] in FAMILIES and name not in NAMES and not name.isupper(): report(path, n, f"no function is called {name}")
for a, r in F.items():
    if r["status"] in ("documented", "observed") and not os.path.exists(r["doc"].split("#")[0]): report("re/functions.csv", f"{a:#x}", f"no note {r['doc']}")
sys.path.insert(0, "tools"); from follow import Follower; from probes import STEPS  # what follower and observer name must be starts of functions
for what, functions in [("STEPS in probes.py", STEPS), *Follower.CHECKS.items()]:
    for f in functions:
        if f not in F: report("tools", f"{f:#x}", f"no function starts here: {what}")
print(f"{seen} addresses looked at,", "ok" if not bad else f"{bad} to look at"); sys.exit(bool(bad))
