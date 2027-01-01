#!/usr/bin/env python3
"""Names the places in a line "stopped: ..." that pvz.exe writes to pvz.log when it fails (src/own_program/crash_log.cpp).

  python tools/crash.py [pvz.log]     without a file: the one beside the build; PVZRE_OWN_BUILD chooses the build
The stack is read word by word, so some of its places are left over from calls that had ended.
"""
import bisect, pathlib, re, sys

def places(linker_map):
    """Start and name of every function in the linker's map, as distances from the DLL's start."""
    lines = linker_map.read_text(errors="replace").splitlines(); base = next(int(l.split()[-1], 16) for l in lines if "Preferred load address" in l)
    return sorted((int(m[2], 16) - base, m[1]) for l in lines if (m := re.match(r"\s*0001:\w+\s+(\S+)\s+([0-9a-f]{8,16})\s", l)))
def readable(name): return name if not name.startswith("?") else "::".join(reversed([p for p in name.lstrip("?").split("@@")[0].split("@") if p not in ("pvzre",) and not p.startswith("?")]))
def name_of(known, at): i = bisect.bisect(known, at, key=lambda k: k[0]) - 1; return f"{at:X}" if i < 0 else f"{readable(known[i][1])}+{at - known[i][0]:x}"
def named(line, linker_map):
    known = places(linker_map)
    def name(at): return name_of(known, at)
    head, _, stack = line.partition("; stack"); head = re.sub(r"at our ([0-9A-F]+)", lambda m: f"in {name(int(m[1], 16))}", head)
    return "\n".join([head, *(f"    {name(int(w, 16))}" for w in stack.split())])

def main():
    import own_dll
    log = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else own_dll.OWN.with_name("pvz.log")
    if not log.exists(): print(f"no {log}"); return 1
    for line in log.read_text(errors="replace").splitlines():
        if line.startswith("stopped: "): print(named(line, own_dll.OWN.with_name("pvz_game.map")))
    return 0
if __name__ == "__main__": sys.exit(main())
