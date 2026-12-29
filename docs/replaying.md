# Recording a session and playing it back

The original can record itself: its framework writes everything that comes from outside (mouse, keys, settings, files, the seed of the random numbers) into one
file and plays it back update by update (`-record`, `-play`, `re/framework_app.md`). We use that and add checksums of the whole level after every update
(`src/pvzre/replay/trace.h`). So the same session can run with the original's functions and with ours, and the first update that differs is known, and in what.

**State (2026-12-29):** recording works in the real game: Steam and the wrapper hand the options on (first recording: 297 s, 17,721 commands).
**The original can not play back by itself:** at its start it asks the recording for `properties\default.xml` before it has loaded the recording
("Unable to open properties file"). So the launcher holds the game in `GameApp_Init` just after it has read its options, our DLL has the recording loaded there by the original's own
function, and the game goes on (`src/pvzre/replay/play_start.h`; checked by `check_pvzre.py` and, with a real recording, `check_play_start.py`; not yet in the real game).
Two more faults of the original's playing back, seen with the first recording and put right:
- **Two threads read the recording.** If loading is quicker than when it was recorded, it takes the wrong bits; letters nobody typed and clicks at the wrong time come out.
  Now main thread and loading thread take turns (`src/pvzre/replay/turns.cpp`; `tools/check_playing.py`: six loading speeds, every key and button in time).
  The main thread has to wait inside the player: once that returns with an entry still due, the game's loop never calls it again and hangs.
- **A world of its own** (`src/pvzre/replay/world.cpp`). The recording holds what the game read, but not what is in Steam's cloud, and after saving the game looks at the disk
  itself and ends if the file is not there (0x47067c). A cloud with other files than at the time of the recording shifts the entries: the game broke at the end of loading (0x63ce21).
  So playing back has a cloud in memory, a data folder of its own (`pvzre.play` next to the DLL) and no achievements; the player's saves are neither read nor written.
  `session.py record` keeps the cloud's and the disk's files of the start in `recordings/raw/<name>.cloud` and `.userdata`; after playing back it says whether the real saves are untouched.
- **The window counts as active.** The game asks Windows for it once, when it makes the window (0x5dbbf0), and playing back it hears of no change; with another window in front at that moment
  no button took a click (0x55aa57), while keys worked. The answer is always "active" now.
- **Still from outside:** the computer's date and time (only the garden uses them).
- **Pictures** (`src/pvzre/replay/draws.cpp`). The clock of a level's intro begins with the first picture (board 0x5588), and how often is drawn depends on the computer: the first whole
  replay looked right but was one update apart from the intro on, and really different from update 26,773 on. Recording now notes after which updates a picture was drawn (`<name>.draws`),
  playing back draws after exactly those; without such a file (`try1`) after every update.
- **The end of loading** is a step of the main thread. It reads the list of players, and the recording has the mark "loaded" behind that; playing back, the original does the step
  only after the mark. Now it is done when its first entry is due and the loading thread has ended. The test plays all of the first recording in the emulator, with the original's own step.
- **Full screen:** the positions recorded are those of the screen, but playing back is always in a window of 800 x 600 and takes them as they are. `session.py` fits them (`in_window`),
  for the screen's size of today and for a session that was in full screen all the time. Do not switch to another program while recording, nor between window and full screen.

`pvzre.log` next to the DLL says "play: recording loaded", or why not. What else had to be noted for exact playback is below.

## Record (about five minutes of yours)
1. Steam is running, the game is closed. Build once: `python tools/build.py`.
2. `python tools/session.py record first`. Steam asks whether to start with the options: allow it.
3. Play: any level, some planting, collecting sun; also a won or lost level. **Leave through the menu's quit button**: the recording is written at the end.
4. The tool says how long the recording is. It stays in `recordings/raw/`, never in git: it holds your player's name and saves.

## Play back
5. `python tools/session.py play first original`: hands off mouse and keyboard; `+` makes it faster. It should end with "all the same".
   If not, something from outside is missing in the recording; that comes first.
6. `python tools/session.py play first ours`: the same with all our functions in place.

A copy of your saves before the first time does no harm: playing back may write files.

## Exact since 2026-12-29, 21:13 (observed in the running game)
Besides pictures two more things came from outside; `src/pvzre/replay/sounds.cpp` and `clock.cpp` note them while recording and give the same back:
- **Ends of sounds** (`<name>.sounds`). A sound takes a random number only when one of its eight places is free, and a place is free when the sound card has played to the end. Two replays of the
  same recording parted at about update 8,500 because of it.
- **Time of day** (`<name>.clock`): graves, Dave's plants and the garden. From the first update on it goes by updates, a hundred to the second, in recording and playing back alike.
- Not from outside but different each time: memory that the game does not clear (the list of waves); new memory is now cleared in both.

`session.py again try1 noted2 --direct --fast` made a recording without anybody playing (own drawing, sounds and clock), `play noted2 original --direct --fast` gave **every update the same** (the first 28,500 with the player's input, then without any until it was ended), in
about 40 s. `try1` itself was recorded before all this: it can not be played back exactly, but two replays of it are the same (28,283 updates).
`--direct` starts the game through Steam without anybody at the computer. `check_pvzre.py` refuses to run while the game is running: its stand-in has the same name.

Found later with recordings without a player (2026-12-29, 22:20; levels 15 and 45 were not exact before, now they are):
- **How far loading is** (`<name>.progress`, `progress.cpp`): the title's bar starts animations that depend on it, so ids of later ones did too. One answer for each update is kept.
- **The end of the loading thread** can fall into the middle of an update. The title gets a copy of that mark which changes only between updates (its row in `.progress`).
- **Moves without a change of place** (`moves.cpp`): the original hands them on but does not write them, and every press and release is such a move first. With a button held that is a drag, so its own playing back
  lacks one drag at each release; the garden's idle time (0x4254df) shows it. While recording, a move that is not written is not handed on either.
- **Files written by an update before it counts itself** (`turns.cpp`, level 18): such an entry has the time of the click before it. The original's player takes it for its own, reads only its head
  and is out of step from then on. It is kept back for the game now; `check_playing.py` tries it with files a moment later than recorded, with and without the cure.
- Known limit: places have 12 bits without a sign. A drag that leaves the window to the left or above (the original keeps the mouse then) comes back as about 4,050. Not cured; the made-up player stays inside.

## Recordings without a player
`python tools/play_made.py [some]` plays whole levels and modes in the running game: a made-up player (`src/pvzre/replay/made_player.cpp`) sends the window mouse messages while the original records itself, then the
recording is played back by the original and with our functions; every checksum has to be equal. The recordings stay in `recordings/raw/`, so later runs only play them back (about 25 s each).
Only a recording that the original itself has played back without a difference (`<name>.exact`) is used to judge our functions.
It has a player "Made" of its own at the level that is wanted (`session.py`: `made_files`), a cloud in memory, a small registry and opens no web pages; `session.py` compares the real saves and settings before and after.
