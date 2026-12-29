#!/usr/bin/env python3
"""Calls of a function in code order, with the `this` expression where it is plain.

  python tools/calls.py <address> [depth]
"""
import csv, sys
import capstone
from inventory import table
from survey import IMG, offset
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
ROWS = {int(r["address"], 16): r for r in table("functions.csv")}

def walk(a, depth, indent=0, seen=None):
    seen = seen if seen is not None else set()
    seen.add(a)
    this = ""
    for i in MD.disasm(IMG[offset(a):offset(a) + int(ROWS[a]["size"])], a):
        if i.mnemonic in ("mov", "lea") and i.op_str.startswith("ecx, "): this = i.op_str[5:]
        if i.mnemonic in ("call", "jmp") and i.op_str.startswith("0x"):
            t = int(i.op_str, 16)
            if t in ROWS and t != a:
                print(f"{'  ' * indent}{i.address:x} {i.mnemonic} {ROWS[t]['name']} size {ROWS[t]['size']} this={this}")
                if depth > 1 and t not in seen and ROWS[t]["category"] == "game": walk(t, depth - 1, indent + 1, seen)
            this = ""

if __name__ == "__main__":
    walk(int(sys.argv[1], 16), int(sys.argv[2]) if len(sys.argv) > 2 else 1)
