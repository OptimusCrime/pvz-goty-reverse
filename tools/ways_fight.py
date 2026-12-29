#!/usr/bin/env python3
"""Further conditions in the code of zombies, plants, puzzles, mini-games, effects and the advert's scenes that no other test had seen go both ways (tools/coverage.py), each run in the emulator on both sides.
One line per case: note and rule in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note left the point open or was corrected; the expected value was read from the code, so the run confirms that reading.
The cases with real pictures need tools/scene_pictures.py and tools/pictures.py write once.

  python tools/ways_fight.py [part of a case's name ...] [--time]
"""
import collections, sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_fight import ALL, flag, gone, plant, shot, world, zombie
from brief import MD, ROWS, IMG, offset
from emulate import UC_HOOK_CODE
from more_rules import floats
from ways_plants import KINDS, clear, clear_items, coins, drag, field, game, item, loud, pointer, sun, things, vase
from zombie_rules import byte, place, x
CASES = []
def case(note, text, weight=1, again=False): return lambda f: CASES.append((note, text, weight, f, again)) or f
def yes(v): return v & 255 != 0
def spy(m, address, what):
    """Notes something each time a function is entered; the original still runs."""
    log = []; m.u.hook_add(UC_HOOK_CODE, lambda u, a, s, d: log.append(what(m)), None, address, address); m.u.ctl_flush_tb(); return log
def talk(m): return m.u32(m.board + 0x174)

# The advert (71) and the opening (72)
SCENES = {0x442100: "pool", 0x442DB0: "pool again", 0x443800: "fog", 0x444250: "roof"}
def program(mode, level=1):
    from scene import Screens
    m = Screens(level=level, mode=mode).widgets(); m.put(m.app + 0x868, m.board); m.put(m.app + 0x91C, 2); return m
def calls(a, to):
    """How often a function calls another, counted in its code."""
    n = int(ROWS[a]["size"]); return sum(i.mnemonic == "call" and i.op_str == hex(to) for i in MD.disasm(IMG[offset(a):offset(a) + n], a))
def kinds(records, m): return dict(sorted(collections.Counter(m.i32(a + 0x24) for a in records).items()))
@case("minigames.md Advert and credits scenes", "the four made-up boards: 28, 30, 26 and 51 plants, 16, 11, 11 and 13 zombies, one in five of them drawn as a leader; then 100 updates are played at once; the first leaves the sound off", 6, True)
def advert_boards():
    out = {}; good = True
    for a, name in SCENES.items():
        m = program(71); w = talk(m); flag(m, m.app + 0x9E5, 0); planted, came, played = spy(m, 0x463E60, lambda q: 1), spy(m, 0x536B00, lambda q: 1), spy(m, 0x419190, lambda q: byte(q, w + 0x48)); m.call(a, edi=w)
        out[name] = dict(plants=kinds(m.plants(), m), zombies=kinds(m.zombies(), m), scene=m.i32(m.board + 0x5564), updates=len(played), sound_off=byte(m, m.app + 0x9E5)); good &= len(planted) == calls(a, 0x463E60) == len(m.plants()) and len(came) == calls(a, 0x536B00) and played == [1] * 100 and byte(m, w + 0x48) == 0
    return f"{out}", good and [(sum(v["plants"].values()), sum(v["zombies"].values()), v["scene"], v["sound_off"]) for v in out.values()] == [(28, 16, 2, 1), (30, 11, 2, 0), (26, 11, 3, 0), (51, 13, 4, 0)]
def line(m, w, n):
    """The talk is let on to line n: the line before it has run out."""
    m.put(w + 0x3C, n - 1); m.put(w + 0x38, 1); m.put(m.app + 0x970, -1); m.put(m.app + 0x964, 3); m.call(0x445190, w)
@case("minigames.md Advert and credits scenes", "lines of the talk 3300 to 3317: 3305 to 3308 something in the hand, 3312 pool, 3313 fog, 3314 the list of games, 3315 nothing but an effect, 3316 roof, 3317 nothing and two buttons, which can be pressed when its time is over", 6, True)
def advert_lines():
    m = program(71); w = talk(m); m.call(0x454B00, esi=m.app); m.call(0x4599D0, ebx=m.app); m.put(m.app + 0x964, 3); out = {}; buttons = [m.u32(m.board + o) for o in (0x160, 0x164)]; tunes = []; m.replace(0x4618F0, lambda q: (tunes.append(q.edi), q.ret()))
    m.put(w + 0x3C, -1); m.put(w + 0x28, 3300); m.call(0x445190, w); first = m.i32(w + 0x3C), m.i32(w + 0x38) > 0; held = spy(m, 0x4070E0, lambda q: 1); freed = spy(m, 0x47B470, lambda q: 1)
    for n in range(3301, 3318):
        [q.clear() for q in (held, freed, tunes)]; line(m, w, n); m.call(0x41F690, esi=m.board); out[n] = len(held), len(m.plants()), m.i32(m.board + 0x5564), m.u32(w + 0x44) != 0, byte(m, w + 0x40), [byte(m, b + 0x105) for b in buttons], list(tunes)
        if n == 3311: m.put(w + 0x38, 0x5B); m.call(0x445190, w); out["3311 with 90 left"] = list(tunes)
    m.put(w + 0x38, 1); m.call(0x445190, w); out["3317 over"] = [byte(m, b + 0x105) for b in buttons]; stays = m.i32(w + 0x3C)
    return f"first {first}; line: (hung on, plants, scene, list of games, picture covered, buttons switched off, tune) {out}, then stays at {stays}", first == (3300, True) and [n for n in range(3301, 3318) if out[n][0]] == [3305, 3306, 3307] and {n: out[n][1:4] for n in range(3312, 3318)} == {3312: (30, 2, False), 3313: (26, 3, False), 3314: (0, 3, True), 3315: (0, 3, False), 3316: (51, 4, False), 3317: (0, 4, False)} and out["3311 with 90 left"] == [10] and out[3312][6] == [10] and out[3317][5][0] == 1 and out["3317 over"] == [0, 0] and stays == 3317
@case("minigames.md Advert and credits scenes", "between two lines he is silent for the pause of the line, the next one begins after it; before he has come nothing counts", 3, True)
def advert_pause():
    m = program(71); w = talk(m); m.call(0x454B00, esi=m.app); out = {}
    for state in (0, 1): m.put(m.app + 0x964, state); m.put(w + 0x3C, -1); m.put(w + 0x28, 3300); m.call(0x445190, w); out[f"state {state}"] = m.i32(w + 0x3C)
    m.put(m.app + 0x964, 3); m.call(0x445190, w); t = m.i32(w + 0x38); n = 0; log = []
    while len(log) < 3 and n < 2000:
        m.call(0x445190, w); n += 1; s = m.i32(w + 0x3C), m.i32(m.app + 0x970)
        if not log or log[-1][1:] != s: log.append((n, *s))
    return f"while he comes {out}; line 3300 lasts {t}; (update, line, line spoken) {log}", out == {"state 0": -1, "state 1": -1} and log[0][1:] == (3300, 3300) and log[1] == (t, 3301, 3301) or len(log) > 1 and log[1] == (t, 3300, -1)
def opening(m, at):
    w = talk(m); g = m.canvas(); m.put(w + 8, at); colour = spy(m, 0x59EA70, lambda q: tuple(q.i32(q.u32(q.esp + 4) + 4 * i) for i in range(4))); filled = spy(m, 0x59EB80, lambda q: tuple(q.i32(q.esp + 4 + 4 * i) for i in range(4))); band = spy(m, 0x59EC10, lambda q: 1); logo = spy(m, 0x520D90, lambda q: tuple(round(q.f32(q.esp + 4 + 4 * i), 2) for i in range(4))); m.call(0x4459F0, w, ecx=g); return colour, filled, logo, len(band)
@case("minigames.md Advert and credits scenes", "the opening's words: black up to 5,890; words from 1,000, in 300 to full, out from 4,290 to 4,590; the title from 5,500, five times as large down to its own size at 5,900, on a half dark band; black comes from 10,890 to 11,890 and stays", 6, True)
def opening_words():
    out = {}; m = program(72)
    for at in (0, 1000, 1010, 1150, 1300, 3000, 4290, 4440, 4590, 4740, 4890, 4900, 5500, 5510, 5700, 5890, 5900, 8000, 10890, 11390, 11890, 11900): c, f, l, b = opening(m, at); out[at] = tuple(c), len(f), l[0][2] if l else 0, b
    black = {at: out[at][1] for at in out}; word = {at: max((c[3] for c in out[at][0] if c[0] == 255), default=0) for at in out}
    said = {a: (len(v[0]), sorted({c for c in v[0]}), *v[1:]) for a, v in out.items()}
    return f"time: (colours set, which, whole pictures filled, size of the title, band) {said}", all((0, 0, 0, 255) in out[a][0] for a in (0, 1000, 5890, 11890, 11900)) and (0, 0, 0, 255) not in out[5900][0] and [word[a] for a in (1000, 1150, 1300, 3000, 4290, 4440, 4590, 4740, 4900)] == [0, 128, 255, 255, 255, 128, 0, 0, 0] and out[5900][2] == 1 and out[5510][2] > 4.5 and 1 < out[5700][2] < 3 and [a for a in out if out[a][3]] == [5510, 5700, 5890, 5900, 8000, 10890, 11390, 11890] and black[11390] == black[10890] + 1
@case("minigames.md Advert and credits scenes", "the opening goes by its clock: the board is made at 10, the title's effect at 5,900, siren 200 before the dark, the tune fades from 10,890, at 13,890 the adventure starts", 5, True)
def opening_clock():
    out = {}; m = program(72); w = talk(m); m.put(0x72EFD4, 1001); m.put(0x72F598, 1002); names = {1001: "wave", 1002: "siren"}; play = m.u32(m.u32(m.app) + 0xD8); began = []; m.replace(0x4541D0, lambda q: (began.append((q.arg(0), q.arg(1))), q.ret(0, 8))); effects = spy(m, 0x5271E0, lambda q: q.i32(q.esp + 16)); music = m.u32(m.app + 0x95C)
    heard = []; m.replace(play, lambda q: (heard.append(names.get(q.arg(0), q.arg(0))), q.ret(0, 4))); move = m.u32(m.u32(m.board) + 0xA4); shift = []; m.replace(move, lambda q: (shift.append((q.i32(q.esp + 4), q.i32(q.esp + 8))), q.ret(0, 8)))
    for at in (0, 10, 5890, 5900, 8890, 10680, 10690, 10890, 11890, 13880, 13890):
        [q.clear() for q in (heard, shift, effects, began)]; m.put(music + 8, 5); m.put(music + 0x44, 0, 0); before = len(m.plants()); m.put(w + 8, at); m.call(0x4458E0, eax=w); out[at] = dict(shift=shift[0][0], made=len(m.plants()) - before, heard=list(heard), effect=0x51 in effects and at == 5900, fade=m.i32(music + 0x44), begins=list(began), off=byte(m, m.app + 0x9E5))
    return f"{out}", out[10]["made"] == 28 and out[0]["made"] == 0 and out[5900]["heard"] == ["wave"] and out[5900]["effect"] and out[10690]["heard"] == ["siren"] and out[10680]["heard"] == [] and out[10890]["fade"] == 250 and [k for k, v in out.items() if v["fade"]] == [10890] and out[13890]["begins"] == [(0, 0)] and out[13880]["begins"] == [] and out[5890]["shift"] == 100 and out[11890]["shift"] == -100

# Match three (modes 20 and 24)
def corner(c, r): return 40 + 80 * (c + 1), 80 + 100 * (r + 1)
def places(m, at): return {k: (m.i32(p + 8), m.i32(p + 0xC)) for k, p in at.items()}
def twist(m, at, c, r): a = places(m, at); s = {k: (m.i32(p + 0x28), m.i32(p + 0x1C)) for k, p in at.items()}; m.call(0x423E10, m.challenge, *corner(c, r)); b = places(m, at); return {k: tuple(q - p for p, q in zip(a[k], b[k])) for k in at if a[k] != b[k]}, {k: (m.i32(p + 0x28), m.i32(p + 0x1C)) for k, p in at.items() if (m.i32(p + 0x28), m.i32(p + 0x1C)) != s[k]}
@case("puzzles.md Match three", "a click that makes no run: each of the four twitches 20 pixels clockwise; nothing if one of them is missing, outside columns 0 to 6 and rows 0 to 3, when the level is over, lost or between rounds", 4, True)
def twist_not():
    out = {}
    for name, c, r, hole, extra in (("usual", 2, 1, None, ()), ("corner 6, 3", 6, 3, None, ()), ("column 7", 7, 1, None, ()), ("row 4", 2, 4, None, ()), ("without upper left", 2, 1, (2, 1), ()), ("without upper right", 2, 1, (3, 1), ()), ("without lower left", 2, 1, (2, 2), ()), ("without lower right", 2, 1, (3, 2), ()), ("over", 2, 1, None, (0x5624, 1)), ("pause", 2, 1, None, (0x561C, 5)), ("0x5618 at 0", 2, 1, None, (0x5618, 0))):
        m = game(24); at = field(m); m.put(m.challenge + 0x54, 0); hole and (flag(m, at.pop(hole) + 0x141, 1), m.call(0x41F690, esi=m.board)); extra and m.put(m.board + extra[0], extra[1]); m.sounds.clear(); out[name] = twist(m, at, c, r)[0], 0x44 in m.sounds
    return f"moved (x, y) {out}", out["usual"] == ({(2, 1): (20, 0), (3, 1): (0, 20), (2, 2): (0, -20), (3, 2): (-20, 0)}, True) and [k for k, v in out.items() if v[0]] == ["usual", "corner 6, 3"]
@case("puzzles.md Match three", "a click that makes a run turns the four clockwise", 2)
def twist_run():
    m = game(24); at = field(m, {(2, 1): 31, (4, 1): 31, (5, 1): 31}); moved = twist(m, at, 2, 1)
    return f"to (column, row) {moved[1]}, state {m.i32(m.challenge + 0x54)}, {m.i32(m.challenge + 0x58)} updates", moved[1] == {(2, 1): (3, 1), (3, 1): (3, 2), (3, 2): (2, 2), (2, 2): (2, 1)} and m.i32(m.challenge + 0x54) == 1 and m.i32(m.challenge + 0x58) == 100
@case("puzzles.md Match three", "a drag begins at 10 pixels; the longer way counts, up and down if equal; 30 pixels that way if there is no run, also off the field's edge; from an empty square nothing", 4, True)
def drags():
    out = {}
    for name, c, r, dx, dy, hole in (("9, 9", 2, 2, 9, 9, 0), ("10 right", 2, 2, 10, 0, 0), ("left", 2, 2, -15, 3, 0), ("down", 2, 2, 3, 12, 0), ("up", 2, 2, 3, -12, 0), ("equal", 2, 2, 12, 12, 0), ("off to the left", 0, 2, -12, 0, 0), ("off above", 2, 0, 0, -12, 0), ("off below", 2, 4, 0, 12, 0), ("empty square", 2, 2, 12, 0, 1)):
        m = game(20); at = field(m); p = at[c, r]; hole and (flag(m, p + 0x141, 1), m.call(0x41F690, esi=m.board)); a = m.i32(p + 8), m.i32(p + 0xC); drag(m, 80 + 80 * c, 130 + 100 * r, dx, dy); out[name] = m.i32(p + 8) - a[0], m.i32(p + 0xC) - a[1], byte(m, m.challenge + 8)
    return f"(moved x, y, still dragging) {out}", [v[:2] for v in out.values()] == [(0, 0), (30, 0), (-30, 0), (0, 30), (0, -30), (0, 30), (-30, 0), (0, -30), (0, 30), (0, 0)] and [k for k, v in out.items() if v[2]] == ["9, 9"]
@case("board_small_parts.md Match three", "the first drag ends the advice how to do it (0x11): gone at once, or after 101 more if it is one that stays", 2, True)
def drag_advice():
    out = {}
    for name, now, style, left in (("this advice", 0x11, -1, 500), ("another", 0x12, -1, 500), ("one that stays, letters 5", 0x11, 5, 500), ("ends sooner by itself", 0x11, 5, 40)):
        m = game(20); field(m); t = m.u32(m.board + 0x158); m.put(m.board + 0x5604, now); m.put(t + 0x290, style, 5); m.put(t + 0x88, left); drag(m, 240, 330, 12, 0); out[name] = m.i32(t + 0x88), m.i32(m.board + 0x5604)
    return f"(time left, number of the advice) {out}", list(out.values()) == [(0, -1), (500, 0x12), (106, -1), (40, -1)]
@case("board_small_parts.md Match three", "hint in mode 24: the four whose turn makes a run flash for 300, one that already flashes longer keeps that; no run: none", 3)
def hint_turn():
    m = game(24); at = field(m, {(2, 1): 31, (4, 1): 31, (5, 1): 31}); f = m.alloc(0x100); m.call(0x422EC0, m.challenge, ebx=f); out = {}
    for c, r in ((2, 1), (0, 3), (6, 3)): [m.put(p + 0xBC, 450 if k == (3, 1) else 0) for k, p in at.items()]; got = yes(m.call(0x426050, m.challenge, c, eax=r, ecx=f)); out[c, r] = got, {k: m.i32(p + 0xBC) for k, p in at.items() if m.i32(p + 0xBC)}
    return f"square of four: (makes a run, flashing) {out}", out == {(2, 1): (True, {(2, 1): 300, (3, 1): 450, (2, 2): 300, (3, 2): 300}), (0, 3): (False, {(3, 1): 450}), (6, 3): (False, {(3, 1): 450})}

def advice(m, time_=0): t = m.u32(m.board + 0x158); m.put(t + 0x88, time_); time_ or m.put(t + 0x290, -1); return t
@case("board_small_parts.md Match three", "advice to repair, once a level: five packets, 200 sun (that on its way counts), a hole, no other message up, the level not over", 3, True)
def repair_advice():
    out = {}
    for name, packets, have, hole, message, over, told in (("usual", 5, 200, 1, 0, 0, 0), ("4 packets", 4, 200, 1, 0, 0, 0), ("199 sun", 5, 199, 1, 0, 0, 0), ("no hole", 5, 200, 0, 0, 0, 0), ("a message up", 5, 200, 1, 50, 0, 0), ("over", 5, 200, 1, 0, 1, 0), ("said before", 5, 200, 1, 0, 0, 1)):
        for mode in (20, 24):
            m = game(mode); at = field(m); hole and (flag(m, at[3, 1] + 0x141, 1), flag(m, m.challenge + 0x14 + 19, 1), m.call(0x41F690, esi=m.board)); m.put(m.bank + 0x24, packets); sun(m, have); advice(m, message); m.put(m.board + 0x5604, -1); flag(m, m.board + 0x55D6, told); flag(m, m.board + 0x5624, over); m.put(m.challenge + 0x58, 900); m.call(0x426520, ecx=m.challenge); out[name, mode] = m.i32(m.board + 0x5604), byte(m, m.board + 0x55D6)
    return f"(advice, marked as said) {out}", [k for k, v in out.items() if v[0] == 0x16] == [("usual", 20), ("usual", 24)]
@case("board_small_parts.md Match three", "the turning mark: the square of four under the pointer while nothing moves; none where one of the four is missing, away from the field or in a pause", 3, True)
def turning_mark():
    out = {}; m = game(24); mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); at = field(m); flag(m, at[5, 2] + 0x141, 1); flag(m, m.challenge + 0x14 + 32, 1); m.call(0x41F690, esi=m.board)
    for name, c, r, state, pause in (("2, 1", 2, 1, 0, 0), ("6, 3", 6, 3, 0, 0), ("7, 1", 7, 1, 0, 0), ("next to a hole", 4, 1, 0, 0), ("moving", 2, 1, 2, 0), ("pause", 2, 1, 0, 1)):
        m.put(m.challenge + 0x54, state); m.put(m.challenge + 0x58, 900); m.put(mgr + 0x108, *corner(c, r)); m.put(m.challenge + 0xA8, 77, 77); flag(m, m.board + 0x17C, pause); m.call(0x428200, eax=m.challenge); out[name] = m.i32(m.challenge + 0xA8), m.i32(m.challenge + 0xAC); state and m.call(0x426520, ecx=m.challenge)
    return f"(column, row) {out}", out["2, 1"] == (2, 1) and out["6, 3"] == (6, 3) and [k for k, v in out.items() if v == (-1, -1)] == ["7, 1", "next to a hole", "moving", "pause"]
@case("board_small_parts.md Match three", "the waiting time stands still once the level is over, lost or between rounds", 1, True)
def waiting():
    out = {}
    for name, at_, v in (("usual", 0, 0), ("over", 0x5624, 1), ("pause of the rounds", 0x561C, 9), ("0x5618 at 0", 0x5618, 0)): m = game(20); field(m); m.put(m.challenge + 0x58, 1); at_ and m.put(m.board + at_, v); hints = spy(m, 0x426470, lambda q: 1); m.call(0x426520, ecx=m.challenge); out[name] = len(hints), m.i32(m.challenge + 0x58)
    return f"(looked for a move, time) {out}", {k: v[0] for k, v in out.items()} == {"usual": 1, "over": 0, "pause of the rounds": 0, "0x5618 at 0": 0}
@case("board_small_parts.md Match three", "taking away and falling: of the plants on a square the first of plant, pumpkin, flying one and pot counts; nothing above the top row; a column with nothing above stays empty", 2, True)
def layers():
    m = game(20); out = {}
    for k in (0, 30, 35, 16):
        clear(m); m.call(0x41F690, esi=m.board); ps = [plant(m, k, c, 2) for c in (2, 3, 4)]; f = m.alloc(0x100); m.call(0x422EC0, m.challenge, ebx=f); m.call(0x4245D0, m.challenge, 2, eax=f, ecx=2); a = [byte(m, p + 0x141) for p in ps]; m.call(0x41F690, esi=m.board); p = plant(m, k, 3, 1); m.call(0x422EC0, m.challenge, ebx=f); m.call(0x4247E0, m.challenge, 3, 4, f); out[k] = a, m.i32(p + 0x1C)
    clear(m); m.call(0x41F690, esi=m.board); m.call(0x422EC0, m.challenge, ebx=f); m.put(m.challenge + 0x54, 0); m.call(0x4247E0, m.challenge, 3, 4, f); m.call(0x4247E0, m.challenge, 3, 0, f); out["empty column, top row"] = m.i32(m.challenge + 0x54)
    return f"type: (gone, row after falling to 4) {out}", all(out[k] == ([1, 1, 1], 4) for k in (0, 30, 35, 16)) and out["empty column, top row"] == 0
@case("puzzles.md Match three, upgrades", "an upgrade already bought: its packet would take the sun again and change nothing (it is gone by then); while plants move neither the new field nor the repair costs anything", 2, True)
def bought_twice():
    out = {}
    for kind, state, done in ((7, 0, 1), (10, 0, 1), (23, 0, 1), (54, 1, 0), (54, 2, 0), (55, 2, 0), (55, 1, 0)):
        m = game(20); at = field(m); flag(m, at[3, 1] + 0x141, 1); flag(m, m.challenge + 0x14 + 19, 1); m.call(0x41F690, esi=m.board); sun(m, 2000); p = m.bank + 0x28; m.put(p + 0x34, kind); flag(m, p + 0x48, 1); done and m.write(m.challenge + 0x4A, b"\1\1\1"); m.put(m.challenge + 0x54, state); before = [m.i32(q + 0x24) for q in m.plants()]; m.call(0x42B520, m.challenge, eax=p); out[kind, state] = 2000 - sun(m), before == [m.i32(q + 0x24) for q in m.plants()], byte(m, p + 0x48)
    return f"(packet, state): (paid, nothing changed, packet still there) {out}", [v[0] for v in out.values()] == [1000, 500, 250, 0, 0, 0, 0] and all(v[1] for v in out.values())

# Slot machine, aquarium, vases, zombie puzzles
@case("puzzles.md Slot machine", "the prize's text waits while a flying message is up: that one is cut to its field 0x294 (letters + 100) + 101 updates, never made longer", 4, True)
def slot_texts():
    out = {}
    for reels in ((0, 0, 0), (56,) * 3, (57,) * 3, (0, 0, 1), (56, 56, 1), (57, 57, 1), (0, 1, 3)):
        got = []
        for left, letters, style in ((500, 7, 3), (60, 7, 3), (0, 7, 3), (500, 7, -1)):
            m = game(18); t = advice(m); m.put(t + 0x290, style, letters); m.put(t + 0x88, left); m.put(t + 0x318, 0); coins(m); [m.put(m.bank + 0x28 + 0x50 * i + 0x34, k) for i, k in enumerate(reels)]; m.put(m.challenge + 0x54, 4); m.put(m.bank + 0x64, 0); m.put(m.bank + 0x28 + 0x3C, 0); m.call(0x427370, m.challenge, seconds=5); got.append((m.i32(t + 0x88), m.i32(t + 0x318)))
        out[reels] = got
    return f"reels: (time left, style of the waiting one) for a flying one with 500, with 60, over, and a plain one with 500: {out}", len({tuple(v) for v in out.values()}) <= 2 and all(v[0] == (108, 16) and v[1] == (60, 16) and v[2][0] == 750 and v[3][0] == 750 for v in list(out.values())[:6])
@case("board_small_parts.md Slot machine", "the tool tip at the handle: 55 by 80 from x 473 of the bank; with an empty hand and the reels at rest only; the red line below 25 sun", 3)
def slot_tip():
    out = {}
    for name, dx, dy, held, state, have in (("handle", 473, 0, 0, 0, 25), ("24 sun", 500, 40, 0, 0, 24), ("left of it", 472, 40, 0, 0, 25), ("last column", 527, 79, 0, 0, 25), ("right of it", 528, 40, 0, 0, 25), ("below", 500, 80, 0, 0, 25), ("packet in the hand", 500, 40, 1, 0, 25), ("reels turn", 500, 40, 0, 4, 25)):
        m = game(18); clear(m); m.call(0x41F690, esi=m.board); m.put(m.bank + 0xC, 0); bx, by = m.i32(m.bank + 8), m.i32(m.bank + 0xC); pointer(m, held); m.put(m.challenge + 0x54, state); sun(m, have); red = []; m.replace(0x5290E0, lambda q: (red.append(1), q.ret())); m.replace(0x528FE0, lambda q: q.ret()); tip = m.u32(m.board + 0x16C); m.put(tip + 0x54, 0, 0); r = yes(m.call(0x4254F0, edi=m.challenge, edx=bx + dx, ecx=by + dy)); out[name] = r, len(red), m.i32(tip + 0x54) - bx if r else None, m.i32(tip + 0x58) - by if r else None
    return f"(shown, red line, its place from the bank) {out}", [k for k, v in out.items() if v[0]] == ["handle", "24 sun", "last column"] and [k for k, v in out.items() if v[1]] == ["24 sun"] and out["handle"][2:] == (488, 65)
@case("minigames.md How a mode works, pointer", "moving the pointer: mode 20 drags the plant that was taken, else the move counts as used over the field's plants or a button; nothing once the level is over", 2, True)
def moved():
    out = {}
    for name, mode, dragging, at_, over in (("dragging", 20, 1, (300, 330), 0), ("over a plant", 20, 0, (240, 330), 0), ("dragging, over", 20, 1, (300, 330), 1), ("dragging, 0x561c", 20, 1, (300, 330), 2), ("dragging, 0x5618", 20, 1, (300, 330), 3), ("mode 24", 24, 1, (300, 330), 0)):
        m = game(mode); field(m); flag(m, m.challenge + 8, dragging); m.put(m.challenge + 0xC, 240, 330); over and m.put(m.board + (0, 0x5624, 0x561C, 0x5618)[over], over < 3); used = spy(m, 0x4242E0, lambda q: 1); r = yes(m.call(0x425460, esi=m.challenge, eax=at_[0], edx=at_[1])); out[name] = r, len(used)
    return f"(used, dragged) {out}", [v[1] for v in out.values()] == [1, 0, 0, 0, 0, 0] and out["dragging"][0]
@case("puzzles.md Aquarium", "the first bought zombie ends its lesson and arrow (0x13 to 0x14); buying the trophy takes the present message away, a flying one after its field 0x294 (letters + 100) + 101", 2, True)
def aquarium_lesson():
    out = {}
    for name, kind, lesson, style, left in (("58", 58, 0x13, -1, 0), ("58, no lesson", 58, 0, -1, 0), ("59, plain message", 59, 0, -1, 500), ("59, flying one", 59, 0, 3, 500), ("59, flying one nearly over", 59, 0, 3, 50)):
        m = game(23); coins(m); t = advice(m); m.put(t + 0x290, style, 7); m.put(t + 0x88, left); m.put(m.board + 0x559C, lesson); m.put(m.board + 0x5604, 0x33); sun(m, 1000); p = m.bank + 0x28; m.put(p + 0x34, kind); m.sounds.clear(); m.call(0x42B880, m.challenge, eax=p); out[name] = m.i32(m.board + 0x559C), m.i32(t + 0x88), m.i32(m.board + 0x5604), list(m.sounds)
    return f"(lesson, time of the message, advice, sounds) {out}", out["58"][0] == 0x14 and out["58, no lesson"][0] == 0 and [out[k][1] for k in list(out)[2:]] == [0, 108, 50] and all(out[k][2] == -1 for k in list(out)[2:]) and 0x13 in out["58"][3]
@case("puzzles.md Aquarium", "the swimmer turns away at the edges: swimming out of x 0 to 680 or y 100 to 400 it goes at 0.3 and looks for another way within 100; straight ones turn round at x 200 and 550; of seven draws five give any direction, one right, one left", 3, True)
def swimmer():
    import math; out = {}
    def go(x_, y_, angle, state=63, wait=500, speed=0.5): m = game(23); clear_items(m); z = m.zombies()[0]; floats(m, z + 0x2C, x_, y_, speed); floats(m, z + 0x120, angle); m.put(z + 0x28, state); m.put(z + 0x68, wait); m.call(0x53DA80, eax=z); return round(m.f32(z + 0x34), 3), m.i32(z + 0x68), round(m.f32(z + 0x120), 2), m.i32(z + 0x28)
    down, up, right, left = -math.pi / 2, math.pi / 2, 0.0, math.pi
    for name, a in (("middle", (300., 250., .3)), ("x -1 to the left", (-1., 250., left)), ("x -1 to the right", (-1., 250., right)), ("x 681 to the right", (681., 250., right)), ("x 681 to the left", (681., 250., left)), ("y 99, angle up", (300., 99., up)), ("y 99, angle down", (300., 99., down)), ("y 401, angle up", (300., 401., up)), ("y 401, angle down", (300., 401., down)), ("straight, 199 to the left", (199., 250., left, 65)), ("straight, 201 to the left", (201., 250., left, 65)), ("straight, 551 to the right", (551., 250., right, 65)), ("straight, 549 to the right", (549., 250., right, 65)), ("slow after eating", (300., 250., .3, 64))): out[name] = go(*a)
    draws = {}
    for n in range(7): m = game(23); clear_items(m); z = m.zombies()[0]; floats(m, z + 0x2C, 300., 250., .3); m.put(z + 0x28, 63); m.put(z + 0x68, 0); m.replace(0x6052F0, lambda w: w.ret(n if w.arg(0) == 7 else 0)); m.call(0x53DA80, eax=z); draws[n] = m.i32(z + 0x28), round(m.f32(z + 0x120), 2) if n > 4 else "any", m.i32(z + 0x68)
    edge = [k for k, v in out.items() if v[1] == 100]
    return f"(speed, time to the next choice, angle, state) {out}; draws {draws}", edge[:2] == ["x -1 to the left", "x 681 to the right"] and len(edge) == 4 and out["straight, 199 to the left"][2] == 0 and out["straight, 201 to the left"][2] == 3.14 and out["straight, 551 to the right"][2] == 3.14 and out["straight, 549 to the right"][2] == 0 and draws == {**{n: (63, "any", 300) for n in range(5)}, 5: (65, 0, 300), 6: (65, 3.14, 300)}
@case("puzzle_rules.md Vases, click", "the hammer comes down on the vase's square: animation 0x61 at its place, twice 20 frames a second, held at the end; the challenge is in state 9 meanwhile", 1, True)
def vase_click():
    m = game(51); clear(m); m.call(0x41F690, esi=m.board); g = vase(m, 5, 2, 1); m.sounds.clear(); m.call(0x42D3A0, m.challenge, eax=g); i = m.u32(m.challenge + 0x74) & 0xFFFF; a = m.u32(m.u32(m.effects + 8)) + 0xA0 * i; got = m.i32(a), m.f32(a + 8), m.i32(a + 0x10), m.f32(a + 0x2C), m.f32(a + 0x38), m.i32(m.challenge + 0x54), m.i32(m.challenge + 0xA8), m.i32(m.challenge + 0xAC); state = []; opened = spy(m, 0x42D6B0, lambda q: 1); n = 0
    while not opened and n < 300: m.step(1); n += 1
    return f"(animation, rate, at its end, x, y, state, column, row) {got}, sounds {m.sounds[:1]}, opened after {n} updates, state then {m.i32(m.challenge + 0x54)}", got[:3] == (0x61, 40.0, 3) and got[5:] == (9, 5, 2) and 0x2F in m.sounds and 0 < n < 200
@case("puzzle_rules.md Zombie packet", "a right click or a place off the lawn puts the packet back; without enough sun nothing happens; with the switch 0x934 it costs nothing; the two advices are given once", 3, True)
def packet_back():
    out = {}
    for name, kind, col, y, count, have, free, told in (("usual", 60, 6, 250, 1, 500, 0, 0), ("right click", 60, 6, 250, -1, 500, 0, 0), ("above the lawn", 60, 6, 20, 1, 500, 0, 0), ("49 sun", 60, 6, 250, 1, 49, 0, 0), ("0 sun, 0x934", 60, 6, 250, 1, 0, 1, 0), ("left of the line", 60, 2, 250, 1, 500, 0, 0), ("left of the line again", 60, 2, 250, 1, 500, 0, 1), ("66 right of the line", 66, 6, 250, 1, 500, 0, 0), ("66 again", 66, 6, 250, 1, 500, 0, 1)):
        m = game(61); sun(m, have); flag(m, m.app + 0x934, free); advice(m); m.put(m.board + 0x5604, -1); flag(m, m.board + 0x55F5, told); flag(m, m.board + 0x55F6, told); q = pointer(m, 1, kind); m.put(q + 0x24, 0); n = len(m.zombies()); m.sounds.clear(); m.call(0x42DE00, m.challenge, 80 + 80 * col, y, count); out[name] = len(m.zombies()) - n, have - sun(m), m.i32(q + 0x30), m.i32(m.board + 0x5604), sorted(set(m.sounds))
    return f"(zombies, paid, still in the hand, advice, sounds) {out}", out["usual"][:2] == (1, 50) and out["0 sun, 0x934"][:2] == (1, 0) and [k for k, v in out.items() if v[0]] == ["usual", "0 sun, 0x934"] and [out[k][2] for k in ("right click", "above the lawn")] == [0, 0] and out["left of the line"][3] == 0x35 and out["66 right of the line"][3] == 0x36 and out["left of the line again"][3] == -1 and out["66 again"][3] == -1

# Zombies
def heard(m): flag(m, m.app + 0x9E5, 0); return m
@case("zombie_life.md Walking", "without an animation there is no ground track: types 8, 9, 13, 14, 16, 18, 11 in water, and any in states 12 and 32 or at 0x48 of 0 to 2 and 6 to 8 move by their own speed, 0.4 of it when slowed; others stand (17 is made in state 32; 20 never walks)", 2, True)
def no_track():
    out = {}
    def go(k, **more): m = heard(world()); z = zombie(m, k, 400, **more); m.put(z + 0x118, 0); floats(m, z + 0x34, 0.5); a = m.f32(z + 0x2C); m.call(0x53F440, esi=z); return round(m.f32(z + 0x2C) - a, 2)
    for k in ALL: out[k] = go(k, x48=3), go(k, x48=1)
    more = {"0 in state 12": go(0, x48=3, x28=12), "0 in state 32": go(0, x48=3, x28=32), "0, 0x48 at 0": go(0, x48=0), "2": go(0, x48=2), "5": go(0, x48=5), "6": go(0, x48=6), "8": go(0, x48=8), "9": go(0, x48=9), "8 slowed": go(8, x48=3, xac=100), "8 charmed": go(8, x48=3, bb8=1), "11 in water": go(11, x48=3, bbd=1), "11 on land": go(11, x48=3, bbd=0)}
    return f"by type (0x48 at 3, at 1): {out}; {more}", [k for k, v in out.items() if v[0]] == [8, 9, 13, 14, 16, 17, 18] and all(v[1] == -.5 for k, v in out.items() if k != 20) and list(more.values()) == [-.5, -.5, -.5, -.5, 0, -.5, -.5, 0, -.2, .5, -.5, 0]
@case("zombie_life.md Losing things", "the item on the head changes its look at two thirds and one third, only when it goes over such a line; one hit may skip the middle look; the rest of a hit goes on to the body; flag 8 no flash, flag 4 slows", 3, True)
def headlook():
    out = {}; PART = {1: "cone", 2: "bucket", 4: "hard hat", 3: "helmet", 8: "8", 9: "9"}
    for item_ in (1, 2, 3, 4, 8, 9):
        got = []
        for have, hit in ((90, 29), (90, 31), (59, 20), (59, 30), (90, 61), (29, 10), (90, 100)): m = heard(world()); z = zombie(m, 0, 400, xc4=item_, xd0=have, xd4=90); set_ = spy(m, SETPIC, lambda q: 1); rest = m.call(DAMAGE, z, eax=hit, ebx=0); got.append((m.i32(z + 0xD0), rest, len(set_), m.i32(z + 0xC4)))
        out[PART[item_]] = got
    flash = {}
    for f in (0, 8, 4): m = heard(world()); z = zombie(m, 0, 400, xc4=2, xd0=90, xd4=90); m.put(z + 0x54, 0); m.call(DAMAGE, z, eax=5, ebx=f); flash[f] = m.i32(z + 0x54), m.i32(z + 0xAC)
    return f"of 90, hits 29, 31, 20 of 59, 30 of 59, 61, 10 of 29, 100: (left, passed on, pictures changed, item) {out}; by flag (flash, slowed) {flash}", all([g[0] for g in v] == [61, 59, 39, 29, 29, 19, 0] and [g[1] for g in v] == [0] * 6 + [10] and [bool(g[2]) for g in v][:6] == [False, True, False, True, True, False] and v[6][3] == 0 for v in out.values()) and flash == {0: (25, 0), 8: (0, 0), 4: (25, 1000)}
DAMAGE, SETPIC = 0x545AB0, 0x47B510
@case("zombie_life.md Looks", "the edge of the house: in the losing scene the winner is cut off left of x -123 by day and night, -172 at the pool, -220 on the roof and there below 187; before 1,500 not drawn", 1, True)
def door():
    out = {}
    for scene, clock, state in ((0, 1501, -4), (1, 1501, -4), (2, 1501, -4), (3, 1501, -4), (4, 1501, -4), (5, 1501, -4), (0, 1500, -4), (0, 1501, -3)):
        m = world(); z = zombie(m, 0, 50); m.put(z + 8, 50, 200); m.put(z + 0x6C, state); m.put(m.board + 0x5564, scene); m.put(talk(m) + 8, clock); cut = []; m.replace(0x59FBE0, lambda q: (cut.append(tuple(q.i32(q.esp + 4 + 4 * i) for i in range(4))), q.ret(0, 16))); out[scene, clock, state] = yes(m.call(0x548B90, edx=z, ecx=m.alloc(0x100))), [(a + 50, b + 200, c, d) for a, b, c, d in cut]
    return f"(drawn, what stays: x, y, width, height) {out}", [v[1][0][0] if v[1] else None for v in out.values()] == [-123, -123, -172, -172, -220, -220, None, None] and [v[0] for v in out.values()] == [True] * 6 + [False, True] and out[4, 1501, -4][1][0][3] == 187
@case("zombie_life.md Looks", "0x540860, for a zombie without an animation: draws the old way from one picture (0x540950), never for types 0, 1, 2, 4, 5, 6, 7, 14, 21, 33, and only if the address of the place ends in 00 (a flag was meant); it gets no picture and reads one at address 0; every type is made with an animation, so it never runs", 2, True)
def old_drawing():
    from scene import Scene
    import unicorn; m = Scene(level=9); m.begin(); without, way, read = [], {}, []
    for k in ALL: z = m.add_zombie(k, 2); m.u32(z + 0x118) or without.append(k); flag(m, z + 0xEC, 1)
    z = m.add_zombie(0, 2); m.put(z + 0x118, 0); g = m.canvas(); real = []; m.replace(0x540950, lambda q: (real.append(1), q.ret(0, 4))); a = m.alloc(0x300) + 0xFF & ~0xFF
    for end in (0, 0x10): way[end] = [k for k in range(34) if (real.clear(), m.put(z + 0x24, k), m.call(0x540860, g, a + end, eax=z)) and real]
    m = Scene(level=9); m.begin(); z = m.add_zombie(3, 2); m.put(z + 0x118, 0); a = m.alloc(0x300) + 0xFF & ~0xFF; g = m.canvas()
    [m.u.hook_add(h, lambda u, k, at, n, v, d: (read.append(hex(at)) if 0x10 <= at < 0x100 else None) and False) for h in (unicorn.UC_HOOK_MEM_READ, unicorn.UC_HOOK_MEM_READ_UNMAPPED)]
    try: m.call(0x540860, g, a, eax=z); end = "came back"
    except RuntimeError as e: end = "stopped"
    return f"types made without an animation {without}; drawn the old way, by the end of the address {way}; type 3 then reads at {read[:4]}, {end}", without == [] and way == {0: [k for k in range(34) if k not in (0, 1, 2, 4, 5, 6, 7, 14, 21, 33)], 0x10: []} and bool(read)

# Plants, tree, effects
@case("plant_life.md 45", "it pulls coins until its five places or the coins are gone: only types 1, 2, 3, at least 50 old, neither taken nor in motion 5; the nearest first; they show as 18, 19, 20 and an effect hung on them goes", 2, True)
def pull():
    out = {}
    for name, made in (("seven", [(1 + i % 3, 300 + 40 * i, {}) for i in range(7)]), ("others", [(4, 300, {}), (1, 340, {"x4c": 49}), (2, 380, {"b50": 1}), (3, 420, {"x5c": 5}), (1, 460, {})])):
        m = world(); clear_items(m); p = plant(m, 45, 2, 2); cs = []
        for k, at, more in made: c = m.call(0x40FF90, at, 280, k, 0, ecx=m.board) & 0xFFFFFFFF; m.put(c + 0x4C, 60); [(flag if n[0] == "b" else m.put)(*((m, c + int(n[1:], 16), v) if n[0] == "b" else (c + int(n[1:], 16), v))) for n, v in more.items()]; cs.append(c)
        m.call(0x468870, eax=p); out[name] = [m.i32(p + 0xC8 + 0x14 * i + 0x10) for i in range(5)], [byte(m, c + 0x38) for c in cs]
    return f"(pictures held, coins taken) {out}", out["seven"] == ([18, 19, 20, 18, 19], [1] * 5 + [0, 0]) and out["others"] == ([18, 0, 0, 0, 0], [0, 0, 0, 0, 1])
@case("particles.md Going over", "only the partner is drawn: a particle that is being faded from is not", 1)
def fades():
    import ways_effects as F
    out = {name: len(F.shown({}, lambda m, s, e, p: m.put(p + 0x38, v))) for name, v in (("usual", 0), ("being faded from", 5), ("its time over", -1))}
    return f"pictures drawn {out}", out["usual"] > 0 and out["being faded from"] == 0 and out["its time over"] == out["usual"]
@case("board_small_parts.md Tree of wisdom", "what it says stands in a bubble at (400, 152) up to height 6, (395, 60) up to 11, (390, 52) from 12; the number from height 50 on, swelling to 1.2 and back between 55 and 20 updates before the end, the old one until 30", 3)
def tree():
    out = {}
    for size, state, time_ in ((6, 12, 0), (7, 12, 0), (11, 14, 0), (12, 14, 0), (12, 13, 0), (49, 0, 0), (50, 0, 0), (60, 11, 60), (60, 11, 38), (60, 11, 20), (50, 11, 31), (50, 11, 30), (49, 11, 20)):
        m = game(50); m.call(0x41F690, esi=m.board); m.put(m.u32(m.app + 0x94C) + 4 * 50 + 0x58, size); m.put(m.challenge + 0x54, state, time_); m.put(m.app + 0x320, m.alloc(0x200)) if not m.u32(m.app + 0x320) else None; m.replace(0x47ADF0, lambda q: q.ret())
        font = m.alloc(0x40); table = m.alloc(0x80); width = m.alloc(16); m.put(font, table, 20); m.put(table + 0x1C, width); m.replace(width, lambda q: q.ret(100, 4)); m.put(0x72EF94, font)
        bubble, scale = [], []; m.replace(0x47AEB0, lambda q: q.ret(0, 8)); m.replace(0x59F180, lambda q: (bubble.append((q.i32(q.esp + 8), q.i32(q.esp + 12))), q.ret(0, 12))); m.replace(0x5287C0, lambda q: q.ret()); m.replace(0x5201C0, lambda q: (scale.append(round(q.f32(q.arg(2)), 2)), q.ret())); m.call(0x4307A0, m.challenge, ecx=m.alloc(0x100)); out[size, state, time_] = bubble, scale
    return f"(size, state, time): (bubble at, size of the letters) {out}", [v[0] for v in out.values()][:5] == [[(400, 152)], [(395, 60)], [(395, 60)], [(390, 52)], []] and [bool(v[1]) for v in out.values()] == [False] * 6 + [True] * 4 + [False, True, False] and out[60, 11, 60][1] == [1.0] and 1.15 < out[60, 11, 38][1][0] <= 1.2 and out[60, 11, 20][1] == [1.0]

def run(i):
    start = time.time()
    try: text, good = CASES[i][3](); return i, text, ("read again" if CASES[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:300]} at lines {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_fight' in t.filename][1:]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CASES) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CASES)))
    with ProcessPoolExecutor(5) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CASES[i][2]))}
    for i in wanted: note, text, _, f, _ = CASES[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} cases, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"), ("?", "without an answer"))))
    sys.exit(any(done[i][2] in ("DIFFERS", "?") for i in wanted))
