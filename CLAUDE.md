# Plants vs. Zombies: reverse engineering and reimplementation

**Goal (user, 2026-12-29):** reimplement the game from scratch in our own C++, behaving exactly like the original, playable only with the user's own copy of the GOTY edition (Steam), whose files are read at runtime. The same approach as `../settlers3-reverse`: our functions replace the original's one by one through Detours, each proven identical by automated tests, later input recording and replay, at the end a standalone program.

**Afterwards (user, 2026-12-29):** once everything is rewritten and runs without the original exe, drop what is tied to 32 bits and Windows (the game shall run on macOS), as in Settlers 3. New modes and plants come last, only after that.

**Limits:** behaviour must be the same, the code need not be: hand-written from our own analysis, no decompiler output, no code from other PvZ projects or published PopCap sources. Never in the repository: the game's text, art, sound, files, CD keys or serial numbers (`tools/guard.py` runs before every commit; new clone: `git config core.hooksPath .githooks`).

## Rules
- `Plants Vs Zombies/` and `analysis/` are ignored by git; never commit anything from them.
- The licence check stays as it is: no unwrapped runnable copy of the original, no replaced Steam files; hooks join the game started through Steam. The PopCapDRM client code is not analysed. The program of its own plays only when a running Steam says that the game is owned, without a switch to leave that out (user, 2027-01-01).
- Say what was observed, what is inferred and what is unknown. Status `observed` only after a check in the running game.
- Start of a session: read `LOGBOOK.md`. End: update it, run the checks, commit.
- The repository is public (`origin`, OptimusCrime/pvz-goty-reverse): commit and push finished pieces of work as they come (user, 2026-12-29). Before a push nothing of the game may be in it.
- When a milestone starts or ends, update `docs/roadmap.json`. Every push to `main` makes the page anew from what is committed (`.github/workflows/pages.yml`); `python tools/progress.py` before a push renews only the picture and the roadmap of `README.md`.

## Reimplementation
- How to: `docs/rewriting.md`. `src/pvzre/` (folders by subject: `re/source_structure.md`): plain C++ without Windows, assembler or addresses except in the `REPLACE` lines (`src/pvzre/replace.h`), which say where the original takes its arguments. The game's records: `game/records.h`. Readable names and short comments; a number with a meaning gets a name.
- A new function: write it, `python tools/build.py`, `python tools/emutest.py <name>`; it must agree and every condition must be seen both ways. A way that can not happen goes with its reason into `re/unreachable.csv`. The whole run writes `re/verified.csv`, which the progress page shows.
- After a batch also `python tools/play_both.py some`: whole levels with all our functions, all memory equal.
- Status `observed` still needs the running game; the emulator does not count.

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
| `python tools/build.py [target]` | build launcher, observer and `pvzre.dll` (finds Visual Studio's own cmake) |
| `python tools/emutest.py [name]`, `tools/play_both.py [some]` | our functions against the original: one by one, and in whole levels |
| `python tools/play_game.py [some] [actions] [seed]` | a made-up player at the mouse, from the main menu on, twice: original and ours |
| `python tools/ties.py [functions]`, `tools/left_running.py <level> <updates>` | what our code still needs of the original (`docs/own_program.md`); which of its functions still run in a level |
| `python tools/wide.py [part of a file name] [--show kind]` | what a 64-bit compiler says to our sources (`docs/own_program.md`, step 7) |
| `python tools/two_views.py [--show type]`, `offsets` | objects that our sources describe twice: do they drift apart in 64 bits; `offsets`: do the offsets in the comments agree with the compiler |
| `python tools/check_library.py [questions] [seed]`, `files` | the C library of the program of its own against the original's; `files`: every number in the text files of `main.pak` |
| `python tools/check_globals.py` | our global objects against those of the original's start list |
| `python tools/build.py pvz`, `tools/check_own_program.py` | the program of its own (`docs/own_program.md`) and its checks without playing; it needs a running Steam that says the game is owned |
| `python tools/play_both.py own`, `tools/play_game.py own` | the same levels and games with that program, none of the original's code left |
| `python tools/play_recording.py [name]` | the original's recordings played back by that program, all checksums compared; needs Steam, shows nothing without `--show` |
| `python tools/check_places.py [--read]` | every variable at the original's places: size in 32 and 64 bits, overlaps, and whether its first value is read; for the program built with `PVZRE_OWN_PLACES=1` (`docs/own_program.md`, step 7) |
| `PVZRE_BITS=64 python tools/build.py pvz` | the program of its own in 64 bits (`docs/64bit_plan.md`: all builds, `PVZRE_LOW`, `PVZRE_GUARD`, what is missing); `PVZRE_OWN_BUILD=<build>` chooses what `play_recording.py` plays |
| `PVZRE_BITS=64 PVZRE_PORTABLE=1 PVZRE_BUILD=portable python tools/build.py pvz`, `tools/linux_build.sh` (under WSL) | the program through SDL instead of Windows (`docs/portable_plan.md`); the Linux build downloads nothing and must stay so: large downloads in WSL may crash this computer |
| `python tools/compare_pictures.py <build> <other>` | what two builds drew in the same recording (`play_recording.py --pictures`), point by point |
| `python tools/play_live.py [level:3 ...]` | that program playing by itself until it ends, on a hidden desktop: finds what only happens at the end; with `PVZRE_GUARD=1` every write behind a block |
| `python tools/chains.py` | calculations of several steps in plain `double`, which 64 bits would round differently: write them with `Real` and `0.5_r` (`src/pvzre/real.h`) |
| `python tools/check_tables.py` | our tables of virtual functions against the original's, entry by entry |
| `python tools/show_game.py <folder> [steps]` | that program on the screen with real mouse and keys, pictures of it, and saves of its own |
| `python tools/crash.py`, `tools/where.py`, `tools/looks.py` | that program when it goes wrong: names for the places in its `stopped:` lines; where a running one is; the records of two playbacks field by field |
| `python tools/build.py unpack_check`, `tools/unpack_original.py`, `tools/check_unpacking.py` | pictures, sounds and packed definitions of `main.pak` with today's png, jpeg, zlib and Tremor against the original's |
| `python tools/guard.py` | is anything of the game in the repository? |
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
| `python tools/session.py record\|play <name>` | record a session with the original's own recorder and play it back with its functions or ours, compared by checksums (`docs/replaying.md`) |
| `python tools/recording.py`, `tools/trace.py`, `tools/check_pvzre.py`, `tools/check_play_start.py`, `tools/check_playing.py` | read a recording; compare checksums; does the DLL join a process rightly; does a recording load at the start; do keys and buttons come in time |
| `launcher --wait` | load the observer into the game once you start it; list in `probes.txt`, counts in `observer.log` |
