#!/usr/bin/env python3
"""Extract the program's own definition tables: field name, offset and type of each file format.

Entry, 16 bytes: name pointer, offset in the record, type code, further description (a list's
record, or a choice's or flag's names). A table ends with an empty name. A record header is
12 bytes: table pointer, record size, constructor. Writes re/definitions.csv.
"""
import csv, re
from inventory import RE
from survey import IMG, TEXT, TEXT_END, offset, u32
LOW, HIGH = 0x71F000, 0x72DDE0

def name(p):
    o = offset(p) if p else None
    if o is None: return None
    end = IMG.find(b"\0", o, o + 40)
    text = IMG[o:end] if end > o else b""
    return text.decode() if re.fullmatch(rb"[A-Za-z][A-Za-z0-9_]*", text) else None

def is_empty(p):
    o = offset(p) if p else None
    return o is not None and IMG[o] == 0

def tables():
    va, out = LOW, []
    while va < HIGH - 32:
        rows, p = [], va
        while p < HIGH - 16 and name(u32(p)) and u32(p + 4) < 0x1000 and u32(p + 8) < 16 and (u32(p + 12) == 0 or LOW <= u32(p + 12) < HIGH):
            rows.append((name(u32(p)), u32(p + 4), u32(p + 8), u32(p + 12))); p += 16
        if rows and is_empty(u32(p)) and u32(p + 4) == u32(p + 8) == 0:
            out.append((va, rows)); va = p + 16
        else: va += 4
    return out

def sizes(starts):
    """table -> record size, from the 12-byte headers."""
    return {u32(v): u32(v + 4) for v in range(LOW, HIGH - 12, 4)
            if u32(v) in starts and 0 < u32(v + 4) < 0x1000 and TEXT <= u32(v + 8) < TEXT_END}

if __name__ == "__main__":
    found = tables(); size = sizes({va for va, _ in found}); outside = 0
    with (RE / "definitions.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["table", "record_size", "field", "offset", "type", "description"])
        for va, rows in found:
            s = size.get(va); outside += sum(s is not None and o >= s for _, o, _, _ in rows)
            print(f"{va:#x} record {hex(s) if s else 'size not found'}, {len(rows)} fields: {rows[0][0]} .. {rows[-1][0]}")
            w.writerows([f"0x{va:08x}", hex(s) if s else "", n, hex(o), t, hex(d) if d else ""] for n, o, t, d in rows)
    print(len(found), "tables;", outside, "offsets outside their record")
