"""Filled lists for the bench of the containers (tools/emucontainers.py): rings of records of every kind the original keeps in one."""
import re, struct
# kind: size of the record, what lies where in it
LISTS = {"AddressList": (4, {}), "NumberPairList": (8, {}), "RectList": (16, {}), "ModalList": (20, {}), "MessageList": (28, {}), "PakList": (12, {}), "TransformList": (36, {}),
    "GraphicsList": (0x4C, {4: "floats"}), "FontLayerList": (0x110, {}), "ActiveLayerList": (0x30, {}), "StringList": (28, {0: "String"}), "StringNumberList": (32, {0: "String"}),
    "PopupAdList": (0x64, {0xC: "StringList", 0x2C: "String", 0x48: "String"})}
WORDS = {f"{k}::Place": 2 for k in LISTS}
OWNERS = {0x5A1D90: ("font layer", 0x110), 0x5A77D0: ("active layer", 0x30)}  # records that copy themselves; others prove how

def stand_ins(m, note):
    for a, (what, size) in OWNERS.items(): m.replace(a, lambda x, what=what, size=size: (note(f"copy {what} {x.arg(0):#x} to {x.ecx:#x}"), x.write(x.ecx, x.read(x.arg(0), size)), x.ret(x.ecx, 4)))
    for a, what in ((0x5A7000, "font layer"), (0x5A7890, "active layer")): m.replace(a, lambda x, what=what: (note(f"take down {what} {x.ecx:#x}"), x.ret(0)))
    m.replace(0x473A80, lambda x: (note(f"copy player {x.arg(0):#x} to {x.ebx:#x}"), x.write(x.ebx, x.read(x.arg(0), 0x30)), x.ret(0, 4)))

class List:
    """One list: its nodes in order."""
    def __init__(self, case, kind, at=None):
        r = case.rng; self.kind = kind; size = LISTS[kind][0]; n = r.choice((0, 1, 2, 3, 5)); self.nodes = [case.room(size + 8) for _ in range(n)]
        self.at = at or case.room(0x1C); self.proxy = case.put(case.room(4), self.at); self.head = case.junk(size + 8); ring = [self.head, *self.nodes, self.head]
        for before, node, after in zip(ring, ring[1:], ring[2:]): case.put(node, after, before); record(case, kind, node + 8)
        case.put(self.head, ring[1], ring[-2]); case.bytes(self.at, r.randbytes(0x14)); self.used = 0 if case.yes(.04) else self.proxy; self.count = n
        if case.yes(.06) and re.search("_(Insert|CountUp|CountOne)", case.name): self.count = 0xFFFFFFFF // size - r.randrange(2)
        case.put(self.at, self.used); case.put(self.at + 0x14, self.head, self.count)
    def node(self, i): return self.nodes[i] if 0 <= i < len(self.nodes) else self.head
def record(c, kind, at):
    size, parts = LISTS[kind]; c.bytes(at, c.rng.randbytes(size))
    for where, part in parts.items():
        if part == "floats": c.bytes(at + where, struct.pack("<6f", *(c.rng.uniform(-9, 9) for _ in range(6))))
        elif part == "StringList": List(c, part, at + where)
        else: c.string(at=at + where)
    return at

def argument(c, kind, arg):
    """The words of one argument, or nothing if it is not of a list."""
    m = re.match(r"(\w+?List)(?:::(\w+))?(\*?)$", kind)
    if not m or m[1] not in LISTS: return None
    name, part, star = m.groups(); r = c.rng; c.lists = lists = getattr(c, "lists", []); own = lists[0] if lists else None
    if part is None:
        if arg == "list" and "Construct" in c.name: return [c.junk(0x1C)]
        if arg == "other" and own and "Assign" in c.name and c.yes(.15): return [own.at]
        one = List(c, name); lists.append(one)
        if arg == "list" and c.yes(.06) and re.search("Erase(Again)?$|AddLast(Again)?$|Remove|LastValue|Assign", c.name): c.put(0x14, one.head, one.count); one.used *= "Erase" in c.name; return [0]  # no list at all: the original reads from the beginning of memory before it looks
        if arg == "other" and "Assign" in c.name and c.yes(.05): c.put(0x14, one.head, one.count); return [0]
        return [one.at]
    if part == "Value":
        if own and own.nodes and c.yes(.2): return [r.choice(own.nodes) + 8]
        return [record(c, name, c.room(LISTS[name][0] + 8))]
    if part == "Node": return [r.getrandbits(32)]
    if arg == "result": return [c.junk(8)]
    if own is None: own = List(c, name); lists.append(own)
    if arg == "first":
        c.source = source = List(c, name); c.from_ = r.randrange(len(source.nodes) + 1); source.used or c.yes(.5) and c.put(0, source.proxy); return [source.used, source.node(c.from_)]
    if arg == "behind": i = r.randrange(c.from_, len(c.source.nodes) + 1); return [r.choice((0, own.proxy)) if c.yes(.1) else c.source.used, c.source.node(i)]
    if "Erase" in c.name and c.yes(.04): return [List(c, name).proxy, own.head]  # said to be of another list: only so it can be the head
    proxy = r.choice((0, own.used)) if c.yes(.1) else own.used
    return [proxy, own.node(r.randrange(len(own.nodes) + 1))]
