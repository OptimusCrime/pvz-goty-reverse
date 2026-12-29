# Plants vs. Zombies: reverse engineering and reimplementation

**Goal (user, 2026-12-29):** reimplement the game from scratch in our own C++, behaving exactly like the original, playable only with the user's own copy of the GOTY edition (Steam), whose files are read at runtime. The same approach as `../settlers3-reverse`: our functions replace the original's one by one through Detours, each proven identical by automated tests, later input recording and replay, at the end a standalone program.

**Limits:** the code is hand-written from our own analysis: no decompiler output, no code from other PvZ projects or published PopCap sources. No game text, art, sound or files in the repository.

## Rules
- `Plants Vs Zombies/` and `analysis/` are ignored by git; never commit anything from them.
- The licence check stays as it is: no unwrapped runnable copy of the original, no replaced Steam files; hooks join the game started through Steam. The PopCapDRM client code is not analysed.
- Say what was observed, what is inferred and what is unknown. Status `observed` only after a check in the running game.
- Start of a session: read `LOGBOOK.md`. End: update it, run the checks, commit.
- The repository is public (`origin`, OptimusCrime/pvz-goty-reverse): commit and push finished pieces of work as they come (user, 2026-12-29). Before a push nothing of the game may be in it.
- When a milestone starts or ends, update `docs/roadmap.json`. Run `python tools/progress.py` before a push: every push to `main` publishes the page (`.github/workflows/pages.yml`).

## Facts
- `PlantsVsZombies.exe` is a wrapper. The game is a second program inside it at file offset 0x1A71A2 (2010-12-10, MSVC 9, base 0x400000).
- Steam's installed copy (app 3590) is byte-identical, so all addresses apply to it.
- Started directly, the wrapper stops with "Unable to load Steam.dll" (Steam was not running): start the game from Steam.

## Commands
| Command | Purpose |
|---|---|
| `python tools/carve_image.py` | make `analysis/game_image.bin`; open that in REA |
| `python tools/survey.py`, `tools/find_vtables.py` | baseline and vtables, from the image and REA's exported `analysis/evidence_bundle.json` |
| `python tools/inventory.py check` | check `re/functions.csv` |
| `python tools/name.py` | name a function and set its status |
| `python tools/progress.py` | write the data of `docs/progress.html`, the picture and the roadmap of `README.md` |
| `python tools/pak.py list` | list the archive |
| `cmake --preset x86`, `cmake --build --preset x86` | build launcher and observer (cmake is Visual Studio's own, not on the PATH) |
| `python tools/check_observer.py` | check the hooks on our own program |
| `python tools/probes.py [documented\|all\|report]` | write the observer's address list (small by default); `report` reads its log with names |
| `python tools/check_all.py [--quick]` | every check; `--store` renews the kept outputs in `re/runs/` |
| `python tools/pictures.py write` | check the resource loaders and write the names of picture, sound and font variables for `dump.py` |
| `python tools/scene_pictures.py`, `tools/scene.py <name ...\|all>` | the original draws an emulated level by itself; pictures in `analysis/scenes/`, never in the repository |
| `python tools/dump.py <address ...>`, `tools/brief.py` | read a function: instructions with names; callers, texts, fields |
| `python tools/<topic>_rules.py`, `tools/world.py` | single rules run in the emulator; the emulated level behind them |
| `python tools/follow.py` | compare a running level with the notes, read-only, and record it (`--accept <report>` lists what a real session may set to observed, `--replay <tape>` checks a recording again, `--test` without the game) |
| `python tools/follow_all.py [plants] [5000] [1/2]` | the follower on all levels and modes in the emulator; with any plants, so many updates, one half of the work |
| `python tools/coverage.py [record\|list\|show]` | which conditions of the code the emulator tests have seen go both ways; where to look for what a note leaves out |
| `python tools/containers.py` | role of every list and map copy in the framework, by the shape of its code |
| `python tools/check_follow_live.py` | try follower and watcher on a living process of our own that mirrors an emulated level |
| `python tools/watch.py` | check board and wave findings in the running game, read-only (`--test` without it) |
| `launcher --wait` | load the observer into the game once you start it; list in `probes.txt`, counts in `observer.log` |
