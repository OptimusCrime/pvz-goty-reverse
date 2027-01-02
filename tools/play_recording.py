#!/usr/bin/env python3
"""Plays recordings of the original back with the program of its own (docs/own_program.md): the checksums of all updates must be those of the recording.

  python tools/play_recording.py [name ...] [--show] [--real-time] [--limit=<seconds>] [--entries] [--look=<from>-<to>] [--pictures] [--log]
Without a name: all recordings in recordings/raw/ that the original itself has played back exactly (tools/play_made.py). Steam has to run and to say that the game is owned.
The window is on a desktop that is not shown; with --show it is on the screen. --entries names every entry that the game takes out of the recording, and who asked for it.
--look writes level, zombies, plants and mowers of these updates to recordings/raw/<name>.own.look; tools/looks.py compares it with another. PVZRE_OWN_BUILD chooses the build.
--pictures keeps what was drawn every 250 updates in analysis/drawn/<build>/<name>/ (tools/compare_pictures.py compares two builds); --log shows what the program wrote down.
"""
import pathlib, shutil, subprocess, sys, tempfile, time
import crash, own_dll
from emutest import ROOT
from hidden_desktop import Program
from session import NOTED, RAW, changed, copied, saves
from trace import align, compare, rows
PROGRAM = own_dll.OWN.with_name("pvz.exe")
LOOK = next((a.split("=")[1] for a in sys.argv if a.startswith("--look=")), "")  # updates whose records are wanted whole
PICTURES = ROOT / "analysis/drawn" / PROGRAM.parent.parent.parent.name
QUIET, NO_START = 60, 30  # seconds without a new update, and before a window with a message counts as the end

class Shown:
    """The same as Program, on the screen."""
    def __init__(self, command, folder): self.process = subprocess.Popen(list(map(str, command)), cwd=folder)
    def wait(self, seconds):
        try: return self.process.wait(seconds)
        except subprocess.TimeoutExpired: return None
    def windows(self): return []
    def end(self): self.process.kill()

def prepared(name, folder, fast):
    """Everything the program needs, in a folder of its own, so that no two games and no saves meet."""
    for file in ("pvz.exe", "pvz_game.dll"): shutil.copy(PROGRAM.with_name(file), folder)
    (folder / "pvz.txt").write_text("play trace" + " fast" * fast + " entries" * ("--entries" in sys.argv) + " look" * bool(LOOK) + " pictures" * ("--pictures" in sys.argv))
    if LOOK: (folder / "pvzre.range").write_text(LOOK.replace("-", " "))
    copied(RAW / f"{name}.cloud", folder / "pvzre.cloud"); copied(RAW / f"{name}.userdata", folder / "pvzre.play/userdata")
    for kind in NOTED:
        if (RAW / f"{name}.{kind}").exists(): shutil.copy(RAW / f"{name}.{kind}", folder / f"pvzre.{kind}")
    shutil.copy(RAW / f"{name}.dmo", folder / "recording.dmo")

def watched(program, trace, whole, limit):
    """Until it ends, has written as much as was recorded, stands still or asks something. Why it ended."""
    begin = grown = time.time(); size = 0
    while program.wait(1) is None:
        now = trace.stat().st_size if trace.exists() else 0
        if now != size: size, grown = now, time.time()
        if size > whole: return "all played"  # at the recording's end the game may go on by itself
        if time.time() - begin > limit: return f"not through after {limit:.0f} s"
        if time.time() - grown > (QUIET if size else NO_START):
            return "it says: " + " | ".join(f"{title}: {words}" for _, title, words in program.windows()) if size < whole else "all played"
    return f"ended with {program.wait(0)}"

def played(name, show, fast, limit):
    recorded = (RAW / f"{name}.recorded.trace").read_bytes()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as place:
        folder = pathlib.Path(place); prepared(name, folder, fast); trace = folder / "pvzre.trace"
        program = (Shown if show else Program)([folder / "pvz.exe", "-play", f"-demofile={folder / 'recording.dmo'}"], folder)
        try: why = watched(program, trace, len(recorded), limit)
        finally: program.end(); program.wait(10)
        log = (folder / "pvz.log").read_text(errors="replace").strip() if (folder / "pvz.log").exists() else "no log"; own = trace.read_bytes() if trace.exists() else b""
        if (folder / "pvzre.look").exists(): shutil.copy(folder / "pvzre.look", RAW / f"{name}.own.look")
        if (folder / "pvzre.pictures").exists(): kept = PICTURES / name; shutil.rmtree(kept, ignore_errors=True); shutil.copytree(folder / "pvzre.pictures", kept)
    for line in (l for l in log.splitlines() if l.startswith(("stopped: ", "entry: "))): print(crash.named(line, PROGRAM.with_name("pvz_game.map")))
    if "--log" in sys.argv: print(log)
    own = own[:len(own) // 48 * 48]
    if not own: return False, f"not one update ({why}; {log.splitlines()[-1]})"
    (RAW / f"{name}.own.trace").write_bytes(own); a, b = align(rows(recorded), rows(own)); different = compare(a, b)
    if different: return False, f"first difference in {different} ({why})"
    if not b or b[-1]["update"] < a[-1]["update"] - 5: return False, f"the same until update {b[-1]['update'] if b else 0:,} of {a[-1]['update']:,}, then no more ({why})"
    return True, f"{min(len(a), len(b)):,} updates, all the same"

def main():
    names = [a for a in sys.argv[1:] if not a.startswith("--")] or sorted(p.stem for p in RAW.glob("*.exact")); good = 0
    limit = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--limit=")), 600)
    if not names: print("no recordings: tools/play_made.py makes some"); return 1
    if "steam.exe" not in subprocess.run(["tasklist", "/fi", "imagename eq steam.exe"], capture_output=True, text=True, errors="replace").stdout.lower(): print("Steam is not running: start it and sign in, the program asks it whether the game is owned"); return 2
    for name in names:
        before = saves(); begin = time.time(); same, words = played(name, "--show" in sys.argv, "--real-time" not in sys.argv, limit); good += same
        print(f"{'ok  ' if same else 'FAIL'} {name}: {words}, {time.time() - begin:.0f} s" + (f"; YOUR OWN SAVES CHANGED: {changed(before)}" if changed(before) else ""), flush=True)
        if changed(before): break
    print(f"{good} of {len(names)} the same"); return good != len(names)
if __name__ == "__main__": sys.exit(main())
