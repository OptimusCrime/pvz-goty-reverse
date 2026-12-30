"""Filled sets and maps for the bench of the containers (tools/emucontainers.py): red and black trees of every shape the rules allow, with the original's records."""
import re, struct
import emulists
# kind: size of the record, where it lies in the node, what its key is, what lies where in the record
TREES = {"NumberSet": (4, 0xC, "word", {}), "IdSet": (4, 0xC, "int", {}), "LetterMap": (2, 0xC, "letter", {}), "IntMap": (8, 0xC, "int", {}), "NumberMap": (8, 0xC, "word", {}), "KerningMap": (8, 0xC, "letter", {}), "FallingMap": (8, 0xC, "falling", {}),
    "SizeMap": (12, 0xC, "int", {}), "WindowMap": (20, 0xC, "word", {}), "LeakMap": (0x114, 0xC, "word", {}), "LetterRectMap": (20, 0xC, "letter", {}), "StringSet": (28, 0xC, "nocase", {}),
    "StringIntMap": (32, 0xC, "string", {}), "StringBoolMap": (32, 0xC, "string", {}), "StringDoubleMap": (40, 0x10, "string", {32: "double"}), "SymbolMap": (36, 0xC, "words", {8: "String"}),
    "SymbolLineMap": (40, 0xC, "words", {8: "String"}), "StringArrayMap": (0x34, 0xC, "string", {28: "StringArray"}), "TimingMap": (48, 0x10, "name", {}), "MusicMap": (48, 0x10, "int", {}),
    "StringMap": (56, 0xC, "string", {28: "String"}), "WideStringMap": (56, 0xC, "string", {28: "WideString"}), "SharedImageMap": (64, 0xC, "strings", {}), "CharDataMap": (0x44, 0xC, "letter", {28: "KerningMap"}),
    "PlayerMap": (0x64A8, 0x10, "nocase", {32: "String"}), "StringListMap": (56, 0xC, "nocase", {28: "AddressList"}), "PakMap": (0x4C, 0xC, "string", {32: "String"})}
WORDS = {f"{k}::Place": 2 for k in TREES}
colour_at = lambda kind: TREES[kind][0] + TREES[kind][1]
KEYED = {"word": 4, "int": 4, "falling": 4, "letter": 1, "words": 8, "name": 4, "string": 28, "nocase": 28, "strings": 56}  # sizes of the keys

class Tree:
    """One set or map: its nodes in order, the keys, and the node below each."""
    def __init__(self, case, kind, at=None):
        r = case.rng; self.kind, self.case = kind, case; size, inside, self.key, _ = TREES[kind]
        self.shape = [] if case.yes(.12) else shape(r, r.choice((0, 1, 1, 2, 2, 3)), True); n = count(self.shape)
        self.pool = pool(case, self.key, 2 * n + 1); self.nodes = [case.room(colour_at(kind) + 8) for _ in range(n)] if size < 0x1000 else [case.room(0x70) for _ in range(n)]  # only the ends of a large node are used: the others lie in between
        self.at = at or (0x7E3EF4 if case.name.startswith("PictureNumbers") else case.room(0x20)); self.proxy = case.put(case.room(4), self.at); self.head = case.room(colour_at(kind) + 8); self.below = {}
        case.bytes(self.head, r.randbytes(min(colour_at(kind) + 2, 0x200))); case.bytes(self.head + colour_at(kind), b"\1\1")
        root = self.lay(self.shape, 0, self.head) if self.shape else self.head
        case.put(self.head, self.nodes[0] if n else self.head, root, self.nodes[-1] if n else self.head); case.bytes(self.at, r.randbytes(0x18))
        self.count = n
        if case.yes(.03) and "Erase" in case.name: self.count = 0
        if case.yes(.04) and "Insert" in case.name: self.count = 0xFFFFFFFF // size - 1
        self.used = self.proxy if not case.yes(.03) or "FreeAll" in case.name else 0  # as it is where no memory was left for it
        case.put(self.at, self.used); case.put(self.at + 0x18, self.head, self.count); self.root = root
    def lay(self, tree, first, parent):
        """Writes the part of the tree whose first node has this number."""
        c = self.case; black, left, right = tree; here = first + count(left); node = self.nodes[here]
        a = self.lay(left, first, node) if left else self.head; b = self.lay(right, here + 1, node) if right else self.head; self.below[node] = a, b, parent
        c.put(node, a, parent, b); record(c, self.kind, node + TREES[self.kind][1], self.pool[2 * here + 1]); c.bytes(node + colour_at(self.kind), bytes((black, 0))); return node
    def node(self, i): return self.nodes[i] if 0 <= i < len(self.nodes) else self.head

def shape(r, black, may_be_red):
    """A tree with so many black nodes on every way down, no red one below a red one."""
    if may_be_red and r.random() < .5: return 0, shape(r, black, False), shape(r, black, False)
    if not black: return []
    return 1, shape(r, black - 1, True), shape(r, black - 1, True)
def count(tree): return 1 + count(tree[1]) + count(tree[2]) if tree else 0

def pool(c, key, n):
    """So many different keys in the tree's order; those with odd numbers are in the tree."""
    r = c.rng; words = lambda: r.choice((r.randrange(40), r.getrandbits(32))); many = lambda make: _different(make, n)
    text = lambda: "".join(r.choice("abAB1") for _ in range(r.choice((1, 2, 3, 5, 15, 16, 17, 22))))
    if key == "letter": return sorted(r.sample(range(-128, 128), n))
    if key in ("int", "falling"): return sorted(many(lambda: r.choice((r.randrange(-40, 40), r.getrandbits(32) - (1 << 31)))), reverse=key == "falling")
    if key == "word": return sorted(many(words))
    if key == "words": high = [words() for _ in range(3)]; return sorted(many(lambda: (r.choice(high), words())))
    if key == "string": return sorted(many(text))
    if key == "strings": high = [text() for _ in range(3)]; return sorted(many(lambda: (r.choice(high), text())))
    return sorted(many(lambda: text().lower()))
def _different(make, n):
    out = set()
    while len(out) < n: out.add(make())
    return out
def put_key(c, key, at, value):
    mixed = lambda s: "".join(ch.upper() if c.yes(.3) else ch for ch in s)
    if key == "letter": c.bytes(at, struct.pack("b", value))
    elif key in ("word", "int", "falling"): c.put(at, value)
    elif key == "words": c.put(at, *value)
    elif key == "strings": c.string(at=at, text=value[0]); c.string(at=at + 28, text=value[1])
    elif key == "name": s = mixed(value).encode() + b"\0"; c.put(at, c.bytes(c.room(len(s)), s))
    else: c.string(at=at, text=mixed(value) if key == "nocase" else value)
    return at
def record(c, kind, at, value):
    size, _, key, parts = TREES[kind]; c.bytes(at, c.rng.randbytes(min(size, 0x140 if size < 0x1000 else 0x50))); put_key(c, key, at, value)
    for where, part in parts.items():
        if part == "double": c.bytes(at + where, struct.pack("<d", c.rng.uniform(-9, 9)))
        elif part == "StringArray":
            a = c.vector("String"); data = c.words(a, 6); c.put(data[0], at + where) if data[0] else None; c.put(at + where, *data)
        elif part == "AddressList": emulists.List(c, part, at + where)
        elif part == "KerningMap": Tree(c, part, at + where)
        else: c.string(part == "WideString", at + where)
    return at

FULL = "Insert|Add|Find|Bounds|Erase|FreeAll|Clear|LowerBound|CopyAll|CopyBelow|Rotate"
def argument(c, kind, arg):
    """The words of one argument, or nothing if it is not of a set or map."""
    if c.name == "PictureNumbers_FindOrAdd" and arg == "key": tree = Tree(c, "IntMap"); return [put_key(c, "int", c.room(4), c.rng.choice(tree.pool))]
    m = re.match(r"(\w+?(?:Map|Set))(?:::(\w+))?(\*?)$", kind)
    if not m or m[1] not in TREES: return None
    name, part, star = m.groups(); r = c.rng; c.trees = trees = getattr(c, "trees", []); size, inside, key, _ = TREES[name]; tree = trees[0] if trees else None
    if part is None:
        if arg == "map" and re.search("Construct|MakeHead$", c.name): return [c.junk(0x20)]
        if arg == "other" and tree and "Assign" in c.name and c.yes(.15): return [tree.at]
        tree = Tree(c, name); trees.append(tree)
        if arg == "map" and c.yes(.05) and (not c.name.startswith("Game") or re.search("(StringMap|StringBoolMap|PlayerMap)_Find$", c.name)) and re.search("Add|Find|Bounds|EraseRange|Insert|Erase$|FreeAll|FindOrAdd", c.name):  # no map at all: the original reads from the beginning of memory before it looks
            c.put(0x18, tree.head, tree.count); tree.used = 0; tree.at = 0; return [0]
        return [tree.at]
    if tree is None: tree = Tree(c, name); trees.append(tree)
    n = len(tree.nodes)
    if arg == "result": return [c.junk(16)]
    if part == "Place":
        proxy = tree.used
        if c.yes(.04): proxy = r.choice((0, tree.head))
        if arg == "place" and star: i = r.randrange(n + 1) if c.yes(.9) else n; return [c.put(c.room(8), proxy, tree.node(i))]
        if arg == "place": return [proxy, tree.node(r.randrange(n + 1))]
        if arg == "guess":
            c.goal = r.randrange(len(tree.pool)); i = c.goal // 2 + r.choice((0, 0, 0, 0, -1, 1, 2)); return [proxy, tree.node(max(0, min(i, n)))]
        if arg == "first": c.first = 0 if c.yes(.5) else r.randrange(n + 1); return [proxy, tree.node(c.first)]
        return [proxy, tree.node(n if c.yes(.5) else r.randrange(c.first, n + 1))]
    if part in ("Value", "Key"):
        goal = getattr(c, "goal", None)
        if hasattr(c, "where"): goal = c.where
        elif goal is None: goal = r.choice((0, len(tree.pool) - 1)) if c.yes(.2) else r.randrange(len(tree.pool))
        return [record(c, name, c.room(size + 8), tree.pool[goal]) if part == "Value" else put_key(c, key, c.room(KEYED[key]), tree.pool[goal])]
    if part == "Node":
        if c.name.endswith("_NewNode"): return [r.getrandbits(32)]
        if arg == "where":  # a place that is still free, on the side that was said
            left = c.left_side; free = [i for i, a in enumerate(tree.nodes) if tree.below[a][0 if left else 1] == tree.head]
            if not free: c.where = 0; return [tree.head]
            i = r.choice(free); c.where = 2 * i + (0 if left else 2); return [tree.nodes[i]]
        if "Rotate" in c.name:
            side = 1 if "Left" in c.name else 0; good = [a for a in tree.nodes if tree.below[a][side] != tree.head]
            while not good: trees[0] = tree = Tree(c, name); good = [a for a in tree.nodes if tree.below[a][side] != tree.head]; c.again = tree.at
            if c.name.startswith("PictureNumbers"): c.__dict__.pop("again", None)
            return [r.choice(good)]
        if c.name.endswith("_DestroyValue"):
            while not tree.nodes: tree = trees[0] = Tree(c, name)
            return [r.choice(tree.nodes)]
        if "CopyBelow" in c.name and arg == "node": other = Tree(c, name); return [other.root]
        if "CopyBelow" in c.name: return [tree.node(r.randrange(n + 1))]
        return [tree.root if c.yes(.7) else tree.node(r.randrange(n + 1))]
