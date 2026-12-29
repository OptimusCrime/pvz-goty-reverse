#!/usr/bin/env python3
"""re/functions.csv: one row per function. `init` creates it, `sync` rebuilds it
after a new survey and keeps every name and status set by hand, `check` verifies it.

status: unknown     only its region is known (re/regions.csv)
        classified  its class or role is known from a vtable or strings
        identified  read, and named for what it does
        documented  behaviour written up in our own words in re/
        observed    the write-up was checked against the running original
"""
import bisect, collections, csv, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
RE = ROOT / "re"
STATUSES = ("unknown", "classified", "identified", "documented", "observed")
COLUMNS = ["address", "size", "category", "group", "name", "status", "doc", "notes"]

def table(name, delimiter=","):
    with (RE / name).open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter=delimiter))

def sync():
    init({r["address"]: r for r in table("functions.csv")})

def init(kept=None):
    if kept is None and (RE / "functions.csv").exists():
        raise SystemExit("re/functions.csv exists; use sync")
    kept = kept or {}
    regions = table("regions.csv")
    starts = [int(r["start"], 16) for r in regions]
    owners = collections.defaultdict(set)
    for t in table("vtables.tsv", "\t"):
        for i, slot in enumerate(t["slots"].split()):
            owners[int(slot, 16)].add((t["class"], i))
    for t in table("vtables_unnamed.tsv", "\t"):
        for i, slot in enumerate(t["slots"].split()):
            owners[int(slot, 16)].add((f"vtable_{int(t['vtable'], 16):06x}", i))
    installs = collections.defaultdict(set)
    for t in table("vtables_unnamed.tsv", "\t"):
        for by in t["installed_by"].split():
            installs[int(by, 16)].add(f"vtable_{int(t['vtable'], 16):06x}")
    rows = []
    for f in table("functions_baseline.tsv", "\t"):
        a = int(f["address"], 16)
        region = regions[bisect.bisect_right(starts, a) - 1]
        status, notes = "unknown", ""
        if owners[a]:
            status = "classified"
            used = sorted(owners[a])
            notes = "vtable slot of " + ", ".join(f"{c}[{i}]" for c, i in used[:3])
            notes += f" and {len(used) - 3} more" if len(used) > 3 else ""
        if installs[a]:
            status = "classified"
            notes = (notes + "; " if notes else "") + "constructs or destroys " + ", ".join(sorted(installs[a])[:4])
        row = [f["address"], f["size"], region["category"], region["group"], f"sub_{a:08x}", status, "", notes]
        old = kept.pop(f["address"], None)
        if old and not old["name"].startswith("sub_"):
            row[4:] = [old["name"], old["status"], old["doc"], old["notes"]]
        rows.append(row)
    if any(not r["name"].startswith("sub_") for r in kept.values()):
        raise SystemExit("named rows would be lost: " + ", ".join(kept))
    with (RE / "functions.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(COLUMNS); w.writerows(rows)
    print(len(rows), "rows")

def check():
    rows, errors, names, last = table("functions.csv"), [], {}, -1
    known = {f["address"] for f in table("functions_baseline.tsv", "\t")}
    for n, r in enumerate(rows, 2):
        a = int(r["address"], 16)
        if a <= last: errors.append(f"line {n}: not sorted")
        last = a
        if r["address"] not in known: errors.append(f"line {n}: not in the baseline")
        if r["status"] not in STATUSES: errors.append(f"line {n}: status {r['status']}")
        if r["status"] in ("documented", "observed") and not (r["doc"] and (ROOT / r["doc"].split("#")[0]).exists()):
            errors.append(f"line {n}: {r['status']} needs an existing doc")
        if names.setdefault(r["name"], n) != n: errors.append(f"line {n}: name used on line {names[r['name']]}")
    if len(rows) != len(known): errors.append(f"{len(rows)} rows, {len(known)} known functions")
    print("\n".join(errors) or f"ok: {len(rows)} rows")
    return bool(errors)

if __name__ == "__main__":
    command = sys.argv[1] if len(sys.argv) > 1 else "check"
    sys.exit({"init": init, "sync": sync, "check": check}[command]())
