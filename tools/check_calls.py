#!/usr/bin/env python3
"""Does every ORIGINAL line hand its arguments over the way the original's function takes them?

  python tools/check_calls.py [name ...]
Read from the instructions: how much the function takes off the stack at its end (ret N), or, if it leaves that to the caller, up to which argument it reads; and which registers it
reads before it writes them. The tester does not see such a mistake where a stand-in answers for the function: Player_New got its name in a register and the running game stopped (2026-12-30).
"""
import csv, pathlib, re, sys
import capstone.x86_const as X
import capstone
from brief import IMG, offset
from survey import ROOT
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
GAME = ROOT / "src/pvzre"
LINE = re.compile(r"^(ORIGINAL(?:_\w+)?|THIS_AND)\((0x[0-9A-Fa-f]+),\s*([^,]+?),\s*(\w+),\s*(\((?:[^()]|\([^()]*\))*\)),?(.*(?:(?<=,)\s*\n.*)?)$", re.M)  # some have their places on a second line
WHOLE = {}; ROOM = "0x6baa30"  # makes room on the stack and keeps ecx and edx
for family in (("eax", "ax", "al", "ah"), ("ebx", "bx", "bl", "bh"), ("ecx", "cx", "cl", "ch"), ("edx", "dx", "dl", "dh"), ("esi", "si"), ("edi", "di"), ("ebp", "bp")):
    for r in family: WHOLE[r] = family[0]
KNOWN = {}
def walk(start, limit=4000, depth=0):
    """(bytes taken at the end or None, registers read before written on some way, those pushed only to be kept left out)."""
    seen = {}; todo = [(start, frozenset())]; ends = set(); reads = set(); pushed = set()
    while todo and len(seen) < limit:
        at, written = todo.pop()
        while True:
            if at in seen and seen[at] <= written: break
            seen[at] = written if at not in seen else seen[at] & written; written = seen[at]
            y = next(MD.disasm(IMG[offset(at):offset(at) + 16], at), None)
            if y is None: break
            m = y.mnemonic; r, w = y.regs_access(); r = {WHOLE[y.reg_name(k)] for k in r if y.reg_name(k) in WHOLE}; w = {WHOLE[y.reg_name(k)] for k in w if y.reg_name(k) in WHOLE}
            if m == "push" and y.operands[0].type == X.X86_OP_REG and y.op_str in ("ebx", "esi", "edi", "ebp", "ecx", "edx", "eax"): pushed |= r - written; r = set()  # kept, handed on, or room for a variable
            if m in ("xor", "sub", "sbb") and len(y.operands) == 2 and y.op_str.split(", ")[0] == y.op_str.split(", ")[-1]: r = set()
            if m == "mov" and y.op_str == "edi, edi" or m == "lea" and re.fullmatch(r"(e..), \[(?:\1|e.. \+ 0)\]", y.op_str) or m in ("or", "and") and y.op_str.endswith((", 0xffffffff", ", 0")): r = set()  # filler, or a constant
            reads |= r - written; written = written | w
            if m == "call" and depth < 3 and y.operands[0].type == X.X86_OP_IMM and y.op_str != ROOM:  # the object handed straight on; other registers may be
                inner = y.operands[0].imm; KNOWN[inner] = KNOWN.get(inner) or walk(inner, 400, depth + 1); handed = KNOWN[inner][1] - written; reads |= handed & {"ecx"}; pushed |= handed - {"ecx"}
            if m == "call" and y.op_str != ROOM: written = written | {"eax", "ecx", "edx"}
            if m.startswith("ret"): ends.add(int(y.op_str, 16) if y.op_str else 0); break
            if m == "int3": break
            if m == "jmp":
                if y.operands[0].type != X.X86_OP_IMM: pushed |= set(WHOLE.values()); break  # where it goes on is not seen
                at = y.operands[0].imm; continue
            if m.startswith("j") and y.operands[0].type == X.X86_OP_IMM: todo.append((y.operands[0].imm, written))
            at = y.address + y.size
    return ends, reads, pushed
def main():
    only = [a for a in sys.argv[1:] if not a.startswith("-")]; bad = checked = 0; known = {}
    for path in sorted(GAME.rglob("*")):
        if path.suffix not in (".h", ".cpp"): continue
        for m in LINE.finditer(path.read_text(encoding="utf-8")):
            address = int(m[2], 16)
            if only and m[4] not in only: continue
            places = m[6] + (" REG(ecx, 0)" if m[1] == "THIS_AND" else ""); given = {WHOLE.get(r, r) for r in re.findall(r"REG\((\w+),", places)}; stack = len(re.findall(r"STACK\w*\(", places))
            if address not in known: known[address] = walk(address)
            ends, reads, pushed = known[address]; checked += 1; wrong = []
            if ends and max(ends) and max(ends) != 4 * stack: wrong.append(f"takes {max(ends) // 4} from the stack, is given {stack}")
            if m[5] != "()" and given - reads - pushed: wrong.append("never reads " + ", ".join(sorted(given - reads - pushed)))
            missing = (reads - given) - {"ebp"}
            if missing: wrong.append("reads " + ", ".join(sorted(missing)) + ", which is not given")
            if wrong: bad += 1; print(f"{path.name}: {m[2]} {m[4]}: " + "; ".join(wrong))
    print(f"{checked} calls of the original, {bad} to look at"); return bool(bad)
if __name__ == "__main__": sys.exit(main())
