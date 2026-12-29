# Logbook

## Current focus
1. **Observer in the running game:** needs the game started from Steam (see Open questions).
2. Then the application object's virtual functions, the main loop, and the board object.

## Open questions
- Does the observer work in the real game? Checked only on our own program so far.
- Meaning of the four options of the triangle drawers; 28 of the 86 string-free functions are not registered there.
- Region borders in `re/regions.csv` are estimates from strings and vtables.

## Session log
### 2026-12-29 (1): foundation
- Found the game inside the wrapper; stored in plain form, nothing had to be decrypted.
- Inventory: 11,052 functions, 2.9 MB; 135 vtables with class names, 51 without (mostly the game's own screens and widgets).
- `main.pak` format established and checked on the whole file.
- Launcher and observer built; the check counts exactly 1,000 of 1,000 calls.
- Tried the original directly: the wrapper stopped with "Unable to load Steam.dll", no game process, nothing hooked. That process was ended.
- Start-up path documented (`re/startup.md`).
