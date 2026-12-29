#!/usr/bin/env python3
"""Which conditions of the original's code have the emulator tests ever seen go both ways?

  python tools/coverage.py record [tool ...]   run the tools (default: all that check_all.py compares, and the level runs), note every way taken
  python tools/coverage.py                     totals, by note; renews re/coverage.csv
  python tools/coverage.py list [note.md ...]  functions with the most conditions seen one way only or never
  python tools/coverage.py show <address ...>  the conditions of a function that were not seen both ways
While writing a test: PVZ_COVER=<empty folder> python tools/<test>.py, then the same variable with show or list: what the test adds.
A condition is a conditional jump. "One way" means the tests never made it come out the other way: a place where a note may lack a
condition. Seen is not the same as checked: a test may run through code without looking at what it did.
"""
import collections, csv, os, pathlib, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from brief import MD, ROWS, IMG, offset
from survey import BASE, ROOT
from ways import ENTERED, JUMPED, LIB, WENT_ON, build, merge
STORE = ROOT / "analysis/coverage"; OUT = ROOT / "re/coverage.csv"
EXTRA = ["check_waves.py", "check_emulated.py", "check_saved_level.py", "check_levels.py", "follow.py --test", "follow_all.py plants 3000"]
JCC = {"jo", "jno", "jb", "jae", "je", "jne", "jbe", "ja", "js", "jns", "jp", "jnp", "jl", "jge", "jle", "jg", "jecxz"}

def record(tools):
    from check_all import LONG, PRINTED
    if not LIB.exists(): build()
    STORE.mkdir(parents=True, exist_ok=True); env = {**os.environ, "PVZ_COVER": str(STORE), "PYTHONIOENCODING": "utf-8"}
    def one(c):
        t = time.time(); p = subprocess.run([sys.executable, *("tools/" + c).split()], cwd=ROOT, env=env, capture_output=True); print(f"{c}: {'done' if p.returncode == 0 else 'ended with ' + str(p.returncode)}, {time.time() - t:.0f} s", flush=True)
    with ThreadPoolExecutor(4) as pool: list(pool.map(one, tools or sorted((t + ".py" for t in PRINTED), key=lambda t: t[:-3] not in LONG)))
    if not tools:
        with ThreadPoolExecutor(2) as pool: list(pool.map(one, EXTRA))
    merge(STORE)
def ways():
    """What was recorded, and what the folder in PVZ_COVER adds to it."""
    seen = merge(STORE); more = os.environ.get("PVZ_COVER")
    return bytes(a | b for a, b in zip(seen, merge(pathlib.Path(more)))) if more else seen
def conditions(a):
    """(address, instruction before it and itself as text, where it jumps, what follows)"""
    n = int(ROWS[a]["size"]); o = offset(a); out = []; before = None
    for i in MD.disasm(IMG[o:o + n], a):
        if i.mnemonic in JCC and i.op_str.startswith("0x"): out.append((i.address, before, i.mnemonic, int(i.op_str, 16), i.address + i.size))
        before = f"{i.mnemonic} {i.op_str}".replace("dword ptr ", "").replace("byte ptr ", "b")
    return out
def judge(a, seen):
    """per condition: which of (jumps, goes on) was seen"""
    return [(c, bool(seen[c[4] - BASE] & JUMPED), bool(seen[c[4] - BASE] & WENT_ON)) for c in conditions(a)]
def table():
    seen = ways(); rows = []
    for a, r in ROWS.items():
        if r["category"] not in ("game", "framework"): continue
        j = judge(a, seen); both = sum(x and y for _, x, y in j); one = sum(x != y for _, x, y in j)
        rows.append(dict(address=f"0x{a:08x}", name=r["name"], category=r["category"], doc=r["doc"], run=int(bool(seen[a - BASE] & ENTERED)), conditions=len(j), both=both, one=one, never=len(j) - both - one))
    return rows

if __name__ == "__main__":
    args = sys.argv[1:]
    if args[:1] == ["record"]: record(args[1:]); args = []
    if args[:1] == ["show"]:
        seen = ways()
        for t in args[1:]:
            a = int(t, 16); print(f"{a:#x} {ROWS[a]['name']} ({ROWS[a]['doc']})")
            for (at, before, how, to, on), x, y in judge(a, seen):
                if not (x and y): print(f"  +{at - a:x} {before}; {how} +{to - a:x}: {'never reached' if not x and not y else 'always jumps' if x else 'never jumps'}")
        sys.exit()
    rows = table()
    if args[:1] == ["list"]:
        pick = [r for r in rows if r["one"] + r["never"] and (not args[1:] or any(d in r["doc"] for d in args[1:]))]
        for r in sorted(pick, key=lambda r: -r["one"] - r["never"])[:60]: print(r["address"], r["name"], r["doc"], f"{r['conditions']} conditions, {r['both']} both ways, {r['one']} one way, {r['never']} never", "" if r["run"] else "NOT RUN")
        sys.exit()
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        w = csv.DictWriter(f, rows[0].keys(), lineterminator="\n"); w.writeheader(); w.writerows(rows)
    for kind in ("game", "framework"):
        k = [r for r in rows if r["category"] == kind]; n = sum(r["conditions"] for r in k)
        print(f"{kind}: {sum(r['run'] for r in k)} of {len(k)} functions run; {n} conditions, both ways {sum(r['both'] for r in k) / n:.1%}, one way {sum(r['one'] for r in k) / n:.1%}, never {sum(r['never'] for r in k) / n:.1%}")
    notes = collections.defaultdict(lambda: [0, 0, 0])
    for r in rows:
        if r["category"] == "game": n = notes[r["doc"].split("#")[0]]; n[0] += r["conditions"]; n[1] += r["both"]; n[2] += r["one"]
    for d, (n, b, o) in sorted(notes.items(), key=lambda t: t[1][1] - t[1][0]):
        if n: print(f"{d}: {n} conditions, {b / n:.0%} both ways, {o / n:.0%} one way")
