# Logbook

## Current focus
1. **Observer in the running game:** needs the game started from Steam (see Open questions).
2. Confirm that 0x731c50 -> 0x868 is the board while a level runs, and that 0x419190 is called for each update.
3. What each zombie state (0x28) means; which routine sets which is quick to list.
4. Run `tools/watch.py` in a level: checks pools, ids, number of waves and each wave's cost against the notes.
5. Check `tools/userfile.py` and `re/saved_level.md` on real files, once the game has been played on this PC.

## Open questions
- Does the observer work in the real game? Checked only on our own program so far.
- Meaning of the four options of the triangle drawers; 28 of the 86 string-free functions are not registered there.
- Region borders in `re/regions.csv` are estimates from strings and vtables.

## Session log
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
