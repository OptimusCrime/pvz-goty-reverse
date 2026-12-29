#!/usr/bin/env python3
"""Put every still unnamed function of the framework and the libraries into a class, for tools/name.py or a marks file:
    python tools/framework_classes.py [file with more names: address,name,...]   prints address,name,status,doc,notes
Evidence, in this order: virtual tables, fragments split off (exception parts), the size and callees of the container
templates (one copy per element type, not optimised, so equal copies have equal sizes), then the place among the object
files: a function's file lies between two others of the same file. Owner of a container copy: nearest caller with a name.
Licence client and beta login (LEAVE) are not looked at."""
import ast, collections, csv, sys
from brief import CALLS, IMG, MD, ROWS, UP, offset
START, END = 0x54BA50, 0x68C000
LEAVE = [(0x607E40, 0x60A110), (0x637CE0, 0x63BF10), (0x63E010, 0x63E670), (0x642E70, 0x645070)]
# object files of the libraries, in link order
FILES = [(0x646140, "OggFile"), (0x648020, "Png"), (0x650A40, "Jpeg"), (0x650DD0, "Png"), (0x652D80, "Jpeg"), (0x6534D0, "Png"),
         (0x6538D0, "Jpeg"), (0x656810, "Png"), (0x657140, "Jpeg"), (0x657EC0, "Png"), (0x658180, "Jpeg"), (0x658750, "Zlib"),
         (0x65AF30, "Vorbis"), (0x65C8D0, "Ogg"), (0x65E510, "Vorbis"), (0x65E7C0, "Png"), (0x663950, "Jpeg"), (0x664510, "Png"),
         (0x6687F0, "Jpeg"), (0x66B490, "Zlib"), (0x66FE40, "Vorbis"), (0x6727D0, "Jpeg"), (0x6830E0, "Zlib"), (0x684B00, "Vorbis"),
         (0x687AC0, "Jpeg"), (0x68ADD0, "Zlib"), (0x68B490, "Vorbis")]
TEXTS = {"map/set<T> too long": "Map_Insert", "invalid map/set<T> iterator": "Map_Erase", "list<T> too long": "List_CountUp",
         "vector<T> too long": "Vector_TooLong", "bad cast": "Stream_UseFacet", "invalid string position": "Text_CheckPosition"}
BAD_ALLOC, THROW, CHECK, COPY = 0x40AB40, 0x6A7576, 0x6A05B2, 0x6A007E
TREE = {145: "Construct", 261: "Destruct", 380: "EraseRange", 97: "MakeHead", 100: "MakeHead", 91: "FreeNodes", 193: "Next", 238: "Previous",
        163: "RotateRight", 166: "RotateLeft", 280: "AllocateHead", 98: "LowerBound", 104: "FreeAtExit", 72: "Begin", 74: "Begin", 29: "Allocate"}

def rows(path, delimiter="\t"):
    with open(path, encoding="utf-8", newline="") as f: yield from csv.DictReader(f, delimiter=delimiter)

def main():
    names = {a: r["name"] for a, r in ROWS.items() if not r["name"].startswith("sub_")}
    for path in sys.argv[1:]: names.update((int(r["address"], 16), r["name"]) for r in rows(path, ","))
    slots, texts = {}, collections.defaultdict(list)
    for r in rows("re/vtables.tsv"):
        for i, s in enumerate(r["slots"].split()): slots.setdefault(int(s, 16), (r["class"], i))
    for line in open("analysis/function_strings.tsv", encoding="utf-8"):
        a, _, s = line.rstrip("\n").split("\t"); texts[int(a, 16)].append(ast.literal_eval(s))
    new, containers = {}, set()
    for a in sorted(ROWS):
        if not START <= a < END or a in names or any(lo <= a < hi for lo, hi in LEAVE): continue
        size, calls = int(ROWS[a]["size"]), CALLS.get(a, [])
        code = IMG[offset(a):offset(a) + min(size, 24)]
        text = next((TEXTS[t] for t in texts[a] if t in TEXTS), None)
        if a in slots and ("@std" in slots[a][0] or "@" not in slots[a][0]):
            name, note = f"Stream_{a:x}", f"iostream {slots[a][0].split('@')[0].strip('?$')} slot {slots[a][1]}"
        elif a in slots: name, note = f"{slots[a][0].split('@')[0]}_Slot{slots[a][1]}", "virtual, not read"
        elif a >= FILES[0][0]:
            name, note = f"{[n for lo, n in FILES if lo <= a][-1]}_{a:x}", "by its place among the library's functions"
        elif not code.startswith(b"\x55\x8b\xec") and size < 200 and b"\x55\x8b\xec" not in code[:8]:
            name, note = (f"Catch_{a:x}", "exception part") if THROW in calls else (f"BlockEnd_{a:x}", "split off: end of a guarded block")
        elif text: name, note = f"{text}_{a:x}", "container copy"
        elif calls == [COPY] or calls and set(calls) == {COPY}: name, note = f"Vector_MoveRange_{a:x}", "container copy"
        elif size == 77 and THROW in calls: name, note = f"Container_AllocateNode_{a:x}", "container copy"
        elif size in TREE and all(c in names and names[c].split("_")[0] in ("Pointer", "Iterator", "Node", "Tree", "Map", "Empty", "Free", "Int", "String",
                                  "Tree45", "Tree29", "Tree2d", "Tree41", "Allocator", "Return") or c in new or c > END or START < c for c in calls):
            name, note = f"Map_{TREE[size]}_{a:x}", "container copy"
        else: name, note = f"Container_{a:x}", "container or stream copy"
        new[a] = [name, note]
        if " copy" in note: containers.add(a)
    for a in containers:                                   # nearest named caller
        seen, front = {a}, [a]
        while front:
            front = [u for f in front for u in UP[f] if u not in seen and not seen.add(u)]
            owner = next((names[u] for u in front if u in names and names[u].split("_")[0] not in ("Pointer", "Iterator", "Tree", "Map", "Vector", "Container")), None)
            if owner: new[a][1] += "; for " + owner[:34]; break
    out = csv.writer(sys.stdout, lineterminator="\n"); out.writerow(["address", "name", "status", "doc", "notes"])
    for a, (name, note) in new.items(): out.writerow([f"0x{a:08x}", name, "classified", "", note])

if __name__ == "__main__": main()
