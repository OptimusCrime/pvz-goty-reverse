#!/usr/bin/env python3
"""Stops anything of the original game from being committed: its files (also renamed), its text, programs and media of any kind, and what looks like a licence key.

  python tools/guard.py            every tracked file
  python tools/guard.py --staged   what the next commit would hold (.githooks/pre-commit; switch on once: git config core.hooksPath .githooks)
"""
import hashlib, pathlib, re, subprocess, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent; GAME = ROOT / "Plants Vs Zombies"
MAGIC = {b"MZ": "program", b"\x89PNG": "picture", b"\xff\xd8\xff": "picture", b"GIF8": "picture", b"BM": "picture", b"OggS": "sound", b"RIFF": "sound", b"FORM": "sound", b"ID3": "sound", b"PK\3\4": "archive", b"\xc0\x4a\xc0\xba": "game archive", b"\x37\xbd\x37\x4d": "game archive", b"Extended Module": "music"}
KEY = re.compile(r"\b(?=[A-Z0-9-]*\d)(?=[A-Z0-9-]*[A-Z])[A-Z0-9]{4,6}(?:-[A-Z0-9]{4,6}){3,}\b")
FOLDERS = ("Plants Vs Zombies/", "analysis/", "evidence/", "recordings/raw/")
def git(*a): return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, check=True).stdout
norm = lambda s: re.sub(r"\s+", " ", s).lower().strip()
def game():
    """Hashes of the user's own game files and the longer lines of its text, if the game is here."""
    if not (GAME / "main.pak").exists(): return set(), None
    from pak import entries
    hashes = {hashlib.sha256(p.read_bytes()).digest() for p in GAME.rglob("*") if p.is_file() and p.stat().st_size > 16}; lines = set()
    for name, body, _ in entries():
        if len(body) > 16: hashes.add(hashlib.sha256(body).digest())
        if name.lower().endswith("lawnstrings.txt"): lines = {n for l in body.decode("latin1").splitlines() if not l.startswith("[") and len(n := norm(l)) >= 28}
    return hashes, re.compile("|".join(re.escape(l[:28]) for l in lines)) if lines else None
def main():
    staged = "--staged" in sys.argv; names = git(*(["diff", "--cached", "--name-only", "--diff-filter=d", "-z"] if staged else ["ls-files", "-z"])).decode("utf-8").split("\0")[:-1]
    if not names: return 0
    hashes, text = game(); bad = []
    for n in names:
        body = git("show", f":{n}") if staged else (ROOT / n).read_bytes() if (ROOT / n).exists() else b""
        if n.startswith(FOLDERS): bad.append((n, "lies in a folder that stays out"))
        for m, kind in MAGIC.items():
            if body.startswith(m) and not (m in (b"BM", b"MZ") and body[:200].isascii() and b"\0" not in body[:200]): bad.append((n, f"is a {kind}"))
        if len(body) > 16 and hashlib.sha256(body).digest() in hashes: bad.append((n, "is a file of the game"))
        t = body.decode("utf-8", "replace")
        if k := KEY.search(t): bad.append((n, f"looks like a key in line {t[:k.start()].count(chr(10)) + 1}"))  # never shown
        if text and (k := text.search(norm(t))): bad.append((n, "holds text of the game"))
    for n, why in bad: print(f"{n}: {why}")
    print(f"{len(names)} files, " + ("nothing of the game" if not bad else "STOPPED")); return bool(bad)
if __name__ == "__main__": sys.exit(main())
