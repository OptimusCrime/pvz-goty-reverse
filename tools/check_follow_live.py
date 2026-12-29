#!/usr/bin/env python3
"""Try tools/follow.py and tools/watch.py on a living process without the game: a process of our own mirrors an emulated level, as data at the
same addresses, and keeps it running at about the game's speed. The follower attaches to it as it would to the game.

  python tools/check_follow_live.py
"""
import ctypes as C, os, re, subprocess, sys, time

def mirror(seconds):
    from world import World
    m = World(level=9, random=3); m.begin(); m.put(m.board + 0x5578, 200); m.put(m.app + 0x91C, 3); m.put(0x731C50, m.app); m.put(m.app + 0x868, m.board)
    for r in range(5): m.add_plant(0, r, 1); m.add_plant(2, r, 0)
    k = C.WinDLL("kernel32", use_last_error=True); k.VirtualAlloc.restype = C.c_void_p; k.VirtualAlloc.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint]; parts = []
    for first, last, _ in m.u.mem_regions():
        at = first
        while at <= last:
            n = min(0x10000, last + 1 - at); raw = bytes(m.u.mem_read(at, n))
            if any(raw) or first <= m.board <= last: parts.append([at, n, None])
            at += n
    for part in parts:
        if k.VirtualAlloc(part[0] & ~0xFFFF, 0x10000, 0x3000, 4) is None: print("no room at", hex(part[0]), flush=True); return
    copy = lambda: [C.memmove(p[0], raw, p[1]) and p.__setitem__(2, raw) for p in parts if (raw := bytes(m.u.mem_read(p[0], p[1]))) != p[2]]
    copy(); print("ready", flush=True); end = time.time() + seconds; n = 0
    while time.time() < end: t = time.time(); m.step(); copy(); n += 1; time.sleep(max(0, 0.01 - (time.time() - t)))
    m.put(m.app + 0x868, 0); copy(); print("updates", n, flush=True); time.sleep(3)

if __name__ == "__main__":
    if sys.argv[1:]: mirror(float(sys.argv[1])); sys.exit()
    p = subprocess.Popen([sys.executable, __file__, "45"], stdout=subprocess.PIPE, text=True); first = p.stdout.readline().strip(); print(first)
    if first != "ready": p.wait(); print("FAIL"); sys.exit(1)
    good, made = True, []
    for command in (["tools/watch.py"], ["tools/follow.py", "1.5"]):
        r = subprocess.run([sys.executable, *command], capture_output=True, text=True, timeout=150); print("$", *command, "-> code", r.returncode); print(r.stdout[-3500:], r.stderr[-1500:]); good &= r.returncode == 0; made += re.findall(r"details in (analysis/observed/[\d-]+)\.json", r.stdout)
    print(p.stdout.read()); p.wait()
    good &= len(made) == 1
    for name in made: [os.remove(name + e) for e in (".json", ".tape") if os.path.exists(name + e)]  # only our own: not from the game
    print("PASS" if good else "FAIL"); sys.exit(not good)
