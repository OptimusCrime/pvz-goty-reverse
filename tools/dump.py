#!/usr/bin/env python3
"""Print functions as one compact line of instructions each, with known names and texts. Printed only, never stored in the repository.

  python tools/dump.py <address> [...] [--full]
"""
import re, sys
from calls import MD,ROWS
from survey import IMG,offset
import struct
FULL = '--full' in sys.argv
import csv, pathlib
NAMED = pathlib.Path(__file__).resolve().parent.parent / 'analysis' / 'variables.csv'  # pictures, sounds, fonts: made by pictures.py write
VARIABLE = {int(r['variable'],16): r['name'] for r in csv.DictReader(NAMED.open(encoding='utf-8'))} if NAMED.exists() else {}
def txt(v):
    try:
        o=offset(v); s=IMG[o:IMG.index(b"\0",o)]
        return s.decode() if 2<len(s)<40 and all(32<=c<127 for c in s) else None
    except Exception: return None
def fl(v):
    try: return round(struct.unpack_from("<d",IMG,offset(v))[0],4),round(struct.unpack_from("<f",IMG,offset(v))[0],4)
    except Exception: return None
for a in [x for x in sys.argv[1:] if x != '--full']:
    a=int(a,16)
    if a not in ROWS: print(f'## {a:x}: no function starts here\n'); continue
    r=ROWS[a]; out=[]
    for i in MD.disasm(IMG[offset(a):offset(a)+int(r["size"])],a):
        o=i.op_str.replace("dword ptr ","").replace("byte ptr ","b").replace("qword ptr ","q")
        if i.mnemonic in("int3","nop") or i.mnemonic in("push","pop") and o in("ebx","ebp","esi","edi","ecx"): continue
        m=re.match(r"0x([0-9a-f]+)$",o)
        if i.mnemonic=="call" and m: o=ROWS.get(int(m[1],16),{}).get("name",o)
        elif m and i.mnemonic[0]=="j": o=f"+{int(m[1],16)-a:x}"
        if not FULL and (i.mnemonic in("fnstsw","pop","push","ret") and re.match(r"(ax|e[a-z]+|)$",o) or i.mnemonic=="test" and o.startswith("ah") or i.mnemonic in("sub","add") and o.startswith("esp") or "fs:[0]" in o or o in("ebp, esp","esp, ebp") or i.mnemonic=="and" and o.startswith("esp")): continue
        t=re.search(r"0x([67][0-9a-f]{5})",o)
        if t:
            x=txt(int(t[1],16)); 
            if int(t[1],16) in VARIABLE: o+=f" <{VARIABLE[int(t[1],16)]}>"
            elif x: o+=f" '{x}'"
            elif i.mnemonic.startswith("f"): o+=f" {fl(int(t[1],16))}"
        out.append(f"{i.address-a:x}:{i.mnemonic} {o}")
    print(f"## {a:x} {r['name']} {r['size']}: "+"; ".join(out)+"\n")
