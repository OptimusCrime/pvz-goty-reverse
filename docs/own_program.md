# A program of its own

**It exists since 2027-01-01** (steps 1 to 6): `python tools/build.py pvz` makes `pvz.exe` and `pvz_game.dll`. Without one instruction of the original's it plays like the original in the emulator; on a real screen it has not run yet.
Goal: the game runs without one instruction of the original program. The user's own copy is read as data only, at runtime; nothing of it comes into the repository.
`pvzre.dll` stays beside it: comparing and playing back recordings need the original.

## What our code still needs of the original (`python tools/ties.py functions`)
| What | Number |
|---|---:|
| functions still the original's | 137 |
| of them the C and C++ library | 69 |
| png, jpeg, zlib, Ogg | about 45 |
| adverts, network, report about the computer, streams, licence client | the rest |
| constants and tables by address | 2,110 |
| variables by address | 1,496 |
| imported functions of Windows | 145 |

In a running level none of the original's functions runs any more: 60 updates of level 1, level 10 and mode 26 in the emulator (`python tools/left_running.py <level> <updates>`; without ours it counts 149 in level 1).
Not measured: loading, menus, sound, and what the emulator replaces by a stand-in.

The start-up list of the original (`_initterm`) has 39 entries that build global objects. Nearly all call constructors that are ours already.

`python tools/ties.py own functions` counts the same for the program of its own (2027-01-01): none of the original's functions is left. What it still lists are functions that do nothing (`kEmptyPlaces`) and plain numbers that look like an address.

**Left out, not rewritten:** adverts, the HTTP transfers behind them and the beta login. The list of adverts is not delivered, so the game never reaches them (`re/framework_app.md`).
The report about the computer and the crash report only run when something fails; the program of its own gets a plain message instead.

## Way (proven in Settlers 3)
1. **Our own exe holds the place 0x400000 to 0x81E000 free**: `src/own_program/main.cpp`, at 0x300000 with an empty section behind it. All else is in `pvz_game.dll`, so that the emulator can load it, too.
2. **Read the user's `PlantsVsZombies.exe`**, find the inner program (offset 0x1A71A2, checked by its time stamp), copy only constants, variables and resources. The range of the code is filled with `int 3` (`own_program/player_copy.cpp`). Windows' functions are connected as the original's table of imports names them; two of them are ours, because the game asks for "its own" file and module.
3. **A jump to ours** at the address of every function of ours, so tables of virtual functions work as they are. Whatever is missing stops at its address and so names itself. Places where the original does nothing at all, which stand in many tables, are written as what they are (`kEmptyPlaces`).
4. **Our own start:** the original's list has 319 entries from 0x6D5498 on. `BuildGlobals` (`framework/app/start_globals.cpp`) builds the global objects, `SetStartValues` (`game/app/start_values.cpp`) fills the tables and times of the game itself: the course of the introduction, the colours of the zombatar, the marks in texts, the number of the build for saved levels. Every byte as by the list (`python tools/check_globals.py`). Left out are the HTTP transfer, the crash report, the list of lost memory, the library's record of the player's language (2 entries), the numbers of the licence client, which nobody looked at, and two things that nothing reads.
   Until 2027-01-01 the check began in the middle of the list, at 0x6D58FC, and the whole second part was missing: the introduction was over at once. The emulated levels could not show that, because their memory comes from the original; the first recording did. Then the program's start (`WinMain`), which is ours already (`Game_Main`, `game/app/make_app_main.cpp`) and asks Steam as the original does.
5. **The C library's functions** by those of today's compiler: **written**, `src/pvzre/framework/library_own.cpp` behind `library.h`, switched on by `PVZRE_OWN_PROGRAM`. Memory taken by one library must not be given back to the other: all of them change together.
   `python tools/check_library.py` asks it and the original's (in the emulator) the same: letters, comparing without case, `rand`, `atoi`, `log10`, `pow`, printing and reading whole numbers are the same. `sin` and `cos` are for every angle asked up to 1e9, `atan2` as float, which is what all three places keep.
   One trap found: today's `iswspace` takes 0x85 for a blank, the original's does not, and the XML files are read with it. Ours follows the original.
   Left: printing real numbers differs in halves, in exponents (`e-010`) and beyond 17 digits, which only the log shows. Reading them differs for `nan`, `inf`, `0x10` and `1e+`; all 15,824 different numbers in the text files of `main.pak` are read the same (`check_library.py files`).
   An error thrown keeps only its kind as words; everything that catches one takes any kind and does not look into it.
6. **png, jpeg, zlib, Ogg** by the libraries themselves, from their authors: **written**, `framework/misc/file_libraries_own.cpp` behind `file_libraries.h`, fetched by `cmake/Libraries.cmake` only when asked for. jpeg is the original's version, 6b, because the colours depend on how it calculates.
   `python tools/check_unpacking.py` compares pictures, sounds and packed definitions of `main.pak` with what the original makes of them in the emulator (`tools/unpack_original.py`), by checksums.
   Result (2026-12-31): **all 2,902 the same**: 2,412 png, 72 jpg, 167 ogg, 251 packed definitions. The gif files are read by our own code.
   How the player's language writes numbers goes the same way: `framework/misc/number_style.h`.
7. Then, one area at a time, constants and variables by address become our own; that is what 64 bits and macOS need. **First part done (2027-01-01):** every place of the original's data goes through `src/pvzre/game_data.h` (`GameVariable<T>(place)`, `GameAddress`, `WindowsFunction`, and `GamePlace<T>` for constants outside of functions) or `game_text.h`; nothing else makes an address of such a number (`check_own_program.py` looks for that). The machine code stayed what it was but for 79 of 6,724 functions, which read a constant from memory once more; those with a name agree with the original. Not done by that: the numbers are still the original's, and records still hold pointers of 4 bytes. **Second part done (2027-01-01):** our functions call each other by name. 770 calls still went by the original's address, through assembler that no 64-bit compiler takes; only the calls of the 12 functions that recording hooks (`HOOKED` in `tools/settle.py`) and of libraries that the program of its own replaces still do. `python tools/wide.py` lets a 64-bit compiler read every source: 4,414 complaints before, 267 after. **Third part done (2027-01-01): a 64-bit compiler takes every source** (`wide.py`: nothing left but the header of Tremor, which it does not fetch). Addresses are kept in `std::uintptr_t` or in their real type; what recording hooks is called through `framework/app/recorded.h`; the sizes of records with pointers are checked with `In32Bits(...)` (`src/pvzre/layout.h`). That it compiles does not mean that it would run. **Fourth part done (2027-01-01): records are ordinary structs.** The 1,490 fields that were given by their offset are members now, with the original's offset beside each; offsets, sizes and alignment came from the 32-bit compiler itself, and the machine code is the same. **Fifth part done (2027-01-01): one record for each object.** Two files that described the same object, each with only the fields it used, would drift apart as soon as a pointer has 8 bytes; `App` is now a `Program` with more behind it, screens and the board are `Widget`s, shop and almanac are dialogs, a player begins with its name. `python tools/two_views.py` asks the 32-bit and the 64-bit compiler about every pair of types that still meets in a call: 117 pairs, none drifts apart. Fields fetched by a handwritten offset (`FieldAt`) went from some 180 uses to 3. Objects are made with the size of their record. **Sixth part done (2027-01-01): calls through tables of functions are checked by the compiler.** Every kind of object has a struct that names the entries of its table with their arguments (`framework/tables/`), and some 1,020 calls name the entry instead of a place in bytes: `CallVirtual(widget, &WidgetTable::Resize, x, y, width, height)`. 6,199 of 6,271 compared functions kept their machine code, the others agree with the original in the emulator. **Seventh part done (2027-01-01): the program of its own has its own tables.** 116 tables with 3,750 entries are made from our functions (`framework/tables/our_*_tables.cpp`, `game/tables/`): a copy of the table of the kind below, then the entries of its own. A small adapter (`own_table.h`) hands the object over, and the compiler checks the rest; `python tools/check_tables.py` compares every entry with the original's. The constructors name the table (`widget->table = kWidgetTable`). In 32 bits the program writes its tables to the original's places before the first object is made, so that all comparisons of memory stay valid; elsewhere they lie where the compiler puts them. In `pvzre.dll` the original's own stay. Left: the records of types in front of the tables, which the casts between kinds of pictures read (`Library_CastTo`), and the tables of the library's exceptions; maps whose functions the original shares between whole numbers and pointers (`IntMap`, `NumberMap`), which need a kind of their own each when a pointer is longer than a number; fields still called `unknown…`, where a pointer may hide. The rules for this are those of Settlers 3 (`docs/history/64bit_plan.md` there): real types, no packing, the 32-bit build must not change. What the constants are (sources, 2026-12-31): **Eighth part done (2027-01-01):** of which kind a picture or a font is, the program of its own asks its own tables (`graphics/kind_of.h`), no longer the records of types in front of the original's. Maps whose functions the original's linker made one for numbers and for addresses hold a word (`containers/game_maps.h`); every other description of their nodes is checked against them by the compiler. Found on the way: three places that gave 12 bytes for an answer of 24, and a set of numbers freed as if it were one of addresses, both wrong only with 64 bits. All 44 recordings the same.
   - 1,861 texts, mostly names of pictures, animations and files. They are the game's, so they stay in the user's file. All of them go through one function, `GameText(place)` (`src/pvzre/game_text.h`); constants (`GameTextAt`) and tables hold only the place. The program of its own changes that function alone, so that it reads from the user's file.
   - 121 tables of functions: they become virtual functions of our classes, together with the records they belong to.
   - about 30 others: ids of DirectX, which go away with it, places of imported functions, single letters. Numbers and tables of numbers are ours already.

Proof: the recordings of `tools/play_made.py`, played by the program of its own, every checksum the same.

To Windows `pvz.exe` is a program like the original: made for version 5 and looking after the screen's real size itself (`pvz.manifest`). Without that Windows would stretch its window on a screen with large points and tell it other sizes.
It finds the game's icon and pointer in the copied data, although it has not loaded that program itself (tried with `LoadIcon` and `LoadCursor`).

## What it leaves out
`framework/app/left_out_own.cpp` and `game/app/trial.h`: no adverts, no test login, no report about the computer, no licence client. It is never the trial, because Steam has said that the game is owned.
Nothing is without a side of its own any more; the last was the page for the browser (`page_files.h`), which nothing is known to call and which is therefore not tried in the program of its own.

## Checks
- `python tools/check_own_program.py`: it reads the player's copy, recording and playing back can step in, every place of the original's code that our sources name leads to something of ours, and without Steam it refuses. On a hidden desktop, nothing is shown.
- `python tools/play_both.py own`, `python tools/play_game.py own`: whole levels, and games from the main menu by a made-up player, in the emulator: on one side the original, on the other `pvz_game.dll` with the original's code area filled with `int 3`. All memory must be the same.
  Result (2027-01-01): all 50 levels and 72 modes, 200 updates each, and 29 games from the main menu, 80 actions each, the same.
  Two addresses of the stack count as the same: they are left over in fields that nobody sets. zlib is the same stand-in on both sides, because today's takes other room in memory (what it unpacks: `check_unpacking.py`).
  Found that way: the comparison by which a level's things are put in order for drawing (0x419b50), missing in the list of functions.

## Recordings
`replay/session.h` records and plays back for both programs. Here `pvz.txt` beside `pvz.exe` holds the words (none: an ordinary game), the other files are named as for `pvzre.dll`, messages go to `pvz.log`.
Where `pvzre.dll` uses Detours, here the jump at the original's address leads to the hook first (`own_program/hooks.cpp`). Steam's cloud, the registry and the data folder are kept apart as there.
Checked so far: every hook finds its place, and our code reaches the registry, the cloud and the window only through the slots that are led elsewhere. `python tools/play_recording.py` plays all recordings of `play_made.py` with it, on a desktop that is not shown, and compares the checksums of every update.
**Result (2027-01-01, Steam running): all 44 recordings, 9,001 updates each, every checksum the same as the original's.** `--show` plays on the screen: six of them tried, the same.
What had to be cured first, all of it invisible in the emulator:
- the second part of the original's start list (point 4 above);
- a call of a reader of letters in another convention, three functions of the resource manager and two deletions that stand in tables only (`check_own_program.py` now looks through all tables for such holes);
- the signature of `properties\partner.xml`: the original checks it with the licence client's code, which is not analysed. Ours accepts only the very file of the Steam edition, by its SHA-256, and refuses every other (`own_program/partner_file.cpp`);
- questions of the left-out parts that are in a recording (the list of adverts, eight registry values): during recording and playing back they are asked and the answers ignored, else the recording is out of step;
- Direct3D leaves the main thread calculating with 24 binary digits. Without it, on a hidden desktop, the last digit of random numbers differs; while playing back our program sets the same.

If the program stops at an error, `pvz.log` has a line `stopped: ...` with places and registers; `python tools/crash.py` gives them names, `tools/where.py` tells where a running one is, `tools/looks.py` compares the records of two playbacks (`--look=<from>-<to>` of `play_recording.py` and `session.py`).

## Steam and the licence, decided by the user
The licence check stays as it is, and the client's code is not analysed. The program of its own does not contain it.
**Decided (user, 2027-01-01): a running Steam is required.** `own_program/steam.cpp` asks it, before anything of the game is read, through Valve's `steam_api.dll` from the player's own copy: is Steam running, and does this account own app 3590? If not, the program says so and ends. There is no switch to leave the question out, not for tests either.
