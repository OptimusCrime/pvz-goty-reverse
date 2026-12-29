#!/usr/bin/env python3
"""Print a function's instructions with the names of what it calls.  python tools/show.py 0x465d50 [first count]"""
import sys
from calls import MD, ROWS
from survey import IMG, offset
def lines(a, first=0, count=400):
    for i in list(MD.disasm(IMG[offset(a):offset(a) + int(ROWS[a]["size"])], a))[first:first + count]:
        n = int(i.op_str, 16) if i.mnemonic in ("call", "jmp") and i.op_str.startswith("0x") else 0
        yield f"{i.address & 0xffffff:x} {i.mnemonic} {i.op_str}" + (f" <{ROWS[n]['name']}>" if n in ROWS and not ROWS[n]["name"].startswith("sub_") else "")
if __name__ == "__main__":
    a = int(sys.argv[1], 16); print(ROWS[a]["name"], ROWS[a]["size"], ROWS[a]["status"]); print("; ".join(lines(a, *map(int, sys.argv[2:4]))))
