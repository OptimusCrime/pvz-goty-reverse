#!/usr/bin/env python3
"""Check launcher and observer on our own small program, without the game: five times, each time while a thread is busy in a hooked function."""
import os, pathlib, re, subprocess, sys, time
BIN = pathlib.Path(__file__).resolve().parent.parent / "build/x86/bin/Release"
log, listing = BIN / "observer.log", BIN / "probes.txt"; before = listing.read_text() if listing.exists() else None; good = True

def once():
    log.unlink(missing_ok=True)
    p = subprocess.Popen([BIN / "selftest_target.exe"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env={**os.environ, "OBSERVER_SELFTEST": "1"})
    work, busy = p.stdout.readline().lower().split(); listing.write_text(f"{work}\n{busy}\n")
    loaded = subprocess.run([BIN / "launcher.exe", "--pid", str(p.pid)], capture_output=True, text=True).stdout.strip()
    time.sleep(1); p.stdin.write("\n"); p.stdin.flush(); result = p.stdout.readline().strip(); code = p.wait(10); text = log.read_text() if log.exists() else ""
    calls = [int(n) for n in re.findall(f"calls {busy} (\\d+)", text)]
    ok = result == f"{sum(i * 3 + 1 for i in range(1000))} 0" and f"calls {work} 1000" in text and calls and calls[-1] > 1000 and code == 0
    print("ok  " if ok else "FAIL", loaded, "| 1000 calls counted, busy function", calls[-1:] or "none", "| result", result, "" if ok else text); return ok

try: good = all([once() for _ in range(5)])
finally:
    if before is not None: listing.write_text(before)
print("PASS" if good else "FAIL"); sys.exit(not good)
