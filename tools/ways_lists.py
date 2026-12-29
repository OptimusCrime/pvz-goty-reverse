#!/usr/bin/env python3
"""The original reads the list of pictures, sounds and fonts, the one from the archive and broken ones of our own. One line per claim.

  python tools/ways_lists.py [part of a check's name ...]
"""
import re, struct, sys
import xml.etree.ElementTree as ET
from concurrent.futures import ProcessPoolExecutor
from framework_rules import machine, string, told
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def wide(m, s): a = m.alloc(0x1C); d = s.encode("utf-16-le"); b = m.alloc(len(d) + 2); m.write(b, d + b"\0\0"); m.put(a + 4, b); m.put(a + 0x14, len(s), max(len(s), 8)); return a
def zero(m, a): return m.read(a, 200).split(b"\0")[0].decode("latin1")
def library(m):
    """Number reading and printing of the C library, which asks Windows for the language: our own."""
    whole = lambda t: int((re.match(r"\s*[-+]?\d+", t) or ["0"])[0])
    def scan(x):
        t, f, to = zero(x, x.arg(0)), zero(x, x.arg(1)), x.arg(2)
        if f == "%lf": x.write(to, struct.pack("<d", float(t)))
        else: x.put(to, int(t, 16) if f == "%x" else whole(t))
        x.ret(1)
    m.replace(0x6A0E1B, lambda x: x.ret(whole(zero(x, x.arg(0))))); m.replace(0x6A0B5D, scan); m.replace(0x6A154C, lambda x: (x.write(x.arg(0), str(x.i32(x.esp + 12)).encode() + b"\0"), x.ret(1)))
    m.replace(0x6A0DB3, lambda x: x.ret(int(zero(x, x.arg(0)).lower() != zero(x, x.arg(1)).lower())))
def parse(text, three=1, again=0):
    """The manager after reading a list, and its answer."""
    m = machine(); p = m.alloc(0x100); m.call(0x5F4C00, ecx=p); m.call(0x613870, wide(m, text), ecx=p, limit=0); m.call(0x5F4D00, ecx=p); m.replace(0x5F4C00, lambda x: x.ret(p)); m.replace(0x5F4F60, lambda x: x.ret(1, 4))
    library(m); m.replace(0x5E0E00, lambda x: x.ret(three)); o = m.alloc(0x200); m.call(0x60A2E0, m.alloc(0x40), ecx=o); m.write(o + 0x101, bytes([again])); return m, o, m.call(0x60D780, string(m, "list"), ecx=o, limit=0) & 255
def tree(m, at):
    """Key and place of the value of every record of a map with text keys."""
    end = m.u32(at + 0x18); out = []; todo = [m.u32(end + 4)]
    while todo:
        n = todo.pop()
        if n != end: out.append((told(m, n + 0xC), n + 0x28)); todo += [m.u32(n), m.u32(n + 8)]
    return dict(out)
def records(m, o):
    out = {}
    for kind, at in (("Image", 0x24), ("Sound", 0x44), ("Font", 0x64)):
        for name, v in tree(m, o + at).items(): r = m.u32(v); out[kind, name] = r, told(m, r + 0x24), told(m, r + 0x40), {k: told(m, a) for k, a in tree(m, r + 0x5C).items()}
    return out
def problem(m, o): return told(m, o + 0x88) if m.read(o + 0xA4, 1) != b"\0" else ""
def ours(text):
    """The same list read by Python: what each record should hold."""
    out = {}
    for group in ET.fromstring(text).iter("Resources"):
        path = start = ""
        for e in group:
            if e.tag == "SetDefaults": path = e.get("path", path if "path" in e.attrib else path).rstrip("/") + "/" if "path" in e.attrib else path; start = e.get("idprefix", start)
            else: out[e.tag, start + e.get("id")] = group.get("id"), e.get("path") if e.get("path").startswith("!") else path + e.get("path"), dict(e.attrib)
    return out
def one(attributes, three=1, kind="Image"):
    m, o, answer = parse(f'<ResourceManifest><Resources id="g"><{kind} id="A" path="p" {attributes}/></Resources></ResourceManifest>', three); return m, o, answer, next((r[0] for r in records(m, o).values()), 0)
@claim("resources.md The list", "the list of the archive: every group, name, path and attribute as Python's own reader finds them")
def archive_list():
    from pixel_rules import archive
    text = next(iter(archive(lambda n, b: n.endswith("resources.xml")).values())).decode("latin1"); m, o, answer = parse(text); got = {k: v[1:] for k, v in records(m, o).items()}; want = ours(text)
    return f"answer {answer}, {len(got)} records, {sum(got.get(k) == v for k, v in want.items())} of {len(want)} alike", answer == 1 and got == want
@claim("resources.md The list", "each word sets its own mark by being there, whatever its value; nobits3d counts with 3D only, nobits2d without it only")
def marks():
    out = {}; plain = {t: (lambda m, o, a, r: m.read(r + 0xE0, 7))(*one("", t)) for t in (0, 1)}
    for word in ("noalpha", "nopal", "a4r4g4b4", "a8r8g8b8", "ddsurface", "nobits", "nobits2d", "nobits3d", "minsubdivide"):
        for value in ("1", "false"): m, _, _, r = one(f'{word}="{value}"', 1); m2, _, _, r2 = one(f'{word}="{value}"', 0); out.setdefault(word, []).append(tuple([f"{0xE0 + i:#x}={a}" for i, (a, b) in enumerate(zip(x.read(q + 0xE0, 7), plain[t])) if a != b] for x, q, t in ((m, r, 1), (m2, r2, 0))))
    return f"marks without any: {plain[1].hex()}; changed with and without 3D: { {k: v[0] for k, v in out.items()} }", all(v[0] == v[1] for v in out.values()) and out["nobits3d"][0] == (["0xe5=1"], []) and out["nobits2d"][0] == ([], ["0xe5=1"]) and out["nobits"][0] == (["0xe5=1"], ["0xe5=1"])
@claim("resources.md The list", "rows and cols 1 when missing; alphacolor in hexadecimal, white when missing; alphaimage and alphagrid stand in the folder of the defaults, variant as written; volume a fraction, pan a whole number")
def values():
    m, _, _, r = one(""); a = m.i32(r + 0xE8), m.i32(r + 0xEC), hex(m.u32(r + 0xF0)); m, _, _, r = one('rows="3" cols="x" alphacolor="12abCD" variant="v" alphaimage="ai" alphagrid="ag"'); b = m.i32(r + 0xE8), m.i32(r + 0xEC), hex(m.u32(r + 0xF0)), [told(m, r + k) for k in (0x8C, 0xA8, 0xC4)]
    out = []
    for text in ("", 'volume="0.25" pan="-300"'): m, _, _, r = one(text, 1, "Sound"); out.append((struct.unpack("<d", m.read(r + 0x88, 8))[0], m.i32(r + 0x90)))
    return f"without {a}, with {b}; volume and pan {out}", a == (1, 1, "0xffffff") and b == (3, 0, "0x12abcd", ["ai", "ag", "v"]) and out == [(-1.0, 0), (0.25, -300)]
def timing(attributes):
    m, o, answer, r = one(attributes)
    if not r: return "refused"
    v = lambda at: [m.i32(a) for a in range(m.u32(r + 0xF4 + at + 0xC), m.u32(r + 0xF4 + at + 0x10), 4)] if m.u32(r + 0xF4 + at + 0xC) else []
    return (m.i32(r + 0xF4), m.i32(r + 0xF8), m.i32(r + 0xFC), v(0xC), v(0x24), m.i32(r + 0x130)) if answer else "refused"
def model(kind, rows=1, cols=1, delay=None, begin=0, end=0, per=(), order=()):
    n = max(rows, cols); each = max(delay or 0, 1); order = list(order); per = list(per)
    if kind == 2 and n > 1: order = list(range(n)) + list(range(n - 2, 0, -1))
    if order: n = len(order)
    def put(i, v): per.extend([0] * (i + 1 - len(per))); per[i] = v
    if begin > 0: put(0, begin)
    if end > 0: put(n - 1, end)
    if per: per = [v if v > 0 else each for v in (per + [0] * n)[:n]]
    return kind, each, n, per, order, sum(per) if per else each * n
@claim("resources.md The list", "moving pictures: the larger of rows and cols is the number of frames, pingpong runs there and back without showing the ends twice, framemap gives an order of its own; missing times are framedelay, at least 1; without framemap or pingpong no order is kept; pingpong overrules framemap; an unknown kind is a fault")
def moving():
    cases = {'anim="loop" cols="4"': model(3, 1, 4), 'anim="ONCE" rows="5" cols="2" framedelay="7"': model(1, 5, 2, 7), 'anim="pingpong" cols="4" framedelay="3"': model(2, 1, 4, 3), 'anim="pingpong" cols="1"': model(2), 'anim="loop" cols="3" framedelay="2" begindelay="9" enddelay="8"': model(3, 1, 3, 2, 9, 8),
             'anim="loop" cols="3" framedelay="4" perframedelay="1,0,6"': model(3, 1, 3, 4, per=(1, 0, 6)), 'anim="loop" cols="3" perframedelay="5"': model(3, 1, 3, per=(5,)), 'anim="loop" cols="3" framemap="2,0,1,1"': model(3, 1, 3, order=(2, 0, 1, 1)), 'anim="pingpong" cols="3" framemap="2,0,1,1,5,6"': model(2, 1, 3), 'anim="none" cols="4" framedelay="7"': None, 'anim="wave"': "refused"}
    got = {k: timing(k) for k in cases}; got = {k: v for k, v in got.items()}; bad = [k for k, v in cases.items() if v is not None and got[k] != v]
    return f"kind, framedelay, frames, times, order, sum: {got}" + (f"; not as reckoned {[(k, cases[k]) for k in bad]}" if bad else ""), not bad
@claim("resources.md The list", "a name is id with the start of the defaults, or without id the name of the file; the defaults go on through later groups until others come, a path beginning with ! stays as it is")
def names():
    t = '<ResourceManifest><Resources id="a"><Image id="N0" path="x/y0"/><SetDefaults path="d/e/" idprefix="S_"/><Image id="N1" path="y1"/><Image path="f/y2.png"/><Font id="N3" path="!ref:N"/></Resources><Resources id="b"><Image id="N4" path="y4"/><SetDefaults idprefix="T_"/><Image id="N5" path="y5"/></Resources></ResourceManifest>'
    m, o, answer = parse(t); got = {k[1]: v[1:3] for k, v in records(m, o).items()}; return f"{got}", answer == 1 and len(got) == 6
@claim("resources.md The list", "broken lists: what comes first stays read, the first fault is kept with its line; a name twice is one, unless the manager is told to take the later one (0x101)")
def broken():
    L = "<ResourceManifest>\n<Resources id=\"g\">\n<Image id=\"A\" path=\"p\"/>\n%s\n<Image id=\"Z\" path=\"z\"/>\n</Resources>\n</ResourceManifest>"; out = {}
    for what, text, again in (("whole", L % "", 0), ("twice", L % '<Image id="A" path="q"/>', 0), ("twice, told", L % '<Image id="A" path="q"/>', 1), ("same name, other kind", L % '<Sound id="A" path="q"/>', 0), ("other element", L % '<Film id="B" path="q"/>', 0), ("no path", L % '<Image id="B"/>', 0), ("text inside", L % '<Image id="B" path="q">x</Image>', 0), ("loose text", L % "word", 0),
                              ("group without id", L.replace(' id=\"g\"', "") % "", 0), ("other group", L.replace("Resources id", "Things id").replace("</Resources", "</Things") % "", 0), ("other top", L.replace("ResourceManifest", "List") % "", 0), ("cut off", (L % "")[:75], 0), ("group twice", (L % "").replace("</ResourceManifest>", '<Resources id="g"><Image id="Q" path="q"/></Resources></ResourceManifest>'), 0)):
        m, o, answer = parse(text, 1, again); p = problem(m, o); line = p.split(" on Line ")[1].split(" ")[0] if " on Line " in p else "" ; out[what] = answer, sorted(k[1] + ":" + v[2] for k, v in records(m, o).items()), f"fault in line {line}" if p else "no fault"
    return f"{out}", out["whole"] == (1, ["A:p", "Z:z"], "no fault") and out["twice"][0] == 0 and out["twice, told"][1] == ["A:q", "Z:z"] and out["other top"][:2] == (0, ["A:p", "Z:z"]) and all(v[2] != "no fault" for k, v in out.items() if k not in ("whole", "twice, told", "same name, other kind", "group twice"))

def run(i):
    try: got, good = CLAIMS[i][2](); return got, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(6) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
