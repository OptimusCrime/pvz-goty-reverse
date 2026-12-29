# The program from start to end

Read from the code. Lines marked * were run in the emulator (`tools/app_rules.py`, `tools/ways_texts.py`, `tools/ways_app.py`, `tools/ways_loading.py`). Nothing here was watched in the running game.
Start of `WinMain`: [startup.md](startup.md). Screens: [screens.md](screens.md). Dialogs: [dialogs.md](dialogs.md). The licence client (app 0x998, 0x9a4) was not looked at.

## Start (0x456950)
*Properties, framework with the command line (archive, window), save folder (0x9f8 = application data + `userdata/`), resource list, group `Init`, three numbers, title screen (0x86c), music (0x95c), 110 places for sounds (0x884), effects (0x940), ten typed words, the empty table of animations and the first two of them (0 and 1).* *A resource list that can not be read ends it with an error; so does a group that fails, but without a word of its own.*
*The framework's shared picture cache is only offered (a question, then its program is started) with the developer switch 0x915; without the switch one that runs is let go of again.*
The three numbers from the properties: `MaxExecutions` (0x928), `MaxPlays` (0x92c), `MaxTime` (0x930, 60 if missing); of these the files give only `MaxTime` (`properties\partner.xml`, 60).
`partner.xml` also gives registry key, names, size and the partner's logo (0x63b640; signature checked). Its `MarketingMode` with the value `StageLocked` would make a trial version (0x9e0, 0x45b5a0); here it is empty.

## Loading thread (0x457aa0, started by the title)
| Step | Progress units |
|---|---|
| group `LoaderBar`, texts, terms, layout, number style; then the title may show its bar | |
| group `LoadingImages` | 9 per picture |
| group `LoadingFonts` | 54 per font |
| music (two modules) | 3,500 each |
| pool effect, garden, almanac cards, sound table, trails, particles | 636 in all (6 per particle file) |
| animations for this player (0x45afe0) | 68 each * |
| group `LoadingSounds` | 54 per sound |

- Animations loaded ahead: ten fixed ones, one per plant the player has, one per zombie met (types 12, 17, 22, 23, 25 left out). *New player 14, level 10 24, level 50 73, after an adventure 92.* The others load when first used. *First the ten, then plants, then zombies in order of their types. A click on the title ends the step after the animation in hand and counts it as done; so does the end of the program (0x365) or a closed window (0x954), without the rest of the count.*
- Progress = 0x57c / 0x578. Flags: 0x56a finished, 0x56d stop or failed, 0x954 the player asked to close while loading, 0x365 shutting down. *They are looked at before the music, before the sounds and between two pictures, fonts, sounds or animations; once the music has begun, pool, cards, trails, particles and animations are entered in any case.* The whole sum is worked out before the pictures; *the group `LoaderBar` failing ends the thread.*
- The last player is read from the registry on the main thread (0x5d47e0), once before and once after loading. *(0x457ff0: the list of players, then the name in `CurUser` unless a player is set already; without the name, or if nobody has it, the first of 0x471d30.)*

## Main loop (0x5dd5a0 to 0x5dca10)
- ***100 updates a second***: 10 ms each (0x4b4), multiplier 0x4f0 = 1 (only the playback of a recorded session changes it). *At most one picture for each update. Time since the last pass counts for 200 ms at most: after a longer halt twenty updates are made up. After long work (saving, dialogs, leaving) the account is cleared and none are (0x5cd4c0).*
- *When drawing is late at most nine updates run before the next picture, so the game itself gets slower only when a picture takes more than 90 ms. While loading (0x56b clear) there is no such limit.*
- **The screen's refresh does not count.** The code can count updates by it (0x650, with a fraction carried on in 0x4c0), but asks a mark (0x654) that nothing sets. *It would not make up missed pictures.* `WaitForVSync` (0x664) only makes the game in a window wait until one refresh has passed since the last picture (0x5d5a04).
- Minimised: widgets are not updated.
- *One update of the game (0x4577a0): free finished records (with a board), widgets, music, finished effects (once loaded, 0x56a), end of the level* (0x4575c0, see [level_end.md](level_end.md))*, then Steam. The two speed flags 0x731c3a (slow: one update for four) and 0x731c3b (fast: twenty for one; slow wins) are read here,* but nothing in the program sets them.
- *A window without focus (0x53e) or minimised (0x53f) starts the board's count of pictures a second afresh with every update.*
- *Steam's achievements are asked for in each update until the service has taken the request (0x9e8); with one of its two services missing that counts as done. While nobody is signed in Steam's callbacks do not run either.*

## From screen to screen
| Function | What it does |
|---|---|
| 0x457f20 | title done: title picture dropped (the only one that ever is), menu |
| 0x457ed0 | title done, straight into a mode (only behind the developer switch) |
| 0x4541d0 | start a mode: a saved game is looked for if asked, else its file is erased and a new level made |
| 0x4545e0 | new level: board, start, state 2, seed choice, intro, 0x9a8 = 0 |
| 0x454320 | play begins: state 3 |
| 0x4565a0 | the same level again: closes dialogs 37 and 39, erases the file, new level; the mower state 0x5778 of the board goes through 0x9ac |
| 0x454bf0 | to the menu: music and sounds off, player saved, options taken over, board removed |
| 0x453ff0 | removes the board; its destructor saves the level |

0x9a8 says how the last level was left: 0 new, 1 won, 2 lost, 3 started again, 4 menu, 5 quit, 6 developer dialog.

## The end
- *0x453e80: dialogs 0 to 58, level (0x9a8 = 5, saved), board removed, player saved, then pool effect, garden, effects, almanac cards, copies of pictures, definitions of particles, animations and trails, small pieces, framework. The player is saved only if there is a board.*
- *The destructor 0x453a30: if a level is still there, player and level are saved and the board goes first; then title, sounds, music, words, menu, mode list, plant choice, award, credits, players, all resources, texts.*

## Pausing
- **Losing the window (0x4540d0)** shows the pause dialog when 0x454080 agrees (never with the switch 0x915): *a board, no seed choice in progress, level not ending, no shopkeeper, no dialog open, not modes 43 and 50.*
- **Any dialog** holds the board (0x456850): music and sounds stop (not while plants are chosen), the money stays visible if there is any. *Not in modes 43 and 50*, *and not for a single dialog 28, 49 or 50 (0x4567c0). When the last one closes the keys go to the board, or without one to the menu, and the board goes on (0x4568d0).*

## When things are saved
| What | When |
|---|---|
| Level (0x40c110) | board destroyed, program closed, leaving by dialog 22. Only state 3, never modes 42, 43, 50, 71, 72 (*the same rule in 0x40c280*). If the level is already ending the coins are collected instead |
| Player (0x470430) | end of a level, leaving, quitting, purchases, new record (*0x416820 modes 1 to 15, only a higher number of rounds*, 0x416880), writing the registry; 0x4541b0 from the intro's end and the menu |
| Player list (0x472800) | a player made, renamed or deleted |
| Registry (0x4540f0) | at the end, and in a few places of the framework (slot 23) |

Closing the window while loading only marks 0x954; the program ends at the next step.

## Players (`users.dat`, list at app 0x948)
*At most **200**: a new one beyond that deletes the player used longest ago with all files* (0x473040, 0x472d20). *Names are compared without regard to case: a second one is refused, renaming to another case of the own name works.* Each choice of a player gives a new "last used" number (list 0x28, player 0x1c); numbers of files come from the list's 0x24 (player 0x20).
Names are compared without case; renaming to other letters of the same name is allowed. A name is trimmed and *blanks inside shrink to one* (0x463d20).
*Cloud files without a list: one is built from the files `userN.dat`, each player named "Recovered" and the number* (0x472260). Loading a list sets both counters one above the highest found (0x471e30). App 0xa14 = 1: files on disk only; when the cloud is used: [user_file.md](user_file.md).

## Command line (0x5de470 splits, 0x4573b0, 0x63ab80, 0x5de990)
*Parts are separated by blanks outside quotation marks and by a closing mark; the value follows `=` (every further `=` is dropped). Names count letter by letter: `-PLAY` is unknown.*

| Option | Effect |
|---|---|
| `-play`, `-record` | *play back or record a session; the last of the two holds* |
| `-recnum=` | *records into `popcap<number>.dmo`, one above the highest there. With as many as asked there (5 if no number is given) the lowest is deleted, never more than one* |
| `-playnum=` | *plays back: 1 the newest number, 2 the one before, without looking whether it is there* |
| `-demofile=` | *name of the recording, put behind the program's folder unless it has a drive* |
| `-changedir=`, `-screensaver`, `-betasite=`, `-version` | *folder (0x98), 0x37c*, beta address, version box and end |
| `-crash` | *writes to address 0*, to test the crash report |
| `-tod` | known but without effect: *treated like an unknown one* |
| anything else | *message with its name, and end* |

## Registry (read 0x5d2ed0, written 0x5d2390)
Key: `RegistryKey` from `partner.xml`, here `SteamPopCap\PlantsVsZombies`; without it `PopCap\PlantsVsZombies`. The start reads the properties first, then the registry (0x5df250).
`MusicVolume`, `SfxVolume` (hundredths; 85 and 55 at first), `Muted`, `ScreenMode` (0 window), `PreferredX`, `PreferredY`, `CustomCursors`, `InProgress`, `WaitForVSync`, `CurUser` (last player).

## Keys and words that still work
- **Typed words**, in play, in the pause and in the menu (0x41ea90, 0x450430): nine words and one series of arrows and two letters (a sound only). *Only the last letters typed count, so extra ones before do no harm.* They last until the program ends.
- **Ctrl+Alt+D** switches debug keys on (0x648): F2 speed recording, F3 pictures per second, F8 text about the display (Shift: 3D on or off), F11 screenshot (Shift: a list of all pictures as a web page). Alt+Enter: window or full screen.

**Dead:** the developer switch 0x915 (18 readers: title keys, skipping, list pages, end by a click), 0x731c39 (menu key that fills the record), 0x934 (planting for free) are never set. The jump dialog 35 (0x433990) has no maker that was found; *it takes a level or `area-level` (ten to an area), `f` or `F` before it for the second adventure (0x58 = 1, else 0), `c` or `C` and a number for a mode, held between 0 and 72; anything else is asked again. A level is saved with the player, a mode is not.*

## Small helpers
| Functions | Use |
|---|---|
| 0x454630, 0x454760, 0x454870, 0x454970, 0x454b00 show; 0x454720, 0x454830, 0x454930, 0x454a40, 0x454bb0 close | menu 0x870, award 0x878, credits 0x87c, lists 0x880, seed choice 0x874 |
| 0x4590c0, 0x459170, 0x4591a0, 0x459070 | mode 18; storm (mode 47, level 40); bungee (48, level 45); mode 46 |
| 0x4591d0, 0x459250, 0x458f90 | levels 10, 20, 30; no packets (modes 19, 43, 49, 50, 71, 72, hammer, vases); waves without end of the usual kind (18, 20, 22, 24, 35, 36, 40, 71, 72, level 50) |
| 0x459940 | won for the trophy: *5 rounds in modes 1 to 5, 10 in 6 to 10, once elsewhere; never 11 to 15, 60, 70* |
| 0x45bb30, 0x45bb50, 0x45bb70 | tree at least 1,000, 500, 100 |
| 0x45b9c0, 0x45c970 | *state in words for a crash report: screen, level (`F` before it from the second adventure on) or mode;* name of a saved level's file |
| 0x5d3730, 0x5d3760 | whole file written or read; while a session is recorded or played back the data goes through the recording |

## Unknown
What `MaxExecutions` and the like still do; which of the framework's network and update checks ever run; the measurements behind "slow machine".
