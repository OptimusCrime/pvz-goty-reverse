#!/usr/bin/env python3
"""The program of its own playing by itself, without a recording, until it ends as a player would end it. Nothing is shown: it runs on a hidden desktop. Steam has to run.

  python tools/play_live.py [level:3 mode:18 menu:109 ...]      PVZRE_OWN_BUILD chooses the build, PVZRE_GUARD=1 watches its memory (docs/64bit_plan.md)

Recordings (play_recording.py) are stopped at their end; only here the program also takes itself apart. Nothing is compared: it must reach its last update and end without an error.
"""
import pathlib, shutil, sys, tempfile, time
import crash, own_dll
from hidden_desktop import Program
from session import changed, saves
PROGRAM = own_dll.OWN.with_name("pvz.exe"); UPDATES, LIMIT = 2500, 90
SOME = ("level:3", "level:35", "level:50", "mode:18", "mode:51", "mode:61", "menu:1", "menu:109")

def played(game):
    """What went wrong, or nothing."""
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as place:
        folder = pathlib.Path(place); [shutil.copy(PROGRAM.with_name(n), folder) for n in ("pvz.exe", "pvz_game.dll")]
        (folder / "pvz.txt").write_text("trace made"); (folder / "pvzre.made").write_text(f"{game.replace(':', ' ')} {UPDATES} 1")
        program = Program([folder / "pvz.exe"], folder); ended = program.wait(LIMIT); asks = [words for _, _, words in program.windows()] if ended is None else []; program.end(); program.wait(10)
        trace, log = folder / "pvzre.trace", folder / "pvz.log"; updates = trace.stat().st_size // 48 if trace.exists() else 0
        stops = [crash.named(line, PROGRAM.with_name("pvz_game.map")) for line in (log.read_text(errors="replace").splitlines() if log.exists() else []) if line.startswith("stopped: ")]
    if stops: return stops[0]
    if ended is None: return f"not at its end after {LIMIT} s, {updates} updates; it says: {asks}"
    if ended & 0xFFFFFFFF in range(0xC0000000, 0xC0001000): return f"ended with {ended & 0xFFFFFFFF:#x} after {updates} updates"  # an error of Windows; otherwise the original's own answer, an address
    return "" if updates >= UPDATES else f"only {updates} updates"

def main():
    good, games, before = True, [a for a in sys.argv[1:] if ":" in a] or SOME, saves()
    for game in games: wrong = played(game); good &= not wrong; print(f"{'FAIL' if wrong else 'ok  '} {game} {wrong}".rstrip(), flush=True)
    if changed(before): good = False; print("FAIL your own saves changed")
    return int(not good)
if __name__ == "__main__": sys.exit(main())
