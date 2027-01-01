#!/usr/bin/env python3
"""How far is our code from 64 bits? A 64-bit compiler reads every source of the program of its own (nothing is built); its complaints, sorted by kind and by folder (docs/own_program.md, step 7).

  python tools/wide.py [part of a file name ...] [--show kind]     --show C2338: every place with this number (all: every place). PVZRE_JOBS: how many compilers at once (4)
"""
import collections, glob, os, pathlib, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
ROOT = pathlib.Path(__file__).resolve().parent.parent; SOURCES = ROOT / "src/pvzre"
# Warnings about numbers that lose half of an address or gain one, which are only hints at /W4.
CUTS = ("4302", "4311", "4312", "4244", "4267", "4319")
def compiler():
    """Visual Studio's variables for a 64-bit build."""
    place = sorted(glob.glob("C:/Program Files/Microsoft Visual Studio/*/*/VC/Auxiliary/Build/vcvars64.bat"))[-1]
    told = subprocess.run(f'"{place}" >nul && set', shell=True, capture_output=True, text=True, errors="replace").stdout
    return dict(line.split("=", 1) for line in told.splitlines() if "=" in line)
def read(path, room):
    command = ["cl", "/nologo", "/Zs", "/std:c++20", "/EHsc", "/permissive-", "/W3", "/wd4201", "/wd4324", *(f"/w1{n}" for n in CUTS), "/DPVZRE_OWN_PROGRAM", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", f"/I{ROOT / 'src'}", f"/I{SOURCES}", str(path)]
    told = subprocess.run(command, cwd=room, env=ENVIRONMENT, capture_output=True, text=True, errors="replace", shell=False).stdout
    return path, set(re.findall(r"^(.+?)\((\d+)(?:,\d+)?\): (?:fatal )?(?:error|warning) (C\d+): (.*)$", told, re.M))
def main():
    global ENVIRONMENT
    words = sys.argv[1:]; show = words.pop(words.index("--show") + 1) if "--show" in words else None; parts = [w for w in words if not w.startswith("--")]
    ENVIRONMENT = compiler(); os.environ["PATH"] = ENVIRONMENT.get("PATH") or ENVIRONMENT.get("Path")
    paths = [p for p in sorted(SOURCES.rglob("*.cpp")) if "replay" not in p.parts and p.name != "dllmain.cpp" and (not parts or any(w in p.relative_to(SOURCES).as_posix() for w in parts))]
    places, clean = {}, []  # a header's complaint comes with every source that reads it, and counts once
    with tempfile.TemporaryDirectory() as room, ThreadPoolExecutor(int(os.environ.get("PVZRE_JOBS", 4))) as pool:
        for path, found in pool.map(lambda p: read(p, room), paths):
            if not found: clean.append(path)
            for file, line, number, words_ in found: places.setdefault((file, int(line), number), words_)
    near = lambda file: pathlib.Path(file).resolve().relative_to(SOURCES).as_posix() if str(SOURCES).lower() in str(pathlib.Path(file).resolve()).lower() else file
    kinds = collections.Counter(number for _, _, number in places); examples = {number: words_ for (_, _, number), words_ in places.items()}
    print(f"{len(clean)} of {len(paths)} sources without a complaint; {len(places)} places in the others")
    for number, count in kinds.most_common(): print(f"{count:6} {number}  {examples[number][:150]}")
    for folder, count in collections.Counter("/".join(near(f).split("/")[:2]) for f, _, _ in places).most_common(25): print(f"{count:6} {folder}")
    if show: print("\n".join(f"{near(f)}:{n} {k} {w[:200]}" for (f, n, k), w in sorted(places.items()) if show in (k, "all")))
    return 0
if __name__ == "__main__": sys.exit(main())
