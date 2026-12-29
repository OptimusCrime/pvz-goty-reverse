#!/usr/bin/env python3
"""Starting values of each zombie type, by following the initialiser 0x536b00 with a known type.

Only the type, zero and fixed numbers are tracked. Branches on anything else are not taken and are
counted, so a value can miss a special case; column `unknown_branches` shows how many there were.
Writes re/zombie_start.csv.
"""
import csv, capstone
from capstone.x86 import *
from inventory import RE
from survey import IMG, offset
START, END = 0x536DE2, 0x537FAD
FIELDS = {0x28: "state", 0xC8: "health", 0xC4: "head_item", 0xD0: "head_health", 0xD8: "shield", 0xDC: "shield_health", 0xE4: "extra_health"}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
TESTS = {"je": lambda a, b: a == b, "jne": lambda a, b: a != b, "jl": lambda a, b: a < b, "jle": lambda a, b: a <= b, "jg": lambda a, b: a > b, "jge": lambda a, b: a >= b}

def follow(kind):
    regs = {X86_REG_EBX: 0}; out = {"health": 270}; at, compared, unknown, seen = START, None, 0, 0
    def value(i, o):
        if o.type == X86_OP_IMM: return o.imm
        if o.type == X86_OP_REG: return regs.get(o.reg)
        if o.mem.base == X86_REG_EBP and o.mem.disp == 0xC or o.mem.base == X86_REG_EDI and o.mem.disp == 0x24: return kind
    while at != END and seen < 3000:
        seen += 1; i = next(md.disasm(IMG[offset(at):offset(at) + 16], at, 1), None)
        if i is None or i.mnemonic == "ret": break
        ops, step = i.operands, i.address + i.size
        if i.mnemonic == "cmp": compared = (value(i, ops[0]), value(i, ops[1]))
        elif i.mnemonic == "jmp":
            if ops[0].type != X86_OP_IMM: break
            step = ops[0].imm
        elif i.mnemonic in TESTS and compared and None not in compared: step = ops[0].imm if TESTS[i.mnemonic](*compared) else step
        elif i.mnemonic[0] == "j": unknown += 1
        elif i.mnemonic == "call":
            for r in (X86_REG_EAX, X86_REG_ECX, X86_REG_EDX): regs.pop(r, None)
        elif i.mnemonic in ("test", "push", "fcomp", "fcom"): compared = None if i.mnemonic == "test" else compared
        elif ops:
            v = value(i, ops[1]) if i.mnemonic == "mov" and len(ops) > 1 else None
            if ops[0].type == X86_OP_REG:
                regs.pop(ops[0].reg, None)
                if v is not None: regs[ops[0].reg] = v
                if ops[0].size < 4: regs = {r: x for r, x in regs.items() if r in (X86_REG_EBX, X86_REG_ESI, X86_REG_EDI)}
            elif i.mnemonic == "mov" and ops[0].type == X86_OP_MEM and ops[0].mem.base == X86_REG_EDI and ops[0].mem.disp in FIELDS: out[FIELDS[ops[0].mem.disp]] = "?" if v is None else v
        at = step
    return out, unknown, at == END

if __name__ == "__main__":
    with (RE / "zombie_start.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["type", *FIELDS.values(), "unknown_branches", "reached_end"])
        for kind in range(34):
            out, unknown, done = follow(kind); row = [kind, *(out.get(n, "") for n in FIELDS.values()), unknown, "yes" if done else "no"]
            w.writerow(row); print(*row, sep="\t")
