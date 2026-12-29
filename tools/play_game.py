#!/usr/bin/env python3
"""Plays the whole program in the emulator by mouse from its main menu, twice at the same time: once the original, once with all our functions in place of its own.
A made-up player presses on, buys and plants, picks up what falls, sets zombies. After every action all memory of both must be the same, byte by byte.

  python tools/play_game.py [some] [actions] [seed]    levels and modes; some = four of them; 250 actions each if not said otherwise
Needs tools/scene_pictures.py and tools/pictures.py write once.
"""
import collections, os, random, struct, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
from unicorn import UC_HOOK_CODE
import emulate
from emutest import Dll, functions
GAMES = [("level", n) for n in (1, 2, 3, 5, 7, 12, 15, 22, 27, 33, 35, 43, 50)] + [("mode", n) for n in (1, 17, 18, 19, 20, 21, 23, 24, 26, 30, 31, 34, 51, 55, 61, 65)]
def start(what, ours):
    from ways_journey import Journey
    class Player(Journey):
        def next_turn(m):
            """A dialog waits for its answer: yes, or the only button."""
            if not m.plan:
                m.asked = getattr(m, "asked", 0) + 1
                if m.asked < 60: m.plan = m.pressed(*m.place(1000), 5)
            return super().next_turn()
    kind, n = what; m = Player(level=n if kind == "level" else 30).open(finished=0 if kind == "level" else 1, money=500, record=[] if kind == "level" else [(0x58 + 4 * i, 1) for i in range(1, 73) if i != n] + [(at, 1) for at in (0x34C, 0x350, 0x364)]); dll = Dll(); dll.load(m); m.calls = collections.Counter()
    if ours:
        for address, entry in dll.entries.items():
            if address in m.stand_ins: continue
            m.write(address, b"\xe9" + struct.pack("<i", entry - address - 5)); m.u.hook_add(UC_HOOK_CODE, lambda u, a, s, x: m.calls.update((x,)), address, address, address)
        import emutest; emutest.SPECS.update(emutest.functions()); dll.stand_ins(m); m.u.ctl_flush_tb()  # as in play_both.py
    if kind == "level": m.press(100, after=0)
    else: begin_mode(m, n)
    m.wait(lambda: m.u32(m.app + 0x868), 900); return m
def updates(m, n):
    """n updates with the loop inside the emulator: each call from outside costs 15 ms."""
    if n <= 0: return
    if not hasattr(m, "round"):
        m.round = m.alloc(32); m.left = m.round + 24; m.write(m.round, b"\xe8" + struct.pack("<i", m.frame - m.round - 5) + b"\xff\x0d" + struct.pack("<I", m.left) + b"\x75" + struct.pack("<b", -13) + b"\xc3")
    m.put(m.left, n); m.clock += 10 * n; m.call(m.round, seconds=60)
def act(m, places, wait, draw):
    """Clicks and time; the picture, by far the slowest part, only now and then."""
    for x, y in places: m.plan = [d for d in m.pressed(x, y, 1) if draw or d[0] != 0x54F1E0]; m.follow(); updates(m, wait)
    if not places: updates(m, wait)
def begin_mode(m, n):
    """The mode's entry in its list, pressed (tools/ways_journey.py: entry)."""
    button, first = (110, 1) if n <= 15 else (101, 16) if n <= 50 else (102, 51); at = n - first; m.press(button, after=30)
    m.click((38 + 155 * (at % 5) + 52, (125 + 145 * (at // 5) if button == 110 else 93 + 119 * (at // 5)) + 57), after=0)
def state(m): return m.read(0x71F000, 0xC8000), m.read(emulate.HEAP, m.top - emulate.HEAP)
def action(rng, m):
    """What the player does next: places to click, updates to wait after each."""
    m.board = b = m.u32(m.app + 0x868); lawn = lambda: (rng.randrange(45, 755), rng.randrange(85, 575))
    if m.u32(m.app + 0x874):  # choosing plants: what the place needs (else the game asks back), some others, then the start button
        need = {2: [16], 3: [16], 4: [33], 5: [33]}.get(m.u32(b + 0x5564), []) if b else []; kinds = [1, 0, *need, *rng.sample([2, 3, 4, 5, 7], 4)]
        return [(22 + 53 * (k % 8) + 25, 128 + 73 * (k // 8) + 35) for k in kinds] + [(154 + 78, 545 + 21)], 12
    if not b or m.u32(m.app + 0x91C) != 3: return ([(402, 536)] if m.u32(m.app + 0x878) else [], 40)
    coins = [(int(m.f32(c + 0x24)) + 25, int(m.f32(c + 0x28)) + 30) for c in m.coins()]; what = rng.random(); slots = m.u32(m.u32(b + 0x15C) + 0x24)
    if coins and what < .35: return [(max(5, min(790, x)), max(5, min(590, y))) for x, y in rng.sample(coins, min(3, len(coins)))], 3
    if what < .85 and slots: return [m.packet(rng.randrange(slots)), lawn()], rng.choice((2, 10, 40))
    if what < .9: return [(rng.randrange(560, 640), 35), lawn()], 5  # the shovel
    return ([lawn()] if what < .97 else [], rng.choice((20, 100)))
def play(what, actions, seed):
    begin = time.time(); name = f"{what[0]} {what[1]}"; rng = random.Random(f"{seed} {name}"); did = []
    try: a, b = start(what, False), start(what, True)
    except Exception as e: return name, None, 0, f"does not start: {type(e).__name__} {str(e)[:120]}", {}
    for i in range(actions):
        places, wait = action(rng, a); action(random.Random(0), b); why = []; did.append((places, wait))
        for m in (a, b):
            try: act(m, places, wait, i % 25 == 24); why.append("")
            except Exception as e: why.append(f"{type(e).__name__} {str(e)[:110]}")
        x, y = state(a), state(b)
        if x != y or a.top != b.top or bool(why[0]) != bool(why[1]):
            at = [f"{base + i:#x}" for base, p, q in zip((0x71F000, emulate.HEAP), x, y) if p != q for i in [i for i, (u, v) in enumerate(zip(p, q)) if u != v][:4]]
            return name, False, i, f"differs in action {i} {did[-1]}, before {did[-3:-1]}: memory {at}, board {a.board:#x}, ends {why}", b.calls
        if why[0]: return name, True, i, f"both stop at action {i}: {why[0]}", b.calls
    return name, True, actions, f"{a.u32(a.board + 0x5568) if a.board else '-'}: {len(a.plants()) if a.board else 0} plants, {len(a.zombies()) if a.board else 0} zombies, wave {a.u32(a.board + 0x5594) if a.board else 0}, {time.time() - begin:.0f} s", b.calls
def main():
    numbers = [int(a) for a in sys.argv[1:] if a.isdigit()]; actions, seed = (numbers + [250, 1][len(numbers):])[:2]; todo = [("level", 3), ("level", 12), ("level", 33), ("mode", 18)] if "some" in sys.argv else GAMES; good = total = 0; calls = collections.Counter()
    with ProcessPoolExecutor(int(os.environ.get("PVZRE_JOBS", 8))) as pool:
        for f in as_completed([pool.submit(play, w, actions, seed) for w in todo]):
            name, ok, n, why, c = f.result(); good += bool(ok); total += n; calls += collections.Counter(c); print(f"{'ok  ' if ok else 'FAIL'} {name}, {n} actions: {why}", flush=True)
    names = {k: v[0] for k, v in functions().items()}; used = [k for k in names if calls[k]]
    print(f"{good} of {len(todo)} games the same as the original, {total:,} actions, {len(used)} of our functions used"); return good != len(todo)
if __name__ == "__main__": sys.exit(main())
