#!/usr/bin/env python3
"""Compare re/waves.md with the original wave planner, run in the emulator (tools/emulate.py)."""
import struct, sys
from emulate import Machine
SPECIAL = {5: 4, 10: 3, 20: 3, 25: 4, 30: 3, 40: 3, 45: 2}  # adventure levels whose points are multiplied

def world(level, rounds, mode=0):
    m = Machine(); b, app, user, part = m.alloc(0x57D8), m.alloc(0xA18), m.alloc(0x6500), m.alloc(0x100)
    m.put(b, 0x6ECC60); m.put(b + 0xA4, app); m.put(b + 0x178, part); m.put(part, app, b); m.put(b + 0x5568, level)
    m.put(app + 0x868, b); m.put(app + 0x94C, user); m.put(app + 0x918, mode); m.put(user + 0x50, level); m.put(user + 0x58, rounds)
    m.put(0x731C50, app); m.put(0x731CDC, app)
    return m, b

def seed(m, value):
    """The generator at 0x7e2e00 is a Mersenne Twister: 624 numbers, then its position."""
    s = [value & 0xFFFFFFFF]
    for i in range(1, 624): s.append((1812433253 * (s[-1] ^ s[-1] >> 30) + i) & 0xFFFFFFFF)
    m.write(0x7E2E00, struct.pack("<625I", *s, 624))

def plan(level, rounds, value=1):
    m, b = world(level, rounds); seed(m, value)
    m.call(0x40DF70, edi=b, edx=level); allowed = [t for t in range(34) if m.read(b + 0x54EC + t, 1)[0]]
    m.call(0x40C7D0, edi=b); waves = []
    for w in range(m.u32(b + 0x557C)):
        p = list(struct.unpack("<50i", m.read(b + 0x6CC + 200 * w, 200))); waves.append(p[:p.index(-1)] if -1 in p else p)
    return m, allowed, waves

def rule(level, rounds, w, count, cost_of, new):
    """What re/waves.md says: (opening crowd, points left for the rest, least the rest costs)."""
    every = 10 if rounds or count >= 10 else count
    big = w % every == every - 1 and not (level == 1 and not rounds)
    points = 2 * w // 5 + 1 if rounds and level != 5 else w // 3 + 1; crowd = []
    if big: crowd = [0] * min(points, 8) + [1]; points = int(points * 2.5) - sum(map(cost_of, crowd))
    points *= SPECIAL.get(level, 1)
    # a type new in this level is placed even when it costs more than the points left
    return crowd, points, max(points, cost_of(new)) if new is not None else points

if __name__ == "__main__":
    total = 0; bad = []
    for value in range(1, 6):
        for rounds in (0, 1):
            for level in range(1, 51):

                m, allowed, waves = plan(level, rounds, value); cost_of = lambda t: m.u32(0x723B18 + 0x1C * t + 8)
                table = m.u32(0x72ACB8 + 4 * (level - 1)); want = 8 if level == 15 else table if not rounds or level in (10, 20, 30) else 20 if table < 10 else table + 10
                if len(waves) != want: bad.append((rounds, level, "waves", len(waves), want))
                first = [t for t in range(34) if m.u32(0x723B18 + 0x1C * t + 0xC) == level and t]  # level 50's type 25 is placed though not in the allowed list
                for w, p in enumerate(waves):
                    total += 1; last = w == len(waves) - 1; new = first[0] if first and (last or w == (6 if first[0] in (16, 17) else len(waves) // 2)) else None
                    crowd, points, least = rule(level, rounds, w, len(waves), cost_of, new)
                    if level == 45 and crowd:  # five of type 20 first; before the last wave nothing else
                        if p[:5] != [20] * 5 or (not last and len(p) != 5): bad.append((rounds, level, w, "type 20", p))
                        if not last: continue
                        p = p[5:]; points = -99  # the rest only has to contain the crowd and the types not yet placed
                    if p[:len(crowd)] != crowd: bad.append((rounds, level, w, "crowd", p)); continue
                    cost = sum(map(cost_of, p[len(crowd):])); full = len(p) == 50
                    ok = cost == points or full or (new is not None and points <= cost <= points + cost_of(new)) or (last and cost > points)
                    if not ok or any(t not in allowed + [0, 1] + first + [2, 3, 4, 5] * (level == 15 and last) for t in p): bad.append((rounds, level, w, "last" if last else "", "cost", cost, "points", points, "new", new, p[:12]))
                missing = [t for t in allowed if t not in sum(waves, []) and t != 19]
                if missing: bad.append((rounds, level, "allowed but never placed", missing))
    print(total, "waves planned by the original;", len(bad), "differ from the rule"); print(*bad[:40], sep="\n"); sys.exit(bool(bad))
