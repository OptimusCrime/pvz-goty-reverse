#!/usr/bin/env python3
"""For tools/emutest.py, on top of emusave.py: single players, their files, the list of them and the service's cloud. prepare(bench) adds what the hints need."""
import re, struct
from emuhints import hint
from emusave import cloudy, digest, word

def prepare(b):
    m, d, c = b.m, b.desk, b.desk.save_cells; note = lambda *w: b.outside.append(" ".join(map(str, w)))
    def text(at): n = m.u32(at + 0x14); from_ = m.u32(at + 4) if m.u32(at + 0x18) >= 16 else at + 4; b.null |= from_ < 0x1000; return m.read(from_, min(n, 400))
    def letters(at): b.null |= at < 0x1000; return m.read(at, 200).split(b"\0")[0]
    def cell(name, value=0): c[name] = a = m.alloc(4); m.put(a, value)
    for name, value in (("cloud size", 20), ("cloud reads", 1), ("cloud takes", 1), ("vista", 1), ("known", 1), ("answer", 1000)): cell(name, value)
    d.cloud_files = [m.alloc(0x40) for _ in range(6)]
    for a, n in zip(d.cloud_files, (b"user7.dat", b"users.dat", b"user12345678901.dat", b"user12345678901234567890.dat", b"game4_0.dat", b"my user3.dat")): m.write(a, n + b"\0")
    table = m.u32(d.steam)
    def put(x): note("cloud write", letters(x.arg(0)), digest(x.read(x.arg(1), x.arg(2)))); x.ret(x.u32(c["cloud takes"]), 12)
    def get(x): note("cloud read", letters(x.arg(0)), x.arg(2)); x.write(x.arg(1), bytes(range(7, 7 + x.arg(2)))); x.ret(x.u32(c["cloud reads"]), 12)
    def name(x): note("cloud name", x.arg(0)); x.put(x.arg(1), 77); x.ret(d.cloud_files[x.arg(0) % 6], 8)
    for at, act in ((0, put), (4, lambda x: (note("cloud size", letters(x.arg(0))), x.ret(x.u32(c["cloud size"]), 4))), (8, get), (0x14, name)): code = m.alloc(16); m.put(table + at, code); m.replace(code, act)
    def folder(x): note("folder of", text(x.arg(1)), x.arg(2) & 255); d.make_text(x.arg(0), b"C:/dat"); x.ret(x.arg(0))
    def saved(x):
        note("registry read", text(x.arg(0))); known = x.u32(c["known"])
        if known: d.make_text(x.arg(1), (b"", b"anna", b"nobody", b"Eve with a long name")[known - 1])
        x.ret(int(known > 0), 8)
    for at, act in ((0x606CA0, folder), (0x6053F0, lambda x: (note("vista?"), x.ret(x.u32(c["vista"])))), (0x5D2300, lambda x: (note("registry write", text(x.arg(0)), text(x.arg(1))), x.ret(1, 8))), (0x5D2DB0, saved), (0x6395C0, lambda x: (note("framework's registry"), x.ret(0)))): m.replace(at, act)
    fill = m.actions[m.stand_ins[0x607010]]; m.replace(0x607010, lambda x: (setattr(b, "null", b.null or b"%s" in letters(x.arg(1)) and x.arg(2) < 0x1000), fill(x))); b.silent.add(m.stand_ins[0x607010])  # a text whose letters lie nowhere
    cell("folder", 1); m.replace(0x605490, lambda x: (d.make_text(x.arg(0), (b"", b"C:/dat/", b"C:/a folder with a long name/")[x.u32(c["folder"])]), x.ret(x.arg(0)))); b.silent.add(m.stand_ins[0x605490])
    def number(x): t = re.match(rb"[ \t-\r]*([+-]?\d*)", letters(x.arg(0)))[1]; v = max(-1 << 31, min((1 << 31) - 1, int(t) if t.strip(b"+-") else 0)); note("number of", letters(x.arg(0))); x.ret(v & 0xFFFFFFFF)
    m.replace(0x6A0E1B, number)  # the library's own asks Windows for its error number when it is too large
    m.replace(0x470120, lambda x: (note("loads player", "a new one" if 0x0F000000 <= x.arg(0) < 0x0F100000 else hex(x.arg(0)), text(x.ecx)), x.ret(0, 4))); b.silent.discard(m.stand_ins[0x470120])  # shown by itself; a wrong file there would end the program
    rooms(b)
    # files as the original writes them
    make = lambda f, *stack, **regs: written(b, lambda: m.call(f, *stack, **regs))
    empty_file(b, 0); d.user_file = make(0x46E930, m.user, d.sync); u = d.others[0]; m.write(u, m.read(m.user, 0x6500)); m.put(u + 0x37C, 3); m.put(u + 0x4848, 2)
    empty_file(b, 0); d.full_file = make(0x46E930, u, d.sync); m.write(u, bytes((7 * k) & 255 for k in range(0x6488))); d.make_text(u, b"Other")
    empty_file(b, 0); d.list_file = make(0x471E30, d.players, d.sync); empty_file(b, 0); b.outside.clear()
    b.places["PlayerMap*"] = [d.players + 4]; d.own = m.alloc(0x100); d.menu_like = m.alloc(0x200); m.put(d.menu_like + 0xA4, m.app); m.write(d.own, bytes(range(200)))
def rooms(b):
    """Keeps where the last run made nodes for the list."""
    m, d = b.m, b.desk; alloc = m.alloc; d.rooms = []
    def keep(n):
        a = alloc(n)
        if a == getattr(b, "free", 0): d.rooms.clear()
        if n == 0x64C0: d.rooms.append(a)
        return a
    m.alloc = keep
def unfilled(b, a, *runs):
    """A blank player is made on the stack, and nobody clears the made faces behind their number: the copy in the list holds there what earlier calls left on the stack, which is not the same in ours."""
    at = next((x + 0x30 for x in b.desk.rooms if x <= a < x + 0x64C0), 0)
    if not at: return False
    number = lambda run: int.from_bytes(bytes(run.get(i, b.base[i >> 12][i & 4095]) for i in range(at + 0x4848, at + 0x484C)), "little")
    return all(number(run) <= 100 and at + 0x484C + 72 * number(run) <= a < at + 0x646C for run in runs)
def written(b, run): run(); w = b.desk.writer; return b.m.read(b.m.u32(w + 8), b.m.u32(w + 0xC))
def empty_file(b, reads):
    """The writer empty, the file made by the original with it."""
    m, d = b.m, b.desk; m.put(d.writer + 4, 0, d.memory, 0, 0x40000)
    if m.u32(d.sync) == 0x6EE530 and not m.u32(d.sync + 0x28): m.call(0x446370, d.sync, d.writer)
def nodes(b): 
    m = b.m; head = m.u32(b.desk.players + 0x1C); out = []
    def walk(n):
        if not m.read(n + 0x64B9, 1)[0]: walk(m.u32(n)); out.append(n); walk(m.u32(n + 8))
    walk(m.u32(head + 4)); return head, out
def data_at(b, pokes, at, data):
    old = b.m.read(at, len(data))
    for i in range(0, len(data), 4):
        w = data[i:i + 4]
        if w != old[i:i + 4]: pokes[at + i, len(w)] = int.from_bytes(w, "little")
def reads(b, pokes, rng, data, cut=.3):
    d = b.desk; data_at(b, pokes, d.disk, data); n = len(data) if rng.random() > cut else rng.randrange(len(data) + 1); r = d.reader; pokes.update({(r + 4, 4): 0, (r + 8, 4): d.disk, (r + 0xC, 4): n, (r + 0x10, 4): 0, (r + 0x14, 1): 0}); return n
def writes(b, pokes, rng):
    d = b.desk; w = d.writer; full = rng.random() < .15; pokes.update({(w + 4, 4): rng.choice((0, 0x1234)) if full else 0, (w + 8, 4): 0 if full else d.memory, (w + 0xC, 4): 0 if full else rng.choice((0, 7)), (w + 0x10, 4): 0x40000})
def either(b, pokes, rng, data, cut=.3, whole=0, terms=0):
    d = b.desk; reading = rng.random() < .6; pokes[d.sync + 4, 4] = d.reader if reading else 0; pokes[d.sync + 8, 4] = 0 if reading else d.writer; reads(b, pokes, rng, data, cut); writes(b, pokes, rng)
    if not reading and rng.random() < .6: pokes[d.writer + 0xC, 4] = 0; pokes[d.writer + 0x10, 4] = rng.choice((rng.randrange(1, 9), rng.randrange(1, 0x300), rng.randrange(0x2E0, 0x338), rng.randrange(0x2E0, 0x338), terms, whole and whole - 1, rng.randrange(0x2E0, 0x338)) + 2 * (whole and rng.randrange(whole - 72, whole),)) or 32  # room runs out somewhere on the way
    return reading
def text_file(t): return struct.pack("<H", len(t)) + t

def user_file(b, rng):
    """The player's file, sometimes with another version, faces, garden, or cut where new parts begin."""
    data = bytearray(rng.choice((b.desk.user_file, b.desk.full_file)))
    if rng.random() < .15: data[0:4] = word(rng.choice((11, 13, 0)))
    if rng.random() < .3: data[rng.randrange(0x334, len(data))] ^= 1
    return bytes(data[:rng.choice((len(data),) * 4 + (0x330, 0x334, 0x338, rng.randrange(0x334, len(data)), len(data) - 1, len(data) - 21, len(data) - 25))])
def a_player(b, pokes, rng):
    """Plants, faces and flags of a player, in any number."""
    m = b.m; u = rng.choice(b.places["Player*"][:1]); n = rng.randrange(4); f = rng.randrange(3); pokes.update({(u + 0x37C, 4): n, (u + 0x4848, 4): f, (u + 0x6480, 1): rng.randrange(2), (u + 0x380, 1): rng.choice((0, 1, 7)), (u + 0x381, 1): rng.randrange(2)})
    for i in range(6): pokes[u + 0x388 + 4 * i, 4] = rng.getrandbits(32); pokes[u + 0x4870 + 4 * i, 4] = rng.randrange(20); pokes[u + 0x646C + i, 1] = rng.randrange(3); pokes[u + 0x24 + i, 1] = rng.randrange(3); pokes[u + 0x39 + i, 1] = rng.randrange(3)
    return u
def length_of(b, pokes, u):
    """Bytes of this player's file."""
    d = b.desk; one, two = len(d.user_file), len(d.full_file); m = b.m; plants, faces = m.u32(m.user + 0x37C), m.u32(m.user + 0x4848); return one + 0x58 * (pokes[u + 0x37C, 4] - plants) + 72 * (pokes[u + 0x4848, 4] - faces)
def on_disk(b, pokes, rng, data):
    c, d = b.desk.save_cells, b.desk; data_at(b, pokes, d.disk, data); pokes[c["level"], 4] = 0; pokes[c["size"], 4] = len(data); pokes[c["there"], 4] = int(rng.random() < .9); pokes[c["opens"], 4] = rng.choice((0x1234,) * 9 + (0,)); pokes[c["longer"], 4] = rng.choice((0,) * 9 + (1,)); pokes[c["wrong"], 4] = rng.choice((0xFFFFFFFF,) * 9 + (rng.randrange(40),))
    for n, v in (("cloud size", (0, 4, 20, 100)), ("cloud reads", (0, 1, 1)), ("cloud takes", (0, 1)), ("vista", (0, 1)), ("known", (0, 0, 1, 2, 2, 3, 4, 4)), ("files", (0, 1, 6, 6)), ("folder", (0, 1, 2))): pokes[c[n], 4] = rng.choice(v)
def program(b, pokes, rng):
    """The program with its players; either of its two pointers may be there or not."""
    m, d = b.m, b.desk; cloudy(b, pokes, rng); pokes.update({(0x731C50, 4): m.app, (0x731CDC, 4): m.app, (m.app + 0x94C, 4): rng.choice((0, m.user)), (m.app + 0x374, 4): rng.choice((0, 0x77)), (d.long, 4): rng.randrange(2)})
    pokes[m.app + 0x9E8 + 0x14, 4] = 0
    dialog = d.dialog; pokes.update({(dialog + 0x17C, 4): m.u32(dialog + 0x180), (dialog + 0x180, 4): m.u32(dialog + 0x184), (dialog + 0x184, 4): m.u32(dialog + 0x194), (m.u32(m.app) + 0x120, 4): m.u32(d.asking), (d.answers["any"], 4): rng.choice((1000, 1001, 1002))})
    for at in (0x180, 0x184, 0x194): p = m.u32(dialog + at); pokes.update({(p + 0xA4 + 0x14, 4): 0, (p + 0xA4 + 0x18, 4): 15})
def a_list(b, pokes, rng):
    """The list, sometimes empty; the uses in any order, the names that differ in the record and its key."""
    m, d = b.m, b.desk; head, all_ = nodes(b); l = d.players
    if rng.random() < .15: pokes.update({(head, 4): head, (head + 4, 4): head, (head + 8, 4): head, (l + 0x20, 4): 0}); all_ = []
    for n in all_: pokes[n + 0x30 + 0x1C, 4] = rng.choice((1, 2, 3, 9, 0x80000001)); pokes[n + 0x30 + 0x20, 4] = rng.choice((1, 5, 30, 0x80000002)); pokes[n + 0x30 + 0x6480, 1] = rng.randrange(2)
    return head, all_

@hint("DataReader_Read", "DataReader_ReadString", "DataReader_Destruct", "DataReader_Delete")
def reader(b, pokes, mine, give, rng, exact):
    d = b.desk; r = d.reader; give("reader", r); n = rng.choice((0, 1, 4, 40)); give("count", n); give("to", b.scratch + 0x40); t = rng.choice((b"", b"Al", b"A name with many letters")); reads(b, pokes, rng, text_file(t) + bytes(40)); give("text", rng.choice(d.player_names))
    d.last = bytes(rng.choice((0, 3, 60)))  # what an open file holds
    if rng.random() < .3: pokes[r + 8, 4] = 0; pokes[r + 4, 4] = rng.choice((0, 0x1234)); pokes[d.save_cells["longer"], 4] = 0
    if rng.random() < .3: pokes[r + 4, 4] = 0x1234
    if rng.random() < .4: pokes[r + 0x14, 1] = 1; pokes[r + 8, 4] = 0 if rng.random() < .5 else b.desk.own
@hint("DataWriter_Grow", "DataWriter_WriteNumber", "DataWriter_WriteShort", "DataWriter_WriteString", "FileWriter_Destruct", "FileWriter_Delete")
def writer(b, pokes, mine, give, rng, exact):
    d = b.desk; w = d.writer; give("writer", w); give("text", rng.choice(d.player_names)); writes(b, pokes, rng); give("size", rng.choice((0, 0x3FFFF, 0x40000, 0x20, 0x41)))
    if rng.random() < .7: pokes[w + 8, 4] = b.desk.own; pokes[w + 0x10, 4] = 0x20; pokes[w + 0xC, 4] = rng.choice((0, 0x1C, 0x1E, 0x1F, 0x20))
@hint("ReadError_Copy", "ReadError_Delete", "ReadError_Destruct")
def error(b, pokes, mine, give, rng, exact): a = b.scratch + 0x40; give("error", a); give("from", a + 0x20); [pokes.update({(a + i, 4): 0x6EE4F8, (a + i + 4, 4): 0, (a + i + 8, 4): 0}) for i in (0, 0x20)]
@hint("SavedFileMaps_Reset", "DataWriter_ConstructRead", "DataWriter_ConstructWrite", "DataWriter_Destruct", "DataWriter_Delete")
def maps(b, pokes, mine, give, rng, exact):
    d = b.desk; give("file", d.sync); give("reader", d.reader); give("writer", d.writer)
    if rng.random() < .4: a = b.desk.own; pokes.update({(d.sync + 0x5C, 4): a, (d.sync + 0x60, 4): a + 4 * rng.randrange(1, 5), (d.sync + 0x64, 4): a + 0x20})
@hint("Player_Sync")
def one_player(b, pokes, mine, give, rng, exact):
    d = b.desk; u = a_player(b, pokes, rng); give("player", u); give("file", d.sync); either(b, pokes, rng, user_file(b, rng), .1, length_of(b, pokes, u), length_of(b, pokes, u) - 26 - 72 * pokes[u + 0x4848, 4]); program(b, pokes, rng); pokes[0x731CDC, 4] = rng.choice((0, b.m.app))
@hint("Player_SyncSummary")
def summary(b, pokes, mine, give, rng, exact): give("player", b.m.user); give("file", b.desk.sync); either(b, pokes, rng, text_file(rng.choice((b"", b"Bo", b"A name with many letters"))) + word(5, 6))
@hint("Player_Load", "Player_Save", "Player_DeleteFiles", "Player_SaveToCloud")
def player_file(b, pokes, mine, give, rng, exact):
    program(b, pokes, rng); on_disk(b, pokes, rng, user_file(b, rng)); give("player", a_player(b, pokes, rng)); pokes[b.m.user + 0x20, 4] = rng.choice((4, 123456789)); give("inCloud", rng.choice((b.desk.short, b.desk.name)))
@hint("PottedPlant_New")
def potted(b, pokes, mine, give, rng, exact): give("plant", b.scratch + 0x40)
@hint("PlayerList_CloudRoom", "PlayerList_Construct", "PlayerList_DeleteObject", "PlayerMap_Delete", "PlayerList_Destruct", "PlayerList_First", "PlayerList_Clear471df0", "PlayerList_Load", "PlayerList_SaveToCloud", "PlayerList_Save", "PlayerEntry_Free",
      "PlayerList_ByName", "PlayerList_Nth", "Player_New", "PlayerList_Insert", "PlayerList_FindOrAdd", "PlayerList_Find", "PlayerTree_EraseSubtree", "PlayerMap_Free", "PlayerTree_NewHead", "PlayerTree_Allocate")
def the_list(b, pokes, mine, give, rng, exact):
    m, d = b.m, b.desk; program(b, pokes, rng); head, all_ = a_list(b, pokes, rng); l = d.players; give("list", l); give("map", l + 4); own = m.u32(l + 4); n = rng.choice((all_ or [head]) * 6 + [head]); give("own", own)
    give("node", n); give("name", rng.choice(d.player_names)); give("from", rng.choice(d.player_names)); give("to", rng.choice(d.player_names))
    if rng.random() < .15 and all_: pokes[l + 0x20, 4] = rng.choice((199, 200, 201))
    give("player", b.places["Player*"][1]); give("number", b.scratch + 0x60); pokes[b.scratch + 0x60, 4] = rng.choice((rng.randrange(8), 77)); give("pair", (n if n != head else all_[0] if all_ else head) + 0x10); give("result", b.scratch + 0x80); give("after", b.scratch + 0x80); give("count", rng.choice((1, 2, 200000))); give("cloud", m.app + 0x9E8); give("file", d.sync)
    data = d.list_file if rng.random() < .7 else word(rng.choice((14, 14, 13))) + struct.pack("<H", rng.randrange(3)) + b"".join(text_file(rng.choice((b"Al", b"al", b"One with a long name"))) + word(rng.randrange(4), rng.randrange(9)) for _ in range(2)); on_disk(b, pokes, rng, data[:rng.randrange(len(data))] if rng.random() < .25 else data)
@hint("PlayerList_Sync")
def list_file(b, pokes, mine, give, rng, exact): the_list(b, pokes, mine, give, rng, exact); d = b.desk; either(b, pokes, rng, rng.choice((d.list_file, word(13), word(14, 0), word(14) + struct.pack("<H", 2) + text_file(b"Al") + word(3, 0x80000000) + text_file(b"AL") + word(2, 5))))
@hint("PlayerTree_RotateLeft")
def turn(b, pokes, mine, give, rng, exact): m = b.m; the_list(b, pokes, mine, give, rng, exact); _, all_ = nodes(b); [pokes.pop(k, None) for k in list(pokes) if k[0] in (_, _ + 4, _ + 8, b.desk.players + 0x20)]; give("node", rng.choice([x for x in all_ if not m.read(m.u32(x + 8) + 0x64B9, 1)[0]]))
@hint("PlayerList_EraseNode", "PlayerList_DeleteEntry", "PlayerList_Delete", "PlayerList_DropOldest", "PlayerList_Rename")
def out_of_tree(b, pokes, mine, give, rng, exact):
    """Trees of any shape and colouring that the original itself could have made: players put in and taken out by it before."""
    the_list(b, pokes, mine, give, rng, exact); shapes(b, pokes, rng, give)
def shapes(b, pokes, rng, give):
    m, d = b.m, b.desk; head, all_ = nodes(b); n = rng.choice((1, 2, 3, 4, 4, 4, 5, 6, 6, 6, 6, 0)); keep = all_[:n]; own = m.u32(d.players + 4)
    links = {}; black = {}
    def grow(part, parent, depth, top):
        if not part: return head
        k = len(part) // 2 if rng.random() < .6 else rng.randrange(len(part)); x = part[k]; links[x] = [grow(part[:k], x, depth + 1, top), parent, grow(part[k + 1:], x, depth + 1, top)]; return x
    def paint(x, was_black):
        """Every colouring with the same number of black ones on all ways; None if there is none."""
        if x == head: return [(1, {})]
        out = []
        left, right = paint(links[x][0], None), paint(links[x][2], None)
        for h, a in left:
            for g, c in right:
                if h != g: continue
                both = a | c; out.append((h + 1, both | {x: 1}))
                if all(y == head or both[y] for y in (links[x][0], links[x][2])): out.append((h, both | {x: 0}))
        return out
    for _ in range(20):
        links.clear(); top = grow(keep, head, 0, None); ways = [c for h, c in paint(top, None) if top == head or c[top]]
        if ways: break
    colour = rng.choice(ways)
    for x in keep: pokes.update({(x, 4): links[x][0], (x + 4, 4): links[x][1], (x + 8, 4): links[x][2], (x + 0x64B8, 1): colour[x]})
    pokes.update({(head, 4): keep[0] if keep else head, (head + 4, 4): top, (head + 8, 4): keep[-1] if keep else head, (d.players + 0x20, 4): n if rng.random() < .95 else 0}); give("node", rng.choice(2 * keep + n * [top] + [head]))
@hint("Cloud_Write", "Cloud_Read", "Cloud_FileName")
def clouds(b, pokes, mine, give, rng, exact):
    d = b.desk; program(b, pokes, rng); on_disk(b, pokes, rng, bytes(range(60))); give("name", rng.choice(d.player_names)); give("size", b.scratch + 0x40); pokes[b.scratch + 0x40, 4] = rng.choice((0, 5, 60)); give("data", d.disk); give("cloud", b.m.app + 0x9E8); give("number", b.scratch + 0x44); pokes[b.scratch + 0x44, 4] = rng.randrange(6); give("result", b.scratch + 0x80)
@hint("App_MoveUsersToCloud", "App_KeepCloudUsers", "App_AskCloudConflict", "GameApp_WriteRegistry", "GameApp_ReadRegistry", "App_DescribeState", "Player_MakeReadyPlayers")
def of_program(b, pokes, mine, give, rng, exact):
    m, d = b.m, b.desk; program(b, pokes, rng); a_list(b, pokes, rng); on_disk(b, pokes, rng, d.list_file); give("app", m.app); give("result", b.scratch + 0x80); give("menu", d.menu_like); pokes[0x731C50, 4] = rng.choice((0,) + (m.app,) * 9); pokes[m.app + 0x91C, 4] = rng.choice((0, 1, 5, 6, 7, 3, 3, 3)); pokes[m.app + 0x868, 4] = rng.choice((0, m.board, m.board)); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 1, 7, 43)); pokes[m.app + 0x94C, 4] = rng.choice((0, m.user, m.user)); pokes[m.user + 0x58, 4] = rng.randrange(2)
    if rng.random() < .1: pokes[d.players + 0x20, 4] = 7; pokes[d.save_cells["there"], 4] = 0  # one more than there are
@hint("PlayerList_Nth")
def nth(b, pokes, mine, give, rng, exact): the_list(b, pokes, mine, give, rng, exact); give("number", rng.randrange(-1, 8))
@hint("PlayerList_Load")
def from_cloud(b, pokes, mine, give, rng, exact):
    the_list(b, pokes, mine, give, rng, exact); c = b.desk.save_cells
    if rng.random() < .4: give("fromDisk", 0); pokes.update({(c["storage"], 4): b.desk.steam, (c["files"], 4): 6, (c["exists"], 4): 0, (c["cloud has"], 4): 0, (b.m.app + 0xA14, 1): 0})  # players' files without a list
@hint("Player_MakeReadyPlayers")
def ready(b, pokes, mine, give, rng, exact):
    of_program(b, pokes, mine, give, rng, exact); m = b.m; _, all_ = nodes(b)
    if rng.random() < .7: words, node = rng.choice(((0x6EEC40, 0), (0x6EEC48, 0), (0x6EEC50, 0), (0x6EEC58, 0), (0x6EEC60, 2), (0x6EEC6C, -1))); name = m.read(words, 12).split(b"\0")[0]; at = all_[node] + 0x10; data_at(b, pokes, at + 4, name.ljust(12, b"\0")); pokes[at + 0x14, 4] = len(name)  # one of them is there already
