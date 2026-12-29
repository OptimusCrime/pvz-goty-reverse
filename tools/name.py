#!/usr/bin/env python3
"""Set rows of re/functions.csv: python tools/name.py <address> <name> <status> <doc or -> <notes>"""
import csv, sys
from inventory import COLUMNS, RE, STATUSES, table
def update(changes):
    rows = table("functions.csv"); index = {int(r["address"], 16): r for r in rows}
    for address, name, status, doc, notes in changes:
        assert status in STATUSES, status
        index[address].update(name=name, status=status, doc="" if doc == "-" else doc, notes=notes)
    with (RE / "functions.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, COLUMNS, lineterminator="\n"); w.writeheader(); w.writerows(rows)
if __name__ == "__main__":
    if len(sys.argv) != 6: raise SystemExit(__doc__)
    update([(int(sys.argv[1], 16), *sys.argv[2:])])
