#!/usr/bin/env python3
"""The program of its own (docs/own_program.md), as far as it can be checked without playing. Nothing is shown: it runs on a hidden desktop.

  python tools/check_own_program.py     after `python tools/build.py pvz`; PVZRE_OWN_BUILD chooses the build
"""
import pathlib, re, shutil, subprocess, sys, tempfile, time
import pefile
import own_dll
from emutest import ROOT, SOURCES, functions
from hidden_desktop import Program
PROGRAM, COPY = own_dll.OWN.with_name("pvz.exe"), ROOT / "Plants Vs Zombies"

def prepares():
    """It reads the player's copy, connects Windows' functions, builds the global objects, and Windows finds the game's icon and pointer in it; another file it refuses."""
    return Program([PROGRAM, "--prepare", COPY]).wait(60) == 0 and Program([PROGRAM, "--prepare", ROOT]).wait(60) == 1
def same_to_windows():
    """What Windows reads of a program before it treats its windows one way or another: the version it is made for, and who looks after the size of the screen's points. As in the original, or what differs."""
    def told(pe):
        pages = [pe.get_data(l.data.struct.OffsetToData, l.data.struct.Size) for kind in pe.DIRECTORY_ENTRY_RESOURCE.entries if kind.id == 24 for e in kind.directory.entries for l in e.directory.entries]  # 24: manifest
        return pe.OPTIONAL_HEADER.MajorSubsystemVersion, any(re.search(rb"<(\w+:)?dpiAware[^>]*>true<", page) for page in pages)
    return told(pefile.PE(str(PROGRAM))), told(pefile.PE(str(ROOT / "analysis/game_image.bin")))
def joins_sessions():
    """Recording, playing back and the made-up player find all the places where they step in (replay/session.h). What went wrong, or nothing. In a folder of its own."""
    wrong = []
    for words, files, expected in (("trace", {}, ""), ("play trace", {}, "a data folder of its own"), ("trace made", {"pvzre.made": "level 1 100 1"}, "a data folder of its own"), ("made", {}, "what shall be played?")):
        with tempfile.TemporaryDirectory() as folder:
            folder = pathlib.Path(folder); [shutil.copy(PROGRAM.with_name(n), folder) for n in ("pvz.exe", "pvz_game.dll")]
            [(folder / n).write_text(t) for n, t in {"pvz.txt": words, **files}.items()]
            code = Program([folder / "pvz.exe", "--prepare", COPY]).wait(60); log = (folder / "pvz.log").read_text() if (folder / "pvz.log").exists() else ""
            if code != (1 if words == "made" else 0) or expected not in log: wrong.append(f"{words}: ended with {code}, {log.strip() or 'no log'}")
    return wrong
def unknown_places():
    """Places of the original's code that our sources name and that lead nowhere in this program."""
    known = set(functions()) | set(own_dll.empty_places()); out = []
    shared = {SOURCES / h for h in (*own_dll.HEADERS, "framework/misc/number_style.h", "framework/app/page_files.h", "game/app/trial.h")}
    for path in sorted(p for p in SOURCES.rglob("*.*") if p.suffix in (".cpp", ".h") and p not in shared and p.name != "dllmain.cpp" and "replay" not in p.parts):
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            words = re.sub(r"PLACE_OF\(0x\w+", "", line.split("//")[0])
            if re.match(r"\s*REPLACE", words) or "SmallFont<" in words: continue  # SmallFont hands its place to PLACE_OF
            out += [f"{path.relative_to(SOURCES).as_posix()}:{number} {a}" for a in re.findall(r"\b0x[4-6][0-9A-Fa-f]{5}\b", words) if own_dll.CODE <= int(a, 16) < own_dll.CODE_END and int(a, 16) not in known]
    return out
def casts_around_the_header():
    """Places of the original's data that our sources make an address of by themselves, past game_data.h and game_text.h. (Places of functions are another matter: unknown_places.)"""
    found = []
    for path in sorted(p for p in SOURCES.rglob("*.*") if p.suffix in (".cpp", ".h") and p.name not in ("game_data.h", "game_text.h") and "replay" not in p.parts):
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            found += [f"{path.relative_to(SOURCES).as_posix()}:{number} {a}" for a in re.findall(r"reinterpret_cast<(?:[^<>]|<[^<>]*>)*>\((0x[0-9A-Fa-f]{6})\)", line.split("//")[0]) if own_dll.CODE_END <= int(a, 16) < 0x81E000]
    return found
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
    ours, original = same_to_windows(); tell(ours == original, f"Windows treats its window as the original's: version {ours[0]}, looks after the screen's size itself: {ours[1]}" + ("" if ours == original else f"; the original {original}"))
    wrong = joins_sessions(); tell(not wrong, f"records, plays back and lets a made-up player in: {'; '.join(wrong) or 'every hook finds its place'}")
    places = unknown_places(); tell(not places, f"places of the original's code without a function of ours: {', '.join(places) or 'none'}")
    around = casts_around_the_header(); tell(not around, f"places of its data that do not go through game_data.h: {', '.join(around) or 'none'}")
    answer = refuses_without_steam()
    if answer is None: print("note Steam is running, so how it refuses without Steam is not checked")
    else: tell("Steam is not running" in answer[0] and answer[1] == 1, f"without Steam it says: {answer[0]!r}, and ends with {answer[1]}")
    return not good
if __name__ == "__main__": sys.exit(main())
