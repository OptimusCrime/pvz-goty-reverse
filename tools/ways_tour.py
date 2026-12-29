#!/usr/bin/env python3
"""More ways through the program by mouse and keys (class Journey of tools/ways_journey.py): saving and going on, a lost level, pause, players, almanac, picture maker, options. Needs tools/scene_pictures.py and tools/pictures.py write once.

  python tools/ways_tour.py [names]
"""
from brief import IMG, offset
import ways_scenes
from ways_scenes import CLAIMS, claim
from ways_journey import Journey, table, tell
CLAIMS.clear()
def real(m, *addresses):
    """The original's own function again where a stand-in was put."""
    for a in addresses: m.write(a, IMG[offset(a):offset(a) + 5])
    m.u.ctl_flush_tb()
def text(m, a): return m.read(a + 4 if m.u32(a + 0x18) < 16 else m.u32(a + 4), 260).split(b"\0")[0].decode("latin1")
def disk(m):
    """Saved levels go through the original's code into m.files."""
    real(m, 0x40C110, 0x40C2C0); m.replace(0x606B90, lambda x: x.ret(1)); m.write(m.app + 0xA14, b"\1")
    def store(x): b = x.arg(1); at = x.u32(b + 0x10); m.files[text(m, x.arg(0))] = x.read(at, (x.i32(b + 0x1C) + 7) // 8); x.ret(1, 8)
    def fetch(x):
        d = m.files.get(text(m, x.arg(0)))
        if d is None: return x.ret(0, 12)
        b = x.arg(1); a = x.alloc(len(d) + 16); x.write(a, d); x.put(b + 0x10, a, a + len(d), a + len(d)); x.put(b + 0x1C, 8 * len(d), 0, 0); x.ret(1, 12)
    m.replace(0x5D3730, store); m.replace(0x5D3760, fetch); m.u.ctl_flush_tb(); return m
field = lambda m: (m.i32(m.board + 0x5578), sorted((m.u32(p + 0x24), m.u32(p + 0x28), m.u32(p + 0x1C)) for p in m.plants()), len(m.zombies()), m.u32(m.board + 0x556C))
@claim("dialogs.md A saved level; screens.md How the screens follow each other", "a level left for the menu and opened again: the same sun, plants, zombies and clock behind dialog 37, which holds the game; go on runs it and erases the file, start anew asks (39) and begins again, cancel leads to the menu and keeps the file", ("go on", "anew", "cancel"), table({"go on": (True, True, True, ("board", 1), 0), "anew": (True, True, True, ("board", 0), 0), "cancel": (True, True, True, ("menu", 0), 1)}))
def again(what):
    m = disk(Journey(level=2).open()).level(); m.click(m.packet(1), (200, 330), after=60); m.add_zombie(0, 2); m.go(100); old = field(m); m.click((740, 15), after=20)
    m.answer(1, [1000]); kept = len(m.files) == 1; m.press(100, after=0); m.wait(lambda: m.u32(m.app + 0x868), 600, 1); m.go(3); m.board = m.u32(m.app + 0x868); same = field(m)[:3] == old[:3] and 37 in m.dialogs(); a = field(m); m.go(30); still = field(m) == a
    if what == "anew": m.answer(1, [1000])
    else: m.press(0 if what == "go on" else 1001, after=60)
    w = m.where(); m.board = m.u32(m.app + 0x868); return what, (kept, same, still, ("menu", 0) if "menu" in w else ("board", len(m.plants())), len(m.files))
@claim("level_end.md A lost level; dialogs.md Lost level", "a zombie in the house: dialog 17; its button begins the level anew, the other leads to the menu", ("again", "menu"), table({"again": ([17], "new board", 2), "menu": ([17], "menu", 2)}))
def lost(what):
    m = Journey(level=2).open().level(); old = m.board; pool = m.u32(m.board + 0x118); [m.put(pool + 0x48 * i + 0x44, 0) for i in range(6)] if 0 else [m.write(pool + 0x48 * i + 0x30, b"\1") for i in range(6)]; z = m.add_zombie(0, 2); m.put(z + 0x2C, -90.0); n = m.wait(lambda: 17 in m.dialogs(), 3000); d = m.dialogs(); m.press(1000 if what == "again" else 1, after=60)
    return what, (d, "menu" if "menu" in m.where() else "new board" if m.u32(m.app + 0x868) != old else "same board", m.u32(m.user + 0x50))
@claim("dialogs.md Numbers", "Space in a running level: dialog 19, everything stands still; its button goes on", (0,), tell(([19], True, [], True)))
def pause(_):
    m = Journey(level=2).open().level(); m.add_zombie(0, 2); m.go(20); m.key(0x20, " "); d = m.dialogs(); clock = lambda: (m.u32(m.board + 0x5568 + 4), m.f32(m.zombies()[0] + 0x2C)); a = clock(); m.go(100); still = clock() == a; m.press(1000, after=100)
    return d, still, m.dialogs(), clock() != a
@claim("dialogs.md Players", "rename: the new name is the present player's; delete asks (31): yes makes another the present one, no changes nothing; OK with another name chosen changes the player", ("rename", "delete", "keep", "change"), table({"rename": "Zoe", "delete": "Bob", "keep": "Ann", "change": "Cid"}))
def players(what):
    m = Journey(level=30).open(); m.press(106, after=10)
    if what == "change": m.click((390, 185 + 4 + 24 * 2 + 12), after=10); m.press(1000, after=40)
    elif what == "rename":
        m.press(0, after=10)
        for _ in range(4): m.key(8, "\b")
        for c in "Zoe": m.key(ord(c.upper()), c)
        m.press(1000, after=20)
    else:
        m.answer(1, [1000 if what == "delete" else 1001])
    return what, text(m, m.u32(m.app + 0x94C))
def game_button(m, a): return m.i32(a + 0x10) + m.i32(a + 0x18) // 2, m.i32(a + 0x14) + m.i32(a + 0x1C) // 2
@claim("almanac.md Almanac", "from the menu: entrance, page of plants, a click on the place of type 9 shows its card, back to the entrance, page of zombies, type 4, closed: the menu", (0,), tell((0, 1, 9, 0, 2, 4, "menu", [])))
def almanac(_):
    m = Journey(level=30).open(finished=1); out = []; a = lambda: next(w[0] for w in m.all() if m.u32(w[0]) == 0x6EB4F8); look = lambda at: lambda: out.append(m.i32(a() + at)); page = look(0x1A8); b = lambda at: lambda: m.pressed(*game_button(m, m.u32(a() + at)), 10)
    m.script(lambda: m.pressed(*m.place(108), 10), page, b(0x19C), page, lambda: m.pressed(26 + 52 + 26, 92 + 78 + 39, 10), look(0x1BC), b(0x198), page, b(0x1A0), page, lambda: m.pressed(22 + 85 * 4 + 42, 86 + 40, 10), look(0x1C0), b(0x194)); return (*out, m.where()[-1], m.dialogs())
@claim("dialogs.md Picture maker's terms", "accept without the box leaves the terms open; with it the player's mark is set and the menu slides to the picture maker; back closes them", ("no box", "box", "back"), table({"no box": (["still open"], 0), "box": ([], 1), "back": ([], 0)}))
def terms(what):
    m = Journey(level=30).open(finished=1); seen = []; at = lambda x, y: lambda: m.pressed(100 + x, 75 + y, 10); ends = lambda: m.pressed(*m.place(111), 10)
    m.script(ends, *([at(422, 362)] if what == "box" else []), at(60, 358) if what == "back" else at(480, 358), *([lambda: seen.append("still open"), at(60, 358)] if what == "no box" else []), after=100); return what, (seen + m.dialogs(), m.read(m.user + 0x381, 1)[0])
if __name__ == "__main__": ways_scenes.main(14)
