#!/usr/bin/env python3
"""Checks that pvzre.dll joins a process rightly, on a program of our own (src/pvzre_host): all functions led to ours, one of them called, the trace written, `original` leaves all as it is.

  python tools/check_pvzre.py
"""
import pathlib, re, shutil, struct, subprocess, sys, tempfile
from emutest import DLL, functions
from trace import FIELDS, rows
STAMP = int(re.search(r"kGameTimestamp\s*=\s*(0x[0-9A-Fa-f]+|\d+)", (pathlib.Path(__file__).resolve().parent.parent / "src/game_build.h").read_text())[1], 0)
def main():
    good = True; total = len(functions())
    with tempfile.TemporaryDirectory() as folder:
        folder = pathlib.Path(folder); shutil.copy(DLL, folder); exe = bytearray((DLL.parent / "pvzre_host.exe").read_bytes()); struct.pack_into("<I", exe, struct.unpack_from("<I", exe, 0x3C)[0] + 8, STAMP); (folder / "host.exe").write_bytes(exe)
        for words, test in (("trace", lambda n, all_, worth: n == all_ and worth == 100), ("original trace", lambda n, all_, worth: n == 0 and worth == -1)):
            (folder / "pvzre.txt").write_text("\n".join(words.split())); (folder / "pvzre.log").unlink(missing_ok=True); (folder / "pvzre.trace").unlink(missing_ok=True)
            p = subprocess.run([str(folder / "host.exe"), str(folder / "pvzre.dll")], capture_output=True, text=True, timeout=60); log = (folder / "pvzre.log").read_text().strip() if (folder / "pvzre.log").exists() else "no log"
            m = re.match(r"(\d+) of (\d+) replaced, worth (-?\d+), register kept 1", p.stdout); t = rows((folder / "pvzre.trace").read_bytes()) if (folder / "pvzre.trace").exists() else []
            ok = p.returncode == 0 and bool(m) and test(*map(int, m.groups())) and [r["update"] for r in t] == list(range(1, 101)) and all(r["mode"] == 7 for r in t); good &= ok
            print(f"{'ok  ' if ok else 'FAIL'} {words}: {re.sub(r'[0-9]+ of [0-9]+ replaced', 'all replaced' if m and m[1] == m[2] else 'none replaced' if m and m[1] == '0' else 'SOME replaced', p.stdout.strip())}; {len(t)} updates noted" + ("" if ok else f"; code {p.returncode}, {log}"))
    return not good
if __name__ == "__main__": sys.exit(main())
