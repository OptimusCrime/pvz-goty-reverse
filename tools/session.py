#!/usr/bin/env python3
"""Records a session of the game and plays it back, with the original's functions or with ours (docs/replaying.md). The game is started through Steam, as always.

  python tools/session.py record <name>            you play; the original records itself, pvzre.dll only writes checksums
  python tools/session.py play <name> original     plays it back without us: must be the same as when it was recorded
  python tools/session.py play <name> ours         plays it back with our proven functions in place (re/verified.csv); --all also with the others
  python tools/session.py again <name> <new>       plays it back with this computer's own drawing, sounds and clock and notes those: a new recording without anybody playing,
                                                  to check that playing back <new> gives exactly the same (after a while the clicks no longer fit the game; that does not matter)
  python tools/session.py made <name> level|mode|menu <number> [updates] [seed]
                                                  a made-up player plays while the original records itself, with a player of its own (your saves and settings are not touched)
  python tools/session.py compare <name>           where the runs part (also done after each playing back)
Add --direct to hand the options to steam.exe itself instead of a steam:// address: that does without Steam's question (tried: nobody has to be there).
Add --fast to play back up to 20 times as fast.
Add --look=<from>-<to> to keep level, zombies, plants and mowers of these updates whole (tools/looks.py compares two such files).
Add --without=<file> to leave out the functions named in it, --limit=<seconds> to end a game that does not come to its end.
Everything goes to recordings/raw/, which git ignores: a recording holds your player's name and saves.
"""
import csv, ctypes, struct, pathlib, shutil, subprocess, sys, time, urllib.parse, os, winreg
from recording import Recording, full_screen, in_window
from trace import align, compare, rows
LOOK = next((a.partition("=")[2] or "now and then" for a in sys.argv if a.startswith("--look")), "")  # write level, zombies, plants and mowers whole: every 300th update, and these
ROOT = pathlib.Path(__file__).resolve().parent.parent; RAW = ROOT / "recordings/raw"; BIN = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86") / "bin/Release"; APP = 3590
def url(*options): return f"steam://run/{APP}//{urllib.parse.quote(' '.join(options))}/"
def begin(options):
    """Through Steam, which starts the game's own wrapper with its licence check, either way."""
    if "--direct" not in sys.argv: return os.startfile(url(*options))
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as key: steam = winreg.QueryValueEx(key, "SteamExe")[0]
    subprocess.Popen([steam, "-applaunch", str(APP), *options])
class Entry(ctypes.Structure): _fields_ = [("size", ctypes.c_uint32), ("usage", ctypes.c_uint32), ("pid", ctypes.c_uint32), ("heap", ctypes.c_size_t), ("module", ctypes.c_uint32), ("threads", ctypes.c_uint32), ("parent", ctypes.c_uint32), ("priority", ctypes.c_long), ("flags", ctypes.c_uint32), ("name", ctypes.c_wchar * 260)]
def programs():
    """Id and name of all that runs. Asked of Windows directly: tasklist took up to 40 s while the tests kept the computer busy."""
    k = ctypes.windll.kernel32; k.CreateToolhelp32Snapshot.restype = ctypes.c_void_p; h = ctypes.c_void_p(k.CreateToolhelp32Snapshot(2, 0)); e = Entry(size=ctypes.sizeof(Entry)); found = {}
    more = k.Process32FirstW(h, ctypes.byref(e))
    while more: found[e.pid] = e.name.lower(); more = k.Process32NextW(h, ctypes.byref(e))
    k.CloseHandle(h); return found
def moved(source, to):
    """The program is gone a moment before Windows lets go of its files."""
    for turn in range(40):
        try: return shutil.move(source, to)
        except PermissionError:
            if turn == 39: raise
            time.sleep(.25)
def still_runs():
    """Does Steam count the game as running? It notes the end a moment after the program is gone; a start before that brings up its "already running" box, which waits for somebody."""
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, rf"Software\Valve\Steam\Apps\{APP}") as key: noted = winreg.QueryValueEx(key, "Running")[0]
    except OSError: noted = 0
    return bool(noted) or bool({"plantsvszombies.exe", "popcapgame1.exe"} & set(programs().values()))
def closed(seconds=180):
    """Waits until the game before is really over, twice in a row; nothing is ended here."""
    quiet = 0; end = time.time() + seconds
    while quiet < 2 and time.time() < end: quiet = 0 if still_runs() else quiet + 1; time.sleep(1)
    return quiet >= 2
def run(options, words, trace):
    """Starts the game with these options, joins it and waits for its end."""
    if not closed(): print("the game is still running, so no other can be started: close it first"); return False
    RAW.mkdir(parents=True, exist_ok=True); (BIN / "pvzre.txt").write_text("\n".join(words)); [(BIN / n).unlink(missing_ok=True) for n in ("pvzre.log", "pvzre.trace", "pvzre.counts", "pvzre.look", "pvzre.range", *NOTED.values())]
    if "-" in LOOK: (BIN / "pvzre.range").write_text(LOOK.replace("-", " "))
    print("Steam may ask whether to start the game with these options: allow it.", flush=True); joiner = subprocess.Popen([str(BIN / "launcher.exe"), "--ours", *(["--play"] if {"play", "made"} & set(words) else []), "--wait", "180"], stdout=subprocess.PIPE, text=True); time.sleep(1); begin(options)
    said = joiner.communicate()[0].strip(); print(said)
    if joiner.returncode: return False
    pid = int(next(l for l in said.splitlines() if l.startswith("game process")).split()[-1]); print("joined; waiting for the end of the game", flush=True)
    limit = next((float(a[8:]) for a in sys.argv if a.startswith("--limit=")), 1e9); since = time.time(); trace_now = BIN / "pvzre.trace"; size, still = 0, time.time()
    first = trace.with_name(trace.name.split(".")[0] + ".recorded.trace"); whole = first.stat().st_size if first.exists() else 0
    while pid in programs():
        time.sleep(1); now = trace_now.stat().st_size if trace_now.exists() else 0
        if now != size: size, still = now, time.time()
        if "play" in words and size and "--direct" in sys.argv and (time.time() - still > (10 if now >= .9 * whole else 60) or whole and now > whole + 48 * 300): subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True); time.sleep(3); break  # at the recording's end the game may go on by itself, or show its error box
        if time.time() - since > limit: subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True); print(f"ended after {limit:.0f} s: the game did not come to its end"); since = 1e18; time.sleep(3)
    print((BIN / "pvzre.log").read_text().strip() if (BIN / "pvzre.log").exists() else "the DLL wrote nothing"); 
    if (BIN / "pvzre.trace").exists(): moved(BIN / "pvzre.trace", trace)
    if LOOK and (BIN / "pvzre.look").exists(): moved(BIN / "pvzre.look", trace.with_suffix(".look"))
    return True
def steam_cloud():
    """Steam's folder with the game's cloud files of whoever is signed in; None if there is none."""
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as key: steam = pathlib.Path(winreg.QueryValueEx(key, "SteamPath")[0])
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam\ActiveProcess") as key: user = winreg.QueryValueEx(key, "ActiveUser")[0]
    folder = steam / f"userdata/{user}/{APP}/remote"; return folder if user and folder.is_dir() else None
USERDATA = pathlib.Path(os.environ["ProgramData"]) / "Steam/PlantsVsZombies/userdata"
def copied(source, to):
    """A copy of the files in this folder; empty if it is not there."""
    if to.exists(): shutil.rmtree(to)
    to.mkdir(parents=True); files = [p for p in source.iterdir() if p.is_file()] if source and source.is_dir() else []; [shutil.copy2(p, to) for p in files]; return len(files)
def changed(before): now = saves(); return sorted({pathlib.PureWindowsPath(k).name for k in before.keys() | now.keys() if before.get(k) != now.get(k)})
def settings():
    """The game's values in the registry, without what Steam's wrapper notes at every start."""
    try: key = winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\SteamPopCap\PlantsVsZombies")
    except FileNotFoundError: return {}
    with key: return {"registry " + n: v for n, v, _ in (winreg.EnumValue(key, i) for i in range(winreg.QueryInfoKey(key)[1])) if n not in ("LastGamePID", "LastGameExecuted", "RegExData", "LastVerCheckQueryTime")}
def saves(): return settings() | {str(p): (p.stat().st_size, p.stat().st_mtime_ns) for d in (steam_cloud(), USERDATA, USERDATA.with_name("userdata_backup")) if d and d.is_dir() for p in d.iterdir()}
def compared(name):  # a game that stops early is not the same, however equal it was until then
    first = RAW / f"{name}.recorded.trace"; good = True
    for other in ("original", "ours"):
        path = RAW / f"{name}.{other}.trace"
        if not path.exists() or not first.exists(): continue
        a, b = align(rows(first.read_bytes()), rows(path.read_bytes())); d = compare(a, b); short = bool(a) and (not b or b[-1]["update"] < a[-1]["update"] - 5); good &= not d and bool(a) and not short
        print(f"{other}: {min(len(a), len(b)):,} updates compared, " + (f"first difference in {d}" if d else f"equal so far, but it STOPPED EARLY, {a[-1]['update'] - (b[-1]['update'] if b else 0):,} updates before the end" if short else "all the same" if a else "nothing to compare"))
    return good
def unproven(): return [] if "--all" in sys.argv else [r["name"] for r in csv.DictReader(open(ROOT / "re/verified.csv", encoding="utf-8")) if r["ok"] != "1"]
def left_out(): return unproven() + [w for a in sys.argv if a.startswith("--without=") for w in pathlib.Path(a[10:]).read_text().split()]
def made_files(kind, number):
    """users.dat and user1.dat (re/user_file.md) of a player "Made": in this level of the first adventure, or through with it and all modes open."""
    done = kind != "level"; records = [0] * 100; marks = [0] * 21
    if done: records = [int(0 < m < 71 and m != number) for m in range(1, 101)]; marks[(0x34C - 0x32C) // 4] = marks[(0x350 - 0x32C) // 4] = marks[(0x364 - 0x32C) // 4] = 1
    return {"users.dat": struct.pack("<IHH4sII", 14, 1, 4, b"Made", 1, 1), "user1.dat": struct.pack("<I3i100i80i21i", 12, 30 if done else number, 500, int(done), *records, *[0] * 80, *marks) + bytes(42 + 1) + struct.pack("<i", 0) + bytes(21)}
NOTED = {"draws": "pvzre.drawn", "sounds": "pvzre.heard", "clock": "pvzre.began", "progress": "pvzre.loading"}  # after which updates a picture was drawn, when a sound had ended, the time of day at the first update
def keep_noted(name): [shutil.move(BIN / file, RAW / f"{name}.{n}") for n, file in NOTED.items() if (BIN / file).exists()]
def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("record", "play", "compare", "again", "made"): print(__doc__); return 2
    what, name = sys.argv[1:3]; file = RAW / f"{name}.dmo"
    if what == "compare": return not compared(name)
    if " " in str(file): print("the folder's path must not have blanks"); return 2
    if what == "made":
        plan = [a for a in sys.argv[3:] if not a.startswith("--")]
        if len(plan) < 2 or plan[0] not in ("level", "mode", "menu") or file.exists(): print("made <name> level|mode|menu <number> [updates] [seed], with a name that is free"); return 2
        kind, number, updates, seed = (*plan, *("12000", "1")[len(plan) - 2:])[:4]; cloud = RAW / f"{name}.cloud"; copied(None, cloud); copied(None, RAW / f"{name}.userdata"); [(cloud / n).write_bytes(d) for n, d in made_files(kind, int(number)).items()]
        copied(cloud, BIN / "pvzre.cloud"); shutil.rmtree(BIN / "pvzre.play", ignore_errors=True); [p.write_text(f"{kind} {number} {updates} {seed}") for p in (BIN / "pvzre.made", RAW / f"{name}.made")]; before = saves()
        good = run(["-record", f"-demofile={file}"], ["original", "trace", "made"] + ["look"] * bool(LOOK) + ["fast"] * ("--fast" in sys.argv), RAW / f"{name}.recorded.trace"); keep_noted(name); print("your own saves: " + (f"CHANGED: {changed(before)}; this should not happen, please tell" if changed(before) else "untouched"))
        if not good or not file.exists(): print("the game wrote no recording"); return 1
        r = Recording(file.read_bytes()); print(f"recorded {r.updates / 100:.0f} s, {sum(1 for _ in r.commands())} commands"); return 0
    if what == "record":
        if file.exists(): print(f"{file} is there already: take another name"); return 2
        if not steam_cloud(): print("note: Steam has no cloud files for this game, or nobody is signed in")
        print(f"saves at the start: {copied(steam_cloud(), RAW / f'{name}.cloud')} in the cloud, {copied(USERDATA, RAW / f'{name}.userdata')} on disk")  # what the recording does not hold (docs/replaying.md)
        if not run(["-record", f"-demofile={file}"], ["original", "trace"], RAW / f"{name}.recorded.trace"): return 1
        keep_noted(name)
        if not file.exists(): print("the game wrote no recording"); return 1
        r = Recording(file.read_bytes()); print(f"recorded {r.updates / 100:.0f} s, {sum(1 for _ in r.commands())} commands"); return 0
    if what == "again":
        new = sys.argv[3] if len(sys.argv) > 3 and not sys.argv[3].startswith("--") else ""
        if not new or not file.exists() or (RAW / f"{new}.dmo").exists(): print("again <name> <new>: a recording there is, and a name that is free"); return 2
        shutil.copy(file, RAW / f"{new}.dmo"); [shutil.copy(p, RAW / f"{new}.made") for p in [RAW / f"{name}.made"] if p.exists()]; [copied(RAW / f"{name}.{d}", RAW / f"{new}.{d}") for d in ("cloud", "userdata")]; name, file = new, RAW / f"{new}.dmo"
    mode = "original" if what == "again" else next((a for a in sys.argv[3:] if not a.startswith("--")), "ours")
    if mode not in ("ours", "original") or not file.exists(): print("play <name> ours|original, after recording it"); return 2
    data = file.read_bytes()
    if full_screen(Recording(data)) and not (RAW / f"{name}.made").exists():  # played back in a window always: the mouse has to fit that
        ctypes.windll.user32.SetProcessDPIAware(); screen = [ctypes.windll.user32.GetSystemMetrics(i) for i in (0, 1)]; file = RAW / f"{name}.window.dmo"; file.write_bytes(in_window(data, *screen)); print(f"recorded in full screen ({screen[0]} x {screen[1]}): mouse fitted to the window")
    if not (RAW / f"{name}.cloud").exists(): print("no copy of the cloud from the start of this recording: taken as empty")
    copied(RAW / f"{name}.cloud", BIN / "pvzre.cloud"); play = BIN / "pvzre.play"; shutil.rmtree(play, ignore_errors=True); copied(RAW / f"{name}.userdata", play / "userdata"); before = saves(); [(BIN / f"pvzre.{n}").unlink(missing_ok=True) for n in NOTED]
    for n in NOTED:
        if (RAW / f"{name}.{n}").exists(): shutil.copy(RAW / f"{name}.{n}", BIN / f"pvzre.{n}")
    done = run(["-play", f"-demofile={file}"], ["play", "trace"] + ["again"] * (what == "again") + ["fast"] * ("--fast" in sys.argv) + ["count"] * (mode == "ours") + ["look"] * bool(LOOK) + ["original"] * (mode == "original") + left_out(), RAW / f"{name}.{'recorded' if what == 'again' else mode}.trace")
    if what == "again": keep_noted(name)
    if (BIN / "pvzre.counts").exists(): moved(BIN / "pvzre.counts", RAW / f"{name}.counts")  # how often each of our functions was called
    print("your own saves: " + (f"CHANGED while playing back: {changed(before)}; this should not happen, please tell" if changed(before) else "untouched"))
    return not (done and compared(name))
if __name__ == "__main__": sys.exit(main())
