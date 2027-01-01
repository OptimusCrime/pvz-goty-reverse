#!/usr/bin/env python3
"""What does our built DLL still need of the original's program? Every address of it in our instructions and data, by kind (docs/own_program.md).

  python tools/ties.py [own] [functions]     PVZRE_BUILD chooses the build; own: pvz_game.dll instead (PVZRE_OWN_BUILD); functions: list those that are still the original's, with the number of places
"""
import collections, csv, pathlib, sys
import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
import own_dll
from emutest import DLL, functions
ROOT = pathlib.Path(__file__).resolve().parent.parent
CODE, CONSTANTS, VARIABLES, RESOURCES = 0x401000, 0x6D5000, 0x71F000, 0x7E7000
IMPORTS_END = 0x6D5400  # the import address table stands at the start of the constants

def numbers(pe):
    """Numbers in our code (operands) and in our data (whole words); the table of replacements itself is left out."""
    base, whole = pe.OPTIONAL_HEADER.ImageBase, Cs(CS_ARCH_X86, CS_MODE_32); whole.detail = True; whole.skipdata = True
    for s in pe.sections:
        name, data = s.Name.rstrip(b"\0"), s.get_data()
        if name.startswith((b".repl", b".rsrc", b".reloc")): continue
        if s.Characteristics & 0x20000000:
            for i in whole.disasm(data, base + s.VirtualAddress):
                if i.id: yield from (v & 0xFFFFFFFF for o in i.operands for v in ((o.imm,) if o.type == 2 else (o.mem.disp,) if o.type == 3 else ()))
        else: yield from (int.from_bytes(data[k:k + 4], "little") for k in range(0, len(data) - 3, 4))

def main():
    dll = own_dll.OWN if "own" in sys.argv else DLL
    rows = {int(r["address"], 16): r for r in csv.DictReader(open(ROOT / "re/functions.csv", encoding="utf-8"))}; ours = functions(); starts = sorted(rows)
    left, kinds = collections.Counter(), collections.defaultdict(set)
    for v in numbers(pefile.PE(str(dll))):
        if not CODE <= v < RESOURCES: continue
        if v in ours: kinds["functions that are ours"].add(v)
        elif v in rows: left[v] += 1
        elif v < CONSTANTS: kinds["places inside a function (or plain numbers)"].add(v)
        elif v < IMPORTS_END: kinds["imported functions of Windows"].add(v)
        else: kinds["constants and tables" if v < VARIABLES else "variables"].add(v)
    print(f"{len(left):6,} functions still the original's"); [print(f"{len(v):6,} {k}") for k, v in sorted(kinds.items(), key=lambda x: -len(x[1]))]
    for group, n in collections.Counter(rows[v]["group"] for v in left).most_common(): print(f"       {n:4} {group}")
    if "functions" in sys.argv: [print(f"{v:#x} {n:5} {rows[v]['name']:44} {rows[v]['group']}") for v, n in left.most_common()]
if __name__ == "__main__": main()
