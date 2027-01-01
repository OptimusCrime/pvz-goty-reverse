"""Calculations of several steps in plain `double`, which 64 bits would round differently (src/pvzre/real.h).

`python tools/chains.py [part of a path ...]` asks clang-query for every + - * / between plain doubles whose result does not become a float at once. Each is listed with its line:
write its numbers as `0.5_r`, or begin with `Real(...)`. None may be left but those of real.h itself and of the C library's replacement.
"""
import glob, os, pathlib, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import wide

SRC = pathlib.Path(__file__).resolve().parent.parent / "src/pvzre"
QUERY = r'''set output diag
set traversal IgnoreUnlessSpelledInSource
set bind-root false
let step binaryOperator(hasAnyOperatorName("+", "-", "*", "/"), hasType(asString("double")), isExpansionInFileMatching("src.pvzre"))
let isCast anyOf(hasParent(cxxStaticCastExpr(hasType(asString("float")))), hasParent(cxxFunctionalCastExpr(hasType(asString("float")))), hasParent(callExpr(callee(functionDecl(hasName("Narrow"))))))
m binaryOperator(step, unless(isCast)).bind("step")
m binaryOperator(hasAnyOperatorName("+=", "-=", "*=", "/="), hasType(asString("double")), isExpansionInFileMatching("src.pvzre")).bind("step")
'''
OPTIONS = ("--driver-mode=cl", "/std:c++20", "/EHsc", "/permissive-", "/DPVZRE_OWN_PROGRAM", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS", f"/I{SRC.parent}", f"/I{SRC}", "-Wno-everything")

def steps(path, program, query, env):
    """The places one source shows, and what clang did not understand in it."""
    done = subprocess.run([program, "-f", query, str(path), "--", *OPTIONS], env=env, capture_output=True, text=True, errors="replace")
    places = re.findall(r'^(\S.*?)\((\d+),(\d+)\): note: "step" binds here', done.stdout, re.M)
    return places, [line for line in (done.stdout + done.stderr).splitlines() if "error:" in line]

def main():
    programs = glob.glob("C:/Program Files*/Microsoft Visual Studio/*/*/VC/Tools/Llvm/x64/bin/clang-query.exe")
    if not programs: raise SystemExit("clang-query is missing: the part 'C++ Clang tools' of Visual Studio")
    parts = sys.argv[1:]; env = wide.compiler(); found, unread = set(), 0
    paths = [p for p in sorted(SRC.rglob("*.cpp")) if "replay" not in p.parts and p.name != "dllmain.cpp" and (not parts or any(part in p.as_posix() for part in parts))]
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(5) as pool:
        query = pathlib.Path(folder) / "steps.query"; query.write_text(QUERY)
        for path, (places, errors) in zip(paths, pool.map(lambda p: steps(p, programs[0], str(query), env), paths)):
            if errors: unread += 1; print(f"{path.name} was not read to its end: {errors[0][:200]}")
            found |= {(pathlib.Path(at).resolve().relative_to(SRC).as_posix(), int(line), int(column)) for at, line, column in places}
    found = {f for f in found if f[0] not in ("real.h", "framework/library_own.cpp")}
    for name, line in sorted({f[:2] for f in found}): print(f"{name}:{line}: {(SRC / name).read_text(encoding='utf-8').splitlines()[line - 1].strip()[:200]}")
    print(f"{len(paths)} sources, {len(found)} steps in plain double" + (f", {unread} sources not read to their end" if unread else ""))
    return int(bool(found))
if __name__ == "__main__": sys.exit(main())
