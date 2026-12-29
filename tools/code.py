#!/usr/bin/env python3
"""The original's instructions of one function in full, for rewriting it: every ret, every fnstsw, blocks marked, calls and variables by name, constants with their value.

  python tools/code.py <name or address> ...        dump.py is the shorter form for reading
"""
import csv, re, struct, sys
from brief import MD, IMG, ROWS, offset
NAMES = {r["name"]: a for a, r in ROWS.items()}
def constant(kind, a):
    o = offset(a); q = kind == "qword"; return struct.unpack("<d" if q else "<f", IMG[o:o + (8 if q else 4)])[0]
def show(a):
    n = int(ROWS[a]["size"]); lines = list(MD.disasm(IMG[offset(a):offset(a) + n], a)); targets = {int(y.op_str, 16) for y in lines if y.mnemonic.startswith("j") and y.op_str.startswith("0x")}; r = ROWS[a]
    print(f"## {a:#x} {r['name']}, {n} bytes, {r['doc']}: {r['notes']}")
    for y in lines:
        text = y.op_str.replace("dword ptr ", "").replace("byte ptr ", "b").replace("word ptr ", "w")
        if y.mnemonic in ("call", "jmp") and y.op_str.startswith("0x") and int(y.op_str, 16) in ROWS: text = ROWS[int(y.op_str, 16)]["name"] + f" ({y.op_str})"
        if y.mnemonic.startswith("f") and not y.mnemonic.startswith("fi") and (m := re.search(r"(dword|qword) ptr \[(0x[0-9a-f]+)\]", y.op_str)) and 0x6D5000 <= int(m[2], 16) < 0x71F000: text += f"   = {constant(m[1], int(m[2], 16))!r}"
        print(("\n" if y.address in targets else "") + f"{y.address:x} {y.mnemonic} {text}")
    print()
if __name__ == "__main__":
    for w in sys.argv[1:]: show(NAMES[w] if w in NAMES else int(w, 16))
