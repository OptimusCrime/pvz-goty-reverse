#!/usr/bin/env python3
"""The program of its own (docs/own_program.md), as far as it can be checked without playing. Nothing is shown: it runs on a hidden desktop.

  python tools/check_own_program.py     after `python tools/build.py pvz`; PVZRE_OWN_BUILD chooses the build
"""
import re, subprocess, sys, time
import own_dll
from emutest import ROOT, SOURCES, functions
from hidden_desktop import Program
PROGRAM, COPY = own_dll.OWN.with_name("pvz.exe"), ROOT / "Plants Vs Zombies"
LEFT = {"framework/app/program_page.cpp"}  # a page for the browser, written with the original's streams: no direct call of it is known

def prepares():
    """It reads the player's copy, connects Windows' functions and builds the global objects; another file it refuses."""
    return Program([PROGRAM, "--prepare", COPY]).wait(60) == 0 and Program([PROGRAM, "--prepare", ROOT]).wait(60) == 1
def unknown_places():
    """Places of the original's code that our sources name and that lead nowhere in this program."""
    known = set(functions()) | set(own_dll.empty_places()); out = []
    shared = {SOURCES / h for h in (*own_dll.HEADERS, "framework/misc/number_style.h", "game/app/trial.h")}
    for path in sorted(p for p in SOURCES.rglob("*.*") if p.suffix in (".cpp", ".h") and p not in shared and p.name != "dllmain.cpp" and "replay" not in p.parts and p.relative_to(SOURCES).as_posix() not in LEFT):
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            words = re.sub(r"PLACE_OF\(0x\w+", "", line.split("//")[0])
            if re.match(r"\s*REPLACE", words) or "SmallFont<" in words: continue  # SmallFont hands its place to PLACE_OF
            out += [f"{path.relative_to(SOURCES).as_posix()}:{number} {a}" for a in re.findall(r"\b0x[4-6][0-9A-Fa-f]{5}\b", words) if own_dll.CODE <= int(a, 16) < own_dll.CODE_END and int(a, 16) not in known]
    return out
def refuses_without_steam():
    """What it says when Steam is not running; None if Steam is running, for then it would play."""
    if "steam.exe" in subprocess.run(["tasklist", "/fi", "imagename eq steam.exe"], capture_output=True, text=True, errors="replace").stdout.lower(): return None
    program = Program([PROGRAM])
    try:
        for _ in range(100):
            if windows := program.windows(): break
            time.sleep(.1)
        for window, *_ in windows: program.close(window)
        return " ".join(w[2] for w in windows), program.wait(10)
    finally: program.end()

def main():
    good = True
    def tell(ok, words): nonlocal good; good &= ok; print(f"{'ok  ' if ok else 'FAIL'} {words}")
    tell(prepares(), "reads the player's copy; refuses a folder without one")
    places = unknown_places(); tell(not places, f"places of the original's code without a function of ours: {', '.join(places) or 'none'}")
    answer = refuses_without_steam()
    if answer is None: print("note Steam is running, so how it refuses without Steam is not checked")
    else: tell("Steam is not running" in answer[0] and answer[1] == 1, f"without Steam it says: {answer[0]!r}, and ends with {answer[1]}")
    return not good
if __name__ == "__main__": sys.exit(main())
