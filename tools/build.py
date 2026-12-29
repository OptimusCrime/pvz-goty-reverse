#!/usr/bin/env python3
"""Builds launcher, observer and pvzre.dll with Visual Studio's own cmake; prints only errors and warnings. Exit code 0 if it built.

  python tools/build.py [target]     PVZRE_BUILD=<name> in the environment builds into build/<name> instead of build/x86, for work side by side
"""
import glob, os, pathlib, subprocess, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
def main():
    cmake = next(iter(glob.glob("C:/Program Files/Microsoft Visual Studio/*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe")), "cmake"); folder = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86")
    run = lambda *a: subprocess.run([cmake, *a], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    a = run("--preset", "x86", "-B", str(folder)); b = run("--build", str(folder), "--config", "Release", "--parallel", *(["--target", sys.argv[1]] if len(sys.argv) > 1 else [])) if a.returncode == 0 else a
    lines = list(dict.fromkeys(l.split(" [")[0].replace(str(ROOT) + "\\", "").strip() for l in (b.stdout + b.stderr).splitlines() if ": error" in l or ": warning" in l or b.returncode and "rror" in l))
    print("\n".join(l[:300] for l in lines[:25])); print("built" if b.returncode == 0 else "NOT BUILT"); return b.returncode
if __name__ == "__main__": sys.exit(main())
