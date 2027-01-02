# Logbook

## Current focus
1. **Rewriting the game in our own C++** (`src/pvzre`, `docs/rewriting.md`): 4,410 functions are joined and **every one is proven** (same in every case, every way seen; `re/verified.csv` has no `ok` 0).
   Still the original's: the crash report and the report about the computer, the C library, png, jpeg, zlib, Ogg. Adverts, HTTP and the beta login are never reached and stay unwritten.
   **The program of its own exists** (`docs/own_program.md`, `pvz.exe`): in the emulator it plays without one instruction of the original. With a running Steam it plays all 44 recordings, every checksum the same. It has its own tables of functions. Its variables can lie in room of their own. **In 64 bits it plays all 44 recordings too** (`docs/64bit_plan.md`). Window, drawing, sound and files through SDL (`docs/portable_plan.md`) exist and build on Windows and on Linux. **Next, with Steam running: all 44 recordings with the portable and the 32-bit builds**, then pictures and sound compared.
2. **A longer recording by the user** (20 minutes, no Alt+Tab): `python tools/session.py record <name>`; it holds what the made-up player never does.
3. Later: standalone program with the user's own files, then macOS and 64 bits, then new modes and plants.

## Open questions
- One recorded game (level 45) hung once at its start with an empty trace; 16 repeats were fine. Not explained.
- Does the observer work in the real game? Checked only on our own programs so far (`pvzre.dll` does).
- A drag that leaves the window to the left or above is recorded wrongly by the original (12 bits without a sign); not cured.
- Each note ends with what is still unknown in its part.
- Moving the players to Steam's cloud (0x470cd0) erases the local files without looking at whether the upload worked; a copy stays in `userdata_backup/`. Read, not run.

## Session log
### 2027-01-02: without Windows, and a crash of the computer
- **The program of its own through SDL** (`src/portable/`, 64 bits): 13 recordings of 9,001 updates with every checksum the same, on a hidden desktop; the other 31 were cut off by the crash. **Since then the sources have changed and no recording was played again** (Steam was not running). Nothing seen on the screen, no sound heard.
- **clang on Linux takes every source** and the program links (`tools/linux_build.sh`); it reads the player's copy (`--prepare`) and ends with a message where no game is installed. Not played there: WSL has no Steam.
- **The computer stopped at 01:25** in the driver of the Wi-Fi card (`bcmwl63a.sys`), as on 2026-12-12 at the same instruction. WSL was fetching libpng for us at that moment; whether that was the cause is not known. The Linux build fetches nothing any more. `main_portable.cpp` had become zeros and was restored.
- `pvzre.dll`: the 106 functions of the changed files agree with the original one by one; `DDImage_NormalBlt` missed two of its 504 ways under load and saw all of them alone. Level 1 and mode 26 the same for 200 updates. Not run in the real game.
- Found by the checks: `Library_PrintList` wrote one letter behind the room it was given (its callers have that room); files were opened so that nobody else could read them. Both cured.
- Three checks were wrong, not the program: `library_check` called a destructor in the original's way (since `5047bcf`); the stand-in of `check_pvzre.py` lacked what playing back now asks of Windows through the game's own table; the observer's test program could land so low in memory that Detours found no room, now it lies where the game does.

### 2027-01-01, late: detached, and 64 bits
- **The 64-bit program plays all 44 recordings of 9,001 updates, every checksum the same as the original's**, with addresses above 4 GB (looked at from outside: nothing of ours lies below). On a hidden desktop; not yet seen on the screen. Steam is asked there too.
- **Detached:** nothing lies at the original's addresses any more in 64 bits and with `PVZRE_OWN_PLACES`; the player's exe is only read as a file. All 44 recordings the same with the detached 32-bit build, before the arithmetic below; after it three of them, and three with the build at the original's places.
- **Arithmetic:** the original rounds to 24 digits after every step, a 64-bit processor does not. New type `Real` (`src/pvzre/real.h`), new check `chains.py`. It did not change the 32-bit code: 0 of 6,296 functions differed by the type alone.
- **The program's end** was wrong in 64 bits and no recording showed it: two lists in the program's record still had their 32-bit width and ran into the fields behind them, and the trails were given back at the wrong place. Found with the new guarded memory (`PVZRE_GUARD=1`) and the new `play_live.py`.
- Half an address was taken for a small number when a part of an animation is drawn; it depends on where Windows puts the memory, so most runs did not show it. Cured; afterwards all 44 recordings and eight games of `play_live.py` in 64 bits with guarded memory.
- `pvzre.dll`: 42 functions changed in their instructions by the records, all the same as the original in the emulator; whole levels 1, 45 and mode 26 the same for 4,000 updates (`play_both.py some`, the others were still running). Not run again in the real game.
- Silent or missing in 64 bits: music (the game's `bass.dll` has 32 bits), Direct3D, Steam's cloud and achievements.

### 2027-01-01: the program of its own
- **`pvz.exe` plays (evening, Steam running): all 44 recordings of the made-up player, 9,001 updates each, every checksum the same as the original's.** On a hidden desktop; six of them also on the screen.
- **Step 7, seventh part: the program of its own has its own tables of functions**, 116 with 3,750 entries, each compared with the original's (`check_tables.py`, new). All 44 recordings the same with them. Found on the way: an ordinary end of the program would have stopped at the advert that the original shows every second time (`App_ShowAdvertAtEnd`); playing recordings never gets there.
- **Eighth part: no records of types and no maps of 4-byte words any more** (`docs/own_program.md`); `two_views.py` now also looks through wrappers that take `void*`, `--pairs` names what it found.
- **Ninth part: the variables in room of their own** (`PVZRE_OWN_PLACES`, off by default): all 44 recordings the same, 491 places with 123,186 words read from the player's copy as they stand there. New check `check_places.py`. Seen on the screen: menu and achievements. Not seen: the face maker, which first asks for consent to a licence; that is the user's to give.
- **Tenth part: records by name.** Distances in bytes into the program, the window, `Graphics`, widgets and the display became named fields in about 70 files; `WidgetContainer` is the base it is in the original, a lock has room for what Windows makes of it in 64 bits. 28 of 6,281 functions of the DLL differ from before, those with a name agree with the original. Five recordings the same (three with `places`, two with `ownvars`). One fault on the way: `app + 0x668` counted in whole records once `app` had its real type; `emutest.py` found it.
- **`pvz.exe` played by hand on the screen for the first time** (`tools/show_game.py`, new; real mouse, real time, `aside` in `pvz.txt` keeps saves and settings apart): title, new player, notice about the cloud, introduction, level 1-1 won with three pea shooters, menu during the game, closed without a fault. Sound not judged: the made-up settings are silent.
- The biggest fault was in our own check: the original's start list has 319 entries, `check_globals.py` had begun in the middle of it (0x6D58FC in place of 0x6D5498), so the times of the introduction, the zombatar's colours, the marks in texts and the number for saved levels were all nothing. Found because the first recording showed the lawn at once. Now `start_values.cpp`, and the check covers the whole list.
- The rest, one after the other: `docs/own_program.md`, "Recordings". `check_own_program.py` looks through all 192 tables for functions we do not have; `session.cpp` can name every recorded entry (`--entries`) and write the records of some updates (`--look`).
- **In the real game our DLL (4,415 functions) played all 44 recordings, 9,001 updates each, all the same** (started through Steam, on the screen).
- **Step 7, sixth part: calls through tables of functions are checked by the compiler** (`framework/tables/`: one struct for each kind of object, its entries with their arguments). Some 1,020 calls name the entry now. Of 6,271 functions 72 changed their instructions; those with a name agree with the original, `Intro_Start` still without two of its 336 ways (so too before). Afterwards all 44 recordings with `pvz.exe` and five in the real game: the same. `two_views.py` sees these calls too: 117 pairs, none drifts apart.
- **Decided by the user: it requires a running Steam that says the game is owned.** No switch to leave that out.
- `pvz.exe` and `pvz_game.dll` (`src/own_program/`): reads texts, tables and the beginnings of variables from the player's copy; the original's code area holds only jumps to ours and `int 3`.
- Emulator and hidden desktop only, nothing is `observed`. Steam was not running, so the program has only been seen to prepare itself and to refuse.
- **All 50 levels and 72 modes, 200 updates each, the same as the original**, byte by byte, without one of its instructions (`play_both.py own 200`: 24,400 updates, 19,349,225 calls of 359 functions). That was the DLL of about 06:00; what came later is recording and the page for the browser.
- **All 29 games of the made-up player from the main menu, 80 actions each, the same** (`play_game.py own 80`, the DLL of 07:26: 2,320 actions, 1,179 of our functions used). Before that four games of 12 actions.
- **A whole run over all 4,410 functions with the DLL of 07:26** (6 workers, 2 hours, 3.2 million cases): no difference. `Coin_UpdateCollected` had missed three of its 98 ways (a prize whose counter starts below zero, seen only by luck); the test now makes such prizes, and run alone it sees all of them.
- **Step 7 begun: one door to the original's data** (`src/pvzre/game_data.h`), some 600 casts replaced. A plain pointer constant set by a function is only filled at the start of the program, so such constants are `GamePlace<T>`, known when compiling. 76 functions changed in their instructions, all the same as the original.
- **Step 7, second part: our functions call each other by name.** 770 calls by the original's address became 0, apart from the 12 hooked functions and the libraries. A 64-bit compiler (`tools/wide.py`, new) has 267 complaints left of 4,414. One header per area in place of private declarations in some 180 files; on the way, records that were written down twice in different ways (`DrawRow`, `FilePicture`, `WideText`) became one.
- **Step 7, third part: a 64-bit compiler takes every source** of the program of its own; the 32-bit machine code changed in 9 of 6,282 functions. 
- **Step 7, fourth part: the records are ordinary structs**, no field is given by its offset any more (1,490 were). Of 6,274 functions one more changed (`SexyApp_OpenHtmlTemplate`, another register; 400 cases the same as the original).
- **Step 7, fifth part: one record for each object**, checked by the new `tools/two_views.py` (89 pairs of types meet, none drifts apart in 64 bits; 998 offsets in comments agree with the compiler). Some 180 fields fetched by a handwritten offset are members now, 3 are left. Sizes written as numbers come from the records now; fonts, pictures, emitters, atlas and achievements page had private second descriptions. Next: tables of functions of our own in place of the original's, kind by kind, which also lets the compiler check those calls.
- **A mistake of ours in the calls by name, found by the whole run and cured:** the sign in the main menu showed "!" and the name in the wrong order (`GameSelector_DrawSign`: another function with its arguments the other way round). All 770 calls were looked through for an argument order that differs; 25 have one, only this was wrong. It had not been pushed.
- **Second whole run over all 4,410 functions** (the build before the records, 3.5 million cases): 4 differed. Three were mistakes of ours that are cured (the sign above, `D3DInterface_RemoveImage`, `FontData_HandleCommand`). The fourth only the test can reach: `ZenGarden_NextGarden` with garden number -2, which our code used as its own mark for the tree. It now says so with a type. All four agree since; the 45 named functions whose instructions the records changed (of 6,255 compared, with 12 helpers) were run one by one, not all 4,410 again.
- With the build after the records: 8 levels and modes of 200 updates and 4 games of 40 actions of the program of its own, the same as the original; with the last build of the day 4 of 60 updates and 4 games of 30 actions, the same too. Nothing was run in the real game or on the screen.
- `tools/emutest.py` keeps failing cases whole in `analysis/failed_cases/`, and `--help` no longer starts a run.
- Differences that the whole run found after the calls by name, and what they were: three unused bytes behind a letter copied from the stack (records start empty now); a canvas without a picture and a number of the settings, which only the emulated world has (`ANSWERED` in `tools/emutest.py`); a tree whose marks the test itself had overwritten (now protected).
- **Long levels with the program of its own** (the build of 10:20, before these calls), all memory compared: level 1 the same for 4,000 updates; 45 for 3,000; 7, 24 and 50 for 1,000. Stopped there by me, without a difference, because level 7 alone would have taken four hours; 15, 35 and mode 26 had not reached 1,000 or not begun.
- `same_program.py` lists every difference now, not the first 30.
- Recording and playing back are one piece of code for both programs now (`replay/session.cpp`); `dllmain.cpp` only joins the game. In the program of its own every hook finds its place; no recording was played with it yet (needs Steam).
- `check_pvzre.py`, "as fast as it can": under load the launcher sometimes comes too late for the stand-in, which the check counts as a note. Seen once in three runs of the new DLL, the other two were right.
- `check_playing.py` is right again (25 of 25, `noted1` and `noted2`). The test was wrong, not our playing back: it moved files into the update although the recording has a mouse move after them at the same time, so the button had written them at once. Recordings of the made-up player do not fit this check (it expects loading to end as in `noted1`); they are judged by `play_made.py`.
- `ZenGarden_SellPlant` and `Survival_NextRound` see all their ways again, also under load: some cases have no plants now. `check_calls.py` has nothing left to look at.
- **`same_program.py` had compared a DLL with itself** since `emutest.Dll` takes a path (same day), so its "0 differ" of that time say nothing. Right again. Against the DLL of 2026-12-31, 19:47: 15 of 6,906 differ,
  two of them changed on purpose, the others by the compiler or tables read as instructions; the named ones and the callers of the rest are the same as the original in the emulator (11 functions, 5,909 cases).
- None of the original's functions is left in the program of its own (`ties.py own functions`): the browser page's files have two sides now (`page_files.h`), not tried in that program.
- `pvz.exe` had told Windows something else about itself than the original (version, size of the screen's points): the same now, and checked.
- Found: a comparison function (0x419b50) that the list of functions did not have. Two small getters of fonts are ours now.
- `play_game.py` had been broken since the framework's update functions became ours: a few instructions that its tools write over a function count as a stand-in now.

### 2026-12-31: every function proven, and what a program of its own needs
- Emulator only; the screen was not free, so nothing new is `observed`.
- **A whole run over all functions** (14 workers, 83 minutes): 4,394 functions, 2.8 million cases, one difference. The smooth stretching of a picture read the pixel below before it knew whether there is anything to draw; the original asks first (a target without memory would have ended the game). Repaired.
- `MainMenu_Update`: `int + float` had turned the whole number into a float first; `docs/rewriting.md` has the rule. No other place had it.
- 13 new functions: the caches of fonts and surfaces (`tools/emushared.py`), the clock and the measurements, the question for DirectX 8, the XML element.
- Ways that had stayed open for days have states of their own now (`tools/emunudges.py`), or a reason (`re/unreachable.csv`). Three were open only because functions that used to have a stand-in are ours now and really run.
  One was the tester's own mistake: the card's test took the place of "open a file" for everybody, so the old font files were never read.
- `framework/library.h`: the C library in one place, 209 declarations under a dozen names each before. Proven by `tools/same_program.py`, which had to learn that a jump to before a function's start leads to another function.
- **First parts of the program of its own** (`docs/own_program.md`), compared with the original's in the emulator; the DLL stayed the same to the instruction through the moves:
  the C library (`library_own.cpp`, `check_library.py`), png, jpeg, zlib and Ogg (`file_libraries_own.cpp`, `check_unpacking.py`), the global objects (`start_globals.cpp`, `check_globals.py`), and `WinMain` (`Game_Main`).
  Today's `iswspace` takes 0x85 for a blank, the original's does not: it would have cut texts of the XML files at "...".
  The program of its own is still not made: what it asks of Steam is the user's to decide.
- **The game's texts go through one function** (`src/pvzre/game_text.h`), over 20 helpers for the same thing are gone. 76 functions whose instructions changed were tested again, all the same as the original.
  With the usual seed and a loaded computer `ZenGarden_SellPlant` and `Survival_NextRound` miss one rare way each in their 40 seconds (before the change too); seeds 2 and 3 see everything.
- **All pictures, sounds and packed definitions of `main.pak`** (2,902) come out of today's libraries exactly as out of the original's.
- **Whole levels, 4,000 updates each, all memory compared** (the DLL of 18:02, before the changes to texts): 7, 15, 24, 35, 45 and 50 all the same as the original; 24,000 updates, 36,606,506 calls of 362 of our functions. The DLL with the changes to texts has not played these levels.
- **Texts from patterns** had 34 declarations under 15 names; now one checked header (`text_print.h`). 57 functions tested again, all the same.
- `check_all.py` took "0 not run" for a failure; naming a tool runs only that one now.
- `settle.py` puts declarations into the wrong space in headers with a space of their own (84 calls); tried and taken back.
- New tools: `ties.py` (what our code still needs of the original), `left_running.py` (which of the original's functions still run in a level: none in levels 1 and 10 and mode 26, 60 updates each), `play_both.py --only=7,15,mode26`. `play_both.py --help` had started a run over all levels; it prints its help now.
- `PVZRE_JOBS` limits the workers of `emutest.py` and `play_both.py`: other work runs on this computer too, six are enough.

### 2026-12-30: the rest of the game and most of the framework
- From 1,451 to 4,394 functions: particles, saving, all screens and their constructors, dialogs, definitions and groups of resources, drawing; of the framework containers, triangles, pictures, fonts, Direct3D, files, XML, resources, sound, the program's loop.
- **In the running game:** all 44 recorded levels, modes and menu screens the same with 4,379 of our functions, nine of them again with 4,394 (9,001 updates each). 2,188 functions ran in them and are `observed` now (`re/in_game.csv`; 1,074 before).
- **One by one:** 4,371 of 4,394 agree in every case and have shown every way; the other 23 agree too, but some of their ways were never taken (`re/verified.csv`, `ok` 0).
- Whole levels in the emulator (`play_both.py some`): with the 1,936 functions of the morning 8 of 8 the same; with 4,394 only two were finished, level 1 and mode 26, both the same (4,000 updates, 40 and 33 minutes). The other six were stopped for lack of time, without a difference so far: run them again.
- What the full run found at its end: drawing on solid ground read the ground where the picture is clear (the original goes by runs and leaves it alone); texts of almanac and credits freed in the wrong order; a yes that is neither 0 nor 1 (`Zombie_CanBeTarget`).
  None of the three changed a recorded game. `ZenGarden_SellPlant`'s false alarm is explained: the test made up a plant of kind 66, whose name lies behind the list.
- Two mistakes only the running game showed, both in recording and playing back, not in the game: our functions called hooked functions directly, past the hook; and the framework's `SexyAppBase_PlaySample`, now ours, was taken for the game's list of sounds
  because the asker lay in our DLL. The list says itself that it asks now (`replay/seams.h`). Found by halving 694 functions in twelve games.
- Calls between ours are direct now where the types agree (`tools/settle.py`). The check of sizes found four places that passed a number of another width, one of them a float as a whole number; it refuses that now.
- Source in folders by subject (`re/source_structure.md`): the original's debug path names the project, not its folders, so the layout is ours. Names for places in the tables of virtual functions (`game/object_calls.h`).
- `re/functions.csv` has the names of our proven source now, one name per function (1,069 differed, mostly placeholders with an address).
- The tools that go by the kind of a container's copy read the old names from `re/container_copies.csv`. `check_pvzre.py`'s stand-in program has functions of its own in the game's places: when one of ours comes to stand there, add it to `STANDS`.
- Checks of the rules in the emulator stop with "did not finish" when too much runs beside them (six at once and a full test): alone they pass.
- The tester: areas are rows of a table (`AREAS`), `--names`, `--note`. A bench of one area changed the test of another (three bytes cleared on the original's side only): a false alarm, cured.

### 2026-12-29, night: all functions in the running game, levels nobody plays
- 1,157 functions together: whole DLL in the real recording (28,499 updates), every checksum the same. One mistake found by it: `Zombie_Update` read the level of zombies in the main menu, which have none.
- **Made-up player** (`tools/play_made.py`): levels, modes and menu screens are recorded with nobody at the computer, played back by the original, then by ours. `tools/find_wrong.py` finds the function that differs by halving.
- Two levels showed that the original's own playing back was not exact yet: progress and end of loading, and moves without a change of place (`docs/replaying.md`). Cured, both exact now.
- A recording counts only once the original itself has repeated it exactly. Before, a second run blamed our functions for a recording that was no good.
- Helpers settled functions that had open ways; mistakes found and corrected are in the commits.

### 2026-12-29, night (2): 294 more functions, and the whole list in the game
- **All 44 levels, modes and menu screens of `play_made.py` the same in the running game** with all 1,451 functions, 9,000 updates each; the user's session too (`session.py again try1 noted2`: 289,500 updates, the first
  28,500 with the user's input, the rest without any). 1,414 of 1,451 proven one by one; the others agree in every case but have not shown every way.
- **1,074 functions observed** (`re/in_game.csv`): they ran in those games. Counting works now, at the first instruction of ours.
- The running game crashed after 800 updates with the windows' functions, the emulator had said nothing: a menu that closes itself takes its parent out of the manager during its turn; the original keeps the manager in one loop
  and asks again in the other, ours asked again in both. The bench does such things now and finds the old mistake. **A game that stopped early was called "the same"** by `session.py`: it is a failure now.
- `noted1` can no longer be played back exactly, not by the original either: recorded before moves that are not written were held back (22:22). `noted2` takes its place.
- `ZenGarden_SellPlant` shows a false alarm now and then (explained on 2026-12-30).
- Level 18 showed one more gap in playing back: a file written by an update before it counts itself was taken by the original's player, which knows nothing of it; everything after was read wrongly. Cured (`turns.cpp`).
- Joined since: drawing (36), introduction, Dave, lessons, shop, menus (55), windows and buttons of the framework (203). Files that wait for their proof are called `.cpp.draft`.
- The tester is stricter: reading through a null pointer (first 4 KB) is now a difference, or leaves the case out if the original does it. It showed a dozen wrong orders of asking in ours. `--rounds`: ways seen in several rounds add up.
- Two mistakes of the tester: its small bridges overlapped by one byte at some lengths (false alarms only), and pictures, graphics card and particle table were missing, so that some functions had no case at all.
- `play_both.py` and `pvzre.counts` counted only calls through the original's addresses (17 functions); now they count in ours.
- A second reader went through 338 new rows of `re/unreachable.csv`; one wrong row (`Zombie_CanEatPlant`) had been found before and is out. The rows hold for games of the original, not for damaged player files.
- Steam's box "already running": a start waits now until Steam has noted the end of the game before (`session.py`).
- Sources below the Temp folder: MSBuild does not see changed headers there; build from scratch.

### 2026-12-29, evening: a recording of the running game, and why it did not play back
- The first real recording (`try1`, 297 s) was made. Observed in the running game: checksums the same for updates 1 to 346, then to 331 with a stop, then a crash at the end of loading.
- Four causes, one behind the other: the recording was asked before it was loaded; loading and main thread read it without order; the last step of loading belongs to the main thread;
  Steam's cloud had other files than when it was recorded (crash dump: 0x63ce21; the emulator gives the same place and callers). Each has a test now that fails without its cure.
- Playing back has its own cloud and data folder now (`src/pvzre/replay/world.cpp`): it can neither read nor change the player's saves.
- Observed in the next try: loading done, checksums the same up to update 738; then the click on the title was not taken (window not active when it was made), all of the menu 208 updates late,
  its random numbers otherwise the same. Cured and tested with the original's own button.
- The next replay looked right to the eye but was not exact: from the level's intro on one update apart, from about 26,773 on really different.
- **Exact now (observed, 21:13):** three more things came from outside: after which updates a picture is drawn, when a sound has ended (a random number is taken only if a place is free), the time of day (graves,
  garden). They are noted while recording and given back. `session.py again` made a recording without a player, playing it back: 28,499 updates, all the same, in 40 s with `--fast`.
- `--direct` works: the game starts through Steam without anybody at the computer, so replays can be tests from now on. `try1` is older than these notes and can not be exact; two replays of it are the same.
- Corrected: the graves' seed is the time when the program was started, so the same graves return only until the game is closed.
- Next: the long recording by the user (no Alt+Tab), then `play <name> ours`.

### 2026-12-29 (5): the goal is the whole game in our own code; rewriting begun (the game was not run)
- **Goal made clear by the user:** the same as Settlers 3, the whole game rewritten, played with one's own copy; behaviour the same, code our own. The limit "documentation only" was our own mistake and is gone. Later: no 32-bit or Windows ties (macOS), then new modes and plants. Never commit files, text or keys of the game: `tools/guard.py` runs before each commit.
- **Page:** progress page after the model of Settlers 3, published by GitHub Pages (to be switched on in the repository's settings).
- **How it works:** `REPLACE` bridges the original's odd calling (arguments in any register, others must survive). `tools/emutest.py` runs original and ours on the same emulated level with made-up arguments: result, all memory, registers, calls to the outside, and every condition seen both ways. It found several misreadings at once (yeti's direction, the full magnet, the roof's slope when reading the row).
- **Whole games:** `tools/play_both.py` plays levels, `tools/play_game.py` a made-up player at the mouse from the main menu, original and ours side by side, all memory compared.
- **Recording:** the original has a recorder of its own (`-record`, `-play`), with everything from outside in one file. Reader (`tools/recording.py`), checksums after every update (`src/pvzre/replay`), session tool (`tools/session.py`). Only the first two fields of a record hold addresses, so checksums of two runs can be compared.
- **Joining a process** was checked on a program of our own that lies where the game would (`tools/check_pvzre.py`).
- **Other work of the day:** 11 ways through the whole program by mouse and keys, 45 more claims on play, fights and puzzles; four more ways are unfinished (`tools/ways_tour.py`: almanac, renaming, losing, going on with a saved level).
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
