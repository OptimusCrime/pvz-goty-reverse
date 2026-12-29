# Logbook

## Current focus
1. **Observer in the running game:** needs the game started from Steam (see Open questions).
2. Confirm that 0x731c50 -> 0x868 is the board while a level runs, and that 0x419190 is called for each update.
3. Then the board's update order and the layouts of the objects it holds.

## Open questions
- Does the observer work in the real game? Checked only on our own program so far.
- Meaning of the four options of the triangle drawers; 28 of the 86 string-free functions are not registered there.
- Region borders in `re/regions.csv` are estimates from strings and vtables.

## Session log
### 2026-12-29 (1): foundation
- Found the game inside the wrapper; stored in plain form, nothing had to be decrypted.
- Inventory: 11,179 functions, 2.9 MB (127 of them missed by Ghidra, recovered from vtables); 135 vtables with class names, 60 without (mostly the game's own screens and widgets).
- `main.pak` format established and checked on the whole file.
- Launcher and observer built; the check counts exactly 1,000 of 1,000 calls.
- Tried the original directly: the wrapper stopped with "Unable to load Steam.dll", no game process, nothing hooked. That process was ended.
- Start-up path (`re/startup.md`) and thirteen screens (`re/screens.md`) mapped.
