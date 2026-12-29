#!/usr/bin/env python3
"""Find vtables without RTTI (the game's own classes) and who installs them.

A candidate is a run of code pointers in .rdata whose first slot address is
stored by an instruction `mov dword ptr [reg+disp], imm32`. Writes
re/vtables_unnamed.tsv. For each table it counts the slots shared with each RTTI
class's table at the same index: many shared slots suggest that base class.
"""
import collections, csv, re
from survey import IMG, RDATA, ROOT, TEXT, TEXT_END, offset, u32
import bisect, struct

def is_start(va, known):
    """A known function, or code right after padding or a return at an aligned address."""
    if va in known: return True
    if va is None or not TEXT <= va < TEXT_END or va % 16: return False
    before = IMG[offset(va) - 3:offset(va)]
    return before[2] in (0xCC, 0xC3) or before[0] == 0xC2

def main():
    starts = [int(l.split("\t")[0], 16) for l in (ROOT / "re/functions_baseline.tsv").read_text().splitlines()[1:]]
    known = set(starts)
    named = {}
    for row in csv.DictReader((ROOT / "re/vtables.tsv").open(encoding="utf-8"), delimiter="\t"):
        named[int(row["vtable"], 16)] = (row["class"], [int(s, 16) for s in row["slots"].split()])
    code = IMG[offset(TEXT):offset(TEXT) + TEXT_END - TEXT]
    stores = collections.defaultdict(set)
    # C7 /0 with register-indirect addressing, no / 8-bit / 32-bit displacement, no SIB except esp
    for m in re.finditer(rb"\xc7(?:[\x00-\x03\x06\x07]|\x04\x24|[\x40-\x43\x45-\x47].|\x44\x24.|[\x80-\x83\x85-\x87].{4})(.{4})", code, re.S):
        value, = struct.unpack("<I", m.group(1))
        if RDATA <= value < RDATA + 0x4A000 and value not in named and is_start(u32(value), known):
            at = TEXT + m.start()
            stores[value].add(starts[bisect.bisect_right(starts, at) - 1])
    rows, bounds = [], sorted(set(stores) | set(named))
    for va in sorted(stores):
        limit = bounds[bisect.bisect_right(bounds, va)] if va != bounds[-1] else va + 4096
        slots, p = [], va
        while p < limit and is_start(u32(p), known):
            slots.append(u32(p)); p += 4
        shared = sorted(((sum(a == b for a, b in zip(slots, s)), n) for n, s in named.values()), reverse=True)[:1]
        rows.append((va, len(slots), shared[0][1] if shared[0][0] > 1 else "", shared[0][0], sorted(stores[va]), slots))
    with (ROOT / "re/vtables_unnamed.tsv").open("w", encoding="utf-8", newline="\n") as f:
        f.write("vtable\tslot_count\tlikely_base\tshared_slots\tinstalled_by\tslots\n")
        for va, n, base, k, by, slots in rows:
            f.write(f"0x{va:08x}\t{n}\t{base}\t{k}\t{' '.join(f'{b:x}' for b in by)}\t{' '.join(f'{s:x}' for s in slots)}\n")
    path = ROOT / "re/extra_functions.tsv"
    found = {s for r in rows for s in r[5]} - known
    old = {int(l.split("\t")[0], 16) for l in path.read_text().splitlines()[1:]} if path.exists() else set()
    path.write_text("address\tsource\n" + "".join(f"0x{a:08x}\tvtable\n" for a in sorted(found | old)), newline="\n")
    print(len(found), "function starts not in the baseline;", len(rows), "vtables without RTTI")
    for r in rows:
        print(f"{r[0]:#x} {r[1]:3} slots  {r[2]:28} {r[3]:3}  by {' '.join(f'{b:x}' for b in r[4][:6])}")

if __name__ == "__main__":
    main()
