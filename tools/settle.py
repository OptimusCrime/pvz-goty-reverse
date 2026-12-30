#!/usr/bin/env python3
"""Functions written since, but still called in the original: their ORIGINAL line becomes a plain declaration with the types of the written one, so that ours is called.

  python tools/settle.py [--check]    --check only counts them
Two areas written side by side each reach the other's functions through ORIGINAL; built together such a function would be there twice.
"""
import pathlib, re, sys
GAME = pathlib.Path(__file__).resolve().parent.parent / "src/pvzre/game"
LINE = re.compile(r"^(?:ORIGINAL(?:_\w+)?|THIS_AND)\((0x[0-9A-Fa-f]+),\s*([^,]+?),\s*(\w+),\s*(\((?:[^()]|\([^()]*\))*\)),?(.*)$", re.M)
def called(places):
    """Where an ORIGINAL line puts each argument, written as in a REPLACE line. The stack is filled from the last one on."""
    out = {int(n): r for r, n in re.findall(r"REG\((\w+), (\d+)\)", places)}; stack = re.findall(r"STACK\((\d+)\)", places)
    out.update({int(n): f"s{i}" for i, n in enumerate(reversed(stack))}); return [out.get(i, "?") for i in range(max(out, default=-1) + 1)]
def outside(text, known):
    """A declaration of a function written elsewhere must not stand in the file's private part: there it would mean another one."""
    begin, end = text.find("\nnamespace {\n") + 1, text.find("\n}  // namespace\n")
    if not 0 < begin < end: return text
    inner = text[begin:end]; moved = [l for l in inner.split("\n") if (m := re.match(r"[A-Za-z][\w:<>*& ]*?[ *&](\w+)\([^{}]*\);$", l)) and m[1] in known]
    return text[:begin] + "".join(l + "\n" for l in moved) + "\n".join(l for l in inner.split("\n") if l not in moved) + text[end:]
def main():
    files = sorted(GAME.glob("*.cpp")) + sorted(GAME.glob("*.h")); texts = {p: p.read_text(encoding="utf-8") for p in files}
    rows = [(int(a, 16), n, re.findall(r"\w+", w)) for t in texts.values() for a, n, w in re.findall(r"^REPLACE\w*\((0x[0-9A-Fa-f]+),\s*\d+,\s*(\w+)([^)]*)\)", t, re.M)]
    ours = {a: n for a, n, w in rows}; known = set(ours.values()); taken = {a: w for a, n, w in rows}; count = 0; other = []; whole = "\n".join(texts[p] for p in files if p.suffix == ".cpp")
    for path, text in texts.items():
        def settled(m):
            nonlocal count
            name = ours.get(int(m[1], 16))
            if not name: return m[0]
            if name != m[3]: other.append(f"{path.name}: {m[1]} is {m[3]} here and {name} where it is written")
            places = m[5] + (" REG(ecx, 0)" if m[0].startswith("THIS_AND") else "")  # its short form for functions of an object
            if called(places) != taken[int(m[1], 16)]: other.append(f"{path.name}: {name} gets its arguments from {called(places)} here, from {taken[int(m[1], 16)]} where it is written: another order"); return m[0]
            count += 1; written = re.search(rf"^([\w:<>*& ]+?[ *&]){name}(\((?:[^()]|\([^()]*\))*\)) *{{", whole, re.M)
            if not written: other.append(f"{path.name}: the head of {name} was not found"); return m[0]
            return f"{written[1].rstrip()} {name}{written[2]};"  # with the types it has where it is written
        new = outside(LINE.sub(settled, text), known)
        if new != text and "--check" not in sys.argv: path.write_text(new, encoding="utf-8", newline="\n")
    print(f"{count} calls of the original lead to ours" + (" now" if "--check" not in sys.argv else " after settling")); print(*other, sep="\n"); return bool(other)
if __name__ == "__main__": sys.exit(main())
