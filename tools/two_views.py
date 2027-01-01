#!/usr/bin/env python3
"""Objects that our sources describe twice: do both descriptions still agree when a pointer has 8 bytes? (docs/own_program.md, step 7)

Two files that name only the fields they use hand the same object to each other through Same<> (src/pvzre/replace.h) or a table of functions (framework/tables/virtual_call.h). With 32 bits both have every field at the
original's offset. With 64 bits a gap `char unknown...` in one of them that hides a pointer of the other lets the fields behind it drift apart. The compiler tells
which types meet in Same<> and where their members lie, in 32 and in 64 bits; members that share an offset in 32 bits must share one in 64, and none may change places.

  python tools/two_views.py [part of a file name ...] [--show type]     --show App: every member of this type that differs. PVZRE_JOBS: how many compilers at once (4)
  python tools/two_views.py --pairs      also name all the pairs
  python tools/two_views.py offsets      does every offset in the comments of the large records agree with the compiler? A field taken out by mistake moves all behind it.
"""
import collections, glob, os, pathlib, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
ROOT = pathlib.Path(__file__).resolve().parent.parent; SOURCES = ROOT / "src/pvzre"
ASK = "template <class A, class B> struct TwoViews { static constexpr int seen = 1; };\ntemplate <class Result, class Theirs"
def compiler(bits):
    place = sorted(glob.glob(f"C:/Program Files/Microsoft Visual Studio/*/*/VC/Auxiliary/Build/vcvars{bits}.bat"))[-1]
    told = subprocess.run(f'"{place}" >nul && set', shell=True, capture_output=True, text=True, errors="replace").stdout
    return dict(line.split("=", 1) for line in told.splitlines() if "=" in line)
def copy_that_asks(room):
    """The sources once more, with a Same<> that makes the compiler name both types."""
    shutil.copytree(SOURCES, room / "pvzre")
    for source in [*(room / "pvzre").rglob("*.cpp"), *(room / "pvzre").rglob("*.h")]: source.write_text(named_types(source.read_text(encoding="utf-8")), encoding="utf-8")
    header = room / "pvzre/replace.h"; text = header.read_text(encoding="utf-8")
    start = "template <class Result, class Theirs"; first = "    static_assert(((sizeof(Places)"
    assert text.count(start) == 1 and text.count(first) == 1, "Same<> looks different now"
    header.write_text(text.replace(start, ASK).replace(first, "    static_assert(((TwoViews<Places, Arguments>::seen == 1) && ...)); static_assert(TwoViews<Theirs, Result>::seen == 1);\n" + first), encoding="utf-8")
    table = room / "pvzre/framework/tables/virtual_call.h"; text = table.read_text(encoding="utf-8"); start = "template <class Place, class Value> Place HandOver"; first = "        return (Place)value;"
    assert text.count(start) == 1 and text.count(first) == 1, "HandOver looks different now"
    table.write_text(text.replace(start, 'template <class A, class B> struct TwoViews;\n' + start).replace(first, "        static_assert(TwoViews<Place, Value>::seen == 1);\n" + first).replace("#include <type_traits>", '#include <type_traits>\n#include "replace.h"'), encoding="utf-8")
def named_types(text):
    """A wrapper that takes void* hides what it is given: with auto* in its place the compiler names it."""
    def one(line):
        head = re.match(r"inline [^(]*\(", line)
        if not head or not re.search(r"Same<|containers::", line): return line
        end = line.index(") {") if ") {" in line else 0
        return line[:head.end()] + re.sub(r"\bvoid\* (?=\w+ *[,)])", "auto* ", line[head.end():end + 1]) + line[end + 1:] if end else line
    return "\n".join(map(one, text.split("\n")))
def layouts(told):
    """{type: (size, [(offset, member)])}; members of a base count as the type's own."""
    found = {}; told = re.sub(r"<unnamed-tag>", "nameless", told)
    for name, size, body in re.findall(r"^(?:class|struct) (pvzre::[^\n]*?)\tsize\((\d+)\):\n\t\+---\n(.*?)^\t\+---$", told, re.M | re.S):
        members = [(int(at), re.sub(r"^(\| )+", "", what).strip()) for at, what in re.findall(r"^ *(\d+)\t\| (.*)$", body, re.M)]
        found[name] = int(size), [(at, what.split(" ")[-1]) for at, what in members if not what.startswith("+---") and not re.match(r"\{|unknown|unused|pad", what.split(" ")[-1])]
    return found
def read(path, room, bits, environment):
    command = [shutil.which("cl", path=environment.get("PATH") or environment.get("Path")), "/nologo", "/Zs", "/std:c++20", "/EHsc", "/permissive-", "/w", "/d1reportAllClassLayout", "/DPVZRE_OWN_PROGRAM", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", f"/I{room}", f"/I{room / 'pvzre'}", str(path)]
    told = subprocess.run(command, cwd=room, env=environment, capture_output=True, text=True, errors="replace").stdout
    return layouts(told), set(re.findall(r"^(?:class|struct) pvzre::TwoViews<(.*)>\tsize", told, re.M))
def plain(name):
    name = re.sub(r"^(const )?(struct|class|enum) ", "", name.strip()).strip()
    return re.sub(r"( const)? ?[*&]( const)?$", "", name) if re.search(r"[*&]( const)?$", name) else None
def halves(pair):
    depth = 0
    for i, letter in enumerate(pair):
        depth += (letter in "<(") - (letter in ">)")
        if letter == "," and not depth: return pair[:i], pair[i + 1:]
def drift(a32, a64, b32, b64):
    """Members of two views that leave each other: the same place in 32 bits and another in 64, or the other way round."""
    def joined(small, large): return sorted({(at, to, name) for (at, name), (to, _) in zip(small[1], large[1])})
    places = [(at, to, 0, n) for at, to, n in joined(a32, a64)] + [(at, to, 1, n) for at, to, n in joined(b32, b64)]; out = []
    places.sort(); highest = {0: (-1, -1, ""), 1: (-1, -1, "")}
    for at, to, side, name in places:
        was, now, other = highest[1 - side]
        if (was == at) != (now == to) or now > to: out.append((at, to, side, name, other, now))
        if to >= highest[side][1]: highest[side] = at, to, name
    return out
def offsets():
    checked = wrong = 0
    with tempfile.TemporaryDirectory() as place:
        room = pathlib.Path(place).resolve(); copy_that_asks(room); found, _ = read(room / "pvzre/game/app/app_screens.cpp", room, 32, compiler(32))
    for file in ("game/records.h", "game/app/app_originals.h", "game/screens/menu_shared.h", "framework/app/program_record.h"):
        record = None
        for line in (SOURCES / file).read_text(encoding="utf-8").splitlines():
            if start := re.match(r"struct (\w+)(?: : [\w:]+)? \{", line): record = "pvzre::" + start[1]
            field = re.match(r"    \s*[^/]*?\b(\w+)(?:\[[^;]*\])*;\s+// (0x[0-9a-fA-F]+)\b", line)
            places = [at for at, name in found[record][1] if name == field[1]] if field and record in found else []
            if not places: continue
            checked += 1
            if int(field[2], 16) not in places: wrong += 1; print(f"{file}: {record}.{field[1]} says {field[2]}, lies at {[hex(at) for at in places]}")
    print(f"{checked} offsets in comments compared with the compiler's, {wrong} wrong"); return int(wrong > 0)
def main():
    if sys.argv[1:] == ["offsets"]: return offsets()
    words = sys.argv[1:]; show = words.pop(words.index("--show") + 1) if "--show" in words else None; parts = [w for w in words if not w.startswith("--")]
    views, twice = {}, collections.defaultdict(list)
    with tempfile.TemporaryDirectory() as place, ThreadPoolExecutor(int(os.environ.get("PVZRE_JOBS", 4))) as pool:
        room = pathlib.Path(place).resolve(); copy_that_asks(room); small, large = compiler(32), compiler(64)
        paths = [p for p in sorted((room / "pvzre").rglob("*.cpp")) if "replay" not in p.parts and p.name != "dllmain.cpp" and (not parts or any(w in p.as_posix() for w in parts))]
        for path, (in32, _), (in64, pairs) in pool.map(lambda p: (p, read(p, room, 32, small), read(p, room, 64, large)), paths):
            file = path.relative_to(room / "pvzre").as_posix(); key = lambda name: f"{file}: {name}" if "`anonymous" in name else name
            for name in in32.keys() & in64.keys():
                if len(in32[name][1]) == len(in64[name][1]): seen = twice[key(name)]; seen.append((file, in32[name][0], tuple(in32[name][1]), in64[name][0], tuple(in64[name][1])))
            for pair in pairs:
                if not (two := halves(pair)): continue
                a, b = map(plain, two)
                if a and b and a != b and a in in32 and b in in32: views.setdefault("pairs", set()).add((key(a), key(b)))
    pairs = {tuple(sorted(p)) for p in views.pop("pairs", ())}; short = lambda name: name.split("::")[-1] if "<" not in name else name
    for name, seen in sorted(twice.items()):  # the compiler's listing loses a digit here and there: what most sources say counts
        kinds = collections.Counter(one[1:] for one in seen); usual = kinds.most_common(1)[0][0]; views[name] = (usual[0], usual[1]), (usual[2], usual[3])
        other = {f for f, size, members, *_ in seen if size != usual[0] or [n for _, n in members] != [n for _, n in usual[1]]}
        if other: print(f"ONE NAME, TWO RECORDS {name}: {sorted(other)[:4]} and {sorted({f for f, *_ in seen} - other)[:4]}")
    bad = {}
    for a, b in sorted(pairs):
        if a in views and b in views and (d := drift(*views[a], *views[b])): bad[a, b] = d
    sizes = [(a, b) for a, b in sorted(pairs) if a in views and b in views and views[a][0][0] == views[b][0][0] and views[a][1][0] != views[b][1][0]]
    print(f"{len(pairs)} pairs of types meet in calls; {len(bad)} drift apart with 64 bits, {len(set(sizes) - bad.keys())} more only in their size")
    if "--pairs" in sys.argv: print("\n".join(f" {a} | {b}" for a, b in sorted(pairs)))
    for (a, b), d in sorted(bad.items(), key=lambda x: -len(x[1])):
        at, to, side, name, other, now = d[0]; print(f"{len(d):5} {a} | {b}: first {name} at {at:#x}")
        if show and show in (short(a), short(b)): print("\n".join(f"        {(a, b)[s].split('::')[-1]}.{n} {at:#x} -> {to:#x}; the other's {o} -> {w:#x}" for at, to, s, n, o, w in d))
    for a, b in sizes:
        if (a, b) not in bad: print(f" size {a} {views[a][1][0]:#x} | {b} {views[b][1][0]:#x}")
    return 0
if __name__ == "__main__": sys.exit(main())
