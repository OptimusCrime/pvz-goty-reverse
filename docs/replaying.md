# Recording a session and playing it back

The original can record itself: its framework writes everything that comes from outside (mouse, keys, settings, files, the seed of the random numbers) into one
file and plays it back update by update (`-record`, `-play`, `re/framework_app.md`). We use that and add checksums of the whole level after every update
(`src/pvzre/replay/trace.h`). So the same session can run with the original's functions and with ours, and the first update that differs is known, and in what.

**State:** reader, checksums and the DLL's way into a process are tested without the game (`recording.py --test`, `trace.py --test`, `check_pvzre.py`).
Not tried in the running game yet. Unknown until then: whether the wrapper hands the options on to the game, and whether anything outside the recording
(time of day in the garden, Steam's cloud) makes two runs differ.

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
