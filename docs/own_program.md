# A program of its own: the plan

Libraries (5 and 6) and start (4) written and compared, the rest not started; measured on 2026-12-31. Goal: the game runs without one instruction of the original program. The user's own copy is read as data only, at runtime; nothing of it comes into the repository.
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

In the sources 106 functions are the libraries' and have a second side for the program of its own (steps 5 and 6). What has none yet (2026-12-31):
the adverts (3), the test login (1), the page for the browser made from a file with gaps (8 functions of the C++ library's streams; no direct call of it is known, it only stands in two tables of virtual functions), the report about the computer (1), and what asks the licence client (4, not looked at).

**Left out, not rewritten:** adverts, the HTTP transfers behind them and the beta login. The list of adverts is not delivered, so the game never reaches them (`re/framework_app.md`).
The report about the computer and the crash report only run when something fails; the program of its own gets a plain message instead.

## Way (proven in Settlers 3)
1. **Our own exe holds the place 0x400000 to 0x81E000 free.** `src/pvzre_host` does so already for the checks (base 0x300000, a section of its own).
2. **Read the user's `PlantsVsZombies.exe`**, find the inner program (offset 0x1A71A2, checked by its time stamp), copy only constants, variables and resources. The range of the code is filled with `int 3`.
3. **A jump to ours** at the address of every function of ours, so tables of virtual functions work as they are. Whatever is missing stops at its address and so names itself.
4. **Our own start:** the 39 global objects: 33 are built by `BuildGlobals` (`framework/app/start_globals.cpp`), every byte as by the original's list (`python tools/check_globals.py`). Left out are the HTTP transfer, the crash report, the list of lost memory, the library's record of the player's language (2 entries) and the numbers of the licence client, which nobody looked at. Then the program's start (`WinMain`), which is ours already (`Game_Main`, `game/app/make_app_main.cpp`) and asks Steam as the original does.
5. **The C library's functions** by those of today's compiler: **written**, `src/pvzre/framework/library_own.cpp` behind `library.h`, switched on by `PVZRE_OWN_PROGRAM`. Memory taken by one library must not be given back to the other: all of them change together.
   `python tools/check_library.py` asks it and the original's (in the emulator) the same: letters, comparing without case, `rand`, `atoi`, `log10`, `pow`, printing and reading whole numbers are the same. `sin` and `cos` are for every angle asked up to 1e9, `atan2` as float, which is what all three places keep.
   One trap found: today's `iswspace` takes 0x85 for a blank, the original's does not, and the XML files are read with it. Ours follows the original.
   Left: printing real numbers differs in halves, in exponents (`e-010`) and beyond 17 digits, which only the log shows. Reading them differs for `nan`, `inf`, `0x10` and `1e+`; all 15,824 different numbers in the text files of `main.pak` are read the same (`check_library.py files`).
   An error thrown keeps only its kind as words; everything that catches one takes any kind and does not look into it.
6. **png, jpeg, zlib, Ogg** by the libraries themselves, from their authors: **written**, `framework/misc/file_libraries_own.cpp` behind `file_libraries.h`, fetched by `cmake/Libraries.cmake` only when asked for. jpeg is the original's version, 6b, because the colours depend on how it calculates.
   `python tools/check_unpacking.py` compares pictures, sounds and packed definitions of `main.pak` with what the original makes of them in the emulator (`tools/unpack_original.py`), by checksums.
   Result (2026-12-31): **all 2,902 the same**: 2,412 png, 72 jpg, 167 ogg, 251 packed definitions. The gif files are read by our own code.
   How the player's language writes numbers goes the same way: `framework/misc/number_style.h`.
   `python tools/build.py own_parts` compiles all our functions as for the program of its own; no function of ours is without a body there.
7. Then, one area at a time, constants and variables by address become our own; that is what 64 bits and macOS need. What the constants are (sources, 2026-12-31):
   - 1,861 texts, mostly names of pictures, animations and files. They are the game's, so they stay in the user's file. All of them go through one function, `GameText(place)` (`src/pvzre/game_text.h`); constants (`GameTextAt`) and tables hold only the place. The program of its own changes that function alone, so that it reads from the user's file.
   - 121 tables of functions: they become virtual functions of our classes, together with the records they belong to.
   - about 30 others: ids of DirectX, which go away with it, places of imported functions, single letters. Numbers and tables of numbers are ours already.

Proof: the recordings of `tools/play_made.py`, played by the program of its own, every checksum the same.

## To be decided by the user
**Steam and the licence.** The licence check stays as it is, and the client's code is not analysed. A program of its own does not contain it, so what it asks before it plays (the files alone, or a running Steam that says the game is owned) is not for us to settle.
Until then only the parts that do not depend on it are built, and no exe that plays the game is made.
