#!/usr/bin/env python3
"""Where each screen object is made: allocation size and the field that keeps it.

For each creator in re/screens.csv, follow `push size; call operator new` up to the
constructor call, then report the next stores of eax into a field. Prints only.
"""
import capstone
from inventory import table
from survey import IMG, offset
NEW = 0x69FD92
def main():
    sizes = {int(r["address"], 16): int(r["size"]) for r in table("functions_baseline.tsv", "\t")}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for r in table("screens.csv"):
        a, ctor = int(r["creator"], 16), int(r["constructor"], 16)
        size = pushed = None; seen = False; stores = []
        for i in md.disasm(IMG[offset(a):offset(a) + sizes[a]], a):
            if i.mnemonic == "push" and i.op_str[0].isdigit(): pushed = int(i.op_str, 16)
            elif i.mnemonic == "call" and i.op_str == hex(NEW) and not seen: size = pushed
            elif i.mnemonic == "call" and i.op_str == hex(ctor): seen = True
            elif seen and i.mnemonic == "mov" and i.op_str.startswith("dword ptr [e") and i.op_str.endswith(", eax") \
                    and "esp" not in i.op_str and "fs:" not in i.op_str and len(stores) < 2: stores.append(i.op_str)
        print(f"{r['name']:22} constructor {'found' if seen else 'NOT FOUND'} size {size and hex(size)} kept in {stores}")
if __name__ == "__main__":
    main()
