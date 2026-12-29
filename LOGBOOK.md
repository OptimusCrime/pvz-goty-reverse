# Logbook

## Current focus
1. **The running game:** nothing is `observed` yet. Order for the first run: `python tools/watch.py`, then `python tools/follow.py`, both read-only; then the observer (`tools/probes.py`, `launcher --wait`). Start the game from Steam.
2. Real player files and saved levels: `tools/userfile.py`, `tools/savedlevel.py`, once the game has been played on this PC.
3. Reading is done apart from what is left out on purpose (licence, registration, beta login, C runtime) and stream and number formatting code of the C++ library. What remains is the check in the running game.

## Open questions
- Does the observer work in the real game? Checked only on our own program so far.
- Each note ends with what is still unknown in its part.
- Moving the players to Steam's cloud (0x470cd0) erases the local files without looking at whether the upload worked; a copy stays in `userdata_backup/`. Read, not run.

## Session log
### 2026-12-29 (4): leftovers (static and emulator only, the game was not run)
- **Containers:** 1,223 copies of map, list, array and stream code in the framework got their role by the shape of their code (`tools/containers.py`, `re/framework_containers.md`); 22 trees, 8 arrays and 5 lists run against plain Python, all as expected. Many older names were guesses by size and wrong.
- **Small functions** of the game (367) and the framework (386), textures, mirrored and smoothed drawing: read, partly run. Player number 0x334 has no effect; `minsubdivide` makes fewer, larger textures.
- **Drawing without 3D:** the seven large drawing functions run in every colour format, no pixel differs from the rules (`re/framework_blits.md`). Four blocks of 0x58a850 can never run; 0x5b34d0 draws some parts of a sheet wrongly.
- **Libraries:** zlib 1.1.3, libpng 1.0.5, libjpeg 6b and Tremor; 662 functions with their public names (`re/libraries.md`).
- **Archive reader and buffer** run on a made-up archive (`re/framework_base.md`). Seeking from the end counts backwards; reading a line writes one byte more than asked; `..` leaves a letter of the first folder.
- **Follower with random plants** on all 122 levels and modes: 119 without difference, three gaps in the test itself (a turned zombie bites newcomers, night roof, gates), closed and those three run again. A second run with other plants and four more rules: 121 without difference, and one more gap closed (plants crushed flat by the boss). No note was wrong.
- **Follower:** four more rules (falling sun, plant timers, slowed and frozen time, ice) and `--accept`, which turns a report of the real game into statuses. Six of its rules named a wrong function (four of them no function at all); corrected, and `check_notes.py` now looks at these addresses too.
- **Audit of claims that had only been read:** 430 run in the emulator (`tools/audit_fight.py`, `audit_levels.py`, `audit_rest.py`, `audit_framework.py`, `audit_board.py`, `audit_drawing.py`, `audit_units.py`, `audit_rules.py`), 65 were wrong or incomplete and are corrected, e.g. thrown shots over water rows (40 lower, not higher), the reload of plant 47 (3,475), loot in mode 21, sun of a bitten type 1. So about one unstarred statement in six or seven may be inexact, mostly by leaving out a condition: run it before building on it.
- Own mistake put right: 0x5bd0d0 is the common part of two rectangles, not the box around both.
- **Checks:** `check_all.py` starts long tools first and runs slow ones side by side where they do not disturb each other.
### 2026-12-29 (3): the whole game mapped (static and emulator only, the game was not run)
- **Emulator:** `tools/world.py` prepares a level with the original's own code and runs its updates, with real animations. All 50 levels were played to their last wave, every mode starts.
- **Written up:** zombies, plants, board, loose objects, last enemy, mini-games, vases and zombie puzzles, garden, tree, shop, screens, dialogs, plant choice, saving, resources, music, texts, animations, particles, drawing, framework. All in `re/`.
- **Functions:** 11,201, of them 22 found inside others (code after padding). Every game function has a name; 854 runtime functions keep the names Ghidra knew, about 3,850 exception pieces are tied to their functions (`tools/unwind.py`). Without a name: 583 runtime pieces and 67 on the licence side, left alone on purpose.
- **Six parts were read by sub-agents;** their notes were spot-checked against the code and their tools run again before the commit.
- **Checks:** `tools/check_all.py` runs all of them; what the `*_rules` tools print is kept in `re/runs/` and compared.
- **Second reading:** six readers who had not written the notes checked them claim by claim. Around a hundred corrections; the worst were swapped things
  (prizes at the end of a level, directions of type 28, cymbals and drums, "hidden" and "coming soon"). Settled on the way: what the zombie puzzles wait for, the mixes of mode 70, adding without 3D, smoothing.
  The original's own player save agrees with `tools/userfile.py` to the last byte. A third reader did most of the rest: resources, texts, screens, music, start-up.
- **Run instead of read:** `tools/more_rules.py`, 157 runs of rules that were only read (waves, targets, ice, lessons, achievements, presents); six corrections, among them flags mistaken for rounds in modes 1 to 15.
- **Leftovers written up:** packets, shop, texts, cloud, credits, storm, small parts of modes, and the framework: window, input, parsers, widgets, drawing, fonts, picture files, sound. Of 1,717 small PNG files every one comes out as with our own decoder. The game never uses its FMOD code, shared cache or advertisements.
- **Observer:** `Effects_Update` jumps into its own first bytes, which a hook replaces: such functions are now left out. Threads stand still while hooks are set; checked five times on our own busy program.
- **Follower:** drops samples taken in the middle of an update, records everything it reads (`analysis/observed/*.tape`) so later checks can run on old sessions, and also checks packets and straight shots.
  Tried on a process of our own that mirrors an emulated level: watcher and follower attach and report without a difference. That is not the game; nothing is `observed` yet.
- **All 50 levels and 72 modes followed in the emulator** (`tools/follow_all.py`; the modes without plants, so many end early): no difference left. On the way the sled team's states turned out wrong in the notes and those of mode 23 missing.
- **States:** every state the code writes into a zombie or plant record was compared with the notes; about 25 were missing and are in now, most of them run (`tools/state_rules.py`).
- **For the first real run:** `tools/follow.py` compares a running level with 20 findings; tested on emulated levels, three rules broken on purpose were noticed.
### 2026-12-29 (2): the board, saved levels, animations (static only, the game was not run)
- **Board:** six object pools with their record sizes, ids and flags; update order; sorted drawing (`re/board.md`).
- **Saved levels:** whole order known from the shared load and save code (`re/saved_level.md`). No saved level on this PC to check it with.
- **Compiled animations:** decoder checked on all 144 files, 4.38 million values, equal to the readable files apart from white space and escaping.
- **Particles and trails:** all 107 files decode to the last byte and agree with the readable ones, all 2,129 values over time included.
- **Player files:** layout read from the code (`re/user_file.md`), reader written; no real file on this PC to check it with.
- **Records:** allocators, initialisers and the main fields of zombies, plants, projectiles and coins (`re/records.md`).
- **Waves:** planning, points, big waves and countdown (`re/waves.md`).
- **Property tables:** zombies, plants, sounds, particles, animations, modes, levels (`re/tables.md`).
- **Combat:** zombies' starting values, order of damage, projectile damage and splash, plant fields and per-type routines (`re/records.md`).
- **For the first real run:** `tools/probes.py` writes the address list, `tools/watch.py` checks the findings read-only.
- **Definition tables:** the program's own field lists, extracted (`re/definitions.csv`): the way into particles and trails.
### 2026-12-29 (1): foundation
- Found the game inside the wrapper; stored in plain form, nothing had to be decrypted.
- Inventory: 11,179 functions, 2.9 MB (127 of them missed by Ghidra, recovered from vtables); 135 vtables with class names, 60 without (mostly the game's own screens and widgets).
- `main.pak` format established and checked on the whole file.
- Launcher and observer built; the check counts exactly 1,000 of 1,000 calls.
- Tried the original directly: the wrapper stopped with "Unable to load Steam.dll", no game process, nothing hooked. That process was ended.
- Start-up path (`re/startup.md`) and thirteen screens (`re/screens.md`) mapped.
