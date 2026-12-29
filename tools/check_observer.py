#!/usr/bin/env python3
"""Check launcher and observer on our own small program, without the game."""
import os, pathlib, subprocess, sys, time
BIN = pathlib.Path(__file__).resolve().parent.parent / "build/x86/bin/Release"
log = BIN / "observer.log"; log.unlink(missing_ok=True)
p = subprocess.Popen([BIN / "selftest_target.exe"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
                     env={**os.environ, "OBSERVER_SELFTEST": "1"})
address = p.stdout.readline().strip()
listing = BIN / "probes.txt"; before = listing.read_text() if listing.exists() else None  # put back afterwards
listing.write_text(address + "\n")
print(subprocess.run([BIN / "launcher.exe", "--pid", str(p.pid)], capture_output=True, text=True).stdout.strip())
time.sleep(1); p.stdin.write("\n"); p.stdin.flush()
result = p.stdout.readline().strip(); p.wait(10)
text = log.read_text() if log.exists() else ""
print(text)
ok = result == str(sum(i * 3 + 1 for i in range(1000))) and f"calls {address.lower()} 1000" in text
if before is not None: listing.write_text(before)
print("PASS" if ok else f"FAIL (result {result})"); sys.exit(not ok)
