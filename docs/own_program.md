# A program of its own: the plan

Not started; measured on 2026-12-31. Goal: the game runs without one instruction of the original program. The user's own copy is read as data only, at runtime; nothing of it comes into the repository.
`pvzre.dll` stays beside it: comparing and playing back recordings need the original.

## What our code still needs of the original (`python tools/ties.py functions`)
| What | Number |
|---|---:|
| functions still the original's | 137 |
| of them the C and C++ library | 69 |
| png, jpeg, zlib, Ogg | about 45 |
| adverts, network, report about the computer, streams, licence client | the rest |
| constants and tables by address | 2,096 |
| variables by address | 1,475 |
| imported functions of Windows | 145 |

In a running level none of the original's functions runs any more: 60 updates of level 1, level 10 and mode 26 in the emulator (`python tools/left_running.py <level> <updates>`; without ours it counts 149 in level 1).
Not measured: loading, menus, sound, and what the emulator replaces by a stand-in.

The start-up list of the original (`_initterm`) has 39 entries that build global objects. Nearly all call constructors that are ours already.

**Left out, not rewritten:** adverts, the HTTP transfers behind them and the beta login. The list of adverts is not delivered, so the game never reaches them (`re/framework_app.md`).
The report about the computer and the crash report only run when something fails; the program of its own gets a plain message instead.

## Way (proven in Settlers 3)
1. **Our own exe holds the place 0x400000 to 0x81E000 free.** `src/pvzre_host` does so already for the checks (base 0x300000, a section of its own).
2. **Read the user's `PlantsVsZombies.exe`**, find the inner program (offset 0x1A71A2, checked by its time stamp), copy only constants, variables and resources. The range of the code is filled with `int 3`.
3. **A jump to ours** at the address of every function of ours, so tables of virtual functions work as they are. Whatever is missing stops at its address and so names itself.
4. **Our own start:** the 39 global objects, then the program's start (`WinMain`) written by us.
5. **The C library's functions** by those of today's compiler. All calls go through `src/pvzre/framework/library.h` already. Memory taken by one library must not be given back to the other: all of them change together.
   Compared already (`python tools/check_library.py`, the original's in the emulator, today's on this computer): letters, comparing without case, `rand`, `atoi`, `log10`, `pow`, printing and reading whole numbers give the same. `sin` and `cos` do for every angle asked up to 1e9, `atan2` as float, which is what all three places keep.
   Printing real numbers differs in halves, in exponents (`e-010`) and beyond 17 digits, which only the log shows. Reading them differs for `nan`, `inf`, `0x10` and `1e+`; all 15,824 different numbers in the text files of `main.pak` are read the same (`check_library.py files`).
6. **png, jpeg, zlib, Ogg:** the libraries themselves, from their authors, in a fitting version. Every picture and sound of `main.pak` is unpacked both ways and compared byte by byte.
7. Then, one area at a time, constants and variables by address become our own; that is what 64 bits and macOS need.

Proof: the recordings of `tools/play_made.py`, played by the program of its own, every checksum the same.

## To be decided by the user
**Steam and the licence.** The licence check stays as it is, and the client's code is not analysed. A program of its own does not contain it, so what it asks before it plays (the files alone, or a running Steam that says the game is owned) is not for us to settle.
Until then only the parts that do not depend on it are built, and no exe that plays the game is made.
