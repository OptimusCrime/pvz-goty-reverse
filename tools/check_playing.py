#!/usr/bin/env python3
"""The original's player in the emulator with a real recording, while the loading thread asks for its entries early, in time or late (docs/replaying.md):
every key and button must come at the recorded update. For comparison also without our turns (src/pvzre/replay/turns.cpp): there it goes wrong.

  python tools/check_playing.py [recording] [updates]
"""
import itertools, pathlib, struct, sys
from concurrent.futures import ProcessPoolExecutor
import pefile
from emulate import Machine
from emutest import AT, DLL, Dll
from recording import Bits, LONG, Recording, full_screen, in_window
RAW = pathlib.Path(__file__).resolve().parent.parent / "recordings/raw"
def last_of_its_time(events, i):
    """Can an update have written this file? Mouse and keys come before the update of their time, so nothing of them may follow: then the button wrote it at once."""
    return all(kind in SYNC for time, kind, _ in itertools.takewhile(lambda e: e[0] == events[i][0], events[i + 1:]))
def play(data, asks, until, turns, first=0, cloud=None, body=False):
    """asks: the update from which the loading thread is ready for its first entry; None: main thread only. first: begin with this entry, long after loading.
    cloud: files in Steam's cloud; then the last step of loading is the original's own (0x457ff0), otherwise one of ours that reads what was recorded."""
    # body: files behind a button are read and written by the next update, before it counts itself, not by the button at once (seen in level 18: 0x5d8f7e then loses the entry)
    r = Recording(data); places = []; events = [(places.append(r.at), e)[1] for e in r.commands()]; before = next((i for i, (t, n, v) in enumerate(events) if n == "loaded"), 0); m = Machine(); app = m.alloc(0xA18); buffer = app + 0x5BC; vt, own = m.alloc(0x200), m.alloc(0x200); m.put(app, vt); m.put(app + 0x320, own); m.put(own, vt); told = []; now = lambda: m.u32(app + 0x4E4)
    m.replace(0x6A2B64, lambda x: x.ret()); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x5D8760, lambda x: x.ret())
    for i in range(0x80): f = m.alloc(16); m.put(vt + 4 * i, f); m.replace(f, lambda x, p={0x24: 4, 0x3E: 4, 0x3F: 4}.get(i, 0): x.ret(0, p))
    for at, name, n in ((0x54F9D0, "press", 3), (0x54F8C0, "release", 3), (0x54FE20, "letter", 1), (0x54FEB0, "key down", 1), (0x54FF20, "key up", 1), (0x54FDD0, "wheel", 1), (0x54FB90, "", 2), (0x54FD70, "", 2)):
        m.replace(at, lambda x, name=name, n=n: (name and told.append((now(), name, tuple(struct.unpack("<i", struct.pack("<I", x.arg(i)))[0] for i in range(n)))), name and answer(x, name), x.ret(0, 4 * n)))
    pe = pefile.PE(str(DLL)); ours = {e.name.decode().strip("@").split("@")[0]: AT + e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols}; Dll().load(m)
    if turns: m.write(0x5D8B03, b"\xe8" + struct.pack("<i", ours["pvzre_next"] - 0x5D8B08))
    def completed(x):  # the main thread's last step of loading
        for _, kind, _ in need[own:]: assert not turns or m.u32(app + 0x5F0) == done; got.append(take(kind))
        x.ret()
    def take(kind):  # the same as read(), without calls: this runs inside a call
        b = Bits(r.body); b.at = m.u32(buffer + 0x20)
        if m.u32(app + 0x5F4) & 0xFF: m.put(app + 0x5F0, m.u32(app + 0x5F0) + b.bits(4)); b.bits(6)
        v = (next(f for n, f in LONG.values() if n == kind)(b) or (None,))[-1]; m.put(buffer + 0x20, b.at); m.write(app + 0x5F4, b"\1"); return v
    later = {}  # what the game reads and writes after loading: behind a button in its answer to it, else in the update that ends with this time
    for i in range(before + 1, len(events)):
        if events[i][1] in SYNC: j = next(j for j in range(i, -1, -1) if events[j][1] not in SYNC); later.setdefault((events[i][0], ("body" if body and last_of_its_time(events, i) else events[j][1]) if events[j][0] == events[i][0] else "update"), []).append(events[i])
    def answer(x, name):
        if turns and (now(), name) in later: x_kept()
        for t, kind, v in later.pop((now(), name), ()): head = m.u32(app + 0x5F4) & 0xFF; assert head or m.u32(app + 0x5F0) == t, (t, kind); wrong.extend([] if (take(kind) if v else skip()) == (v[-1] if v else None) else [(t, kind)])
    def skip(): m.write(app + 0x5F4, b"\1") if not m.u32(app + 0x5F4) & 0xFF else take("registry erased")
    def x_kept(): m.read(ours["pvzre_kept"], 1) != b"\0" and (m.write(ours["pvzre_kept"], b"\0"), m.put(app + 0x5F0, m.u32(app + 0x5F0) + 1))  # as Turns_GameAsks
    def updated(x): went.append(now()); answer(x, "body"); m.put(app + 0x4E4, now() + 1); answer(x, "update"); x.ret()
    if cloud is None: m.replace(m.u32(vt + 0x40), completed)
    else:
        m.put(vt + 0x40, 0x457FF0); m.put(0x731CDC, app); m.write(app + 0x80, b"key\0"); m.put(app + 0x90, 3, 15); players = m.alloc(0x40); m.put(app + 0x948, players); storage, table = m.alloc(8), m.alloc(0x20); m.put(storage, table); m.import_(0x6D548C, lambda x: x.ret(storage))
        text = lambda x, i: x.read(x.arg(i), 64).split(b"\0")[0].decode()
        def fetched(x): n = cloud[text(x, 0)]; x.write(x.arg(1), n[:x.arg(2)]); x.ret(len(n), 12)
        for i, f in enumerate((None, lambda x: x.ret(len(cloud[text(x, 0)]), 4), fetched, lambda x: x.ret(int(text(x, 0) in cloud), 4), lambda x: x.ret(len(cloud)))):
            if f: at = m.alloc(16); m.put(table + 4 * i, at); m.replace(at, f)
        m.replace(0x606B20, lambda x: x.ret(0)); m.replace(0x606CA0, lambda x: (x.write(x.arg(0), x.read(x.arg(1), 0x1C)), x.ret(x.arg(0)))); m.replace(0x6053F0, lambda x: x.ret(1)); m.replace(0x69FD0A, lambda x: x.ret()); m.replace(0x68EAD7, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x6A00DB, lambda x: x.ret())
        def chosen(x):  # nobody has the name: here all the step reads has been read
            x.ret(0); at = m.u32(buffer + 0x20); got.extend(v[-1] for _, _, v in need[own:]) if at == places[before][0] else wrong.append(("read up to bit", at, "instead of", places[before][0]))
        m.replace(0x471D30, chosen)
    m.replace(m.u32(vt + 0x20), updated); went, wrong = [], []
    def loading(x):  # the loading thread, while the main thread waits: once it is ready it reads the entry that is due
        waited[0] += 1
        if waited[0] < 5000 and rounds + waited[0] < asks: return x.ret(1)
        if len(got) >= own: m.write(app + 0x56A, b"\1"); return x.ret(1)  # through: the thread ends
        if waited[0] >= 5000 or not ours_may(x): return x.ret(0)
        b = Bits(r.body); b.at = m.u32(buffer + 0x20); got.append(LONG[m.u32(app + 0x5F8)][1](b)[-1]); m.put(buffer + 0x20, b.at); m.write(app + 0x5F4, b"\1"); x.ret(1)
    def ours_may(x): turn = m.u32(app + 0x5F4) & 0xFF; return not turn and give()
    def give(): t = turn_at(); ok = m.u32(t) == 1; ok and m.put(t, 2); return ok
    turn_at = lambda: turn_place[0]
    waited, turn_place = [0], [ours["pvzre_turn"]]; m.replace(0x5CD500, loading)
    m.import_(0x6D50F8, lambda x: x.ret(1)); m.import_(0x6D510C, lambda x: x.ret(1, 8))  # this thread; its priority
    room = m.alloc(len(r.body) + 16); m.write(room, r.body); m.u.ctl_flush_tb(); m.call(0x63C200, ecx=buffer); m.put(buffer + 0x10, room, room + len(r.body), room + len(r.body)); m.put(buffer + 0x1C, 8 * len(r.body), 0)
    m.write(app + 0x581, b"\1"); m.write(app + 0x5F4, b"\1"); done = events[before][0]; need = [e for e in events[:before] if e[1] in SYNC and e[0] > 0]; own = sum(e[0] < done for e in need); got = []  # own: of the loading thread; the others the main thread reads when loading is completed
    def read(kind):  # what the original's readers do with an entry
        m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); some = m.call(0x63CA80, 1, 0, ecx=buffer)
        if kind == "registry read" and some: m.call(0x63CC10, ecx=buffer)
        return bytes(m.call(0x63C900, ecx=buffer) & 0xFF for _ in range(min(m.call(0x63CC10, ecx=buffer), 9999))) if some else None
    if first:
        at, time = places[first]; x, y = next(e[2][:2] for e in reversed(events[:first]) if e[1] == "move"); m.put(buffer + 0x20, at); m.put(app + 0x5F0, time); m.put(app + 0x5E8, x, y); m.write(app + 0x56A, b"\1\1\0"); m.write(app + 0x604, b"\1"); got = [v[-1] for _, _, v in need]
        later = {k: v for k, v in later.items() if k[0] >= events[first][0]}
    for t, n, v in events if not first else ():  # the start reads its entries by itself, in order
        if t or n not in SYNC: break
        if n in ("registry read", "file read"): read(n)
        elif n == "data": m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); [m.call(0x63C900, ecx=buffer) for _ in range(m.call(0x63CC10, ecx=buffer))]
        else: m.call(0x5D89A0, 1, ecx=app); m.write(app + 0x5F4, b"\1"); m.call(0x63CA80, 1, 0, ecx=buffer) if n != "registry erased" else None
    update, rounds = (time, 0) if first else (0, 0)
    while update <= until and rounds < 4 * until:
        rounds += 1; m.put(app + 0x4E4, update)
        if m.u32(app + 0x5F0) == update or turns and m.u32(app + 0x5F0) < update and m.u32(app + 0x5F4) & 0xFF: waited[0] = 0; m.call(ours["pvzre_player"] if turns else 0x5D8AA0, ecx=app, seconds=30)
        if not turns and len(got) < own and rounds >= asks: got.append(read(need[len(got)][1]))
        if len(got) >= own and rounds >= asks: m.write(app + 0x56A, b"\1")
        frames = len(went); m.call(0x5D47E0, ecx=app, seconds=30)  # the original's own next step: the end of loading, and whether an update may be done
        if len(went) == frames and update >= r.updates: break  # the last button ended the game
        if len(went) == frames: return False, len(told), 0, f"the game hangs at update {update}: no update, and the player is not called again", len(got), len(need)
        update = max(update + 1, m.u32(app + 0x5F0) - 1 if turns and not m.u32(app + 0x5F4) & 0xFF else 0)  # nothing happens in between
    want = [e for e in events if e[1] in SHOWN and (events[first][0] if first else 1) <= e[0] <= until]; late = [k for k in later if k[0] <= until]; return told == want and not wrong and not late and got == [v[-1] for _, _, v in need], len(told), len(want), next((f"{a} instead of {b}" for a, b in zip(told, want) if a != b), "the end is missing" if len(told) < len(want) else f"{wrong[:2]} {late[:2]}" if wrong or late else ""), len(got), len(need)
SHOWN = {"press", "release", "letter", "key down", "key up", "wheel"}; SYNC = {LONG[i][0] for i in (11, 12, 13, 14, 15, 16, 18)}
def parts(data, after, n=12):
    """The rest of the recording in pieces that begin at a move of the mouse with nothing else at that time."""
    e = list(Recording(data).commands()); start = next((i for i, x in enumerate(e) if x[0] > after - 100), len(e)); cuts = []
    for k in range(n):
        i = start + (len(e) - start) * k // n
        while i < len(e) - 1 and not (e[i][1] == "move" and e[i - 1][0] < e[i][0] < e[i + 1][0]): i += 1
        cuts.append(i)
    cuts = sorted({c for c in cuts if c < len(e) - 1}); return [(data, 0, (e[b][0] + 3 if b else e[-1][0]), True, a) for a, b in zip(cuts, cuts[1:] + [0])]
def body_parts(data):
    """The pieces with a file behind a button, once more with the file written by the next update instead of by the button at once."""
    e = list(Recording(data).commands()); behind = [e[i][0] for i in range(1, len(e)) if e[i][1] in SYNC and e[i - 1][0] == e[i][0] and e[i - 1][1] == "release" and last_of_its_time(e, i)]
    return [(*p, None, True) for p in parts(data, 1205, 40) if any(e[p[4]][0] <= t <= p[2] for t in behind)][:3]
def job(x): return x, play(*x)
def click(active):
    """The original's own window making (its end, 0x5dbbe1), widget manager and a button where the title has its own: does it take the click that was recorded there?
    active: what Windows says when the game asks for the active window."""
    m = Machine(); app, manager, button, listener, table, frame = m.alloc(0xA18), m.alloc(0x400), m.alloc(0x200), m.alloc(8), m.alloc(0x80), m.alloc(0x800) + 0x700; clicks = []
    m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); m.replace(0x69FD0A, lambda x: x.ret()); m.replace(0x6A2B64, lambda x: x.ret()); m.import_(0x6D53DC, lambda x: x.ret(active)); m.import_(0x6D5308, lambda x: x.ret(1))
    vt = m.alloc(0x200); m.put(app, vt); m.put(app + 0x374, 77); m.put(app + 0x320, manager)
    for i in range(0x80): f = m.alloc(16); m.put(vt + 4 * i, f); m.replace(f, lambda x, n={0x3E: 4, 0x3F: 4, 0x55: 8}.get(i, 0): x.ret(0, n))
    for i in range(0x20): f = m.alloc(16); m.put(table + 4 * i, f); m.replace(f, lambda x, i=i: (i == 2 and clicks.append(x.arg(0)), x.ret(0, 8 if i in (0, 1) else 4)))
    m.put(listener, table); m.call(0x54E2C0, app, ecx=manager); m.call(0x559A90, 5, listener, ecx=button); m.put(manager + 0x48, 800, 600)
    m.call(m.u32(m.u32(button) + 0xA0), 240, 529, 314, 50, ecx=button); m.call(m.u32(m.u32(manager) + 0xC), button, ecx=manager)
    m.write(app + 0x53E, b"\1\0"); m.write(app + 0x542, b"\1"); m.put(frame - 0x280, app); m.replace(0x5DBCA1, lambda x: x.ret()); m.call(0x5DBBE1, ebp=frame)  # as the constructor leaves it, then the window
    m.call(0x54FB90, 393, 559, ecx=manager); m.call(0x54F9D0, 393, 559, 1, ecx=manager); m.call(0x54F8C0, 393, 559, 1, ecx=manager); return clicks == [5]
def last_step(x):
    """The original's own last step of loading, with these files in the cloud."""
    data, asks, until, cloud = x
    try: same, _, _, why, got, need = play(data, asks, until, True, cloud=cloud); return same, why or f"{got} of {need} entries for loading"
    except (RuntimeError, AssertionError) as e: return False, f"the game breaks: {e}"
def main():
    numbers = [a for a in sys.argv[1:] if a.isdigit()]; names = [a for a in sys.argv[1:] if not a.isdigit()]; found = sorted((p for p in RAW.glob("*.dmo") if ".window." not in p.name), key=lambda p: (p.name.startswith("made"), p.name != "noted1.dmo", p.name)); path = pathlib.Path(names[0]) if names else found[0] if found else None
    if not path: print("no recording to check"); return 0
    data = path.read_bytes(); until = int(numbers[0]) if numbers else 1205; good = True
    if full_screen(Recording(data)):
        small = in_window(data, 1920, 1080); a, b = list(Recording(data).commands()), list(Recording(small).commands()); f = lambda v: ((v[0] - 240) * 800 // 1440, v[1] * 600 // 1080) + tuple(v[2:])
        ok = len(a) == len(b) and all(p[:2] == q[:2] and (tuple(max(0, w) for w in f(p[2])) if p[1] in ("move", "press", "release") else p[2]) == q[2] for p, q in zip(a, b)); good &= ok; print(f"{'ok  ' if ok else 'FAIL'} mouse in the window: {len(b)} entries, times and contents kept"); data = small
    for active, name, right in ((77, "its own window counts as active", True), (0, "another window in front", False)):
        same = click(active) == right; good &= same; print(f"{'ok  ' if same else 'FAIL'} a click on a button, {name}: {'taken' if right == same else 'not taken'}")
    with ProcessPoolExecutor(6) as pool:
        ways = [({}, "the cloud as it was when recorded (empty)", True), ({"users.dat": bytes(22)}, "the cloud as it is afterwards", False)]
        for (_, name, right), (same, why) in zip(ways, pool.map(last_step, [(data, asks, until, w[0]) for w in ways for asks in (331,)])):
            good &= same == right; print(f"{'ok  ' if same == right else 'FAIL'} the original's own last step of loading, {name}: {'as recorded' if same else 'goes wrong, as it must'}, {why}")
        for (_, asks, last, turns, *first), (same, n, all_, why, got, need) in pool.map(job, [(data, asks, until, turns) for turns in (True, False) for asks in ((1, 100, 230, 331, 420, 900) if turns else (100, 230, 305))] + parts(data, until) + body_parts(data)):
            if turns: good &= same
            print(f"{'ok  ' if same else 'FAIL' if turns else 'note'} {'taking turns' if turns else 'as the original'}, {f'later on from entry {first[0]}{', files a moment later' if len(first) > 1 else ''}' if first else f'loading asks from update {asks}'}, to update {last}: {n} of {all_} keys and buttons, {got} of {need} entries for loading" + (f"; first {why}" if why else ""))
    return not good
if __name__ == "__main__": sys.exit(main())
