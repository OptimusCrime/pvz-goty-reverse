#!/usr/bin/env python3
"""Tabulate the shop's 30 items with the game's own routines: page, price by number bought, from which level, when sold out. Writes re/shop.csv.

  python tools/shop.py
"""
import csv, time
from pathlib import Path

def table():
    from world import World
    m = World(); store = m.alloc(0x300); m.put(store + 0x16C, m.app); count = m.user + 0x1EC; m.replace(0x45CA20, lambda x: x.ret(20000))  # today's number
    m.put(m.garden + 4, 0); yes = lambda v: v & 0xFF != 0; page = {}
    for p in range(4):
        m.put(store + 0x1B0, p)
        for i in range(8):
            item = m.call(0x4992D0, eax=i, edx=store)
            if item >= 0: page[item] = (p + 1, i + 1)
    out = []
    def early(item, level, rounds): m.put(m.user + 0x50, level, m.i32(m.user + 0x54), rounds); return yes(m.call(0x499630, eax=item, ecx=store))
    for item in range(30):
        first = next((f"level {n}" for n in range(1, 51) if not early(item, n, 0)), None) or ("after the first adventure" if not early(item, 1, 1) else "never")
        early(item, 1, 1); prices, limit = [], "none"
        start = 1000 if item in (14, 15, 28) else 0
        for n in range(0, 40):
            m.put(count + 4 * item, start + n if start and n else n)
            if item == 26: limit = "not sold"; break
            if yes(m.call(0x499530, edi=item, ebx=store)): limit = n; break
            prices.append(10 * m.call(0x49B1A0, ecx=item))
        m.put(count + 4 * item, 0); shown = "; ".join(f"{p}" for i, p in enumerate(prices) if i == 0 or p != prices[i - 1])
        out.append((item, *page.get(item, ("", "")), first, shown, limit))
    return out

if __name__ == "__main__":
    began = time.time(); rows = table()
    with (Path(__file__).resolve().parents[1] / "re/shop.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow("item,page,place,offered_from,price,stock_at_which_it_is_sold_out".split(",")); w.writerows(rows)
    for r in rows: print(*r)
    print(f"{time.time() - began:.0f} s")
