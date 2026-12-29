#!/usr/bin/env python3
"""Check findings in re/ against original functions run in the emulator. Each check prints ok or DIFF."""
import struct, sys, zlib
from check_waves import seed, world
from emulate import Machine
import userfile
BAD = []
def check(what, got, want):
    ok = got == want; print("ok  " if ok else "DIFF", what, "" if ok else f"got {got!r}, expected {want!r}"); ok or BAD.append(what)

def checksum():
    m = Machine(); data = bytes(range(256)) * 3; a = m.alloc(1000); m.write(a, data)
    check("checksum 0x637a60 is CRC-32", m.call(0x637A60, 0, a, len(data)) & 0xFFFFFFFF, zlib.crc32(data))

def random_numbers():
    import random
    m = Machine(); seed(m, 5489); got = [m.call(0x6052F0, 1 << 30) for _ in range(1500)]
    s = [5489]
    for i in range(1, 624): s.append((1812433253 * (s[-1] ^ s[-1] >> 30) + i) & 0xFFFFFFFF)
    r = random.Random(); r.setstate((3, (*s, 624), None)); plain = [r.getrandbits(32) for _ in range(1500)]
    check("random numbers are a Mersenne Twister with the top bit cut off", got, [(x & 0x7FFFFFFF) % (1 << 30) for x in plain])

def pools():
    m, b = world(1, 0)
    for name, alloc, head, size, id_at, reg in (("zombies", 0x4219D0, 0xA8, 0x168, 0x164, "esi"), ("plants", 0x421A80, 0xC4, 0x14C, 0x148, "esi"), ("projectiles", 0x421B60, 0xE0, 0x94, 0x90, "edi"), ("coins", 0x421C40, 0xFC, 0xD8, 0xD0, "edi"), ("grid items", 0x421DC0, 0x134, 0xEC, 0xE8, "esi")):
        block = m.alloc(size * 64); m.put(b + head, block, 0, 64, 0, 0, 0xFFFE)
        got = [m.call(alloc, **{reg: b + head}) for _ in range(4)]
        check(f"{name}: records follow each other", got, [block + size * i for i in range(4)])
        check(f"{name}: ids, upper half never 0", [m.u32(g + id_at) for g in got], [0xFFFE0000, 0xFFFF0001, 0x00010002, 0x00020003])
        check(f"{name}: header after four", [m.u32(b + head + 4 * i) for i in (1, 3, 4)], [4, 4, 4])

def plant_numbers():
    m, b = world(1, 0); T = 0x726978
    check("sun cost and recharge come from the plant table", [(m.call(0x46DFA0, eax=t, edx=-1 & 0xFFFFFFFF), m.call(0x46E3A0, ecx=t, edx=0xFFFFFFFF)) for t in range(48)], [(m.u32(T + 36 * t + 16), m.u32(T + 36 * t + 20)) for t in range(48)])
    check("type 48 takes them from the plant it copies", [(m.call(0x46DFA0, eax=48, edx=t), m.call(0x46E3A0, ecx=48, edx=t)) for t in range(40)], [(m.u32(T + 36 * t + 16), m.u32(T + 36 * t + 20)) for t in range(40)])

def player_file():
    """Let the original write a player record, read it with our reader, and let the original read it back."""
    import random
    r = random.Random(1); m = Machine(); SIZE = 0x6484; a, b = m.alloc(SIZE), m.alloc(SIZE); raw = bytearray(r.randbytes(SIZE))
    for at in (*range(0x24, 0x4E), 0x380, 0x381, *range(0x646C, 0x6480)): raw[at] &= 1
    struct.pack_into("<i", raw, 0x37C, 7); struct.pack_into("<i", raw, 0x4848, 3); m.write(a, bytes(raw))
    out, ctx = m.alloc(0x20), m.alloc(0x20); m.put(out, 0, 0, m.alloc(0x8000), 0, 0x8000); m.put(ctx, 0, 0, out, 0)
    m.call(0x46E930, a, ctx); data = m.read(m.u32(out + 8), m.u32(out + 12)); p = userfile.player(data)
    check("player file: our reader consumes what the original writes", len(data), 0x334 + 7 * 88 + 43 + 4 + 3 * 72 + 21)
    check("player file: fixed numbers", (p["numbers_0x50"], p["records_0x5c"], p["purchases_0x1ec"], p["numbers_0x32c"]), tuple(struct.unpack_from(f"<{n}i", raw, at) for at, n in ((0x50, 3), (0x5C, 100), (0x1EC, 80), (0x32C, 21))))
    check("player file: garden plants", p["garden_plants"], [bytes(raw[0x388 + 88 * i:0x388 + 88 * i + 88]) for i in range(7)])
    check("player file: flag pairs", p["flag_pairs"], [(raw[0x24 + i], raw[0x39 + i]) for i in range(21)])
    n = lambda at: struct.unpack_from("<i", raw, at)[0]
    check("player file: heads", p["heads"], [tuple(n(base + 72 * h + 4 * i) for i in range(9) for base in (0x4870, 0x484C)) for h in range(3)])
    check("player file: last flags", (p["flags_0x646c"], p["flag_0x380"], p["flag_0x381"]), (tuple(raw[0x646C:0x6480]), raw[0x380], raw[0x381]))
    src, inp = m.alloc(len(data)), m.alloc(0x20); m.write(src, data); m.put(inp, 0, 0, src, len(data), 0); m.put(ctx, 0, inp, 0, 0)
    m.call(0x46E930, b, ctx); back = m.read(b, SIZE); same = lambda x, n: back[x:x + n] == raw[x:x + n]
    check("player file: the original reads it back", all(same(x, n) for x, n in ((0x50, 0x330), (0x388, 7 * 88), (0x24, 42), (0x4848, 4 + 3 * 72), (0x646C, 20), (0x380, 2))), True)

def damage():
    """Order of damage: flying (states 73, 74), shield, head item, own health."""
    m, b = world(1, 0); eff = m.alloc(0x1000); m.put(m.u32(0x731C50) + 0x940, eff)
    calls = []
    for a in (0x545DC0,): m.replace(a, lambda x: (calls.append(x.i32(x.esp + 4)), x.ret(0, 8)))
    m.replace(0x545690, lambda x: (calls.append(("shield", x.i32(x.esp + 4), x.i32(x.esp + 8))), x.ret(0, 8)))
    m.replace(0x53A360, lambda x: (calls.append('flying health gone'), x.ret(0, 4)))
    z = m.alloc(0x168); m.put(z, m.u32(0x731C50), b)
    def hit(amount, flags, **fields):
        calls.clear(); m.write(z + 8, bytes(0x160))
        for k, v in fields.items(): m.put(z + int(k[1:], 16), v)
        m.call(0x5462A0, amount, ecx=z, eax=flags); return list(calls)
    check("damage goes to the body when nothing is worn", hit(20, 0, _c8=270), [20])
    check("no damage in states 1, 2, 3 and 16, or when gone", [hit(20, 0, _28=s) for s in (1, 2, 3, 16)] + [hit(20, 0, _ec=1)], [[]] * 5)
    check("flying health first, the rest passes on", (hit(20, 0, _28=73, _e4=5), m.i32(z + 0xE4), m.u32(z + 0x54)), (['flying health gone', 15], 0, 25))
    check("damage flag bit 3: field 0x54 is left alone", (hit(20, 8, _28=73, _e4=50), m.i32(z + 0xE4), m.u32(z + 0x54)), ([], 30, 0))
    check("damage flag bit 0 skips the shield", hit(20, 1, _d8=1, _dc=100), [20])

for f in (player_file, damage, checksum, random_numbers, pools, plant_numbers):
    try: f()
    except Exception as e: check(f.__name__ + " ran", repr(e), "no error")
print("PASS" if not BAD else f"{len(BAD)} DIFFERENT"); sys.exit(bool(BAD))
