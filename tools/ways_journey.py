#!/usr/bin/env python3
"""Ways through the whole program by mouse and keys, run by the original in the emulator from its main menu (tools/scene.py), against the notes on screens and dialogs. Needs tools/scene_pictures.py and tools/pictures.py write once.
Buttons are found by their number among the live widgets and clicked in their middle through the widget manager, so covering, switching off and hit areas count as they do for a player.

  python tools/ways_journey.py [names]
"""
import sys
from scene import ALL, Screens, Waiting, put_text
import ways_scenes
from ways_scenes import CLAIMS, claim
CLAIMS.clear()
FIELDS = {0x868: "board", 0x86C: "title", 0x870: "menu", 0x874: "choice", 0x878: "award", 0x87C: "credits", 0x880: "list"}
class Journey(Screens):
    """The main menu of a player, opened and at rest."""
    def open(m, finished=0, money=0, record=(), names=("Ann", "Bob", "Cid")):
        m.widgets(); m.players(*names); m.put(m.user + 0x54, money, finished)
        for at, v in record: m.put(m.user + at, v)
        m.saved = []; m.replace(0x470430, lambda x: (m.saved.append("player"), x.ret(1, 4))); m.replace(0x472800, lambda x: (m.saved.append("list"), x.ret(1, 4))); m.replace(0x40C110, lambda x: (m.saved.append("level"), x.ret(1, 4))); m.u.ctl_flush_tb()
        m.put(m.app + 0x868, 0); m.put(m.app + 0x970, -1); m.call(0x454630, **{k: m.app for k in ALL}, seconds=20); return m.go(250)
    def all(m, at=None, x=0, y=0):
        """(widget, x, y, width, height, seen, number), the topmost last."""
        head = m.u32((m.mgr if at is None else at) + 0x18); out = []; w = m.u32(head)
        while w != head: a = m.u32(w + 8); p = x + m.i32(a + 0x40), y + m.i32(a + 0x44); out += [(a, *p, m.i32(a + 0x48), m.i32(a + 0x4C), m.read(a + 0x64, 1)[0] == 1, m.i32(a + 0xA0))] + m.all(a, *p); w = m.u32(w)
        return out
    def place(m, number, under=None):
        got = [w for w in m.all() if w[6] == number and m.u32(w[0]) in (0x6EE680, 0x6EE7A8, 0x6EE8D0, 0x6FCD8C) and (under is None or w[0] in under)] or [w for w in m.all() if w[6] == number]
        if not got: raise RuntimeError(f"no button {number}")
        return got[-1][1] + got[-1][3] // 2, got[-1][2] + got[-1][4] // 2
    def press(m, number, after=30): return m.click(m.place(number), after=after)
    def dialogs(m): return [n for n in range(60) if m.call(0x5CE270, n, ecx=m.app)]
    def where(m): return [n for f, n in FIELDS.items() if m.u32(m.app + f)]
    def wait(m, test, most=1500, step=10):
        n = 0
        while not test() and n < most: m.go(step); n += step
        return n if test() else None
    def key(m, code, letter=None):
        m.call(0x54FEB0, code, ecx=m.mgr, seconds=10)
        if letter: m.call(0x54FE20, ord(letter), ecx=m.mgr, seconds=10)
        m.call(0x54FF20, code, ecx=m.mgr, seconds=10); return m.go(2)
    def answer(m, number, inside, after=30):
        """Clicks a button behind which a dialog waits, then these buttons in the dialogs; the first place is looked up now, the others when their turn comes."""
        m.plan = m.pressed(*m.place(number), 10); rest = list(inside)
        class Later(list):
            def __bool__(self): return len(self) > 0 or bool(rest)
            def pop(self, _=0):
                if not len(self): self.extend(m.pressed(*m.place(rest.pop(0)), 10))
                return list.pop(self, 0)
        m.plan = Later(m.plan)
        m.follow(); m.plan = []; return m.go(after)
    def level(m, plays=True):
        """Adventure from the menu until the level runs."""
        m.press(100, after=0); m.hand = m.wait(lambda: m.u32(m.app + 0x868), 600, 1); m.draw(); m.board = m.u32(m.app + 0x868)
        if plays: m.intro = m.wait(lambda: m.u32(m.app + 0x91C) == 3, 1800)
        return m
    def packet(m, i): bank = m.u32(m.board + 0x15C); return m.i32(bank + 8) + m.i32(bank + 0x28 + 0x50 * i + 8) + 25, m.i32(bank + 0xC) + m.i32(bank + 0x28 + 0x50 * i + 0xC) + 35
def tell(want):
    """A single part whose answer has to be this."""
    return lambda r: (f"{r[0]}", r[0] == want)
def table(want): return lambda r: (f"{dict(r)}", dict(r) == want)

MAIN = "screens.md How the screens follow each other"
OPEN = {101: "list 1", 102: "list 3", 110: "list 0", 103: "dialog 2", 104: "award 2", 105: "dialog 13", 106: "dialog 29", 107: "dialog 4", 108: "dialog 3", 109: "mode 43", 111: "dialog 52"}
def reached(m):
    d = m.dialogs(); w = m.where()
    if d: return f"dialog {d[-1]}"
    if "list" in w: return f"list {m.u32(m.u32(m.app + 0x880) + 0x1E0)}"
    if "award" in w: return f"award {m.u32(m.u32(m.app + 0x878) + 0xB8)}"
    if "board" in w: return f"mode {m.u32(m.app + 0x918)}"
    return " ".join(w)
@claim(MAIN, "every button of the main menu after a finished adventure leads where the note says", tuple(OPEN), table(OPEN))
def buttons(n):
    m = Journey(level=30).open(finished=1, money=5000)
    try: m.press(n, after=100)
    except Waiting: pass
    return n, reached(m)
SHUT = {(101, 0): "dialog 48", (102, 0): "dialog 48", (110, 0): "dialog 48", (101, 0x34C): "list 1", (102, 0x350): "list 3", (110, 0x364): "list 0"}
@claim(MAIN, "the three lists are closed with a message in the first adventure until their mark is set", tuple(SHUT), table(SHUT))
def closed(p):
    m = Journey(level=30).open(record=[(p[1], 1)] if p[1] else ())
    try: m.press(p[0], after=20)
    except Waiting: pass
    return p, reached(m)
@claim("screens_detail.md Main menu; board.md", "level 2 from the menu: the board comes after 450 updates of the hand; a click on the second packet and on the lawn plants type 1 in that place for 50 sun", (0,), lambda r: (f"{r[0]}", r[0] == (450, 50, 0, [(1, 2, 2)])))
def planted(_):
    m = Journey(level=2).open().level(); a = m.i32(m.board + 0x5578); m.click(m.packet(1), (200, 330), after=20)
    return m.hand, a, m.i32(m.board + 0x5578), [(m.u32(p + 0x24), m.u32(p + 0x28), m.u32(p + 0x1C)) for p in m.plants()]
LEAVE = {"menu yes": ("menu", 4, True), "menu no": ("same board", 0, False), "restart yes": ("new board", 0, False), "restart no": ("same board", 0, False), "back": ("same board", 0, False)}
@claim("dialogs.md Numbers; Options", "leaving a running level from its options: menu asks (22) and saves the level, restart asks (23) and begins it anew, no or back goes on", tuple(LEAVE), table(LEAVE))
def leave(what):
    m = Journey(level=2).open().level(); old = m.board; m.saved.clear(); m.go(30); m.click((740, 15), after=20)
    if what == "back": m.press(1000)
    else: m.answer(1 if "menu" in what else 2, [1000 if "yes" in what else 1001], after=30)
    if "no" in what: m.press(1000)
    w = m.where(); return what, ("menu" if "menu" in w else "same board" if m.u32(m.app + 0x868) == old else "new board", m.u32(m.app + 0x9A8), "level" in m.saved)
@claim("shop.md Buying", "the slot at 750: yes takes the price and gives a slot, no changes nothing, too little money brings dialog 25 only", ("yes", "no", "poor"), table({"yes": (5000 - 75, 1), "no": (5000, 0), "poor": (10, 0)}))
def buy(what):
    m = Journey(level=30).open(finished=1, money=10 if what == "poor" else 5000); first = m.place(107); slot = (422 + 25, 206 + 43); m.plan = m.pressed(*first, 330) + m.pressed(*slot, 10); left = [1000] if what == "poor" else [1000 if what == "yes" else 1001]
    class Later(list):
        def __bool__(self): return True
        def pop(self, _=0):
            if not len(self):
                if not left: raise Waiting()
                self.extend(m.pressed(*m.place(left.pop(0)), 10))
            return list.pop(self, 0)
    m.plan = Later(m.plan)
    try:
        m.follow()
    except Waiting: pass
    return what, (m.i32(m.user + 0x54), m.i32(m.user + 0x1EC + 4 * 21))
def win(m):
    """The level's last zombie dies at x 400; the player clicks what it leaves. Returns kinds of rewards and the updates until the award."""
    b = m.board; m.put(b + 0x5594, m.i32(b + 0x557C)); m.put(b + 0x55B4, 0); z = m.add_zombie(0, 2); m.put(z + 0x2C, 400.0); m.go(5); m.write(z + 0xBA, b"\0"); old = set(m.coins()); m.call(0x544900, z); m.write(z + 0xEC, b"\1")
    c = [x for x in m.coins() if x not in old]; kinds = [m.i32(x + 0x58) for x in c]; m.go(150); m.click((int(m.f32(c[0] + 0x24)) + 25, int(m.f32(c[0] + 0x28)) + 35), after=0); return kinds, m.wait(lambda: m.u32(m.app + 0x878), 1200)
award = lambda m: m.u32(m.app + 0x878)
@claim("level_end.md; screens.md After a won level; Award", "level 2 won: the last zombie leaves a packet (7), a click on it, 600 updates, the award of kind 0, saved, no menu button; its button begins level 3 with the new plant", (0,), lambda r: (f"{r[0]}", r[0][:-1] == ([7], ["award"], 0, True, False, 3, ["board", "choice"]) and 590 <= r[0][-1] <= 620))
def won(_):
    m = Journey(level=2).open().level(); m.click(m.packet(1), (200, 330), after=20); m.saved.clear(); kinds, n = win(m); w = m.where(); a = award(m); m.go(200); m.click((740, 30), after=5); menu = not award(m); m.click((324 + 78, 500 + 21), after=20); m.board = m.u32(m.app + 0x868)
    return kinds, w, m.u32(a + 0xB8), "player" in m.saved, menu, m.u32(m.user + 0x50), m.where(), n
@claim("rules.md Achievements; screens_detail.md Award", "won by day without planting anything is number 14, and only that; its page comes before the award: a click on the button's place (324, 515) does nothing 100 updates after the start and leads to the award itself after 300", (0,), tell(([14], 1, 0, 3)))
def morning(_):
    m = Journey(level=2).open().level(); win(m); got = [i for i in range(21) if m.read(m.user + 0x24 + i, 1)[0]]; a = award(m); size = lambda: (m.u32(a + 0xDC) - m.u32(a + 0xD8)) if 0 else m.read(a + 0xD8, 1)[0]
    m.go(100); m.click((402, 536), after=5); first = size(); m.go(300); m.click((402, 536), after=30); return got, first, size(), m.u32(m.user + 0x50)
@claim("seed_choice.md Packets, Buttons", "level 8: packets clicked at their places (22 + 53 column, 128 + 73 row) fill the bank in that order, start at (154, 545) does nothing before all six are there, then the level runs with them", (0,), tell(([1, 0, 3, 2, 4, 5], "choice", 3, [1, 0, 3, 2, 4, 5])))
def chosen(_):
    m = Journey(level=8).open().level(plays=False); m.wait(lambda: m.u32(m.app + 0x874) and m.i32(m.u32(m.app + 0x874) + 0x44) == 0, 900); m.go(60); order = [1, 0, 3, 2, 4, 5]; at = lambda k: (22 + 53 * (k % 8) + 25, 128 + 73 * (k // 8) + 35)
    m.click(*[at(k) for k in order[:5]], after=40); m.click((154 + 78, 545 + 21), after=60); early = "choice" if m.u32(m.app + 0x874) else "gone"; m.click(at(order[5]), after=40); m.click((154 + 78, 545 + 21), after=60); m.wait(lambda: m.u32(m.app + 0x91C) == 3, 1500)
    bank = m.u32(m.board + 0x15C); got = [m.i32(bank + 0x28 + 0x50 * i + 0x34) for i in range(m.u32(bank + 0x24))]; return got, early, m.u32(m.app + 0x91C), got
ENTRIES = {(101, 0, 0): 16, (101, 0, 1): 17, (101, 0, 2): 18, (101, 0, 3): None, (102, 0, 0): 51, (102, 2, 0): 61, (110, 0, 0): 1, (110, 0, 2): 3}
@claim("screens_detail.md Lists of modes", "a click on an entry at its place starts its mode (38 + 155 column, 93 + 119 row, page 0 from 125 with 145); one with a lock does nothing", tuple(ENTRIES), table(ENTRIES))
def entry(p):
    button, row, column = p; m = Journey(level=30).open(finished=1); m.press(button, after=30); y = 125 + 145 * row if button == 110 else 93 + 119 * row; m.click((38 + 155 * column + 52, y + 57), after=40)
    return p, m.u32(m.app + 0x918) if m.u32(m.app + 0x868) else None
@claim("dialogs.md 29, 30, 33; screens.md Players", "a new player: the line below the names in the list, the name typed letter by letter; an empty name brings dialog 33 and leaves things as they are", ("Dora", ""), table({"Dora": ("Dora", 4), "": ("Ann", 3, "asked 33")}))
def typed(name):
    m = Journey(level=30).open(); m.press(106, after=10); m.click((390, 185 + 4 + 24 * 3 + 12), after=10); m.press(1000, after=10) if 30 not in m.dialogs() else None
    for c in name: m.key(ord(c.upper()), c)
    book = m.u32(m.app + 0x948); word = lambda a: m.read(a + 4 if m.u32(a + 0x18) < 16 else m.u32(a + 4), 32).split(b"\0")[0].decode("latin1")
    m.press(1000, after=20); extra = ("asked 33",) if 33 in m.dialogs() else ()
    return name, (word(m.u32(m.app + 0x94C)), m.u32(book + 0x20), *extra)
@claim("screens_detail.md Credits", "a click does not stop the credits; Space brings dialog 48, there going on lets them run, the other button closes them for the menu", ("click", "go on", "menu"), table({"click": ("credits", True), "go on": ("credits", True), "menu": ("menu", False)}))
def pause(what):
    m = Journey(level=30).open(finished=1); m.call(0x454720, esi=m.app); m.call(0x454870, **{k: m.app for k in ALL}, seconds=20); m.dirty(); m.call(0x54F1E0, ecx=m.mgr); m.go(20); c = lambda: m.u32(m.app + 0x87C); n = m.u32(c() + 0xD8)
    if what == "click": m.click((400, 300), after=20)
    else:
        rest = [1000 if what == "go on" else 1001]
        class Later(list):
            def __bool__(self): return len(self) > 0 or bool(rest)
            def pop(self, _=0):
                if not len(self): self.extend([(m.frame,)] * 5 + m.pressed(*m.place(rest.pop(0)), 10))
                return list.pop(self, 0)
        m.plan = Later([(m.frame,)]); m.call(0x54FEB0, 0x20, ecx=m.mgr, seconds=20); m.follow(); m.plan = []; m.go(30)
    return what, (m.where()[-1], bool(c()) and m.u32(c() + 0xD8) > n + 20)
if __name__ == "__main__": ways_scenes.main(14)
