# 64 bits, and away from the original's exe

The approach is that of `../settlers3-reverse`: first a build that compiles, then one that runs with low addresses, then with high ones, each judged by the recordings. The 32-bit builds stay and keep proving the same sources.

## Builds
| What | How | Folder by custom |
|---|---|---|
| `pvzre.dll`, joined to the original | `python tools/build.py` | `build/x86` |
| program of its own, variables at the original's places | `python tools/build.py pvz` | |
| the same with room of its own (**detached**) | `PVZRE_OWN_PLACES=1` | `build/places` |
| 64 bits, every address below 2 GB | `PVZRE_BITS=64 PVZRE_LOW=1` | `build/x64low` |
| **64 bits** | `PVZRE_BITS=64` | `build/x64high` |

`PVZRE_BUILD=<name>` chooses the folder; `PVZRE_OWN_BUILD=<name> python tools/play_recording.py` plays the recordings with it. In 64 bits the variables always have room of their own.
`PVZRE_GUARD=1` while playing puts every block of memory at the end of a page of its own and never uses it again (`framework/guarded_memory.cpp`): writing behind a block or into a freed one then stops at the instruction that does it.
`python tools/play_live.py` lets the program play by itself and end. Recordings are stopped before the end, so only this showed that two lists of the program's record were still as wide as with 32 bits, and that an array was given back at the wrong place.

## What still comes from the player's `PlantsVsZombies.exe`
Read as a file, not loaded and not run: the game's texts, its tables, the first values of variables, pictures and pointers among its resources. None of it may be in the repository. No instruction of it is used, and in the detached builds nothing lies at its addresses; a number such as `0x725964` is only the name of a place in the copied data.

## What had to change
1. **Records.** Every distance counted by hand is a field or `offsetof` now. Records that Windows, DirectDraw, files or the sound library give us keep their own sizes, which are others in 64 bits; only records in files are packed.
2. **Tables of fields of the definitions** (`definition_layouts.cpp`): built from our own records instead of read from the original's data, whose distances are those of 32 bits.
3. **Arithmetic** (`src/pvzre/real.h`). Direct3D sets the x87 to 24 binary digits, so the original rounds after every single step. A 64-bit processor keeps 53 digits until a result is stored, and then the last bit of a zombie's speed differs (`made-level1`, update 977). `Real` rounds each step; in 32 bits it is a plain `double`, and the machine code stayed the same.
   The x87 keeps its wide range while it does that: numbers too small for a float still have 24 digits. One recording needs it (`made-mode23`, update 2674).
   `python tools/chains.py` lists calculations of several steps that still are plain `double`: none.
4. **Steam** is asked through the 64-bit part of its own installation, the same two questions as before and with the same consequence.

## Missing in 64 bits
- Music: the game's `bass.dll` has 32 bits. `own_program/silent_music.cpp` answers in its place and plays nothing. Sounds are not concerned.
- Direct3D 7, which Windows only has for 32 bits: the game draws without it, as it does on a computer without such a card.
- Steam's cloud and achievements are not connected.
- JPEG 2000, whose library is not there in the original either.

The first two go away with a layer for window, drawing and sound that is not tied to Windows, which macOS needs anyway.
