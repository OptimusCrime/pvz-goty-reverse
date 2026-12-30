"""Arguments for the small pieces of the containers (tools/emucontainers.py): sorting, places, room, errors, records and what is only handed on."""
import re, struct
import emulists, emutrees
WORDS = {"DrawRow": 3}
BEFORE = 0x419B50  # how the original puts the rows of its drawing in order

def rows(c, arg):
    r = c.rng; name = c.name; row = lambda: struct.pack("<3I", r.randrange(3), r.randrange(c.spread), 0x1000 * r.randrange(c.spread))
    if arg in ("first", "heap"):
        c.count = r.choice((1, 2, 3, 4, 5, 6, 9, 20, 40, 41, 42, 47, 60, 100)) if "Three" not in name else 4; c.spread = r.choice((1, 2, 4, 1000)); all_ = [row() for _ in range(c.count)]; by = lambda b: struct.unpack("<3I", b)[1:]
        if c.yes(.3): all_.sort(key=by, reverse=c.yes(.5))
        if c.yes(.3): all_ = [all_[0] if c.yes(.7) else a for a in all_]
        c.rows = c.bytes(c.room(12 * c.count), b"".join(all_)); return [c.rows]
    if arg == "middle": return [c.rows + 12 * (c.count // 2 if "Choose" in name else 1)]
    if arg == "last": return [c.rows + 12 * (2 if "Three" in name else c.count - ("Choose" in name))]
    if arg == "hole": c.hole = r.randrange(c.count); return [c.hole]
    if arg == "top": return [r.randrange(c.hole + 1)]
    if arg == "value": return list(struct.unpack("<3I", row()))
    return [{"before": BEFORE, "count": getattr(c, "count", 0)}.get(arg) or c.junk(8)]

def vector_place(c, kind, arg, places):
    """A place in an array and what is held against it."""
    if arg == "result": return [c.junk(8)]
    r = c.rng; of = places[kind]; full = c.made["Vector " + of]; at = full[0] if full else c.vector(of); proxy, first, n, size = c.vectors[at]; i = r.randrange(n + 1)
    if arg == "place" and "Advance" in c.name: c.spot = i
    if c.yes(.06): proxy = r.choice((0, first or at))
    return [c.put(c.room(8), proxy, first + size * i)]

def place(c, kind, arg):
    """A place in a list or map, given by its address."""
    r = c.rng; name = kind.split("::")[0]; mine = c.__dict__.setdefault("lists" if name in emulists.LISTS else "trees", [])
    if arg == "result": return [c.junk(16)]
    if not mine: mine.append((emulists.List if name in emulists.LISTS else emutrees.Tree)(c, name))
    one = mine[0]; proxy = one.used if not c.yes(.08) else r.choice((0, one.head)); return [c.put(c.room(8), proxy, one.node(r.randrange(len(one.nodes) + 1)))]

def container(c, kind, name):
    """A list or map that is asked for a place in it, now and then none at all."""
    lists = name in emulists.LISTS; mine = c.__dict__.setdefault("lists" if lists else "trees", []); one = (emulists.List if lists else emutrees.Tree)(c, name); mine.append(one)
    if c.yes(.1) and "Unchecked" not in c.name: c.put(0x14 if lists else 0x18, one.head, one.count); return [0]
    return [one.at]

def error(c, kind, arg):
    logic = kind == "LogicError*"
    if arg == "error" and re.search("Construct|Copy", c.name): return [c.junk(0x28 if logic else 12)]
    a = c.room(0x28); c.put(a, 0x6D677C if logic else 0x6D6770, 0, 0)
    if logic: c.string(at=a + 12)
    return [a]

def record(c, kind, arg):
    """The records that are put together, copied, held against each other or taken down here."""
    r = c.rng; name = kind[:-1]
    if arg in ("room", "record") or name in ("LetterNumber",) or arg == "pair" and "Set" in c.name: return [0 if "NamedNumber_Copy" in c.name and c.yes(.2) else c.junk(0x80)]
    a = c.room(0x80); c.bytes(a, r.randbytes(0x70)); text = lambda: "".join(r.choice("ab") for _ in range(r.randrange(3)))
    if name == "NumberPair": return [c.put(a, r.randrange(3), r.randrange(3))]
    if name == "StringPair":
        if "Less" in c.name: return [emutrees.put_key(c, "strings", a, (text(), text()))]
        c.string(at=a); c.string(at=a + 28); return [a]
    if name in ("NamedNumber", "NamedStrings", "NamedPakFile"): c.string(at=a)
    if name == "NamedStrings": v = c.vector("String"); data = c.words(v, 6); data[0] and c.put(data[0], a + 28); c.put(a + 28, *data)
    if name in ("PakFile", "NamedPakFile"): c.string(at=a + (4 if name == "PakFile" else 32))
    if name == "CharData": emutrees.Tree(c, "KerningMap", a + 0x18)
    if name == "GraphicsState": emulists.record(c, "GraphicsList", a)
    if name == "PopupAd": emulists.record(c, "PopupAdList", a)
    return [a]
RECORDS = {k + "*" for k in ("NumberPair", "LetterNumber", "NamedNumber", "StringPair", "NamedStrings", "NamedPakFile", "PakFile", "CharData", "GraphicsState", "PopupAd", "MusicRecord")}

STORES, STORE_COUNT = 0x72F900, 0x731C8C
def store(c, size, at=None):
    """A store of small pieces: some of its free ones, or none left."""
    r = c.rng; free = [c.junk(size) for _ in range(r.choice((0, 1, 2, 4)))]; at = at or c.room(20)
    for a, b in zip(free, [*free[1:], 0]): c.put(a, b)
    return c.put(at, free[0] if free else 0, r.choice((0, c.junk(8))), 0x10 if c.yes(.8) else r.randrange(3), r.randrange(50), size)
def stored(c, kind, arg):
    """The game's lists out of common stores (container_pool_lists.cpp)."""
    r = c.rng; name = c.name; link = 16 if name.startswith("CardList") else 12
    if arg == "size":
        sizes = r.sample((8, 12, 16, 24, 40), r.randrange(5)); c.put(STORE_COUNT, len(sizes)); [c.put(STORES + 20 * i, 0, 0, 16, 0, s) for i, s in enumerate(sizes)]; return [r.choice((8, 12, 16, 24, 40))]
    if arg == "store": return [store(c, r.choice((8, 12, 20)))]
    if arg == "id": return [c.put(c.room(4), r.getrandbits(32))]
    links = [c.junk(link) for _ in range(r.choice((0, 1, 2, 4)))]; c.put(STORE_COUNT, 1); mine = store(c, link, STORES if c.yes(.5) else None); after = 12 if link == 16 else 4
    for i, a in enumerate(links): c.put(a + after, links[i + 1] if i + 1 < len(links) else 0); link == 12 and c.put(a + 8, links[i - 1] if i else 0)
    return [c.put(c.room(16), links[0] if links else 0, links[-1] if links else 0, len(links), mine if links or c.yes(.5) else 0)]

def argument(c, kind, arg, places):
    """The words of one argument, or nothing if it is not of these pieces."""
    r = c.rng; name = c.name
    if name.startswith("Rows_"): return rows(c, arg)
    if name.startswith(("BlockPool_", "EffectList_", "CardList_")): return stored(c, kind, arg)
    if name == "PlayerNode_Allocate": return [r.choice((1, 2, 3, 0x28B17, 0xFFFFFFFF))]
    if name.startswith("PlayerEntry_") and kind in ("PlayerMap::Value*", "PlayerRecord*"):
        if arg == "room": return [c.junk(0x60)]
        a = c.room(0x60); c.bytes(a, r.randbytes(0x50)); c.string(at=a); c.string(at=a + 32) if arg != "player" else None; return [a]
    if m := re.match(r"RoomOf(\d+)_", name): most = 0xFFFFFFFF // int(m[1]); return [r.choice((0, 1, 2, 3, 5, *(x for x in (most + 1, most + 2, 0x80000000, 0xFFFFFFFF) if most < x < 1 << 32)))]
    if re.search("NoMemory_|LogicError_|LengthError_|RangeError_", name):
        if arg == "flags": return [r.getrandbits(8)]
        return error(c, kind, arg) if kind in ("LogicError*", "ExceptionRecord*") else [0] if arg == "text" else None
    if "NewProxy" in name: return [c.junk(0x20)]
    if "FreeProxy" in name: return [c.put(c.junk(0x20), c.room(4))]
    if name.startswith("StringNode_"): a = c.room(0x28); c.string(at=a + 8); return [a]
    if name.startswith("Letters_CopyReversed"):
        if arg == "behind": c.many = r.randrange(5); c.start = c.run("char16_t", c.many); return [c.start + 2 * c.many]
        if arg == "to": made = c.vector("char16_t"); proxy, first, n, size = c.vectors[made]; return [proxy if c.yes(.95) else 0, first + 2 * r.randrange(n + 1)]
        return [c.junk(8) if arg == "result" else c.start if arg == "first" else r.getrandbits(32)]
    if name == "Colour_Swap": last = getattr(c, "last_byte", 0); c.last_byte = last if last and c.yes(.3) else c.junk(4); return [c.last_byte]
    if name in ("Letter_Less", "LetterRect_Make") and kind == "signed char*": return [c.bytes(c.room(4), r.choice((b"\x7f", b"\x80", b"\0", b"a", b"b")))]
    if name == "LetterRect_Make": return [c.junk(0x14)]
    if name == "LetterData_Destroy": a = c.junk(0x44); emutrees.Tree(c, "KerningMap", a + 0x1C); return [a]
    if name == "StringVectorPlace_Plus" and arg == "count": n = c.vectors[c.made["Vector String"][0]][2]; return [r.randrange(-n - 1, n + 2)]
    if name == "Letters_Fill": return {"room": [c.junk(0x40)], "count": [r.randrange(9)]}.get(arg)
    if name.startswith("String_CopyInto") and arg == "room": return [0 if c.yes(.2) else c.junk(0x1C)]
    if name.startswith(("Allocator_", "Block_PlaceIn", "Node_PartAt", "Slot_Store")) and kind != "Address*": return [r.getrandbits(32)]
    if name == "Node_Parent": return [c.junk(16)]
    if name == "Proxy_Container": inner = 0 if c.yes(.3) else c.put(c.room(4), r.getrandbits(32)); return [c.put(c.room(4), inner)]
    if name.startswith(("Slot_", "Number_", "Block_FreePointed", "MusicRecord_Make", "LetterNumber_Make", "NamedNumber_Make")) and kind in ("Address*", "int*", "double*", "signed char*"):
        if arg == "room" and c.yes(.2): return [0]
        return [c.put(c.room(0x28), r.choice((0, 1, 2, 0xFFFFFFFF, 0x80000000)), *(r.getrandbits(30) for _ in range(9)))]
    if name.startswith("NumberPair_Set") and kind == "unsigned": return [r.getrandbits(32)]
    if kind in RECORDS: return record(c, kind, arg)
    if kind.endswith("Place*") and kind[:-1] in places and re.match(r"[A-Z]\w+?Place_", name): return vector_place(c, kind[:-1], arg, places)
    if name == "IntPlace_Make":
        if arg == "record": at = c.vector("int"); proxy, first, n, size = c.vectors[at]; return [first + 4 * (r.randrange(-1, n + 2))]
        return [0 if c.yes(.08) else c.made["Vector int"][0]]
    if name.endswith("Place_Advance") and arg == "count" and hasattr(c, "vectors"): n = c.vectors[next(v for k, v in c.made.items() if k.startswith("Vector "))[0]][2]; return [r.randrange(-c.spot - 1, n - c.spot + 2)]
    if m := re.match(r"(\w+)::Place\*$", kind): return place(c, kind, arg) if re.search("Place|Next|Unchecked|Begin|End|Find", name) and not re.search("(Next|Previous)$", name) and (m[1] in emulists.LISTS or m[1] in emutrees.TREES) else None
    if re.search("_(MakePlace|Begin|End)", name) and (kind.endswith("::Node*")): return [r.getrandbits(32)]
    if re.search("_(MakePlace|Begin|End)", name) and kind[:-1] in (*emulists.LISTS, *emutrees.TREES): return container(c, kind, kind[:-1])
    if arg == "wanted" and getattr(c, "source", None):
        if c.source.nodes and c.yes(.6): return [r.choice(c.source.nodes) + 8]
        return [c.put(c.room(4), r.getrandbits(32))] if kind == "Address*" else [c.string()]
    return None
