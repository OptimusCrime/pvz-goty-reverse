#!/usr/bin/env python3
"""Survey the game image: function sizes, calls, RTTI vtables, string references.

Reads  analysis/game_image.bin, analysis/evidence_bundle.json (REA export)
Writes re/functions_baseline.tsv   address, size, callers, callees, strings
       re/vtables.tsv              vtable address, class, slot count, slots
       analysis/function_strings.tsv  strings per function (game text, not committed)

Sizes run to the next known start minus padding, so they are upper bounds where
Ghidra missed a function. Calls are direct E8/E9 only; virtual calls are absent.
"""
import bisect, collections, json, pathlib, re, struct
import capstone

ROOT = pathlib.Path(__file__).resolve().parent.parent
BASE, TEXT, TEXT_END, RDATA, DATA_END = 0x400000, 0x401000, 0x6D4E9C, 0x6D5000, 0x72DE00
SECTIONS = ((0x401000, 0x400, 0x2D4000), (0x6D5000, 0x2D4400, 0x4A000), (0x71F000, 0x31E400, 0xEE00))
IMG = (ROOT / "analysis/game_image.bin").read_bytes()

def offset(va):
    for start, raw, size in SECTIONS:
        if start <= va < start + size:
            return raw + va - start
    return None

def u32(va):
    o = offset(va)
    return struct.unpack_from("<I", IMG, o)[0] if o is not None else None

def evidence_rows(operation):
    """The {address, value} rows of one retained REA inventory."""
    bundle = json.loads((ROOT / "analysis/evidence_bundle.json").read_text(encoding="utf-8"))
    best = []
    def walk(node):
        nonlocal best
        if isinstance(node, dict):
            if node.get("operation") == operation:
                find(node.get("normalized_result"))
            for v in node.values():
                walk(v)
        elif isinstance(node, list):
            for v in node:
                walk(v)
    def find(node):
        nonlocal best
        if isinstance(node, list) and node and isinstance(node[0], dict) and "address" in node[0]:
            if len(node) > len(best):
                best = node
        elif isinstance(node, (dict, list)):
            for v in (node.values() if isinstance(node, dict) else node):
                find(v)
    walk(bundle)
    if not best:
        raise SystemExit(f"no rows for {operation} in the evidence bundle")
    return best

def vtables():
    """MSVC RTTI: type descriptor <- complete object locator <- vtable[-1]."""
    types = {}
    for m in re.finditer(rb"\.\?A[VU][^\0]+\0", IMG[0x31E400:0x32D200]):
        types[0x71F000 + m.start() - 8] = m.group()[4:-1].decode().split("@@")[0]
    locators = {}
    for va in range(RDATA, RDATA + 0x4A000 - 16, 4):
        if u32(va) == 0 and u32(va + 12) in types:
            locators[va] = (types[u32(va + 12)], u32(va + 4))
    out = []
    for va in range(RDATA, RDATA + 0x4A000 - 4, 4):
        if u32(va) in locators:
            name, sub = locators[u32(va)]
            slots, p = [], va + 4
            while (t := u32(p)) is not None and TEXT <= t < TEXT_END:
                slots.append(t); p += 4
            out.append((va + 4, name, sub, slots))
    return out

def main():
    starts = sorted({int(r["address"], 16) for r in evidence_rows("list_procedures")
                     if re.fullmatch(r"0x[0-9a-f]+", r["address"]) and TEXT <= int(r["address"], 16) < TEXT_END})
    strings = {int(r["address"], 16): str(r.get("value")) for r in evidence_rows("list_strings")
               if re.fullmatch(r"0x[0-9a-f]+", r["address"])}
    tables = vtables()
    known = set(starts)
    extra = ROOT / "re/extra_functions.tsv"  # starts Ghidra missed, from tools/find_vtables.py
    more = {int(l.split("\t")[0], 16) for l in extra.read_text().splitlines()[1:]} if extra.exists() else set()
    missed = sorted(({s for t in tables for s in t[3]} | more) - known)
    starts = sorted(known | set(missed))
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    callers, callees, refs, sizes = (collections.defaultdict(set) for _ in range(3)), None, None, {}
    callers, callees, refs = callers
    everything = set(starts)
    for i, start in enumerate(starts):
        end = starts[i + 1] if i + 1 < len(starts) else TEXT_END
        code = IMG[offset(start):offset(start) + end - start].rstrip(b"\xcc")
        sizes[start] = len(code)
        for _, size, mnem, ops in md.disasm_lite(code, start):
            if mnem in ("call", "jmp") and ops.startswith("0x"):
                t = int(ops, 16)
                if t in everything and t != start:
                    callees[start].add(t); callers[t].add(start)
            for h in re.findall(r"0x[67][0-9a-f]{5}\b", ops):
                if int(h, 16) in strings:
                    refs[start].add(int(h, 16))
    with (ROOT / "re/functions_baseline.tsv").open("w", encoding="utf-8", newline="\n") as f:
        f.write("address\tsize\tsource\tcallers\tcallees\tstring_refs\n")
        for s in starts:
            f.write(f"0x{s:08x}\t{sizes[s]}\t{'ghidra' if s in known else 'vtable'}\t{len(callers[s])}\t{len(callees[s])}\t{len(refs[s])}\n")
    with (ROOT / "re/vtables.tsv").open("w", encoding="utf-8", newline="\n") as f:
        f.write("vtable\tclass\tsubobject\tslot_count\tslots\n")
        for va, name, sub, slots in tables:
            f.write(f"0x{va:08x}\t{name}\t{sub}\t{len(slots)}\t{' '.join(f'{s:x}' for s in slots)}\n")
    with (ROOT / "analysis/function_strings.tsv").open("w", encoding="utf-8", newline="\n") as f:
        for s in starts:
            for r in sorted(refs[s]):
                f.write(f"0x{s:08x}\t0x{r:08x}\t{strings[r]!r}\n")
    json.dump({f"{k:#x}": sorted(v) for k, v in callees.items()}, (ROOT / "analysis/calls.json").open("w"))
    print(f"{len(starts)} functions ({len(missed)} only from vtables), {sum(sizes.values()):,} bytes; "
          f"{len(tables)} vtables; {len(strings)} strings, {sum(map(len, refs.values()))} references")

if __name__ == "__main__":
    main()
