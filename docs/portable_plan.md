# Without Windows: window, drawing, sound and files through SDL

The program of its own (`docs/own_program.md`, `docs/64bit_plan.md`) reached Windows in one place only: the original's table of imports, which `own_program/player_copy.cpp` fills by name. In the portable program these names lead to functions of ours in `src/portable/`, written with the C++ library and SDL 3. The game's own code stays the same. The approach is that of `../settlers3-reverse`.

## Builds
| What | How |
|---|---|
| on Windows, 64 bits | `PVZRE_BITS=64 PVZRE_PORTABLE=1 PVZRE_BUILD=portable python tools/build.py pvz` |
| its recordings, hidden | `PVZRE_OWN_BUILD=portable python tools/play_recording.py` |
| on Linux, with clang, under WSL | `MSYS_NO_PATHCONV=1 wsl -d Ubuntu -- bash tools/linux_build.sh` |

Outside of Windows the program is always portable. The Linux build **downloads nothing**: it takes the libraries that the build on Windows has fetched, so that one has to be made first.

## Who answers what
| Of Windows | Here |
|---|---|
| table of imports | `own_program/imports_portable.cpp`; what nobody answers says so in `pvz.log` once, by name |
| DirectDraw | `direct_draw.cpp`, `screen.cpp`: surfaces of 32 bits in ordinary memory, one of them shown |
| DirectSound | `direct_sound.cpp`, `audio.cpp` |
| `bass.dll` | `music.cpp`: scores with libopenmpt, the one recording with Tremor |
| windows, messages, keys, mouse | `windows.cpp`, `input.cpp`, `message_boxes.cpp`, `pointers.cpp` |
| files, folders, the registry | `files.cpp`, `paths.cpp`, `settings.cpp` (a text file beside the players) |
| threads, locks, time | `locks.cpp`, `clock.cpp` |
| fonts of the system | `letters.cpp`: SDL's small letters; the game shows them only in views for its makers |

Steam is asked the same two questions as before, with the same consequence, through its own library on each system.

## What other compilers need to be told
`CMakeLists.txt` has the switches for clang:
- no joining of steps in a calculation (`-ffp-contract=off`), a `char` with a sign on every processor,
- records may be looked at through other views of them,
- a function may be asked of an object that is not there, as in the original. Without `-fno-delete-null-pointer-checks` clang takes that question out.

## Still missing
- Played on Linux: that needs a Steam for Linux that says the game is owned. WSL has none; the program is only seen to read the player's copy, and to refuse without one.
- Is the picture the same? The checksums say nothing about it: `tools/compare_pictures.py` compares two builds point by point.
- Is the sound right? Music, loudness and speed have not been listened to.
- Direct3D, as in every 64-bit build: the game draws without it.
- Steam's cloud and achievements.
- macOS: not tried.
