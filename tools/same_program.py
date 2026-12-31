#!/usr/bin/env python3
"""Two builds of pvzre.dll: are all functions the same, instruction by instruction? For changes that must not change anything (names, enums, folders).

  python tools/same_program.py <old dll> [new dll]     functions of ours called by the joined ones are compared too; addresses that only moved count as equal. Exit code 0 if nothing differs.
"""
import pathlib, re, sys
from concurrent.futures import ProcessPoolExecutor
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
import emutest
AT, LONGEST = emutest.AT, 60000
def load(path): emutest.DLL = pathlib.Path(path); return emutest.Dll()
def decode(dll, start, piece=400):
    """The instructions from here on, decoded in pieces: most functions are short."""
    md = Cs(CS_ARCH_X86, CS_MODE_32); at = start
    while at < start + LONGEST:
        last = at
        for one in md.disasm_lite(bytes(dll.image[at - AT:at - AT + piece + 16]), at):
            if one[0] >= last + piece: break
            yield one; at = one[0] + one[1]
        if at == last: return
def body(dll, start):
    """Its instructions, and what it calls in the DLL, in order."""
    out, calls, far = [], [], 0
    for address, size, name, text in decode(dll, start):
        to = int(text, 16) if re.fullmatch(r"0x[0-9a-f]+", text) else 0
        if name == "call" and to: calls.append(to); text = "ours"
        elif name[0] == "j" and to:
            if name != "jmp" or start <= to < address + 5000: far = max(far, to); text = hex(to - start)  # a jump to before its start leads to another function
            else: calls.append(to); text = "ours"
        out.append((name, re.sub(r"0x40[0-9a-f]{6}", "moved", text)))
        if name in ("ret", "jmp") and address >= far or name == "int3": break
    return out, calls
def start(*paths): global OLD, NEW; OLD, NEW = map(load, paths)
def compare(pair):
    (x, calls), (y, others) = body(OLD, pair[0]), body(NEW, pair[1]); i = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
    return pair, x == y, list(zip(calls, others)), f"{x[i:i + 1]} is now {y[i:i + 1]}"
def main():
    paths = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else str(emutest.DLL); start(*paths); names = {OLD.bodies[a]: v[0] for a, v in emutest.functions().items() if a in OLD.bodies}
    gone = sorted(set(OLD.bodies) - set(NEW.bodies)); todo = [(OLD.bodies[a], NEW.bodies[a]) for a in OLD.bodies if a in NEW.bodies]; seen = set(todo); bad = []
    with ProcessPoolExecutor(4, initializer=start, initargs=paths) as pool:
        while todo:
            more = []
            for pair, same, calls, why in pool.map(compare, todo, chunksize=50):
                if not same: bad.append(f"{names.get(pair[0], f'a helper at {pair[0]:#x}')}: {why}")
                else: more += [c for c in calls if c not in seen and not seen.add(c)]
            todo = more
    print("\n".join(bad[:30])); print(f"{len(seen)} functions compared, {len(bad)} differ, {len(gone)} are no longer there"); return bool(bad or gone)
if __name__ == "__main__": sys.exit(main())
