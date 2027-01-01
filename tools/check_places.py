#!/usr/bin/env python3
"""The variables and tables that our sources keep at the original's places (src/pvzre/game_data.h): how large is each, and does one lie within another? (docs/own_program.md, step 7)

The program of its own gives each a place of its own, twice as far apart, so that what holds addresses has room with 64 bits. That is right only if everything is reached from its own beginning: a
number set by its own place but read as the fifth of an array would be looked for somewhere else. The compiler tells the sizes.

Whatever the original's file holds at such a place, game/tables/first_values.cpp must read from there; each place by itself, also where two lie side by side.

  python tools/check_places.py [--list]     PVZRE_JOBS: how many compilers at once (4)
  PVZRE_OWN_BUILD=<name> python tools/check_places.py --read     also lets that program (built with PVZRE_OWN_PLACES=1) read them, in the emulator, and compares every word with the file
"""
import collections, os, pathlib, re, struct, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import two_views
FIRST, BEHIND = 0x71F000, 0x7E61DC  # the original's variables
ASK = """
template <class Value, std::uintptr_t place> struct SeenPlace { char room[sizeof(Value)]; static constexpr int seen = 1; };
template <class Value, std::uintptr_t place> Value& SeenVariable() { static_assert(SeenPlace<Value, place>::seen == 1); return GameVariable<Value>(place); }
}  // namespace pvzre
"""
def rewrite(text):
    """GameVariable<T>(0x1234) as SeenVariable<T, 0x1234>(), and the constants of game_data.h beside it."""
    out, at = [], 0
    for found in re.finditer(r"\bGameVariable<", text):
        end, deep = found.end(), 1
        while deep: deep += (text[end] == "<") - (text[end] == ">"); end += 1
        place = re.match(r"\((0x[0-9A-Fa-f]+)\)", text[end:])
        if place: out += [text[at:found.start()], f"SeenVariable<{text[found.end():end - 1]}, {place[1]}>()"]; at = end + place.end()
    text = "".join(out) + text[at:]
    text = re.sub(r"^(?!#)VARIABLE\((.+?), (\w+), (0x\w+)\)", r"inline \1& \2 = SeenVariable<\1, \3>();", text, flags=re.M)
    text = re.sub(r"^using (\w+) = Archive<(0x\w+)>;", r"using \1 = Archive<\2>; static_assert(sizeof(SeenVariable<void*[2], \2>()) != 0);", text, flags=re.M)
    text = re.sub(r"(: SharedAt<(0x\w+), (0x\w+)> \{\};)", r"\1 static_assert(sizeof(SeenVariable<void*, \2>()) + sizeof(SeenVariable<void*, \3>()) != 0);", text)
    def constants(line):  # GamePlace<T> names{0x1234}, ...: the first of them counts
        told = re.match(r"\s*(?:inline )?constexpr GamePlace<(.+?)> (\w+\{0x.*)", line)
        if not told or "void" in told[1]: return line
        return line.split("//")[0].rstrip() + "".join(f" static_assert(sizeof(SeenVariable<{told[1]}, {a}>()) != 0);" for a in re.findall(r"\w+\{(0x\w+)\}", told[2].split("//")[0]))
    return "\n".join(map(constants, text.split("\n")))
SET_AT_START = {0x723A24, 0x723ACC, 0x7254D0, 0x725964, 0x725974, 0x725978, 0x72687C, 0x72CB48}  # by HandOverTables, SetTextMarks and the layouts of definition_layouts.cpp, before anybody reads them
def filled():
    """The original's data as its file has it: a function from a place and a size to the bytes."""
    data = (two_views.ROOT / "analysis/game_image.bin").read_bytes(); head, = struct.unpack_from("<I", data, 0x3C); count, = struct.unpack_from("<H", data, head + 6); first = head + 24 + struct.unpack_from("<H", data, head + 20)[0]
    for i in range(count):
        name, _, at, size, where = struct.unpack_from("<8sIIII", data, first + 40 * i)
        if name.startswith(b".data"): start = 0x400000 + at; return lambda place, length: data[where + place - start:where + min(place - start + length, size)] if place >= start else b""
def read_at_start():
    text = (two_views.SOURCES / "game/tables/first_values.cpp").read_text(encoding="utf-8")
    return {int(a, 16) for a in re.findall(r"\b0x7[1-7][0-9A-F]{4}\b", text)}
def compare(places, bytes_at):
    """Every word of every place as first_values.cpp reads it: the same as in the file, or the same variable in its new place."""
    import own_dll
    from emulate import Machine
    from emutest import AT
    m = Machine(); dll = own_dll.OwnDll(); dll.load(m); start = m.call(next(AT + e.address for e in dll.pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_first_values")) or m.eax; wrong = words = 0
    text = (two_views.SOURCES / "game/tables/first_values.cpp").read_text(encoding="utf-8"); found = re.findall(r"\{(0x7\w{5}), (\d+) \*", text) + re.findall(r"ReadRows<.*?>\((0x7\w{5}), (\w+)\)", text) + re.findall(r"\{(0x7\w{5}), (\d+)\}", text.split("kFaceParts[]")[1]); rows = {int(a, 16): int(n, 0) for a, n in found}
    for at, size, is_array in places:
        tail = range(at + size, at + size * (1 if is_array else rows.get(at, 1)), 4)  # the rows behind the first, where the sources name only that
        for place in tail:
            a, b = struct.unpack("<I", bytes_at(place, 4).ljust(4, b"\0"))[0], m.u32(start + 2 * (at - FIRST) + place - at); words += 1
            if a != b and not (FIRST <= a < BEHIND and b == start + 2 * (a - FIRST)): wrong += 1; print(f"{place:#x}, behind {at:#x}: {b:#x} instead of {a:#x}")
        there = bytes_at(at, size).ljust(size, b"\0"); here = m.read(start + 2 * (at - FIRST), size)
        for i in range(0, size - size % 4, 4):
            a, b = (struct.unpack_from("<I", x, i)[0] for x in (there, here)); words += 1
            if a != b and not (FIRST <= a < BEHIND and b == start + 2 * (a - FIRST)): wrong += 1; print(f"{at + i:#x}: {b:#x} instead of {a:#x}")
        if size % 4 and there[-(size % 4):] != here[-(size % 4):]: wrong += 1; print(f"{at:#x}: {here.hex()} instead of {there.hex()}")
    print(f"{len(places)} places read by the program, {words:,} words, {wrong} wrong"); return wrong
def main():
    seen = collections.defaultdict(set)
    with tempfile.TemporaryDirectory() as place, ThreadPoolExecutor(int(os.environ.get("PVZRE_JOBS", 4))) as pool:
        room = pathlib.Path(place).resolve(); two_views.copy_that_asks(room); small, large = two_views.compiler(32), two_views.compiler(64)
        for path in [*(room / "pvzre").rglob("*.cpp"), *(room / "pvzre").rglob("*.h")]:
            text = path.read_text(encoding="utf-8")
            if path.name == "game_data.h": text = text[:text.rindex("}  // namespace pvzre")] + ASK
            else: text = rewrite(text)
            path.write_text(text, encoding="utf-8")
        paths = [p for p in sorted((room / "pvzre").rglob("*.cpp")) if "replay" not in p.parts and p.name != "dllmain.cpp"]
        for path, in32, in64 in pool.map(lambda p: (p, two_views.read(p, room, 32, small)[0], two_views.read(p, room, 64, large)[0]), paths):
            for name, (size, _) in in32.items():
                if found := re.fullmatch(r"pvzre::SeenPlace<(.*),(\d+)>", name): seen[int(found[2])].add((size, in64.get(name, (0, 0))[0], found[1], path.relative_to(room / "pvzre").as_posix()))
    wrong, highest, holder = 0, 0, None; bytes_at, known = filled(), read_at_start() | SET_AT_START
    for at in sorted(seen):
        size = max(s for s, *_ in seen[at]); wide = max(w for _, w, *_ in seen[at]); what = sorted(seen[at])[0]
        if "--list" in sys.argv: print(f"{at:#x} {size:#7x} {wide:#7x} {what[2]}")
        if FIRST <= at < BEHIND and at not in known and any(bytes_at(at, size)): wrong += 1; print(f"{at:#x} {what[2]} ({what[3]}) holds something from the start that first_values.cpp does not read")
        if at < highest: wrong += 1; print(f"{at:#x} {what[2]} ({what[3]}) lies within {holder[0]:#x} {holder[1]} ({holder[2]})")
        if FIRST <= at < BEHIND and wide > 2 * size: wrong += 1; print(f"{at:#x} {what[2]} ({what[3]}) has {size:#x} bytes and needs {wide:#x} with 64 bits, more than twice as many")
        if at + size > highest: highest, holder = at + size, (at, what[2], what[3])
    print(f"{len(seen)} places with the compiler's sizes, {wrong} wrong")
    if "--read" in sys.argv: wrong += compare([(at, max(s for s, *_ in seen[at]), any("[" in what for *_, what, _ in seen[at])) for at in sorted(seen) if FIRST <= at < BEHIND and at not in SET_AT_START], bytes_at)
    return int(wrong > 0)
if __name__ == "__main__": sys.exit(main())
