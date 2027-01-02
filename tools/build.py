#!/usr/bin/env python3
"""Builds launcher, observer and pvzre.dll with Visual Studio's own cmake; prints only errors and warnings. Exit code 0 if it built.

  python tools/build.py [target]     `unpack_check` and `pvz` (the program of its own, docs/own_program.md) fetch png, jpeg, zlib and Tremor (cmake/Libraries.cmake). PVZRE_OWN_PLACES=1: that program with its variables in room of its own. PVZRE_PORTABLE=1 (with PVZRE_BITS=64): through SDL instead of Windows (docs/portable_plan.md). PVZRE_BUILD=<name> in the environment builds into build/<name> instead of build/x86, for work side by side;
                                     PVZRE_PART=<beginning of file names> then leaves out everybody else's files that are not committed yet
"""
import glob, os, pathlib, subprocess, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
def main():
    cmake = next(iter(glob.glob("C:/Program Files/Microsoft Visual Studio/*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe")), "cmake"); folder = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86")
    run = lambda *a: subprocess.run([cmake, *a], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    part = os.environ.get("PVZRE_PART"); files = ""
    if part:
        committed = set(subprocess.run(["git", "ls-files", "src/pvzre"], cwd=ROOT, capture_output=True, text=True).stdout.split())
        files = ";".join(p for p in sorted(x.relative_to(ROOT).as_posix() for x in (ROOT / "src/pvzre").rglob("*.cpp")) if p in committed or any(p.split("/")[-1].startswith(q) for q in part.split(",")))
    bits = "x64" if os.environ.get("PVZRE_BITS") == "64" else "x86"
    a = run("--preset", bits, "-B", str(folder), f"-DPVZRE_FILES={files}", f"-DPVZRE_OWN_PLACES={'ON' if os.environ.get('PVZRE_OWN_PLACES') else 'OFF'}", f"-DPVZRE_PORTABLE={'ON' if os.environ.get('PVZRE_PORTABLE') else 'OFF'}", *([f"-DPVZRE_LOW={'ON' if os.environ.get('PVZRE_LOW') else 'OFF'}"] if bits == "x64" else []), *(["-DPVZRE_LIBRARIES=ON"] if {"unpack_check", "pvz"} & set(sys.argv) else [])); b = run("--build", str(folder), "--config", "Release", "--parallel", *(["--target", sys.argv[1]] if len(sys.argv) > 1 else [])) if a.returncode == 0 else a
    lines = list(dict.fromkeys(l.split(" [")[0].replace(str(ROOT) + "\\", "").strip() for l in (b.stdout + b.stderr).splitlines() if ": error" in l or ": warning" in l or b.returncode and "rror" in l))
    print("\n".join(l[:300] for l in lines[:25])); print("built" if b.returncode == 0 else "NOT BUILT"); return b.returncode
if __name__ == "__main__": sys.exit(main())
