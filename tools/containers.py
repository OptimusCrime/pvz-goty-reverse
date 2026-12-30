#!/usr/bin/env python3
"""The framework's list, map and stream code: role of every copy, by the shape of its code.

  python tools/containers.py          address,name,status,doc,notes for every copy (marks for re/functions.csv)
  python tools/containers.py shapes   shapes without a role
Copies of one template differ only in constants and call targets, so one copy that was read stands for all of its shape.
Record size and owner of each copy: constants of the code and the nearest callers with a name of their own."""
import collections, hashlib, re, sys
from brief import CALLS, IMG, MD, ROWS, UP, by_copy, offset
by_copy()
DOC = "re/framework_containers.md"
FAMILY = re.compile(r"(RectDouble|D3DTester_HasNoErrorTex.|Record_Copy|Record_FreeInNode|Text_Part|Text_WideCopy|Container|Map|List|Vector|Stream|BlockEnd|Catch|Range|Std|Iterator|FunctionEnd|FunctionCatch)_")
INNER = re.compile(r"(Record_|Text_Part|Text_WideCopy|Std_|Container|Map|List|Vector|Stream|BlockEnd|Catch|Range|Iterator|Pointer|Tree|Node|Allocator|Empty|Function(End|Catch))")
# role: one address per shape (last six digits)
ROLES = {
 "Map_Construct": "5e3d50", "Map_MakeHead": "5c19a0 5c3900", "Map_AllocateHead": "5c4f70 5c63b0", "Map_FreeNodes": "5c6b90 5c7b80 5c80d0 5f2360 61b020 623250",
 "Map_NewNode": "5c2050 5c3b50 5c3d70 5c42f0 5c47c0 5c4c40 5ead50 5eb5c0 5eb850 5ebd20 5f0cb0 5f19d0 61cf80 61e5b0 621d70 622780",
 "Map_CopyBelow": "5c3c40 5c4010 5c4e40 5c6280", "Map_CopyAll": "5c0290 5c07b0 5c18e0 5c37f0", "Map_ConstructCopy": "5bdb10 5bdde0",
 "Map_Destruct": "5c1a10 5c01c0 61a4b0", "Map_EraseAll": "5c7b20 5c6220", "Map_EraseRange": "5c36f0 5c4d50 61a3c0 61f810 630e80 6310c0", "Map_Destruct_": "630d50",
 "Map_Add": "5bcbf0 5bd8e0 5bdbe0 5bded0 5be640 5e2c10 5e3520 5e8b10 5ec970 614b40 61d0a0", "Map_AddNear": "5e7cf0 5e8e30 617ad0 618670 61aa20 61b1e0",
 "Map_FindOrAdd": "5e3d70 5e51d0 6140e0 614690 614880 615cf0 615ef0", "Map_Find": "615e50 5be0f0 5e2b30 5e3970 614dd0 6306f0 6142b0 614350 615600",
 "Map_LowerBound": "5e9510 5ed140 5c4120 5eaaf0 5f3480 61e490 61cbb0 61f2a0 618d70", "Map_EraseKey": "5bce10 615520", "Map_Bounds": "5c2a10 61f0c0",
 "Map_Next": "5c5540 5c7eb0 630fe0", "Map_Previous": "5c7fd0", "Map_Rotate": "5c3970", "Map_NextNode": "6313a0 631be0",
 "List_Construct": "6154f0 55d240 61a350 614f50", "List_MakeHead": "619f80 55e520 5c1b10 5e5ff0", "List_NewNode": "55f830 560360 5c2cb0 5c4950 5c5120 5c5620 5ea890 5eae80 5eb070 61cc20 641c90",
 "List_Insert": "55e4c0 5c1ab0 5e5eb0", "List_AddLast": "55d4c0", "List_Erase": "55d2c0 5e28a0 5c9bd0 615370 615040 5e5f10", "List_RemoveLast": "5bd060", "List_Last": "5be5e0",
 "List_Clear": "55f7b0 6250a0 5c48b0 5beaf0 615120", "List_Destruct": "614fd0 55e470 5be550 5be9d0 616c00 5e6120 5e68a0", "List_FreeHead": "61a050 5c1c40",
 "List_ConstructCopy": "5bea30 620220 626c50 626d70", "List_InsertRange": "5c9a10 627450 627790", "List_RemoveFirst": "614ff0 615290",
 "Iterator_Equal": "5f4280 630e30 5bebd0 627ce0 5e7c00 55f5f0 5618c0", "Iterator_Distance": "63d760 55f640", "Iterator_Advance": "63d7b0 560c40 560d00 5c81f0", "Iterator_ListPrevious": "560d90", "Iterator_ListNext": "5bebb0 561940 5f4220 5e8d30", "Iterator_Value": "5618f0 6272e0 631350 5beb90 5c5430 6211b0 5e9670 61a2f0 627570 631310",
 "Iterator_Checked": "5c5830 561bc0", "Iterator_Find": "560df0 561310 6259a0", "Iterator_ListEnds": "614a50 61a0d0 61e910 614aa0 5e2a00 5ec020 630480",
 "Iterator_Letters": "5ea7d0 61c300 61c380 627020 627d10 627d70 613d20 613d50 613d90 613e60",
 "Vector_Construct": "55d380", "Vector_Destruct": "55d410 5e6aa0", "Vector_Free": "55e760 5bf340 5c1d30 61cea0 617a00", "Vector_Clear": "55d730", "Vector_Erase": "55d6a0 55e350 61bb10 55eb80", "Vector_EraseOne": "55e2e0 55dd90",
 "Vector_InsertOne": "55dcf0 55e9e0 63d020", "Vector_InsertMany": "55ed80 560580 55fb60 5c2140 5c2f90 61c480 63d110", "Vector_InsertRange": "63d8b0",
 "Vector_InsertPart": "55f101 55f3db 5608c7 560a6c 55ff00 5601d8 5c2504 5c27f6 5c32f5 5c351a 61c7c0 61c9d8 620b4e 620d73 63d467 63d609 63dc4c",
 "Vector_Reserve": "55ec40 5bf2a0 5c1c90 617970 618170", "Vector_Assign": "55d850 55e0e0 5bc970", "Vector_AddLast": "55d5c0 5bd240 55dc30 63cf50 6178d0", "Vector_Resize": "55e640 55ea80 5bf0b0",
 "Vector_ConstructCopy": "55df20", "Vector_Last": "5bcba0", "Vector_RemoveLast": "614080", "Range_Allocate": "5c8950 5612c0 61cf20", "Vector_TooLong": "5c2990", "Vector_Count": "55dec0", "Vector_At": "55dee0",
 "Range_Copy": "561040 6273e0 560f40 561130 561370 561440 560ff0 561c70 560ec0 627370", "Range_CopyBack": "561620 5610e0 561830 561220 5c89f0 5c9890", "Range_Fill": "5610a0 63d0c0 63dfa0 561b50 5bfb90 5f42d0",
 "Range_New": "561a90 561ce0 5614c0 5616c0 5619a0 5613f0 5615a0 5c9930 5c9ca0",
 "Std_Stream": "5ed1f0 613c00 617520 5e55d0 5e5780 5f4870 5cab20 5e1a70 5e1cd0 5e1da0 5e1fa0 5e3f50 5e84d0 5e8670 5e87d0 5e8750 5e8890 5e9770 5e9850 5ee550 5f2270 5f2a60 5f2e10 616e00 6170e7 6171c0 6173dd 6174c0 5ea5c0 5e2090 5e20c0 5e20e0 5e40f0 5e41f0 5e4190 5e57a0 5e5860 5e5910 5e58d0 613c60 617580 5ca930 5cab50 5ea650",
 "Std_Locale": "5ca1f0 5ca030 5ca0e0 5ca130 5ca170 5ca1d0 5ca240 5ca280 5ca3d0 5ca460 5c9d90 5c9ea0 5c9f40 5c9fe0 5ca660 5f2190 5f2850 5f3980 5f3b20 5f3c90 5f3e30 5f3e90 5f3f10 5f4069 5f41b0 5f4310 5f4430 5f4470 5f4510 5f4770 5f47e0 5ea730",
 "Std_Exception": "5c9e00 5c9e30 5c9e50 5ca060 5ca8f0 5cac30 5cac80", "Std_WriteDigits": "5ee260 5f1dc0 5ed240 5ed320 5edbc0 5edcc0 5f1d40 5f1f40 5ee2d0",
 "Text_Part": "5bed50 616c70 616d80 61c120 626480 6275d0 6276b0 627990 627a00 627a50 627aa0 627b60 5ee490 613b70 6258e0",
 "Text_WideCopy": "5c1e10 5e24f0 5e59b0 5f21e0 613cf0 613dc0 613e10 6175c0 617640 61c280 621300 626510 626eb0 626f10 63bf10 6265c0 6270b0",
 "Container_NewProxy": "5c6c20 6213e0 625810 6258b0 6416e0 61a0a0 61e6a0 61f320 6255b0", "Map_Assign": "614240", "Iterator_KeyLess": "626720",
 "Record_Copy": "5bec30 5bec60 5becd0 5c8c30 5f3750 641500 642cd0", "Record_FreeInNode": "6161b0 616be0 5f34e0 5f38c0 5f3950 5f2300 5c8130 5c8180",
}
SLOTS = {"basic_streambuf": "Delete Overflow PutBack Showmany Underflow Uflow GetMany GetManySafe PutMany SeekBy SeekTo SetBuffer Sync Imbue", "basic_filebuf": "Delete Overflow PutBack Showmany Underflow Uflow GetMany GetManySafe PutMany SeekBy SeekTo SetBuffer Sync Imbue",
         "num_put": "Delete Pointer LongDouble Double Unsigned64 Signed64 Unsigned Signed Bool", "numpunct": "Delete Point Separator Grouping FalseName TrueName", "codecvt_base": "Delete AlwaysPlain MaxLength",
         "ctype": "Delete LowerRange Lower UpperRange Upper WidenRange Widen WidenSafe NarrowRange Narrow NarrowSafe"}
name = lambda a: ROWS[a]["name"]
def code(a): return MD.disasm(IMG[offset(a):offset(a) + int(ROWS[a]["size"])], a)
def shape(a):
    h = hashlib.md5()
    for i in code(a):
        o = i.op_str
        if i.mnemonic[0] == "j" or i.mnemonic == "call": o = "F" if o.startswith("0x") else o
        h.update((i.mnemonic + " " + re.sub(r" - N", " + N", re.sub(r"0x[0-9a-f]+|\b\d+\b", "N", o)) + "\n").encode())
    return h.hexdigest()
def strides(a):
    """Record sizes a copy steps by: shifts of a difference, imul, add to a running place."""
    s = collections.Counter()
    for i in code(a):
        o = i.op_str
        if m := re.fullmatch(r"\w+, \w+, (0x[0-9a-f]+|\d+)", o) if i.mnemonic == "imul" else None: s[int(m[1], 0)] += 3
        elif (m := re.fullmatch(r"e[abcd]x, (0x[0-9a-f]+|\d+)", o)) and i.mnemonic in ("sar", "shl"): s[1 << int(m[1], 0)] += 2
        elif m := re.search(r"\*([248])\]", o): s[int(m[1])] += 2
    return s.most_common(1)[0][0] if s else 0
def tree_size(a):
    """Bytes of key and value in a tree's node: the flag for the head lies behind them (three links before, colour and flag after)."""
    s = {int(m[1], 0) for i in code(a) if i.mnemonic == "movsx" and (m := re.search(r"byte ptr \[\w+ \+ (0x[0-9a-f]+|\d+)\]", i.op_str))}
    return s
def owners(a, depth=6):
    seen, front, out = {a}, [a], []
    for _ in range(depth):
        front = [u for f in front for u in UP[f] if u in ROWS and u not in seen and not seen.add(u)]
        out += [u for u in front if not INNER.match(name(u)) and not name(u).startswith(("sub_", "Unwind", "ExceptionH"))]
        front = [u for u in front if INNER.match(name(u))]
        if out: break
    return out
LICENCE = [(0x607E40, 0x60A110), (0x637CE0, 0x63BF10), (0x63E010, 0x63E670), (0x642E70, 0x645070)]  # not looked at
def copies(): return [a for a, r in ROWS.items() if r["category"] == "framework" and not any(lo <= a < hi for lo, hi in LICENCE) and FAMILY.match(r["name"]) and (r["status"] != "documented" or r["doc"] == DOC)]
def roles():
    mine = copies(); by = collections.defaultdict(list); reps = {}
    for a in mine: by[shape(a)].append(a)
    for role, reps_ in ROLES.items():
        for r in reps_.split(): reps[shape(int(r, 16))] = role.rstrip("_")
    out = {}
    for h, group in by.items():
        known = collections.Counter(re.sub(r"_[0-9a-f]{6}$", "", name(a)) for a in group if not name(a).startswith(("Container", "Stream_", "BlockEnd", "Catch", "FunctionEnd", "FunctionCatch")))
        for a in group: out[a] = reps.get(h) or (known.most_common(1)[0][0] if known else None)
    for a in (0x55e980, 0x55fa40): out[a] = "Vector_End" if a == 0x55e980 else "Vector_Begin"
    out[0x5bd0d0], out[0x561dc0] = "RectDouble_Intersection", "D3DTester_HasNoErrorText"
    for a in mine:
        m = re.search(r"iostream (\w+) slot (\d+)", ROWS[a]["notes"])
        if m and m[1] in SLOTS and int(m[2]) < len(SLOTS[m[1]].split()): out[a] = f"Std_{m[1].replace('basic_', '').title().replace('_', '')}{SLOTS[m[1]].split()[int(m[2])]}"
        elif m: out[a] = f"Std_{m[1].strip('_').replace('basic_', '').title().replace('_', '')}Slot{m[2]}"
    return out

if __name__ == "__main__":
    found = roles()
    if sys.argv[1:] == ["shapes"]:
        for a, r in sorted(found.items()):
            if not r and not name(a).startswith(("BlockEnd", "Catch", "FunctionEnd", "FunctionCatch")): print(f"{a:x} {ROWS[a]['size']} {name(a)}", [name(c) for c in dict.fromkeys(CALLS.get(a, [])) if c in ROWS][:6], "<-", [name(u) for u in UP[a]][:2])
        sys.exit()
    print("address,name,status,doc,notes"); order = sorted(ROWS); before = {}; last = None
    for a in order:
        if not name(a).startswith(("BlockEnd", "Catch", "FunctionEnd", "FunctionCatch")): last = a
        before[a] = last
    for a, role in sorted(found.items()):
        if not role:
            if name(a).startswith(("BlockEnd", "FunctionEnd")): print(f"0x{a:08x},FunctionEnd_{a:x},identified,,end of {found.get(before[a]) or name(before[a])} {before[a]:x}")
            elif name(a).startswith(("Catch", "FunctionCatch")): print(f"0x{a:08x},FunctionCatch_{a:x},identified,,error path of {found.get(before[a]) or name(before[a])} {before[a]:x}")
            continue
        who = owners(a); note = []
        if role.startswith(("Vector", "Range")) and strides(a): note.append(f"{strides(a)} bytes each")
        if role.startswith("Map"):
            t = tree_size(a)
            if t and max(t) >= 0x10: note.append(f"record flag at {max(t):#x}")
        if who: note.append(f"for {name(who[0])}")
        weak = role.startswith(("Std_", "Text_"))  # only named, not explained
        print(f"0x{a:08x},{role}_{a:x},{'identified' if weak else 'documented'},{'' if weak else DOC},{'; '.join(note)}")
