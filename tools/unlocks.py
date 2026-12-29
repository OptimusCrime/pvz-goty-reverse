#!/usr/bin/env python3
"""Which mode is open for which player record: runs the list screen's own lock test (0x4325e0). Writes re/unlocks.csv.

  python tools/unlocks.py
For every mode: the answer in the first adventure, after it, and how many wins on the same page open it (wins are given to the
other modes of the page in their order in the table, never to the mode itself). Answer 0 is open.
"""
import csv
from inventory import RE
from survey import u32
from world import World
TABLE = 0x72A370
MODES = [tuple(u32(TABLE + 24 * i + 4 * k) for k in range(5)) for i in range(72)]
def main():
    m = World(level=1); screen = m.alloc(0x1FC); m.put(screen + 0x1D8, m.app)
    def lock(index, rounds, wins=(), level=1):
        m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds)
        for mode, *_ in MODES: m.put(m.user + 0x5C + 4 * (mode - 1), 0)
        for mode in wins: m.put(m.user + 0x5C + 4 * (mode - 1), 10 if 6 <= mode <= 10 else 5 if mode <= 5 else 1)
        return m.call(0x4325E0, limit=200000, eax=index, edi=screen) & 0xFFFFFFFF
    rows = []
    for i, (mode, _, page, row, column) in enumerate(MODES):
        family = [x[0] for x in MODES if x[2] == page and x[0] != mode and (page != 3 or (x[0] < 61) == (mode < 61))]
        order = sorted(family, key=lambda v: next((x[3], x[4]) for x in MODES if x[0] == v))
        first = next((n for n in range(len(order) + 1) if not lock(i, 0, order[:n])), "")
        later = next((n for n in range(len(order) + 1) if not lock(i, 1, order[:n])), "")
        rows.append([mode, page, row, column, lock(i, 0), first, lock(i, 1), later])
    with open(RE / "unlocks.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow("mode page row column answer_first_adventure wins_needed_first_adventure answer_later wins_needed_later".split()); w.writerows(rows)
    print(len(rows), "modes")
if __name__ == "__main__": main()
