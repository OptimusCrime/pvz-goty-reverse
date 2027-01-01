#!/usr/bin/env python3
"""Run every check. Those with a verdict of their own must end with 0; what the *_rules tools print must equal the copy in re/runs/.

  python tools/check_all.py             all (the slow ones last)
  python tools/check_all.py --quick     without the slow ones
  python tools/check_all.py <tool ...>  only what these *_rules, ways_* and audit_* tools print
  python tools/check_all.py --store [tool ...]   renew the copies in re/runs/ (look at the difference before committing)
"""
import difflib, os, pathlib, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
ROOT = pathlib.Path(__file__).resolve().parent.parent; RUNS = ROOT / "re/runs"
VERDICT = ["guard.py", "recording.py --test", "trace.py --test", "check_pvzre.py", "check_play_start.py", "check_playing.py", "inventory.py check", "check_notes.py", "check_observer.py", "watch.py --test", "compiled.py check", "check_waves.py", "check_emulated.py", "check_saved_level.py", "check_globals.py", "check_library.py 300", "check_own_program.py", "check_calls.py", "check_tables.py", "check_places.py"]
SLOW = [["follow.py --test", "reanim.py check"], ["check_follow_live.py"], ["check_levels.py"], ["play_both.py some"], ["emutest.py"]]  # side by side only within a group: the second needs steady timing, the third 14 processes
PRINTED = ["animation_rules", "app_rules", "board_rules", "container_rules", "credits_rules", "draw_rules", "framework_rules", "framework_small_rules", "base_rules", "blit_rules", "garden_rules", "input_rules", "minigame_rules", "more_rules", "object_rules", "pixel_rules", "plant_rules", "audit_levels", "audit_fight", "audit_rest", "audit_framework", "audit_board", "audit_drawing", "audit_units", "audit_rules", "ways_texts", "ways_effects", "ways_animation", "ways_app", "ways_saved", "ways_drawing", "ways_plants", "tree_rules", "ways_user", "ways_board", "pictures", "ways_lists", "ways_scenes", "ways_screens", "ways_film", "ways_play", "ways_fight", "ways_loading", "ways_journey", "ways_play2", "ways_fight2", "ways_zombies", "library_rules", "screen_rules", "small_rules", "state_rules", "texture_rules", "zombie_rules"]
LONG = ("blit_rules", "library_rules", "minigame_rules", "zombie_rules", "pixel_rules", "object_rules")  # started first
KNOWN = {"reanim.py check": "142 files identical, 4,382,191 values compared, 2 with differences"}  # the two are the original files' own: re/file_formats.md

def run(command):
    start = time.time(); p = subprocess.run([sys.executable, *("tools/" + command).split()], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", env={**os.environ, "PYTHONIOENCODING": "utf-8"})
    return command, p.returncode, p.stdout, p.stderr, time.time() - start
def plain(text): return [l.rstrip() for l in text.splitlines() if not re.fullmatch(r"\d+(\.\d+)? s(econds)?", l.strip())]

def verdict(result):
    command, code, out, err, took = result; ok = code == 0 or KNOWN.get(command, "\0") in out
    print(f"{'ok  ' if ok else 'FAIL'} {took:4.0f} s  {command}{'' if code == 0 or not ok else '  (known difference)'}", flush=True)
    if not ok: print("\n".join((out + err).splitlines()[-8:]))
    return ok
def printed(result, store):
    command, code, out, err, took = result; path = RUNS / (command[:-3] + ".txt"); lines = plain(out); bad = [l for l in lines if re.search(r"(?<!\b0 )not run", l)]
    if store and code == 0: RUNS.mkdir(exist_ok=True); path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    old = path.read_text(encoding="utf-8").splitlines() if path.exists() else []; diff = [l for l in difflib.unified_diff(old, lines, "stored", "now", lineterm="", n=0)][2:]
    ok = code == 0 and not diff and not bad; print(f"{'ok  ' if ok else 'FAIL'} {took:4.0f} s  {command}: {len(lines)} lines{', stored' if store else ''}", flush=True)
    if not ok: print("\n".join(l[:300] for l in (bad + diff + err.splitlines()[-5:])[:12]))
    return ok

if __name__ == "__main__":
    args = sys.argv[1:]; store = "--store" in args; chosen = [a for a in args if not a.startswith("--")] or PRINTED; good = True
    with ThreadPoolExecutor(3) as pool:
        if not store and chosen is PRINTED: good &= all([verdict(r) for r in pool.map(run, VERDICT)])
        good &= all([printed(r, store) for r in pool.map(run, [c + ".py" for c in sorted(chosen, key=lambda c: c not in LONG)])])
    if not store and "--quick" not in args and chosen is PRINTED:
        for group in SLOW:
            with ThreadPoolExecutor(2) as pool: good &= all([verdict(r) for r in pool.map(run, group)])
    print("PASS" if good else "FAIL"); sys.exit(not good)
