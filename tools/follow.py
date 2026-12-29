#!/usr/bin/env python3
"""Follow a level in the running game and compare what happens with the notes. Only reads its memory, changes nothing.

  python tools/follow.py [minutes]   wait for a level, follow it until it is left (or the time is up, or Ctrl+C), then report
  python tools/follow.py --replay <file.tape>   the report again from a recorded session, without the game (after a change in the checks)
  python tools/follow.py --accept <file.json> [--write]   functions whose findings all held, at least 5 cases, in a session of the real game become "observed"; without --write only shown
  python tools/follow.py --test      the same on levels run in the emulator, plus runs with a rule broken on purpose
Each line of the report: ok, DIFF or "not seen", the number of cases, the finding and the functions it rests on. Details and the recording
(all records, board, hand, packets, player) go to analysis/observed/.
"""
import collections, csv, gzip, json, os, pickle, random, struct, sys, time
from watch import Memory, attach, board_of
rows = lambda n: csv.DictReader(open(f"re/{n}.csv", encoding="utf-8"))
START = {int(r["type"]): r for r in rows("zombie_start")}; START[24]["health"] = 270; START[13]["head_health"] = 300  # the table: puzzle health, no helmet
NEXT = collections.defaultdict(lambda: collections.defaultdict(set)); LAST = {}
for r in rows("zombie_states"):
    k, s = (r["run"], r["type"]), int(r["state"])
    if LAST.get(k, s) != s: NEXT[int(r["type"])][LAST[k]].add(s)
    LAST[k] = s
PLANT = {}
for r in rows("plant_actions"):
    if r["what"] == "start": w = r["detail"].split(); PLANT[int(r["type"])] = int(w[1]), int(w[5])
for t, s, n in ((13, 17, 18), (13, 18, 19), (13, 19, 0), *((11, s, n) for s in (63, 64, 65, 66) for n in (63, 64, 65, 66))): NEXT[t][s].add(n)  # sled; mode 23
for t in list(NEXT): NEXT[t][14].add(0); NEXT[t][50].add(44)  # risen from a grave, or beside a dancer
for t in list(NEXT):  # every one of them can fall, be driven over or burnt
    for s in {s for v in NEXT[t].values() for s in v} | set(NEXT[t]) | {0}: NEXT[t][s] |= {1, 2, 3}
SUN = {4: 25, 5: 15, 6: 50}; MONEY = {1: 1, 2: 5, 3: 100}
i32 = lambda b, o: struct.unpack_from("<i", b, o)[0]
f32 = lambda b, o: struct.unpack_from("<f", b, o)[0]

class Tape:
    """Reads go through it; keep() writes what changed since the last kept sample, drop() forgets the sample."""
    PIECE = 256
    def __init__(self, read, path): self.source, self.file, self.last, self.now = read, gzip.open(path, "wb", 5), {}, {}
    def read(self, a, n):
        raw = self.source(a, n)
        for i in range(0, n, self.PIECE): self.now[a + i, min(self.PIECE, n - i)] = raw[i:i + self.PIECE]
        return raw
    def keep(self, app, board):
        new = [(a, v) for (a, n), v in self.now.items() if self.last.get((a, n)) != v]; self.last.update(self.now); self.now = {}; pickle.dump((app, board, new), self.file)
    def drop(self): self.now = {}
    def pause(self): self.now = {}; pickle.dump(None, self.file)
class Played:
    """A tape as memory: every range that was ever read, as it was at that sample."""
    def __init__(self, path): self.file, self.pages = gzip.open(path, "rb"), collections.defaultdict(lambda: bytearray(4096))
    def read(self, a, n):
        out = b""
        while len(out) < n: at = a + len(out); k = at & 4095; out += self.pages[at >> 12][k:k + n - len(out)]
        return bytes(out)
    def samples(self):
        while True:
            try: one = pickle.load(self.file)
            except (EOFError, OSError): return
            for a, v in one[2] if one else ():
                while v: k = a & 4095; part = v[:4096 - k]; self.pages[a >> 12][k:k + len(part)] = part; a += len(part); v = v[len(part):]
            yield one and one[:2]

class Follower:
    CHECKS = {  # finding: functions it rests on
        "zombies start with the health, head item and shield of the table": [0x536B00], "zombie states follow one another as in the emulator": [0x53F850],
        "a zombie's age goes up by one per update": [0x53F850], "slowed time is never above 1,000, or 2,000 after a type 14": [0x545430],
        "plants start with the health of the table": [0x463E60], "plants that sleep are asleep by day, awake by night": [0x46E3D0], "a plant's timer starts again at its time between actions, less at most 15": [0x465BE0],
        "coins that hopped out of something are gone within 900 updates": [0x435290], "sun picked up adds 25, 15 or 50": [0x4346F0], "money picked up adds 1, 5 or 100": [0x4346F0], "sun is never above 9,990": [0x41F4D0],
        "after a wave the next is due in 2,500 to 3,099, 4,500 before a big one": [0x4171F0], "a wave cut short is due in 200": [0x4171F0], "zombies of a wave are those of its plan": [0x416400],
        "no row twice running when others are allowed (5 % at most)": [0x411130], "mowers run 3.33 (2.5 in water) per update": [0x45E8F0], "cost of a packet leaves the sun": [0x41F620],
        "a planted packet waits as long as its type's table says": [0x497560], "a waiting packet counts one per update": [0x495880], "straight shots fly 3.33 per update": [0x4758D0],
        "the next sun falls after 425 + 10 for each fallen, 950 at most, and up to 274 more": [0x416F60], "a plant's timer counts one per update": [0x465BE0],
        "slowed, held and frozen time count one per update": [0x53FD20], "ice melts by one per update": [0x4175F0]}
    def __init__(self, m): self.m, self.seen, self.bad, self.old, self.notes = m, collections.Counter(), collections.defaultdict(list), None, collections.Counter(); self.torn = self.samples = 0; self.rows, self.kinds = [], collections.Counter()
    def check(self, what, ok, detail): assert what in self.CHECKS, what; self.seen[what] += 1; ok or self.bad[what].append(detail)
    def pool(self, board, head, size, gone, id_at):
        block, used = self.m.u32(board + head), min(self.m.u32(board + head + 4), 1024); raw = self.m.read(block, used * size) if used else b""
        out = {}
        for i in range(used):
            b = raw[i * size:(i + 1) * size]; ident = i32(b, id_at) & 0xFFFFFFFF
            if ident >> 16 and not b[gone]: out[ident] = b
        return out
    def look(self, app, board):
        m = self.m; u = m.u32; user, bank = u(app + 0x94C), u(board + 0x15C); shots = self.pool(board, 0xE0, 0x94, 0x50, 0x90)
        return dict(time=u(board + 0x5580), mode=u(app + 0x918), level=u(board + 0x5568), scene=u(board + 0x5564), sun=u(board + 0x5578), money=u(user + 0x54), waves=u(board + 0x557C), wave=u(board + 0x5594), due=u(board + 0x55B4), fall=(u(board + 0x5554), i32(m.read(board + 0x5550, 4), 0)), ice=struct.unpack("<6i", m.read(board + 0x63C, 24)),
                    z=self.pool(board, 0xA8, 0x168, 0xEC, 0x164), p=self.pool(board, 0xC4, 0x14C, 0x141, 0x148), c=self.pool(board, 0xFC, 0xD8, 0x38, 0xD0), l=self.pool(board, 0x118, 0x48, 0x30, 0x44),
                    s=shots, slots=[m.read(bank + 0x28 + 0x50 * i, 0x50) for i in range(min(u(bank + 0x24), 10))])
    def sample(self, app, board):
        """Look twice; if anything differs an update was going on meanwhile, and the sample is dropped."""
        tape = self.m.tape if hasattr(self.m, "tape") else None; now = self.look(app, board)
        if now != self.look(app, board): self.torn += 1; tape and tape.drop(); return None
        if tape: tape.read(board, 0x57E0); tape.read(app, 0xA80); tape.read(self.m.u32(app + 0x94C), 0x880); tape.read(self.m.u32(board + 0x150), 0x60); tape.read(self.m.u32(board + 0x178), 0x100); self.pool(board, 0x134, 0xEC, 0x20, 0xE8)
        old, self.old = self.old, now; self.samples += 1
        if old and 0 < now["time"] - old["time"] < 60: self.compare(old, now, now["time"] - old["time"], board)
        if tape: tape.keep(app, board)
        return now
    def pause(self):
        self.old = None; tape = getattr(self.m, "tape", None); tape and tape.pause()
    def compare(self, a, b, gone, board):
        c = self.check; plain = b["mode"] == 0; small = not (plain and b["level"] == 25 or b["mode"] == 25)  # not the levels with small zombies
        for i, z in b["z"].items():
            t, s = i32(z, 0x24), i32(z, 0x28); before = a["z"].get(i)
            if before is None:
                self.kinds[t] += 1; r = START.get(t)
                bitten = any(o[0xB8] and i32(o, 0x1C) == i32(z, 0x1C) for o in (*a["z"].values(), *b["z"].values()))  # a turned zombie in its row may have bitten it already
                if r and small and i32(z, 0x60) <= gone + 1 and t != 25 and not bitten:
                    want = [int(r[k] or 0) for k in ("health", "head_health", "shield_health")]; want[1] *= not (t == 13 and i32(z, 0xF0)); got = [i32(z, 0xC8), i32(z, 0xD0), i32(z, 0xDC)]
                    c("zombies start with the health, head item and shield of the table", got == want, f"type {t}: {got}, table {want}")
                w = i32(z, 0x6C)
                if 0 <= w < b["waves"] and i32(z, 0x60) <= gone + 1 and s not in (4,) and b["mode"] not in (16, 32, 35) and not (plain and b["level"] == 50): self.plan(b, board, w, t); self.rows.append((w, i32(z, 0x1C), t))
                continue
            c("a zombie's age goes up by one per update", abs(i32(z, 0x60) - i32(before, 0x60) - gone) <= 1, f"type {t}: {i32(z, 0x60) - i32(before, 0x60)} in {gone}")
            s0 = i32(before, 0x28)
            if s != s0 and t in NEXT and t != 25:
                reach, front = {s0}, {s0}
                for _ in range(1 + gone // 10): front = {n for f in front for n in NEXT[t].get(f, ())} - reach; reach |= front
                c("zombie states follow one another as in the emulator", s in reach, f"type {t}: {s0} to {s}"); self.notes[f"type {t}: {s0} -> {s}"] += 1
            cold = i32(z, 0xAC); c("slowed time is never above 1,000, or 2,000 after a type 14", cold <= (2000 if b["mode"] or any(i32(p, 0x24) == 14 for p in a["p"].values()) or cold <= i32(before, 0xAC) else 1000), f"type {t}: {cold}")
            for at, full in ((0xAC, 1000), (0xB0, 400), (0xB4, 300)):  # only of the living; a new hit in between sets the time to full, or more
                v0, v1 = i32(before, at), i32(z, at)
                if 0 < v1 < v0 and s not in (1, 2, 3): c("slowed, held and frozen time count one per update", v0 - v1 == gone or v0 - v1 < gone and v1 >= full - gone, f"type {t}, {at:#x}: {v0} to {v1} in {gone}")
        for v0, v1 in zip(a["ice"], b["ice"]):
            if 0 < v1 < v0 < 1 << 30: c("ice melts by one per update", v0 - v1 == gone or v0 - v1 < gone and v1 >= 3000 - gone, f"{v0} to {v1} in {gone}")
        n, due = b["fall"]
        if plain and n == a["fall"][0] + 1: low = min(425 + 10 * n, 950); c("the next sun falls after 425 + 10 for each fallen, 950 at most, and up to 274 more", low - gone <= due <= low + 274, f"number {n}: {due}")
        for i, p in b["p"].items():
            t = i32(p, 0x24); before = a["p"].get(i)
            if before is None:
                if t in PLANT and plain: c("plants start with the health of the table", i32(p, 0x40) == PLANT[t][0], f"type {t}: {i32(p, 0x40)}, table {PLANT[t][0]}")
                if t in (8, 9, 10, 12, 13, 14, 15, 24, 31, 42) and plain and b["scene"] < 6: c("plants that sleep are asleep by day, awake by night", bool(p[0x143]) == (b["scene"] not in (1, 3, 5)), f"type {t} scene {b['scene']}: asleep {p[0x143]}")
                continue
            if p[0x142]: continue  # crushed flat: it does nothing any more
            every, n0, n1 = i32(p, 0x5C), i32(before, 0x58), i32(p, 0x58)
            if 0 < n1 < n0 and i32(p, 0x48) == 1 and not p[0x143] and not before[0x143]: c("a plant's timer counts one per update", n0 - n1 == gone or n1 >= every - 15 - gone, f"type {t}: {n0} to {n1} in {gone}")
            if every and n1 > n0 and i32(p, 0x48) == 1: c("a plant's timer starts again at its time between actions, less at most 15", every - 15 - gone <= n1 <= every, f"type {t}: {n1} of {every}")
        added = {"sun": 0, "money": 0}; late = 0
        for i, o in a["c"].items():
            k = i32(o, 0x58)
            if i not in b["c"]:
                if o[0x50] and k in SUN: added["sun"] += SUN[k]
                elif o[0x50] and k in MONEY: added["money"] += MONEY[k]
                late += o[0x50] and k in {**SUN, **MONEY}
                if not o[0x50] and i32(o, 0x5C) in (2, 3) and k in (1, 2, 4, 5, 6) and b["mode"] not in (43, 50) and not o[0xC9]: c("coins that hopped out of something are gone within 900 updates", i32(o, 0x4C) <= 900, f"kind {k}: age {i32(o, 0x4C)}")
        planted = any(q1[0x49] and not q0[0x49] for q0, q1 in zip(a["slots"], b["slots"])) or any(i not in a["p"] for i in b["p"])
        if late:
            if added["sun"] and not planted and b["sun"] >= a["sun"]: c("sun picked up adds 25, 15 or 50", b["sun"] - a["sun"] == added["sun"] or b["sun"] >= 9990, f"{b['sun'] - a['sun']}, expected {added['sun']}")
            if added["money"]: c("money picked up adds 1, 5 or 100", b["money"] - a["money"] == added["money"] or b["money"] >= 99999, f"{b['money'] - a['money']}, expected {added['money']}")
        c("sun is never above 9,990", b["sun"] <= 9990, b["sun"])
        if plain and b["wave"] == a["wave"] + 1 and b["wave"] < b["waves"] and b["level"] not in (5, 15, 25, 35, 50):
            due = b["due"]; big = self.big(b, b["wave"]); c("after a wave the next is due in 2,500 to 3,099, 4,500 before a big one", 4500 - gone <= due <= 4500 if big else 2500 - gone <= due <= 3099, f"wave {b['wave']} big {big}: {due}")
        elif plain and b["level"] != 1 and b["wave"] == a["wave"] and a["due"] - b["due"] > gone + 5: c("a wave cut short is due in 200", 200 - gone <= b["due"] <= 200, f"{a['due']} to {b['due']}")
        for i, l in b["l"].items():
            o = a["l"].get(i)
            if o and i32(o, 0x2C) == i32(l, 0x2C) == 2 and i32(l, 0x20) == i32(o, 0x20) == 0: v = (f32(l, 8) - f32(o, 8)) / gone; c("mowers run 3.33 (2.5 in water) per update", abs(v - (2.5 if i32(l, 0x34) == 1 else 3.33)) < 0.03, f"kind {i32(l, 0x34)}: {v:.2f}")
        for q0, q1 in zip(a["slots"], b["slots"]):
            t = i32(q1, 0x34); w0, w1 = q0[0x49], q1[0x49]
            if not (0 <= t < 48) or i32(q0, 0x34) != t: continue
            if w1 and not w0 and plain: want = self.m.u32(0x726978 + 36 * t + 20); c("a planted packet waits as long as its type's table says", i32(q1, 0x28) == want, f"type {t}: {i32(q1, 0x28)}, table {want}")
            if w0 and w1 and i32(q1, 0x4C) == i32(q0, 0x4C): d = i32(q1, 0x24) - i32(q0, 0x24); c("a waiting packet counts one per update", abs(d - gone) <= 1, f"type {t}: {d} in {gone}")
        for i, o in b["s"].items():
            q = a["s"].get(i)
            if q and i32(o, 0x58) == i32(q, 0x58) == 0 and b["mode"] not in (26, 44) and i32(o, 0x60) > gone: v = (f32(o, 0x30) - f32(q, 0x30)) / gone; c("straight shots fly 3.33 per update", abs(v - 3.33) <= 3.4 / gone, f"type {i32(o, 0x5C)}: {v:.2f}")
        new = [i32(p, 0x24) for i, p in b["p"].items() if i not in a["p"]]
        if len(new) == 1 and plain and b["sun"] < a["sun"] and not late and b["level"] % 5: cost = self.m.u32(0x726978 + 36 * new[0] + 16); c("cost of a packet leaves the sun", a["sun"] - b["sun"] == cost, f"type {new[0]}: {a['sun'] - b['sun']}, table {cost}")
    def big(self, b, w):  # w counted from 0: is the wave to come a big one?
        rounds = self.m.u32(self.m.u32(self.m.u32(0x731C50) + 0x94C) + 0x58); every = 10 if rounds or b["waves"] >= 10 else b["waves"]
        return w % every == every - 1 and not (b["level"] == 1 and not rounds)
    def plan(self, b, board, w, t):
        plan = struct.unpack("<50i", self.m.read(board + 0x6CC + 200 * w, 200)); plan = plan[:plan.index(-1)] if -1 in plan else plan
        if t in (24, 20, 9, 10): return  # brought by others
        if 13 in plan and t == 0 or b["scene"] == 1 or w == b["waves"] - 1: return  # replaced, or risen from graves and water
        self.check("zombies of a wave are those of its plan", t in plan, f"wave {w}: type {t}, plan {plan}")
    def report(self):
        by = collections.defaultdict(list); [by[w].append(r) for w, r, t in self.rows]; seq = [r for w in sorted(by) for r in by[w]]
        if len(seq) > 100 and len(set(seq)) > 1: twice = sum(x == y for x, y in zip(seq, seq[1:])) / len(seq); self.check("no row twice running when others are allowed (5 % at most)", twice <= 0.05, f"{twice:.3f} of {len(seq)}")
        wrong = 0
        for what, functions in self.CHECKS.items():
            n, bad = self.seen[what], self.bad[what]; wrong += bool(bad); print(f"{'DIFF    ' if bad else 'ok      ' if n else 'not seen'} {n:6} {what}  [{' '.join(f'{a:x}' for a in functions)}]"); [print("          ", d) for d in list(dict.fromkeys(map(str, bad)))[:5]]
        print("zombie types seen", dict(sorted(self.kinds.items())), "| samples", self.samples, "dropped", self.torn); return wrong
    def save(self, name):
        name += ".json"; json.dump({"seen": self.seen, "different": self.bad, "states": self.notes, "types": self.kinds}, open(name, "w"), indent=1); print("details in", name)

def replay(path):
    p = Played(path); m = Memory(p.read); f = Follower(m)
    for one in p.samples():
        if one is None: f.old = None
        else: f.sample(*one)
    p.file.close(); return f

def accept(path, write):
    """Status from a report. A function counts only if no finding that rests on it differed."""
    from inventory import table
    from name import update
    d = json.load(open(path)); seen, bad = d["seen"], {k for k, v in d["different"].items() if v}; held = collections.Counter(); doubt = set()
    for what, functions in Follower.CHECKS.items():
        for a in functions: held[a] += seen.get(what, 0); doubt |= {a} if what in bad else set()
    rows = {int(r["address"], 16): r for r in table("functions.csv")}; new = [rows[a] for a in sorted(held) if held[a] >= 5 and a not in doubt and rows[a]["status"] == "documented"]
    for r in new: print(f"{r['address']} {r['name']}: {held[int(r['address'], 16)]} cases")
    for a in sorted(doubt): print(f"{a:#010x} {rows[a]['name']}: a finding differed, stays {rows[a]['status']}")
    print(len(new), "functions", "set to observed" if write else "could become observed; nothing written (--write does it)")
    if write and new: update([(int(r["address"], 16), r["name"], "observed", r["doc"] or "-", r["notes"]) for r in new])

def use_packet(m, i, look, forget):
    """Plant type 0 or 1 from the bank through the program's own clicks, as a player does."""
    q = m.u32(m.board + 0x15C) + 0x28; column, row = 5 + i % 3, i // 3
    if m.read(q + 0x49, 1)[0]: return
    m.call(0x4981D0, esi=q, edi=i % 2, edx=0xFFFFFFFF); m.put(q + 0x24, 0, 0); m.write(q + 0x48, b"\1\0"); m.put(m.board + 0x5578, 300); forget(); look(); m.step(); look(); m.step()
    m.call(0x496C30, q); m.call(0x413250, m.board, 80 + 80 * column, 130 + 100 * row, ecx=1)

def emulated(job):
    """A level in the emulator, looked at every few updates as from outside. broken: a rule changed on purpose."""
    level, plants, broken, updates = (*job, 14000)[:4]; import contextlib, io, tempfile
    from world import World
    m = World(level=level, random=level) if isinstance(level, int) else World(mode=level[1], random=level[1]); mem = Memory(m.read); path = os.path.join(tempfile.gettempdir(), f"follow_{os.getpid()}.tape"); tape = mem.tape = Tape(m.read, path); mem.read = tape.read; m.begin(); m.put(m.board + 0x5578, 500); f = Follower(mem); n = 0; out = io.StringIO(); app = m.app; f.sample(app, m.board)
    any_plant = random.Random(plants) if isinstance(plants, int) else None  # a number instead of a list: any plant anywhere the original allows, all the time
    for col, row, kind in [] if any_plant else plants: m.add_plant(col, row, kind); f.sample(app, m.board); m.step()
    if broken == "sun": m.write(0x4346F0 + 0x1F, m.read(0x4346F0 + 0x1F, 0)) or m.replace(0x4346F0, lambda x: (x.write(x.eax + 0x38, b"\1"), x.put(m.board + 0x5578, x.u32(m.board + 0x5578) + 30), x.ret()))
    while n < updates and not m.lost:
        m.step(26); n += 26  # more than 25: the fast way
        for _ in range(4 if any_plant and n % 104 < 26 else 0):
            c, r, k = any_plant.randrange(9), any_plant.randrange(6), any_plant.randrange(48)
            if m.call(0x411520, m.board, c, k, eax=r) == 0: m.add_plant(c, r, k)
        if broken == "health": [m.put(z + 0xC8, 260) for z in m.zombies() if m.i32(z + 0x60) <= 26 and m.i32(z + 0xC8) == 270]
        if broken == "timers" and n % 400 < 27: [m.put(p + 0x58, m.i32(p + 0x58) + 7) for p in m.plants() if m.i32(p + 0x58) > 40]; [m.put(z + 0xAC, m.i32(z + 0xAC) - 9) for z in m.zombies() if m.i32(z + 0xAC) > 40]; m.put(m.board + 0x5554, m.i32(m.board + 0x5554) + 30)
        if broken == "age" and n % 400 < 27: [m.put(z + 0x60, m.i32(z + 0x60) + 5) for z in m.zombies()]
        if broken != 'lying' and n % 200 < 27: [m.call(0x435DC0, ecx=c) for c in m.coins() if m.i32(c + 0x58) in (1, 2, 3, 4, 5, 6) and not m.read(c + 0x50, 1)[0]]
        if n % 1500 < 26 and not broken and n < 13000 and isinstance(level, int): use_packet(m, n // 1500, lambda: f.sample(app, m.board), f.pause)
        f.sample(app, m.board)
    tape.file.close(); again = replay(path); same = (again.seen, again.bad, again.kinds) == (f.seen, f.bad, f.kinds)
    with contextlib.redirect_stdout(out): wrong = f.report(); print("replayed from the tape:", "the same" if same else "DIFFERENT", os.path.getsize(path) // 1024, "KB"); wrong += 0 if same else 100
    os.remove(path)
    return job[:3], wrong, n, out.getvalue()

if __name__ == "__main__":
    if sys.argv[1:] == ["--test"]:
        from concurrent.futures import ProcessPoolExecutor
        lawn = [(c, r, k) for r in range(5) for c, k in ((0, 1), (1, 0), (2, 5), (4, 3))]; jobs = [(9, lawn, ""), (13, [(c, r, k) for c, r, k in lawn if k != 5] + [(3, r, 8) for r in range(5)], ""), (8, [(c, r, k) for c, r, k in lawn if r], "lying"), (9, lawn, "sun"), (9, lawn, "health"), (9, lawn, "age"), (9, lawn, "timers")]; fail = 0
        with ProcessPoolExecutor(7) as pool:
            for (level, _, broken), wrong, n, text in pool.map(emulated, jobs): good = (wrong > 0) == (broken not in ('', 'lying')); fail += not good; print(f"== level {level} {'broken: ' + broken if broken else 'as it is'}, {n} updates: {'as expected' if good else 'NOT as expected'}\n{text}" if broken in ('', 'lying') or not good else f"== level {level} broken: {broken}: noticed")
        print("PASS" if not fail else "FAIL"); sys.exit(fail)
    if sys.argv[1:2] == ["--accept"]: accept(sys.argv[2], "--write" in sys.argv); sys.exit()
    if sys.argv[1:2] == ["--replay"]: sys.exit(bool(replay(sys.argv[2]).report()))
    os.makedirs("analysis/observed", exist_ok=True); name = time.strftime("analysis/observed/%Y%m%d-%H%M%S"); tape = None
    end = time.time() + 60 * float(sys.argv[1]) if len(sys.argv) > 1 else 1e18; print("Waiting for the game and a level (Ctrl+C ends and reports)."); f = None
    try:
        while time.time() < end:
            game = attach()
            if not game: time.sleep(2); continue
            tape = tape or Tape(None, name + ".tape"); tape.source = game[1].read; game[1].read = tape.read; game[1].tape = tape; f = f or Follower(game[1]); f.m = game[1]
            try:
                while time.time() < end:
                    app, board = board_of(f.m)
                    if app and board and f.m.u32(app + 0x91C) == 3: f.sample(app, board); time.sleep(0.03)
                    elif f.seen and not board: raise EOFError
                    else: tape.drop(); f.old and f.pause(); time.sleep(0.5)
            except EOFError: break
            except OSError: time.sleep(2)
    except KeyboardInterrupt: pass
    if f: tape.file.close(); wrong = f.report(); f.save(name); sys.exit(bool(wrong))
