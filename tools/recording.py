#!/usr/bin/env python3
"""Reads the sessions that the original records itself (`-record -demofile=<name>`, re/framework_app.md). A recording holds everything that came from outside:
mouse, keys, the registry, files. So it can hold the player's name and saves: recordings stay in recordings/raw/, which git ignores.

  python tools/recording.py <file>            what is in it, without contents
  python tools/recording.py <file> --events   one line for each command: update, what, values
  python tools/recording.py --test            our reader against the original's own writer and player, in the emulator
"""
import collections, pathlib, random, struct, sys
MARK = 0x42BEEF78
class Bits:
    """The original's bit buffer: lowest bit first, whole bytes at any bit."""
    def __init__(self, data): self.data, self.at = data, 0
    def bits(self, n, signed=False):
        v = 0
        for i in range(n):
            if self.at >> 3 >= len(self.data): break
            v |= (self.data[self.at >> 3] >> (self.at & 7) & 1) << i; self.at += 1
        return v - (1 << n) if signed and v >> (n - 1) else v
    def long(self, signed=True): return self.bits(32, signed)
    def bytes(self, n): return bytes(self.bits(8) for _ in range(n))
    def string(self): return self.bytes(max(0, self.bits(16, True))).decode("latin1")
    def end(self): return len(self.data) * 8 - self.at < 10  # the shortest command has 10; what is left fills the last byte
def boolean(b): return b.bits(8) != 0
def some(b): return b.bytes(b.long())
LONG = {  # number -> name, contents
    0: ("move", lambda b: (b.bits(12), b.bits(12))), 1: ("active", lambda b: (b.bits(1),)), 2: ("minimised", lambda b: (boolean(b),)), 3: ("key down", lambda b: (b.bits(8),)), 4: ("key up", lambda b: (b.bits(8),)),
    5: ("letter", lambda b: (b.bits(8 * (b.bits(1) + 1)),)), 6: ("close", lambda b: ()), 7: ("pointer in", lambda b: ()), 8: ("pointer out", lambda b: ()), 9: ("loaded", lambda b: ()),
    11: ("registry read", lambda b: (b.long(), some(b)) if b.bits(1) else (None,)), 12: ("registry written", lambda b: (b.bits(1),)), 13: ("registry erased", lambda b: ()), 14: ("file there", lambda b: (b.bits(1),)),
    15: ("file read", lambda b: (some(b),) if b.bits(1) else (None,)), 16: ("file written", lambda b: (b.bits(1),)), 17: ("internet", lambda b: (b.long(), b.bits(8), b.string(), b.string())), 18: ("data", lambda b: (some(b),)),  # texts and answers, too
    21: ("wheel", lambda b: (b.bits(8, True),)), 23: ("display", lambda b: (boolean(b), b.bits(8))), 31: ("wait", lambda b: ())}
class Recording:
    def __init__(self, data):
        u32 = lambda a: struct.unpack_from("<I", data, a)[0]
        if len(data) < 24 or u32(0) != MARK: raise ValueError("not a recording")
        self.version, self.seed = u32(4), u32(8); n = struct.unpack_from("<H", data, 12)[0]; self.product = data[14:14 + n].decode("latin1"); at = 14 + n; self.marks = []
        if self.version >= 2: size = u32(at); b = Bits(data[at + 4:at + 4 + size]); self.marks = [(b.string(), b.long()) for _ in range(b.long())]; at += 4 + size
        self.updates = u32(at); self.body = data[at + 4:]
    def commands(self):
        """(update, name, values) in order."""
        b = Bits(self.body); now = 0; x = y = 0
        while not b.end():
            self.at = b.at, now  # where this entry starts, and the time before it
            now += b.bits(4)
            if b.bits(1):
                if b.bits(1): down, button = b.bits(1), b.bits(3, True); yield now, "press" if down else "release", (x, y, button)
                else: x += b.bits(6, True); y += b.bits(6, True); yield now, "move", (x, y)
                continue
            n = b.bits(5)
            if n not in LONG: raise ValueError(f"unknown command {n} at update {now}, bit {b.at}")
            name, read = LONG[n]; values = read(b)
            if n == 0: x, y = values
            if n != 31: yield now, name, values
def full_screen(recording):
    """Was it recorded in full screen? Then positions are those of the screen, else those of the game's 800 x 600."""
    return any(v[0] > 800 or v[1] > 600 for _, n, v in recording.commands() if n == "move")
def in_window(data, width, height):
    """The same recording with the mouse in the game's 800 x 600: the original plays back in a window of that size only, and takes the positions as they are.
    As 0x54ead0 maps them: a picture of 4:3 in the middle of the screen."""
    r = Recording(data); b = Bits(r.body); wide = min(width, height * 4 // 3); high = min(height, width * 3 // 4); left, top = (width - wide) // 2, (height - high) // 2; out = []; x = y = 0
    cut = lambda v, most: max(0, min(most - 1, v))
    put = lambda v, n: out.extend(v >> i & 1 for i in range(n))
    while not b.end():
        start = b.at; time = b.bits(4); moved = False
        if b.bits(1):
            if b.bits(1): b.bits(4)
            else: x += b.bits(6, True); y += b.bits(6, True); moved = True
        else:
            n = b.bits(5); values = LONG[n][1](b)
            if n == 0: x, y = values; moved = True
        if moved: put(time, 4); put(0, 1); put(0, 5); put(cut((x - left) * 800 // wide, 800), 12); put(cut((y - top) * 600 // high, 600), 12)
        else: out.extend(b.data[i >> 3] >> (i & 7) & 1 for i in range(start, b.at))
    body = bytearray((len(out) + 7) // 8)
    for i, bit in enumerate(out): body[i >> 3] |= bit << (i & 7)
    return data[:len(data) - len(r.body)] + bytes(body)
def short(v): return f"<{len(v)} bytes>" if isinstance(v, bytes) else f"<text of {len(v)}>" if isinstance(v, str) else str(v)
def test():
    """The original writes a made-up session, plays it back (what it tells its widgets is written down) and we read the same bytes."""
    from emulate import Machine
    m = Machine(); app = m.alloc(0xA18); buffer = app + 0x5BC; vt, own = m.alloc(0x200), m.alloc(0x200); m.put(app, vt); m.put(app + 0x320, own); m.put(own, vt); told = []
    m.replace(0x6A2B64, lambda x: x.ret()); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1))))
    for i in range(0x80): f = m.alloc(16); m.put(vt + 4 * i, f); pops = {0x90 // 4: 4, 0xF8 // 4: 4, 0xFC // 4: 4}.get(i, 0); m.replace(f, lambda x, p=pops: x.ret(0, p))
    now = lambda: m.u32(app + 0x4E4)
    for at, name, n in ((0x54FB90, "move", 2), (0x54F9D0, "press", 3), (0x54F8C0, "release", 3), (0x54FDD0, "wheel", 1), (0x54FEB0, "key down", 1), (0x54FF20, "key up", 1), (0x54FE20, "letter", 1), (0x54FD70, "pointer out", 2)):
        m.replace(at, lambda x, name=name, n=n: (told.append((now(), name, tuple(struct.unpack("<i", struct.pack("<I", x.arg(i)))[0] for i in range(n)))), x.ret(0, 4 * n)))
    m.replace(0x5D8760, lambda x: x.ret()); m.u.ctl_flush_tb()
    m.call(0x63C200, ecx=buffer); m.write(app + 0x580, b"\1"); rng = random.Random(3); want = []; x = y = 0
    bits = lambda v, n: m.call(0x63C5B0, v, n, ecx=buffer)
    def command(n, *more): m.call(0x5D88D0, ecx=app); bits(0, 1); bits(n, 5); [bits(v, k) for v, k in more]
    for i in range(400):
        m.put(app + 0x4E4, now() + rng.choice((0, 0, 1, 2, 9, 40))); t = now(); what = rng.randrange(12)
        if what < 4: dx, dy = rng.randrange(-32, 32), rng.randrange(-32, 32); x += dx; y += dy; m.call(0x5D88D0, ecx=app); bits(1, 1); bits(0, 1); bits(dx, 6); bits(dy, 6); want.append((t, "move", (x, y)))
        elif what == 4: x, y = rng.randrange(800), rng.randrange(600); command(0, (x, 12), (y, 12)); want.append((t, "move", (x, y)))
        elif what < 7: down, k = rng.randrange(2), rng.choice((1, -1, 2, 3)); m.call(0x5D88D0, ecx=app); bits(1, 1); bits(1, 1); bits(down, 1); bits(k, 3); want.append((t, "press" if down else "release", (x, y, k)))
        elif what == 7: k = rng.randrange(256); command(3, (k, 8)); want.append((t, "key down", (k,)))
        elif what == 8: k = rng.randrange(1, 256); command(5, (0, 1), (k, 8)); want.append((t, "letter", (k,)))
        elif what == 9: k = rng.randrange(-5, 6); command(21, (k, 8)); want.append((t, "wheel", (k,)))
        elif what == 10: command(8); want.append((t, "pointer out", (x, y)))
        else: command(9); want.append((t, "loaded", ()))
    end = now(); start, stop = m.u32(buffer + 0x10), m.u32(buffer + 0x14); body = m.read(start, stop - start)
    head = struct.pack("<IIIH", MARK, 2, 77, 3) + b"1.2" + struct.pack("<I", 4 + 2 + 4 + 4) + struct.pack("<I", 1) + struct.pack("<H", 4) + b"mark" + struct.pack("<I", 9) + struct.pack("<I", end)
    r = Recording(head + body); ours = [(t, n, v) for t, n, v in r.commands()]; plain = [(t, n, v if n != "pointer out" else ()) for t, n, v in want]
    ok1 = ours == plain and (r.seed, r.product, r.marks, r.updates) == (77, "1.2", [("mark", 9)], end)
    m.write(app + 0x580, b"\0\1"); m.write(app + 0x5F4, b"\1"); m.put(app + 0x5F0, 0); m.put(app + 0x5E8, 0, 0); m.call(0x63C3E0, ecx=buffer)
    for t in range(end + 1): m.put(app + 0x4E4, t); m.call(0x5D8AA0, ecx=app)
    ok2 = told == [w for w in want if w[1] != "loaded"]
    print(f"{len(want)} commands over {end} updates written by the original: our reader {'the same' if ok1 else 'DIFFERS'}, the original's player {'the same' if ok2 else 'DIFFERS'}"); 
    if not ok1: print(next(((a, b) for a, b in zip(ours, plain) if a != b), (len(ours), len(plain))))
    if not ok2: print(next(((a, b) for a, b in zip(told, [w for w in want if w[1] != "loaded"]) if a != b), len(told)))
    return not (ok1 and ok2)
def main():
    if "--test" in sys.argv: return test()
    r = Recording(pathlib.Path(sys.argv[1]).read_bytes()); events = list(r.commands()); print(f"version {r.version}, product {r.product}, seed {r.seed}, {r.updates} updates ({r.updates / 100:.0f} s), {len(events)} commands, marks: {len(r.marks)}")
    if "--events" in sys.argv: [print(t, n, *map(short, v)) for t, n, v in events]
    else: print(", ".join(f"{n} {c}" for n, c in collections.Counter(n for _, n, _ in events).most_common()))
if __name__ == "__main__": sys.exit(main())
