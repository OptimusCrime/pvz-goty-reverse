#!/usr/bin/env python3
"""Write docs/progress-data.js (for docs/progress.html; not committed, .github/workflows/pages.yml makes it again after every push), docs/progress.svg and the roadmap in README.md.
From re/functions.csv, re/coverage.csv (what ran in the emulator, tools/coverage.py) and docs/roadmap.json. The map, colours and layout follow the Settlers 3 project.

  python tools/progress.py
"""
import collections, csv, datetime, html, json, pathlib, subprocess
ROOT = pathlib.Path(__file__).resolve().parent.parent
STATUSES = ["unknown", "classified", "identified", "documented", "observed"]  # as in re/functions.csv
KINDS = ["unknown", "classified", "identified", "read", "run", "observed", "ours"]  # as shown: "documented" split by whether the function ran in the emulator; ours: rewritten, and the same as the original in tools/emutest.py (re/verified.csv)
COLOURS = ["#c9ccd1", "#7d8590", "#f2c86b", "#a8c8e6", "#4f8fc0", "#3d9a50", "#7a4fb5"]
LABELS = ["Not looked at", "Library or runtime, only its origin known", "Purpose known", "Documented from reading the code", "Documented, and run in the emulator", "Checked in the running game", "Rewritten in our own C++, same as the original in tests"]
CATEGORIES = {"game": "Game code (PopCap)", "framework": "PopCap's framework", "crt": "C and C++ runtime", "thirdparty": "Third-party libraries"}
# Areas of the game's own code, by the first word of a function's name; the first line that has it counts.
AREAS = [(a, set(w.split())) for a, w in (
    ("Software triangle drawing", "DrawTriangle DrawTriangleAdd RegisterTriangleDrawers Triangles TriangleGroup"),
    ("Loading of resources", "Resources Pak ResourceRecord ResourceSet ResourceMap PictureRecord Picture Pictures XmlElement XMLElement Definition Compiled AttributeList"),
    ("Zombies", "Zombie Boss ZombiePool"),
    ("Plants and projectiles", "Plant PlantPool Projectile ProjectilePool PottedPlant PlantImage"),
    ("Board, waves and planting", "Board WavePlan Hit Tutorial SeedBank SeedPacket Seed HeldPacket ToolTip Coin CoinPool LawnMower LawnMowerPool GridItem GridItemPool Message Level Input DrawList PoolEffect"),
    ("Mini-games and puzzles", "Challenge VaseBreaker Beghouled BeghouledTwist Hammer Portal Zombiquarium IZombie Squirrel LastStand Survival"),
    ("Zen garden and tree", "ZenGarden TreeOfWisdom"),
    ("Screens and dialogs", "AchievementsScreen AlmanacScreen Almanac AlmanacCard AlmanacSlider AwardScreen Achievements ChallengeScreen MainMenu GameSelector OptionsDialog StoreScreen Store SeedChooser CopySeedDialog ImitaterScreen UserDialog NameDialog PauseDialog ContinueDialog GameOverDialog BaseDialog Dialog GameDialog DialogCover DialogButton PictureButton ButtonWidget Button ButtonFont EditField NameField Checkbox TextDialog TitleScreen Widget ScrollListener ButtonListener EditListener"),
    ("Picture maker", "Zombatar ZombatarDialog ZombatarColours AvatarTermsDialog"),
    ("Introduction, neighbour and credits", "Intro Dave CrazyDave Credits CreditScreen Upsell"),
    ("Animation, particles and trails", "Attachment Attachments AttachmentPool Attacher Reanim Reanims ReanimPool Animation AnimationAtlas Atlas Effects Particle Particles ParticleSystem ParticleSystems ParticlePools Emitter Emitters Trail TrailPool Curve FloatTrack Filter State Matrix Pools"),
    ("Program, music and sound", "App GameApp WinMain Music Tune Sound Cloud"),
    ("Players and saved levels", "Player PlayerList PlayerMap PlayerEntry PlayerTree SavedLevel SavedFileMaps Buffer DataReader DataWriter FileWriter ReadError SyncPicture SyncPictureMap SyncPictureTree SyncBytes SyncAnimationKind SyncParticleType SyncTrailType SyncIdList SyncEmitter SyncParticleSystem SyncAnimation SyncZombiePool SyncPlantPool SyncProjectilePool SyncCoinPool SyncLawnMowerPool SyncPool"),
    ("Text and letters", "Text TextList Strings String WideString WideChar WideMemory StringPair StringVector StringMap LetterDraw LetterMap CharRect Char"))]
AREA = {w: a for a, words in AREAS for w in words}
OTHER = "Containers and small helpers"

def place(r):
    """Category and group of a function as the map shows them."""
    if r["category"] in ("game", "unidentified"): return "game", AREA.get(r["name"].split("_")[0], OTHER)
    return r["category"], r["group"]

def counts(text):
    c = [0] * len(STATUSES)
    for r in csv.DictReader(text.splitlines()): c[STATUSES.index(r["status"])] += int(r["size"])
    return c

def git(*args): return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, encoding="utf-8").stdout

def history():
    """Bytes per status at each commit that changed the inventory. Finished commits come from the last data file: git shows a megabyte for each."""
    known = {}
    try:
        old = (ROOT / "docs/progress-data.js").read_text(encoding="utf-8"); old = json.loads(old[old.index("{"):old.rindex("}") + 1]); known = {h[1]: h for h in old["history"]}
    except (OSError, ValueError, KeyError): pass
    out = []
    for line in git("log", "--reverse", "--abbrev=10", "--format=%h %cs", "--", "re/functions.csv").splitlines():
        commit, date = line.split(); out.append(known.get(commit) or [date, commit, counts(git("show", f"{commit}:re/functions.csv"))])
    return out

def squarify(values, x, y, w, h):
    """Squarified treemap (Bruls, Huizing, van Wijk); values sorted, largest first. One (x, y, w, h) each."""
    total = sum(values)
    if total <= 0 or w <= 0 or h <= 0: return [(x, y, 0, 0)] * len(values)
    areas = [v * w * h / total for v in values]; out = []; i = 0
    while i < len(areas):
        short = min(w, h); row = [areas[i]]; s = areas[i]; i += 1
        worst = lambda big, small, s: max(short * short * big / (s * s), s * s / (short * short * small))
        while i < len(areas) and worst(row[0], areas[i], s + areas[i]) <= worst(row[0], row[-1], s): row.append(areas[i]); s += areas[i]; i += 1
        if w >= h:
            cw = s / h; cy = y
            for a in row: out.append((x, cy, cw, a / cw)); cy += a / cw
            x += cw; w -= cw
        else:
            rh = s / w; cx = x
            for a in row: out.append((cx, y, a / rh, rh)); cx += a / rh
            y += rh; h -= rh
    return out

def picture(tree, width=1600, height=900):
    """The picture of README.md: headline, two bars, the map."""
    n = lambda v: f"{v:.1f}".rstrip("0").rstrip("."); esc = html.escape
    def total(cats): c = collections.Counter(); [c.update({k: s}) for cat in cats for fs in tree[cat].values() for s, k in fs]; return c
    game = total(["game"]); everything = total(tree); known = sum(game[k] for k in (3, 4, 5, 6))
    out = [f'<text x="24" y="66" font-size="56" font-weight="600" fill="#1e2924">{100.0 if known == sum(game.values()) else min(99.9, 100 * known / sum(game.values())):.1f}%</text>', '<text x="224" y="62" font-size="28" fill="#1e2924">of the game code is documented</text>']; y = 100
    for label, c in (("Game code", game), ("All code", everything)):
        out.append(f'<text x="24" y="{y + 27}" font-size="20" font-weight="600" fill="#1e2924">{label}</text>'); x, whole = 170, sum(c.values())
        for k in (6, 5, 4, 3, 2, 1, 0):
            w = (width - 194) * c[k] / whole; share = f"{100 * c[k] / whole:.1f}%"
            if not w: continue
            out.append(f'<rect x="{n(x)}" y="{y}" width="{n(w)}" height="40" fill="{COLOURS[k]}"/>')
            if w > 70: out.append(f'<text x="{n(x + w / 2)}" y="{y + 27}" font-size="18" font-weight="600" text-anchor="middle" fill="{"#ffffff" if k in (1, 4, 5, 6) else "#1e2924"}">{share}</text>')
            x += w
        y += 54
    x = 170; y += 8
    for k in (6, 5, 4, 3, 2, 1, 0):
        w = 24 + 9.2 * len(LABELS[k])
        if x + w > width - 24: x = 170; y += 28
        out.append(f'<rect x="{n(x)}" y="{y}" width="16" height="16" fill="{COLOURS[k]}"/><text x="{n(x + 24)}" y="{y + 14}" font-size="19" fill="#1e2924">{LABELS[k]}</text>'); x += w + 36
    top = y + 42; out.append(f'<g transform="translate(0 {top})">'); size = lambda fs: sum(f[0] for f in fs)
    cats = sorted(tree, key=lambda c: -sum(size(fs) for fs in tree[c].values()))
    for cat, (cx, cy, cw, ch) in zip(cats, squarify([sum(size(fs) for fs in tree[c].values()) for c in cats], 0, 0, width, height)):
        head = 18 if ch > 40 and cw > 80 else 0
        out.append(f'<rect x="{n(cx)}" y="{n(cy)}" width="{n(cw)}" height="{n(ch)}" fill="#24372d" stroke="#ffffff" stroke-width="2"/>')
        if head: out.append(f'<text x="{n(cx + 5)}" y="{n(cy + 13)}" font-size="12" font-weight="600" fill="#ffffff">{esc(CATEGORIES[cat])}</text>')
        groups = sorted(tree[cat].items(), key=lambda kv: -size(kv[1]))
        for (name, fs), (gx, gy, gw, gh) in zip(groups, squarify([size(fs) for _, fs in groups], cx + 2, cy + head + 1, cw - 4, ch - head - 3)):
            gh_ = 13 if gh > 30 and gw > 60 else 0; most = int(gw / 6)
            out.append(f'<rect x="{n(gx)}" y="{n(gy)}" width="{n(gw)}" height="{n(gh)}" fill="#4d6157" stroke="#24372d" stroke-width="0.6"/>')
            if gh_: out.append(f'<text x="{n(gx + 3)}" y="{n(gy + 10)}" font-size="10" fill="#ffffff">{esc(name if len(name) <= most else name[:max(1, most - 1)] + "…")}</text>')
            fs = sorted(fs, reverse=True); shapes = {}
            for (_, k), (lx, ly, lw, lh) in zip(fs, squarify([f[0] for f in fs], gx + .5, gy + gh_ + .5, gw - 1, gh - gh_ - 1)):
                if lw >= .05 and lh >= .05: shapes.setdefault((COLOURS[k], lw > 2 and lh > 2), []).append(f"M{n(lx)} {n(ly)}h{n(lw)}v{n(lh)}h-{n(lw)}z")
            for (colour, framed), parts in shapes.items(): out.append(f'<path fill="{colour}"{" stroke=" + chr(34) + "#ffffff" + chr(34) + " stroke-width=" + chr(34) + "0.3" + chr(34) if framed else ""} d="{"".join(parts)}"/>')
    return "\n".join([f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {top + height}" width="{width}" height="{top + height}" font-family="Segoe UI, Helvetica, Arial, sans-serif">', f'<rect width="{width}" height="{top + height}" fill="#ffffff"/>', *out, "</g>", "</svg>"]) + "\n"

def readme(roadmap):
    """The milestones as tables between the marks in README.md."""
    path = ROOT / "README.md"; text = path.read_text(encoding="utf-8"); a, b = "<!-- roadmap:begin", "<!-- roadmap:end -->"; states = {"done": "done", "current": "**in progress**", "next": "next", "planned": "planned"}
    head = text.index("\n", text.index(a)) + 1; lines = [""]
    for p in roadmap["phases"]: lines += [f"**{p['name']}**", "", "| Milestone | State | |", "|---|---|---|", *[f"| {m['title']} | {states[m['status']]} | {m.get('detail', '')} |" for m in p["milestones"]], ""]
    path.write_text(text[:head] + "\n".join(lines) + "\n" + text[text.index(b):], encoding="utf-8", newline="\n")

def main():
    text = (ROOT / "re/functions.csv").read_text(encoding="utf-8"); cover = {r["address"]: r for r in csv.DictReader((ROOT / "re/coverage.csv").read_text(encoding="utf-8").splitlines())}
    ours = {int(r["address"], 16) for r in csv.DictReader((ROOT / "re/verified.csv").read_text(encoding="utf-8").splitlines()) if r["ok"] == "1"}
    groups, functions, tree, docs = [], [], {}, []
    for r in csv.DictReader(text.splitlines()):
        g = list(place(r)); c = cover.get(r["address"]); ran = bool(c and c["run"] == "1"); k = {"documented": 4 if ran else 3, "observed": 5}.get(r["status"], STATUSES.index(r["status"]))
        if int(r["address"], 16) in ours: k = 6
        if g not in groups: groups.append(g)
        doc = r["doc"].removeprefix("re/")
        if doc not in docs: docs.append(doc)
        functions.append([int(r["address"], 16), int(r["size"]), k, groups.index(g), r["name"], r["notes"], docs.index(doc), *([int(c["conditions"]), int(c["both"]), int(c["one"])] if c and int(c["conditions"]) else [])])
        tree.setdefault(g[0], {}).setdefault(g[1], []).append((int(r["size"]), k))
    roadmap = json.loads((ROOT / "docs/roadmap.json").read_text(encoding="utf-8")); claims = sum(p.read_text(encoding="utf-8").count("\n@claim(") for p in (ROOT / "tools").glob("ways_*.py"))
    data = {"generated": datetime.date.today().isoformat(), "kinds": KINDS, "labels": LABELS, "colours": COLOURS, "categories": CATEGORIES, "groups": groups, "docs": docs, "functions": functions, "history": history(), "roadmap": roadmap,
            "notes": len(list((ROOT / "re").glob("*.md"))), "claims": claims, "outputs": len(list((ROOT / "re/runs").glob("*.txt")))}
    body = json.dumps(data, separators=(",", ":"), ensure_ascii=False).replace("],[", "],\n[")
    (ROOT / "docs/progress-data.js").write_text(f"// Generated by tools/progress.py. Do not edit.\nwindow.PROGRESS_DATA = {body};\n", encoding="utf-8", newline="\n")
    (ROOT / "docs/progress.svg").write_text(picture(tree), encoding="utf-8", newline="\n"); readme(roadmap)
    c = counts(text); print(", ".join(f"{s} {n:,} bytes ({100 * n / sum(c):.1f}%)" for s, n in zip(STATUSES, c)))

if __name__ == "__main__": main()
