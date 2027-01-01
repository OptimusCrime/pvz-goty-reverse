# How a function is rewritten

Behaviour is fixed, the shape is free: same result, same writes, same calls to the outside, same random numbers. The code is ours: written from what the
function does, as somebody would who knows the rules of the game, not a transcription of the instructions and never pasted from a decompiler.

1. **Read it:** the note in `re/` (column doc of `re/functions.csv`), then `python tools/code.py <name>` (every instruction, constants with their value).
2. **Write it** in `src/pvzre/<folder>/<area>_<topic>.cpp` (folders: `re/source_structure.md`), up to about 300 lines a file, plain C++ in `namespace pvzre`, one comment line where the rule is not obvious.
   The declaration starts at the beginning of a line; `REPLACE(address, bytes taken off the stack, name, where each argument is)` follows it. `REPLACE_VOID` for void, float, double.
   - Fields: `game/records.h` (add missing ones there in place of a piece of an `unknown...` gap, in their order, with the original's offset and what it is beside them; do not rename others'; the size check below the record tells when a gap does not fit). Kinds: `game/kinds.h`. Tables and variables of the original: `game/tables.h`.
   - A number with a meaning gets a name. What several files need is an `enum class` in `game/kinds.h` (`ZombieState`, `PlantState`, `AppState`, `HeightKind`, `Holds`, `Lesson`, `SquareKind`, `RowKind`, `HeadItem`, `ShieldKind`, `ItemKind`, `CoinKind`, `wares`) and the type of the record's field, so that the compiler finds a wrong one. Several functions that do the same share a helper.
   - Another rewritten function is called by its name (declare it at the top of the file). One that is not rewritten yet gets an `ORIGINAL(...)` line in a header of your area,
     `game/<area>_originals.h`; `REG(ecx, 0) STACK(1)`: argument 0 in ecx, 1 on the stack. Stack arguments: last one first, before the registers. Virtual functions: `CallVirtual(object, &WidgetTable::Resize, x, y, width, height)` (`framework/tables/`); a new entry gets its arguments from the function that stands there, never from the call alone. What stands in a table of ours is written in `our_*_tables.cpp` (`docs/own_program.md`, step 7); after a change there `python tools/check_tables.py`. Objects of Steam, DirectX and libraries: `CallForeign<Result>(object, place in bytes, ...)`.
   - The C library (memory, files, `sprintf`, time) only through `framework/library.h`: one name for each function, and the one place where the program of its own will put today's library.
   - png, jpeg, zlib and Ogg the same way through `framework/misc/file_libraries.h`.
   - The address of a function of ours that others call back: `PLACE_OF(0x633450, ImageLib_ErrorExit)`, not the bare address. The DLL hands over the original's place, the program of its own the function itself.
   - No Windows, no assembler, no `long`, no addresses outside the macros and `tables.h`.
   - Look first for a header that declares it for everybody: `framework/texts.h` (texts), `framework/containers/container_functions.h` (lists, maps, sets, rows; `PlaceAt` makes a place of its two halves), `framework/graphics/drawing.h` (drawing on a canvas), `framework/graphics/graphics_functions.h` (cards, windows, pictures, fonts), `game/effects/effects.h`, `game/definitions/definitions.h`. No private `ORIGINAL` line for a function that is ours.
   - Recording and playing back hook some functions of the original (`HOOKED` in `tools/settle.py`). Call those by their address (`ORIGINAL`), ours too: a direct call would pass the hook by, and the playback goes wrong far away from the cause.
     Where ours takes the place of instructions that recording changes, it asks a seam of `replay/seams.h`, which is empty without a recording.
   - Texts from a pattern: `Text_Format(&text, pattern, values...)` (`framework/misc/text_print.h`), as many values as wanted; a fraction as `Fraction{x}`.
   - Texts of the game are named by place: `GameText(0x...)` where one is used, `constexpr GameTextAt kName{0x...};` as a constant (it is not copied: `kName.Letters()` for a template or `...`). No `reinterpret_cast<const char*>` of an address.
   - Variables and tables by place: `T& g_name = GameVariable<T>(0x...)` (`game_data.h`); a pointer as a constant outside of functions is `constexpr GamePlace<T> g_name{0x...};` (`.At()` for a template or `...`), never `T* const g_name = ...`, which is empty until the program starts.
3. **What must stay exact:** order and number of random numbers and of calls; widths and signs; rounding. The original calculates on the x87 unit with 53 bits:
   an intermediate that it stores as float (`fstp dword`) is a `static_cast<float>`, everything else stays `double`. `test ah, 1`: less; `test ah, 0x41`: less or equal; `test ah, 5` + `jnp`: less. Conversion to whole numbers cuts off.
   A sum that the original keeps on the unit has its first term as `double`: `static_cast<double>(place.x) + 800 - 71.0`. `int + float` turns the whole number into a float first (wrong from 16 million on, found in `MainMenu_Update`),
   and `float - float` is exact only because this compiler calculates on the x87 unit: with SSE, on 64 bits or macOS, it rounds.
4. **Prove it:** `python tools/build.py pvzre && python tools/emutest.py <name>`. It must be the same in every case and every condition must be seen both ways. Look at a difference before changing anything:
   usually a field, a sign or an argument's place. A way that really can not happen goes into `re/unreachable.csv` with the reason (`0xfrom->0xto`, or `0xfirst..0xlast` for all jumps between);
   "the tester does not get there" is no reason: then the tester needs better arguments. A state of one function goes into `tools/emunudges.py`;
   random numbers there with `new_numbers` (the whole generator). A way that is open with every seed has a cause: look at what the original compares there before adding time.
5. **After a batch:** `python tools/play_both.py some 2000`: whole levels with everything in place, all memory equal.

Types of arguments the tester knows: records (`Plant*`, `Zombie*`, `Board*` ...), `Record**` (a cursor), `Rect*` (room for a result), kinds and numbers, `float`, `bool`. A pointer called `target` or `maybe` is sometimes null.

## Proven and not yet proven
`re/verified.csv` lists every function that is written; `ok` 1: the same as the original in the emulator with every condition seen both ways. The others are in the source too, but they are drafts: `session.py play <name> ours`
leaves them out (`--all` takes them in). `python tools/find_wrong.py <recording> <list>` plays an exact recording in the running game with some of them in place and halves the list until it has the one that breaks it.
Helpers that work at the same time: a scratch folder and a `PVZRE_BUILD` each.

`--rounds 3` looks again, with other numbers, at functions that agree but have not shown every way; the ways add up (a whole run does it by itself). Files called `*.cpp.draft` are not built: written, not proven.

## Several areas at once
- What a new area needs in the tester is one row of `AREAS` in `tools/emutest.py`: its files, its outfit (written before the level is remembered; in a case only through pokes), ways that can not happen, and how long and how often to look.
- `python tools/emutest.py --names=<file> --note` tests a list and renews only its rows in `re/verified.csv`.
- After joining: no address twice, then `python tools/settle.py`. It turns `ORIGINAL` lines into direct calls where both sides are written with the same types; `Same<...>` (`replace.h`) stands between two views of one record (name the function with its namespace; a wrapper with the function's own name finds itself first and calls itself for ever, so there the cast with its types stays; `same_program.py` shows that as `jmp 0x0`)
  and refuses arguments of another size or a float for a whole number. Functions in a namespace of their own keep the way through the address.
- Then `python tools/play_made.py --all some`: a mistake that needs two functions shows only there. `tools/find_wrong.py` halves the list down to the one.

## Records
- One record for each object (`game/records.h`, `framework/**/…_record(s).h`). Before describing one, look for it there: a screen or button begins with `Widget`, a dialog with `Dialog` or `BaseDialog`, the game's `App` with `Program`.
- Behind each field stands the original's offset; `python tools/two_views.py offsets` compares these comments with the compiler, and `tools/two_views.py` tells whether two views of one object drift apart in 64 bits. Sizes and offsets of records with pointers are asserted with `In32Bits(...)`.
- A member of a derived record hides one of the same name below it: `App::title` is the title screen, `Program::title` the window's words; the almanac has its own pointer to the app besides that of `BaseDialog`.
- A record with unused bytes between its fields that is compared or copied whole starts with `{}`.
- What recording hooks is called through `framework/app/recorded.h`, not through an address of one's own. When a call by address becomes one by name, compare the order of the arguments: the name's may be another (that is how the sign in the main menu lost its name for a while).

## Changing the shape of finished code
Names, enums, folders: build before and after, then `python tools/same_program.py <old dll>`: every function must be the same, instruction by instruction. What differs is looked at and tested again.
