#!/usr/bin/env python3
"""Functions written since, but still called in the original: their ORIGINAL line becomes a plain declaration with the types of the written one, so that ours is called.

  python tools/settle.py [--check]    --check only counts them
Two areas written side by side each reach the other's functions through ORIGINAL; built together such a function would be there twice.
"""
import pathlib, re, sys
GAME = pathlib.Path(__file__).resolve().parent.parent / "src/pvzre"
LINE = re.compile(r"^(?:ORIGINAL(?:_\w+)?|THIS_AND)\((0x[0-9A-Fa-f]+),\s*([^,]+?),\s*(\w+),\s*(\((?:[^()]|\([^()]*\))*\)),?(.*)$", re.M)
def called(places):
    """Where an ORIGINAL line puts each argument, written as in a REPLACE line. The stack is filled from the last one on."""
    out = {int(n): r for r, n in re.findall(r"REG\((\w+), (\d+)\)", places)}; stack = re.findall(r"STACK\((\d+)\)", places)
    out.update({int(n): f"s{i}" for i, n in enumerate(reversed(stack))}); return [out.get(i, "?") for i in range(max(out, default=-1) + 1)]
def parts(heads):
    """The parameters of a head, each with its name."""
    return [x.strip() for x in heads.strip()[1:-1].split(",") if x.strip()]
def types(heads):
    """Their types alone, without what does not matter for the call."""
    out = []
    for x in parts(heads):
        words = re.findall(r"[\w:]+|[*&]", x); named = len([w for w in words if w not in ("const", "*", "&", "unsigned", "struct")]) > 1; kept = words[:-1] if named and words[-1] not in "*&" else words
        out.append(re.sub(r" (?=[*&])", "", " ".join(kept)))
    return out
def outside(text, known):
    """A declaration of a function written elsewhere must not stand in the file's private part: there it would mean another one."""
    begin, end = text.find("\nnamespace {\n") + 1, text.find("\n}  // namespace\n")
    if not 0 < begin < end: return text
    inner = text[begin:end]; moved = [l for l in inner.split("\n") if (m := re.match(r"(?:struct \w+; )*[A-Za-z][\w:<>*& ]*?[ *&](\w+)\([^{}]*\);$", l)) and m[1] in known]
    return text[:begin] + "".join(l + "\n" for l in moved) + "\n".join(l for l in inner.split("\n") if l not in moved) + text[end:]
# Recording and playing back step in front of these (src/pvzre/replay/hook.h): our functions too call them by their address, or the hook would be passed by.
HOOKED = {0x4577A0, 0x5CD540, 0x5D1EA0, 0x5D3390, 0x5D3FC0, 0x5D5660, 0x5D89A0, 0x5D8AA0, 0x6054C0, 0x62ACE0, 0x62B970, 0x62B9D0}
def main():
    if set(sys.argv[1:]) - {"--check"}: print(__doc__); return 2  # it rewrites the sources: nothing by mistake
    files = sorted(GAME.rglob("*.cpp")) + sorted(GAME.rglob("*.h")); texts = {p: p.read_text(encoding="utf-8") for p in files}
    rows = [(int(a, 16), n, re.findall(r"\w+", w)) for t in texts.values() for a, n, w in re.findall(r"^REPLACE\w*\((0x[0-9A-Fa-f]+),\s*\d+,\s*(\w+)([^)]*)\)", t, re.M)]
    ours = {a: n for a, n, w in rows}; known = set(ours.values()); taken = {a: w for a, n, w in rows}; count = 0; other = []; structs = set(re.findall(r"^struct (\w+)", "\n".join(texts.values()), re.M)); whole = "\n".join(texts[p] for p in files if p.suffix == ".cpp")
    spaced = {n for t in texts.values() for _, space in re.findall(r"^namespace ((?:pvzre::)?(?!pvzre\b)\w+) \{\n(.*?)^\}  // namespace \1$", t, re.M | re.S) for n in re.findall(r"^REPLACE\w*\(0x\w+,\s*\d+,\s*(\w+)", space, re.M)}; later = []  # written in a space of their own, with types only that one knows
    places = {}
    for path, text in texts.items():
        for m in LINE.finditer(text):
            if m[0].startswith(("ORIGINAL", "THIS_AND")): places.setdefault((m[3], *types(m[4])), {}).setdefault(int(m[1], 16), path.name)
    other += [f"{k[0]} is " + " and ".join(f"{a:#x} in {f}" for a, f in v.items()) + ": the linker keeps only one of them" for k, v in places.items() if len(v) > 1]
    for name in (ours[a] for a in sorted(HOOKED) if a in ours):
        other += [f"{path.name}: {name} is called directly, past the hook of recording" for path, t in texts.items() if re.search(rf"^(?!REPLACE)(?:.*[^\w:>*& ] *|\s+){name}\(", t, re.M)]
    for path, text in texts.items():
        def settled(m):
            nonlocal count
            name = ours.get(int(m[1], 16))
            if not name or int(m[1], 16) in HOOKED: return m[0]
            if name != m[3]: other.append(f"{path.name}: {m[1]} is {m[3]} here and {name} where it is written")
            places = m[5] + (" REG(ecx, 0)" if m[0].startswith("THIS_AND") else "")  # its short form for functions of an object
            mine = types(m[4]); there = taken[int(m[1], 16)]; here_from = called(places) if mine else there
            if sorted(here_from) != sorted(there[:len(here_from)] if mine else there): other.append(f"{path.name}: {name} gets its arguments from {here_from} here, from {there} where it is written"); return m[0]
            order = [here_from.index(p) for p in there if p in here_from] if mine else []
            if len(order) != len(types(m[4])) or name in spaced: later.append(name); return m[0]
            count += 1; written = re.search(rf"^([\w:<>*& ]+?[ *&]){name}(\((?:[^()]|\([^()]*\))*\)) *{{", whole, re.M)
            if not written: other.append(f"{path.name}: the head of {name} was not found"); return m[0]
            head = f"{written[1].rstrip()} {name}{written[2]};"; same = types(written[2]) == mine and order == sorted(order); here = m[2].strip()
            missing = "".join(f"struct {t}; " for t in sorted(set(re.findall(r"\b[A-Z]\w+", written[1] + " ".join(types(written[2]))))) if t in structs and not re.search(rf"\b{t}\b", text.replace(m[0], ""))); head = missing + head
            if same and name == m[3]: return hand_out(head, m.start())  # with the types it has where it is written
            if same and path.suffix == ".cpp" and not re.search(rf"\b{name}\b", text): renamed[m[3]] = name; return hand_out(head, m.start())
            if name == m[3] and order != sorted(order): other.append(f"{path.name}: {name} takes its arguments in another order here: two of one name would be mixed up"); return m[0]
            if len(types(written[2])) != len(types(m[4])): other.append(f"{path.name}: {m[3]} has {len(types(m[4]))} arguments, {name} {len(types(written[2]))}"); return m[0]
            kinds = sorted(t for t in set(re.findall(r"\b[A-Z]\w+", written[1] + " ".join(types(written[2])))) if t in structs)
            names = [re.sub(r"\s*\[\]$", "", x).split()[-1].strip("*&") if len(re.findall(r"\w+", x)) > 1 + x.strip().startswith("const") else f"a{i}" for i, x in enumerate(parts(m[4]))]
            heading = ", ".join(f"{t} {n}" for t, n in zip(types(m[4]), names)); begin = "".join(f"struct {t}; " for t in kinds)
            kind = f"{written[1].strip()} (*)({', '.join(types(written[2]))})"; first = hand_out(begin + head[len(missing):], m.start())
            return first + "\n" * bool(first) + f"inline {here} {m[3]}({heading}) {{ return Same<{here}>(static_cast<{kind}>(pvzre::{name}){''.join(', ' + names[i] for i in order)}); }}"  # another view of the same records
        renamed = {}; out_of = {}; before = text
        def hand_out(line, at):
            """A declaration belongs into the space where the function is written: out of a named space inside it."""
            inner = [n for n in re.finditer(r"^namespace (\w+) \{\n(?:.*\n)*?\}  // namespace \1\n", before, re.M) if n[1] != "pvzre" and n.start() < at < n.end()]
            if not inner: return line
            out_of.setdefault(inner[-1][1], []).append(line); return ""
        text = LINE.sub(settled, text)
        for space, lines in out_of.items(): text = text.replace(f"\nnamespace {space} {{\n", "\n" + "\n".join(lines) + f"\nnamespace {space} {{\n", 1)
        for old, name in renamed.items(): text = re.sub(rf"\b{old}\b", name, text)
        new = outside(text, known)
        if new != texts[path] and "--check" not in sys.argv: path.write_text(new, encoding="utf-8", newline="\n")
    print(f"{count} calls of the original lead to ours" + (" now" if "--check" not in sys.argv else " after settling")); print(f"{len(later)} more lead to functions in a space of their own or with other arguments: they go on through the original's address"); print(*other, sep="\n"); return bool(other)
if __name__ == "__main__": sys.exit(main())
