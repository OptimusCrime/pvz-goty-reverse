#!/usr/bin/env python3
"""Which functions touch which of the board's object pools.

A pool is a 0x1c-byte header inside the board (re/board.md). A function counts as a
user when an instruction uses a register-relative displacement inside a header, or
adds the header's offset to a register. Displacements this large are rarely anything
else, but other big objects can share them, so results are candidates. Writes
re/pool_users.csv.
"""
import collections, csv
import capstone
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_EBP, X86_REG_ESP
from inventory import RE, table
from survey import IMG, offset
POOLS = {"zombies": 0xA8, "plants": 0xC4, "projectiles": 0xE0, "coins": 0xFC, "lawnmowers": 0x118, "griditems": 0x134}
SIZES = {"zombies": 0x168, "plants": 0x14C, "projectiles": 0x94, "coins": 0xD8, "lawnmowers": 0x48, "griditems": 0xEC}

def main():
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
    out = []
    for r in table("functions.csv"):
        if r["category"] != "game": continue
        a = int(r["address"], 16); head = collections.Counter(); size = collections.Counter()
        for i in md.disasm(IMG[offset(a):offset(a) + int(r["size"])], a):
            for op in i.operands:
                value = None
                if op.type == X86_OP_MEM and op.mem.base not in (0, X86_REG_ESP): value = op.mem.disp
                elif op.type == X86_OP_IMM and i.mnemonic == "add": value = op.imm
                for p, base in POOLS.items():
                    if value == base or value == base + 4: head[p] += 1
                    if op.type == X86_OP_IMM and i.mnemonic in ("imul", "add") and op.imm == SIZES[p]: size[p] += 1
        for p in POOLS:
            if head[p] and size[p]: out.append([r["address"], r["name"], p, head[p], size[p]])
    with (RE / "pool_users.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["address", "name", "pool", "header_uses", "record_size_uses"]); w.writerows(out)
    count = collections.Counter(o[2] for o in out)
    print(dict(count), len({o[0] for o in out}), "functions")
    return out

if __name__ == "__main__":
    out = main()
    small = {r["address"]: int(r["size"]) for r in table("functions.csv")}
    print("small walkers:", [(o[0], o[2], small[o[0]]) for o in out if small[o[0]] < 130])
