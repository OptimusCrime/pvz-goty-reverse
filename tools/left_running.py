#!/usr/bin/env python3
"""What of the original's code still runs when all our functions stand in its place? A level in the emulator, each entered function of the original counted.

  python tools/left_running.py [level or modeN] [updates] [original]     for the program of our own (docs/own_program.md): what it lists must be ours before the original's code can go; original = without ours, to see that it counts
"""
import bisect, collections, csv, pathlib, sys
from unicorn import UC_HOOK_BLOCK
from play_both import prepare
ROOT = pathlib.Path(__file__).resolve().parent.parent
CODE, CODE_END = 0x401000, 0x6D5000

def main():
    words = [a for a in sys.argv[1:] if a != "original"]; what = words[0] if words else "1"; updates = int(words[1]) if len(words) > 1 else 300
    rows = sorted((int(r["address"], 16), r["name"], r["group"]) for r in csv.DictReader(open(ROOT / "re/functions.csv", encoding="utf-8"))); starts = [r[0] for r in rows]
    m = prepare(("mode", int(what[4:])) if what.startswith("mode") else int(what), "original" not in sys.argv); seen = collections.Counter(); callers = {}
    def block(u, at, size, data):
        i = bisect.bisect_right(starts, at) - 1
        if starts[i] == at and m.read(at, 1) != b"\xe9": seen[at] += 1; at in callers or callers.__setitem__(at, m.u32(m.esp))
    m.u.hook_add(UC_HOOK_BLOCK, block, None, CODE, CODE_END); m.u.ctl_flush_tb(); m.step(updates)
    for at, n in seen.most_common():
        _, name, group = rows[bisect.bisect_right(starts, at) - 1]; back = callers[at]; who = rows[bisect.bisect_right(starts, back) - 1][1] if CODE <= back < CODE_END else "ours"
        print(f"{at:#x} {name:40} {n:8,} from {who:36} {group}")
    print(f"{len(seen)} functions of the original in {updates} updates of {what}")
if __name__ == "__main__": main()
