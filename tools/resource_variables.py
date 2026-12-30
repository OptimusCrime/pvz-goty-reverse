#!/usr/bin/env python3
"""Writes src/pvzre/game/definitions/resource_variables.cpp: which variable of the program each entry of a group of the resource list belongs to, read from the original's 30 generated functions.
Only addresses: the names stay where they are, in the original."""
import csv, pathlib, sys
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from survey import IMG, offset
ROOT = pathlib.Path(__file__).resolve().parent.parent; OUT = ROOT / "src/pvzre/game/definitions/resource_variables.cpp"; START = "Resources_Load_"

def groups():
    """name -> [(address of the entry's name, address of its variable)] in the order in which they are asked for."""
    md = Cs(CS_ARCH_X86, CS_MODE_32); out = {}
    for r in csv.DictReader((ROOT / "re/functions.csv").open(encoding="utf-8")):
        if not r["name"].startswith(START): continue
        a = int(r["address"], 16); name = 0; pairs = out.setdefault(r["name"][len(START):], [])
        for y in md.disasm(IMG[offset(a):offset(a) + int(r["size"])], a):
            if y.mnemonic == "push" and y.op_str.startswith("0x") and 0x6D6000 <= int(y.op_str, 16) < 0x71F000: name = int(y.op_str, 16)
            if y.mnemonic == "mov" and y.op_str.startswith("dword ptr [0x72"): pairs.append((name, int(y.op_str[11:19], 16)))
    return out
def main():
    lines = ["// Which variable of the program each entry of a group belongs to. Written by tools/resource_variables.py: do not change by hand.", '#include "game/definitions/resource_groups.h"', "", "namespace pvzre {", "namespace definitions {", "namespace variables {"]
    for group, pairs in groups().items():
        if not pairs: continue
        lines.append(f"const ResourceVariable k{group}[{len(pairs)}] = {{"); lines += ["    " + " ".join(f"{{{n:#x}, {v:#x}}}," for n, v in pairs[i:i + 8]) for i in range(0, len(pairs), 8)]; lines.append("};")
    OUT.write_text("\n".join([*lines, "}  // namespace variables", "}  // namespace definitions", "}  // namespace pvzre", ""]), encoding="utf-8", newline="\n")
    print(f"{sum(map(len, groups().values()))} entries of {len(groups())} groups")
if __name__ == "__main__": sys.exit(main())
