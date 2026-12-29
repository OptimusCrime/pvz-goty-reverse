#!/usr/bin/env python3
"""Which of our functions have run in the running game, in recordings that came out the same in every checksum (session.py play <name> ours, play_made.py).

  python tools/in_game.py            only tells
  python tools/in_game.py --write    writes re/in_game.csv (function, recordings, calls) and sets those functions to "observed" in re/functions.csv
What it proves: in these recordings nothing in level, objects, sun and random numbers differed with our function in the original's place. Not that every way through it was taken: that is what re/verified.csv says.
"""
import collections, csv, io, sys
from session import RAW, ROOT
from trace import align, compare, rows
def main():
    calls, plays, used = collections.Counter(), collections.Counter(), []
    for f in sorted(RAW.glob("*.counts")):
        name = f.name[:-len(".counts")]; first, ours = RAW / f"{name}.recorded.trace", RAW / f"{name}.ours.trace"
        if not first.exists() or not ours.exists() or ours.stat().st_mtime > f.stat().st_mtime + 60: continue
        a, b = align(rows(first.read_bytes()), rows(ours.read_bytes()))
        if not a or len(b) < .98 * len(rows(first.read_bytes())) or compare(a, b): print(f"left out: {name} was not the same to its end"); continue
        used.append(name)
        for line in f.read_text().splitlines(): n, c = line.split(); calls[n] += int(c); plays[n] += 1
    path = ROOT / "re/functions.csv"; text = path.read_text(encoding="utf-8"); table = list(csv.DictReader(io.StringIO(text))); ours = {r["name"] for r in csv.DictReader(open(ROOT / "re/verified.csv", encoding="utf-8"))}
    print(f"{len(used)} recordings the same; {len(calls)} of our {len(ours)} functions ran in them"); print("not yet:", " ".join(sorted(ours - set(calls)))[:3000])
    if "--write" not in sys.argv: return 0
    with open(ROOT / "re/in_game.csv", "w", encoding="utf-8", newline="\n") as out: out.write("name,recordings,calls\n"); out.writelines(f"{n},{plays[n]},{calls[n]}\n" for n in sorted(calls))
    lines = text.split("\n"); head = lines[0].split(","); at = {r["name"]: r["status"] for r in table}; done = 0
    for i, line in enumerate(lines[1:], 1):
        cells = next(csv.reader([line]), None)
        if cells and cells[head.index("name")] in calls and cells[head.index("status")] == "documented": lines[i] = line.replace(",documented,", ",observed,", 1); done += 1
    path.write_text("\n".join(lines), encoding="utf-8", newline="\n"); print(f"{done} set to observed"); return 0
if __name__ == "__main__": sys.exit(main())
