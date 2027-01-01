#!/usr/bin/env python3
"""Our tables of virtual functions (src/pvzre/*/tables/our_*_tables.cpp) against the original's, entry by entry: does the same function stand there?

  python tools/check_tables.py          reads the sources and the image; nothing runs. Exit code 0 if every entry fits.

An entry may say DoesNothing, SaysYes, NotThere or LeftOut (framework/tables/own_table.h) where the original has an empty function, `return true`, the library's "pure call", or
something of the adverts, the licence or the crash report that we do not write (LEFT_OUT below)."""
import re, struct, sys
from survey import IMG, ROOT, offset
SOURCES = ROOT / "src/pvzre"
EMPTY = {0x491B40, 0x523660, 0x535F90, 0x57AE10, 0x5CE810, 0x62FCE0, 0x62FCF0, 0x62FD00, 0x62FD10, 0x62FD20}
YES, PURE, FORWARDED = {0x5563E0}, {0x6A44E8}, {0x532EF0: 0x54D270}  # the last: only a jump
LEFT_OUT = {0x5D4050, 0x6389C0, 0x639B30, 0x63A550, 0x63A5E0, 0x63A650, 0x63AAF0, 0x63AF40, 0x63B360, 0x63B5F0}
def read():
    """Our functions by their place in the original: (name, body); the entries of each struct; our tables: {name: (place, struct, base or None, [(entry, value)])}."""
    texts = {p: p.read_text(encoding="utf-8") for p in sorted(SOURCES.rglob("*.cpp")) + sorted(SOURCES.rglob("*.h")) + [ROOT / "src/own_program/partner_file.cpp"]}; functions, structs, tables = {}, {"DeletableTable": (None, ["Delete"])}, {}
    for path, text in texts.items():
        for place, name in re.findall(r"^REPLACE\w*\((0x[0-9A-Fa-f]+),(?: \d+,)? (\w+)", text, re.M):
            body = re.search(r"^[\w:<>,* &]+?[ *&]" + name + r"\((?:[^()]|\([^()]*\))*\)\s*\{([^{}]*)\}", text, re.M); functions[int(place, 16)] = name, body and re.sub(r"//[^\n]*", "", body[1]).strip()
        if path.parent.name != "tables": continue
        for name, base, entries in re.findall(r"^struct (\w+)(?: : (\w+))? \{\n(.*?)^\};", text, re.M | re.S): structs.setdefault(name, (base, re.findall(r"^    Entry<.*> (\w+);", entries, re.M)))
        for kind, name, place in re.findall(r"^inline constexpr TablePlace<(\w+), Make\w+> k(\w+)Table\{(0x\w+)\};", text, re.M): tables[name] = [int(place, 16), kind, None, []]
    for path, text in texts.items():
        for name, body in re.findall(r"^\w+ Make(\w+)Table\(\) \{\n(.*?)^\}", text, re.M | re.S):
            base = re.search(r"k(\w+)Table\.Ours\(\)", body); tables[name][2:] = base and base[1], re.findall(r"^    table\.([\w:]+) = (.*);", body, re.M)
    return functions, structs, tables
def main():
    functions, structs, tables = read(); wrong = checked = 0; made = {}
    def entries(kind): base, own = structs[kind]; return (entries(base) if base else []) + [(kind, name) for name in own]
    def values(name):
        if name not in made:
            _, kind, base, own = tables[name]; places = entries(kind); row = (values(base) if base else []); row = row + [None] * (len(places) - len(row))
            for entry, value in own:
                owner, _, short = entry.rpartition("::"); row[max(i for i, (k, n) in enumerate(places) if n == short and owner in ("", k))] = value
            made[name] = row
        return made[name]
    def fits(value, place):
        place = FORWARDED.get(place, place); name, body = functions.get(place, (None, None)); ours = re.fullmatch(r"(?:Ours<|Hooked<(0x\w+), )(?:\w+::)*(\w+)>", value or "")
        if ours: return ours[2] == name and (not ours[1] or int(ours[1], 16) == place)
        return {"DoesNothing": place in EMPTY or body in ("", "return false;", "return 0;", "return nullptr;"), "SaysYes": place in YES or body == "return true;", "NotThere": place in PURE, "LeftOut": place in LEFT_OUT}.get(value, False)
    for name, (at, kind, *_) in tables.items():
        for i, ((_, entry), value) in enumerate(zip(entries(kind), values(name))):
            place, = struct.unpack_from("<I", IMG, offset(at) + 4 * i); checked += 1
            if not fits(value, place): wrong += 1; print(f"{name}.{entry}: {value or 'empty'}; the original has {functions.get(place, ('something else',))[0]} ({place:#x})")
    print(f"{len(tables)} tables, {checked:,} entries, {wrong} wrong"); return bool(wrong)
if __name__ == "__main__": sys.exit(main())
