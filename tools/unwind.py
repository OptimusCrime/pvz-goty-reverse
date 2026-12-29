#!/usr/bin/env python3
"""Tie the compiler's exception pieces to the function they clean up for: handler (pushed at that function's start) -> its table -> the steps.
Also takes over the names Ghidra gave to functions of the C runtime. Writes both to re/functions.csv.

  python tools/unwind.py [--dry]
"""
import bisect, collections, re, struct, sys
from calls import ROWS
from name import update
from survey import IMG, TEXT, TEXT_END, evidence_rows, offset, u32
starts = sorted(ROWS); owner = lambda a: starts[bisect.bisect_right(starts, a) - 1]
code = IMG[offset(TEXT):offset(TEXT) + TEXT_END - TEXT]; users = collections.defaultdict(set); marks = {}; count = collections.Counter()
for m in re.finditer(rb"\x68(?=(....))", code, re.S):
    v = struct.unpack("<I", m[1])[0]
    if 0x6A0000 <= v < TEXT_END: users[v].add(owner(TEXT + m.start()))
for a in starts:
    raw = IMG[offset(a):offset(a) + int(ROWS[a]["size"])]
    for m in re.finditer(rb"\xb8(....)\xe9", raw, re.S):  # mov eax, table; jmp __CxxFrameHandler
        table = struct.unpack("<I", m[1])[0]
        if u32(table) not in (0x19930520, 0x19930521, 0x19930522): continue
        of = {o for at in range(a, a + m.start() + 1) for o in users.get(at, ()) if o != a and o < 0x6D0000}
        if len(of) != 1: count["handlers without one owner"] += 1; continue
        of = of.pop(); marks[a] = "ExceptionHandler", f"for {of:x} {ROWS[of]['name'].split('_')[0]}"; count["handlers"] += 1
        n, first = u32(table + 4), u32(table + 8)
        for i in range(n if n < 5000 else 0):
            step = u32(first + 8 * i + 4)
            if step in ROWS: marks.setdefault(step, ("Unwind", f"step {i} of {of:x}")); count["steps"] += 1
for r in evidence_rows("list_procedures"):
    if not re.fullmatch(r"0x[0-9a-f]+", r["address"]): continue
    a, name = int(r["address"], 16), str(r.get("value"))
    if a in ROWS and a not in marks and ROWS[a]["status"] == "unknown" and ROWS[a]["category"] == "crt" and not re.match(r"(FUN|SUB|sub|thunk_FUN|Unwind|Catch)", name):
        marks[a] = "Crt", name; count["runtime names"] += 1
todo = [a for a in marks if ROWS[a]["status"] == "unknown" and ROWS[a]["category"] == "crt"]; print(dict(count), len(todo), "still unnamed ones get a class")
for a in todo[:3] + [a for a in todo if marks[a][0] == "Crt"][:12]: print(f"  {a:x}", *marks[a])
if "--dry" not in sys.argv: update([(a, f"{marks[a][0]}_{re.sub(r'[^A-Za-z0-9]+', '_', marks[a][1]).strip('_')[:60] + '_' if marks[a][0] == 'Crt' else ''}{a:x}", "classified", "", marks[a][1].replace(",", " ")[:100]) for a in todo])
