#!/usr/bin/env python3
"""Finds which of our functions break an exact recording in the running game (docs/replaying.md): plays it with some of them left out, halving each time.

  python tools/find_wrong.py <recording> <file with doubtful functions> [file with functions to leave out always]
Plays to the end when all is well; stops the game at its error box, at the first difference, or when it stands still. Writes what it found to recordings/raw/<recording>.wrong.txt.
"""
import ctypes, ctypes.wintypes as w, pathlib, subprocess, sys, time
import session
from trace import align, compare, rows
def title(pid):
    """Titles of the windows of this process."""
    found = []; user = ctypes.windll.user32
    @ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)
    def each(window, _):
        owner = w.DWORD(); user.GetWindowThreadProcessId(window, ctypes.byref(owner)); text = ctypes.create_unicode_buffer(200); user.GetWindowTextW(window, text, 200)
        if owner.value == pid and text.value: found.append(text.value)
        return True
    user.EnumWindows(each, 0); return found
class Play:
    def __init__(self, name):
        self.name = name; self.file = session.RAW / f"{name}.window.dmo"; self.file = self.file if self.file.exists() and not (session.RAW / f"{name}.made").exists() else session.RAW / f"{name}.dmo"; self.right = rows((session.RAW / f"{name}.recorded.trace").read_bytes())
    def __call__(self, without, until=None):
        """Update of the first difference, or None if it is the same (to update `until`)."""
        b = session.BIN; trace = b / "pvzre.trace"; r = session.RAW / self.name
        session.copied(r.with_name(self.name + ".cloud"), b / "pvzre.cloud"); session.copied(r.with_name(self.name + ".userdata"), b / "pvzre.play/userdata")
        for n in session.NOTED: (b / f"pvzre.{n}").write_bytes(r.with_name(f"{self.name}.{n}").read_bytes())
        (b / "pvzre.txt").write_text("\n".join(["play", "trace", "fast", *without])); trace.unlink(missing_ok=True); (b / "pvzre.log").unlink(missing_ok=True)
        joiner = subprocess.Popen([str(b / "launcher.exe"), "--ours", "--play", "--wait", "60"], stdout=subprocess.PIPE, text=True); time.sleep(.5); session.begin(["-play", f"-demofile={self.file}"]); said = joiner.communicate()[0]
        if joiner.returncode: raise SystemExit("the game did not start: " + said)
        pid = int(next(l for l in said.splitlines() if l.startswith("game process")).split()[-1]); size = 0; still = time.time()
        while f'"{pid}"' in subprocess.run(["tasklist", "/fi", f"pid eq {pid}", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout:
            time.sleep(.5); now = trace.stat().st_size if trace.exists() else 0
            if now != size: size, still = now, time.time()
            if any("Error" in t for t in title(pid)) or time.time() - still > 20 or (until and size / 48 > until + 100): subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True)
        time.sleep(2); data = trace.read_bytes() if trace.exists() else b""; a, c = align(self.right, rows(data[:len(data) // 48 * 48])); end = min(until or 1 << 30, len(self.right))
        for x, y in zip(a, c):
            if x != y: return x["update"]
        return None if len(c) >= end else len(c) + 1  # it broke off
def main():
    if len(sys.argv) < 3: print(__doc__); return 2
    sys.argv.append("--direct"); play = Play(sys.argv[1]); doubt = pathlib.Path(sys.argv[2]).read_text().split(); never = pathlib.Path(sys.argv[3]).read_text().split() if len(sys.argv) > 4 else []; wrong = []
    while (at := play(never + wrong)) is not None:
        print(f"parts at update {at}; {len(doubt)} doubtful", flush=True); good, bad = 0, len(doubt)  # with the first `good` in place it runs, with `bad` it does not
        if play(never + wrong + doubt, at + 100) is not None: print("also without any of the doubtful ones: something else is wrong"); return 1
        while bad - good > 1:
            half = (good + bad) // 2; good, bad = (half, bad) if play(never + wrong + doubt[half:], at + 100) is None else (good, half)
        wrong.append(doubt.pop(bad - 1)); print("wrong:", wrong[-1], flush=True); (session.RAW / f"{sys.argv[1]}.wrong.txt").write_text("\n".join(wrong))
    print(f"runs to the end, all the same, without {len(wrong)}: {' '.join(wrong)}"); return 0
if __name__ == "__main__": sys.exit(main())
