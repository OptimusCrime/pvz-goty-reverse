#!/usr/bin/env python3
"""Write the observer's address list from re/functions.csv.

  python tools/probes.py         the named functions (small, for a first run)
  python tools/probes.py all     every function of the game's own code
Functions under 16 bytes are left out: the hook needs room.
"""
import csv, sys
from inventory import RE
OUT = RE.parent / "build/x86/bin/Release/probes.txt"
rows = [r for r in csv.DictReader((RE / "functions.csv").open(encoding="utf-8")) if int(r["size"]) >= 16 and r["category"] == "game"]
if sys.argv[1:] != ["all"]: rows = [r for r in rows if not r["name"].startswith("sub_")]
OUT.write_text("".join(f"{int(r['address'], 16):08x}\n" for r in rows)); print(len(rows), "addresses ->", OUT)
