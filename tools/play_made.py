#!/usr/bin/env python3
"""Whole levels and modes in the running game, played by nobody: a made-up player's recording of each (kept in recordings/raw/), then the same with our functions; all checksums must be equal.

  python tools/play_made.py [some] [--all] [--updates=9000] [--seed=1] [level:3 mode:18 menu:109 ...]
--all: also our functions that are not proven yet. The game's window opens and closes by itself; about a minute for each. PVZRE_BUILD chooses the build.
"""
import re, subprocess, sys, time
import session
GAMES = ["level:" + str(n) for n in (1, 2, 3, 5, 8, 10, 15, 18, 25, 28, 35, 38, 45, 48, 50)] + ["mode:" + str(n) for n in (1, 3, 5, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 30, 32, 35, 51, 53, 60, 61, 64, 70)] + ["menu:" + str(n) for n in (109, 107, 108, 111, 103)]
SOME = ["level:3", "level:15", "level:25", "level:45", "mode:18", "mode:24", "mode:51", "mode:61", "menu:109"]
def run(*words):
    """Once more if the game did not come up at all (or the one before was still open); a wrong playback is never tried again."""
    for _ in range(2):
        r = subprocess.run([sys.executable, "tools/session.py", *words, "--direct", "--fast", "--limit=150"], cwd=session.ROOT, capture_output=True, text=True, errors="replace")
        if "joined; waiting" in r.stdout: return r.stdout + r.stderr
        time.sleep(5)
    return r.stdout + r.stderr
def main():
    if "--help" in sys.argv: print(__doc__); return 0
    option = lambda n, usual: next((a.split("=")[1] for a in sys.argv if a.startswith(f"--{n}=")), usual); updates, seed = option("updates", "9000"), option("seed", "1"); good = 0
    games = [a for a in sys.argv[1:] if ":" in a] or (SOME if "some" in sys.argv else GAMES); more = ["--all"] if "--all" in sys.argv else []
    games = sorted(games, key=lambda g: g not in SOME)  # the most telling ones first
    for g in games:
        kind, number = g.split(":"); name = f"made-{kind}{number}-{updates}-{seed}"; begin = time.time(); said = ""
        exact = session.RAW / f"{name}.exact"  # there once the original itself has played the recording back without a difference; only then it can say anything about ours
        if not exact.exists():
            [p.unlink() for p in session.RAW.glob(name + ".*") if p.is_file()]; said = run("made", name, kind, number, updates, seed)
            if "recorded" not in said: print(f"FAIL {g}: no recording: {said.strip().splitlines()[-3:]}", flush=True); continue
            first = run("play", name, "original")
            if "all the same" not in first: print(f"FAIL {g}: the original itself: {[l for l in first.splitlines() if 'compared' in l or 'ended' in l] or first.strip().splitlines()[-3:]}", flush=True); continue
            exact.write_text("the original played it back without a difference\n")
        said += run("play", name, "ours", *more); line = next((l for l in said.splitlines() if l.startswith("ours:")), "      no result: " + " | ".join(said.strip().splitlines()[-4:])); same = "all the same" in line; count = re.search(r"replaced (\d+) of", said[said.rfind("replaced") - 1:]); good += same
        print(f"{'ok  ' if same else 'FAIL'} {g}: {line[6:]}; {count[1] if count else '?'} of our functions, {time.time() - begin:.0f} s" + (" SAVES CHANGED" if "CHANGED" in said else ""), flush=True)
    print(f"{good} of {len(games)} the same"); return good != len(games)
if __name__ == "__main__": sys.exit(main())
