#!/usr/bin/env python3
"""The original's player in the emulator with a real recording, while the loading thread asks for its entries early, in time or late (docs/replaying.md):
every key and button must come at the recorded update. For comparison also without our turns (src/pvzre/replay/turns.cpp): there it goes wrong.

  python tools/check_playing.py [recording] [updates]
"""
import pathlib, struct, sys
from concurrent.futures import ProcessPoolExecutor
import pefile
from emulate import Machine
from emutest import AT, DLL, Dll
from recording import Bits, LONG, Recording, full_screen, in_window
RAW = pathlib.Path(__file__).resolve().parent.parent / "recordings/raw"
def play(data, asks, until, turns):
    """asks: the update from which the loading thread is ready for its first entry; None: main thread only."""
    r = Recording(data); events = list(r.commands()); m = Machine(); app = m.alloc(0xA18); buffer = app + 0x5BC; vt, own = m.alloc(0x200), m.alloc(0x200); m.put(app, vt); m.put(app + 0x320, own); m.put(own, vt); told = []; now = lambda: m.u32(app + 0x4E4)
    m.replace(0x6A2B64, lambda x: x.ret()); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x5D8760, lambda x: x.ret())
    for i in range(0x80): f = m.alloc(16); m.put(vt + 4 * i, f); m.replace(f, lambda x, p={0x24: 4, 0x3E: 4, 0x3F: 4}.get(i, 0): x.ret(0, p))
    for at, name, n in ((0x54F9D0, "press", 3), (0x54F8C0, "release", 3), (0x54FE20, "letter", 1), (0x54FEB0, "key down", 1), (0x54FF20, "key up", 1), (0x54FDD0, "wheel", 1), (0x54FB90, "", 2), (0x54FD70, "", 2)):
        m.replace(at, lambda x, name=name, n=n: (name and told.append((now(), name, tuple(struct.unpack("<i", struct.pack("<I", x.arg(i)))[0] for i in range(n)))), x.ret(0, 4 * n)))
    pe = pefile.PE(str(DLL)); ours = {e.name.decode().strip("@").split("@")[0]: AT + e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols}; Dll().load(m)
    if turns: m.write(0x5D8B03, b"\xe8" + struct.pack("<i", ours["pvzre_next"] - 0x5D8B08))
    def loading(x):  # the loading thread, while the main thread waits: once it is ready it reads the entry that is due
        waited[0] += 1
        if waited[0] < 5000 and rounds + waited[0] < asks: return x.ret(1)
        if waited[0] >= 5000 or not ours_may(x): return x.ret(0)
        b = Bits(r.body); b.at = m.u32(buffer + 0x20); got.append(LONG[m.u32(app + 0x5F8)][1](b)[-1]); m.put(buffer + 0x20, b.at); m.write(app + 0x5F4, b"\1"); x.ret(1)
    def ours_may(x): turn = m.u32(app + 0x5F4) & 0xFF; return not turn and give()
    def give(): t = turn_at(); ok = m.u32(t) == 1; ok and m.put(t, 2); return ok
    turn_at = lambda: turn_place[0]
    waited, turn_place = [0], [ours["pvzre_turn"]]; m.replace(0x5CD500, loading)
    room = m.alloc(len(r.body) + 16); m.write(room, r.body); m.u.ctl_flush_tb(); m.call(0x63C200, ecx=buffer); m.put(buffer + 0x10, room, room + len(r.body), room + len(r.body)); m.put(buffer + 0x1C, 8 * len(r.body), 0)
    m.write(app + 0x581, b"\1"); m.write(app + 0x5F4, b"\1"); before = next((i for i, (t, n, v) in enumerate(events) if n == "loaded"), 0); need = [e for e in events[:before] if e[1] in SYNC and e[0] > 0]; got = []
    def read(kind):  # what the original's readers do with an entry
        m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); some = m.call(0x63CA80, 1, 0, ecx=buffer)
        if kind == "registry read" and some: m.call(0x63CC10, ecx=buffer)
        return bytes(m.call(0x63C900, ecx=buffer) & 0xFF for _ in range(min(m.call(0x63CC10, ecx=buffer), 9999))) if some else None
    for t, n, v in events:  # the start reads its entries by itself, in order
        if t or n not in SYNC: break
        if n in ("registry read", "file read"): read(n)
        elif n == "data": m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); [m.call(0x63C900, ecx=buffer) for _ in range(m.call(0x63CC10, ecx=buffer))]
        else: m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); m.call(0x63CA80, 1, 0, ecx=buffer) if n != "registry erased" else None
    update = rounds = 0
    while update <= until and rounds < 4 * until:
        rounds += 1; m.put(app + 0x4E4, update)
        if m.u32(app + 0x5F0) == update: waited[0] = 0; m.call(0x5D8AA0, ecx=app, seconds=30)
        if not turns and len(got) < len(need) and rounds >= asks: got.append(read(need[len(got)][1]))
        if turns and m.u32(app + 0x5F0) == update: return False, len(told), 0, f"the game hangs at update {update}: an entry is due and the player is not called again", len(got), len(need)
        update += 1
    want = [e for e in events if e[1] in SHOWN and 0 < e[0] <= until]; return told == want and got == [v[-1] for _, _, v in need], len(told), len(want), next((f"{a} instead of {b}" for a, b in zip(told, want) if a != b), "the end is missing" if len(told) < len(want) else ""), len(got), len(need)
SHOWN = {"press", "release", "letter", "key down", "key up", "wheel"}; SYNC = {LONG[i][0] for i in (11, 12, 13, 14, 15, 16, 18)}
def job(x): return x, play(*x)
def main():
    numbers = [a for a in sys.argv[1:] if a.isdigit()]; names = [a for a in sys.argv[1:] if not a.isdigit()]; found = sorted(p for p in RAW.glob("*.dmo") if ".window." not in p.name); path = pathlib.Path(names[0]) if names else found[0] if found else None
    if not path: print("no recording to check"); return 0
    data = path.read_bytes(); until = int(numbers[0]) if numbers else 1205; good = True
    if full_screen(Recording(data)):
        small = in_window(data, 1920, 1080); a, b = list(Recording(data).commands()), list(Recording(small).commands()); f = lambda v: ((v[0] - 240) * 800 // 1440, v[1] * 600 // 1080) + tuple(v[2:])
        ok = len(a) == len(b) and all(p[:2] == q[:2] and (tuple(max(0, w) for w in f(p[2])) if p[1] in ("move", "press", "release") else p[2]) == q[2] for p, q in zip(a, b)); good &= ok; print(f"{'ok  ' if ok else 'FAIL'} mouse in the window: {len(b)} entries, times and contents kept"); data = small
    with ProcessPoolExecutor(6) as pool:
        for (_, asks, _, turns), (same, n, all_, why, got, need) in pool.map(job, [(data, asks, until, turns) for turns in (True, False) for asks in ((1, 100, 230, 331, 420, 900) if turns else (100, 230, 305))]):
            if turns: good &= same
            print(f"{'ok  ' if same else 'FAIL' if turns else 'note'} {'taking turns' if turns else 'as the original'}, loading asks from update {asks}: {n} of {all_} keys and buttons, {got} of {need} entries for loading" + (f"; first {why}" if why else ""))
    return not good
if __name__ == "__main__": sys.exit(main())
