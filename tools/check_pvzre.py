#!/usr/bin/env python3
"""Checks that pvzre.dll joins a process rightly, on a program of our own (src/pvzre_host): all functions led to ours, one of them called, the trace written, `original` leaves all as it is.

  python tools/check_pvzre.py
"""
import pathlib, re, shutil, struct, subprocess, sys, tempfile, time
from emutest import DLL, functions
from trace import FIELDS, rows
STAMP = int(re.search(r"kGameTimestamp\s*=\s*(0x[0-9A-Fa-f]+|\d+)", (pathlib.Path(__file__).resolve().parent.parent / "src/game_build.h").read_text())[1], 0)
SECOND = (1, 0, 1, 0)  # C++ asks for the last argument first: a channel, then the end
STANDS = ("WidgetManager_MouseMove", "DSoundInstance_IsPlaying", "DSoundManager_GetSoundInstance", "App_UpdateFrame", "SexyAppBase_DrawDirtyStuff", "SexyAppBase_GetLoadingThreadProgress")  # there the stand-in for the game has functions of its own
def main():
    if "popcapgame1.exe" in subprocess.run(["tasklist"], capture_output=True, text=True, errors="replace").stdout.lower(): print("the game is running: this check starts a stand-in of the same name and would join the game instead"); return 1
    good = True; total = len(functions())
    with tempfile.TemporaryDirectory() as folder:
        folder = pathlib.Path(folder); shutil.copy(DLL, folder); exe = bytearray((DLL.parent / "pvzre_host.exe").read_bytes()); struct.pack_into("<I", exe, struct.unpack_from("<I", exe, 0x3C)[0] + 8, STAMP); (folder / "host.exe").write_bytes(exe)
        for words, test in (("trace", lambda n, all_, worth: n == all_ and worth == 100), ("trace count", lambda n, all_, worth: n == all_ and worth == 100), ("original trace", lambda n, all_, worth: n == 0 and worth == -1)):
            (folder / "pvzre.txt").write_text("\n".join([*words.split(), *STANDS])); (folder / "pvzre.log").unlink(missing_ok=True); (folder / "pvzre.trace").unlink(missing_ok=True)
            p = subprocess.run([str(folder / "host.exe"), str(folder / "pvzre.dll")], capture_output=True, text=True, timeout=60); log = (folder / "pvzre.log").read_text().strip() if (folder / "pvzre.log").exists() else "no log"
            m = re.search(r"(\d+) of (\d+) replaced, worth (-?\d+), register kept 1", p.stdout); t = rows((folder / "pvzre.trace").read_bytes()) if (folder / "pvzre.trace").exists() else []
            ok = p.returncode == 0 and "moves 3,4 5,4\n" in p.stdout and bool(m) and test(*map(int, m.groups())) and [r["update"] for r in t] == list(range(1, 101)) and all(r["mode"] == 7 for r in t); drawn = (folder / "pvzre.drawn").read_bytes() if (folder / "pvzre.drawn").exists() else b""; ok &= struct.unpack(f"<{len(drawn) // 4}I", drawn) == tuple(i for i in range(1, 101) if i % 3); heard = (folder / "pvzre.heard").read_bytes() if (folder / "pvzre.heard").exists() else b""
            ok &= struct.unpack(f"<{len(heard) // 4}I", heard) == tuple(x for u in (1, 2) for q in range(4) for x in (u, q, 1 + SECOND[q])) and (folder / "pvzre.began").exists() and struct.unpack("<QII", (folder / "pvzre.began").read_bytes())[1] == 4711 and (folder / "pvzre.loading").exists() and (folder / "pvzre.loading").read_bytes() == struct.pack("<IId", 2, 0, .25) and "sounds 00 00 00 00, loading 0.25 0.25 0.25, others 0" in p.stdout; good &= ok
            print(f"{'ok  ' if ok else 'FAIL'} {words}: {re.sub(r'[0-9]+ of [0-9]+ replaced', 'all replaced' if m and m[1] == m[2] else 'none replaced' if m and m[1] == '0' else 'SOME replaced', (p.stdout.strip().splitlines() or ['it said nothing'])[-1])}; {len(t)} updates noted" + ("" if ok else f"; code {p.returncode}, {log}"))
        shutil.copy(DLL.parent / "launcher.exe", folder); (folder / "popcapgame1.exe").write_bytes(exe)
        for early, name in ((60, "held at its start"), (0, "as fast as it can")):
            (folder / "pvzre.cloud").mkdir(exist_ok=True); (folder / "pvzre.cloud/old.dat").write_bytes(b"xyz"); (folder / "pvzre.txt").write_text("original\ntrace\nplay"); (folder / "pvzre.draws").write_bytes(struct.pack("<5I", 2, 3, 3, 5, 6)); (folder / "pvzre.progress").write_bytes(struct.pack("<IIdIId", 1, 0, .5, 9, 0, .75)); (folder / "pvzre.clock").write_bytes(struct.pack("<QII", 1000000, 4712, 0)); (folder / "pvzre.sounds").write_bytes(struct.pack("<6I", 1, 2 + SECOND.index(0), 1, 2, SECOND.index(1), 2)); (folder / "pvzre.log").unlink(missing_ok=True); joiner = subprocess.Popen([str(folder / "launcher.exe"), "--ours", "--play", "--wait", "15"], stdout=subprocess.PIPE, text=True); time.sleep(.3)
            game = subprocess.Popen([str(folder / "popcapgame1.exe"), "-", str(early)], stdout=subprocess.PIPE, text=True); said = game.communicate(timeout=30)[0].strip(); joined = joiner.communicate(timeout=30)[0].strip(); log = (folder / "pvzre.log").read_text().strip() if (folder / "pvzre.log").exists() else "no log"
            world = "cloud 1 3 xyz, then 2 1 5 0, first new.dat 5, room 1, stats 0, folder 1, written 0 1, erased 1, window 4321"; ok = said.splitlines() == ["loaded 1 before the start, 1 in all, answer 1, seed 77 77", world, "pictures 2 3 3 5", "time 1600000 4712", "sounds 11 01 10 11, loading 0.50 0.50 0.50, others 0"] and "play: recording loaded" in log; good &= ok or not early
            print(f"{'ok  ' if ok else 'FAIL' if early else 'note'} play, {name}: {said}" + ("" if ok else f"; {joined}; {log}"))
    return not good
if __name__ == "__main__": sys.exit(main())
