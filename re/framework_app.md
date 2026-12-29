# The framework: program, window, messages, files and network

Read from the code. Statements marked * were run in the emulator (`python tools/input_rules.py`). Nothing here was watched in the running game, and there was no network.
Loop, saving, options of the command line: [app_life.md](app_life.md). Way of a mouse or key message to a widget: [framework.md](framework.md). Edit field, dialogs, XML: [framework_input.md](framework_input.md).
Not looked at: registration and licence, PopCapDRM; of the beta login only the transfer class is named.

## Start and end
| Function | What it does |
|---|---|
| 0x5cb060 | first values: 640 x 480 with 16 bits, one update 10 ms, both volumes 0.85, title and name placeholders (the game puts in its own); loads `version.dll`, `ddraw.dll`, `dsound.dll`; makes widget manager and resource manager; asks whether this is a tablet |
| 0x5df250 | DirectX there? properties, registry, archive `main.pak`; from Vista on the data folder is the common application data folder with company and product, opened for everyone (0x6066a0); a mutex with the product's name shows a second start; random seed from the clock; window classes `MainWindow` and `InvisWindow`; window, sound, volumes; language from the property `LOCALE` (0x606290) |
| 0x5db2b0 | makes the window: at the kept place, at least 4 px inside the work area, else centred; full screen as topmost window. If drawing cannot start: wrong colour depth, full screen is tried; no full screen, window; 3D fails, without 3D; else message and end. 0x5dd450 sets up drawing and places the canvas, 0x5e0f50 turns 3D on or off |
| 0x5cd2b0 | keeps the places of other programs' windows over a change of the screen size and puts them back |
| 0x5d4520 | end: from another thread only a mark (0x56d). Else once: cursor thread awaited, music stopped, window hidden, screen size back, registry written |
| 0x5cc3f0 | last cleaning: `Is3D` kept if it was changed; asks whether to keep 3D on a card not recommended, or whether the picture was right after trouble; removes dialogs, waits for the loading thread, writes a recording |

## Messages (0x5d78c0, taken out by 0x5d9e70)
- **Put in the list:** move, size, activate, close, colours, display change, keys, letters, timer, mouse, wheel. **Left out:** a timer if the newest entry is one, colours or display change if one waits already, *everything* after a close message.
- Focus is noted at once (0x53e). Ctrl and Alt held are kept (0x64a, 0x64b) and each key pressed is first offered to slot 86, which can swallow it.
- Alt with a key goes no further to Windows, except Alt+F4. Closing is queued and told to slot 87; opening again from the task bar asks slot 97; the end of the Windows session shuts down at once (slot 42). A second start of the game sends a message of its own, which goes to slot 46.
- Pulling the border keeps the proportion 0x68c if 0x674 is set (never set: it stays off). Erasing the background is swallowed; painting copies the finished picture again.
- **Screen saver, sleep, monitor off** are refused while the game is loading (0x56b, set by the updates in 0x5d47e0).
- While a mouse button is down the window keeps the mouse; it is let go with the last button. Minimising mutes the sound (0x469, on), coming back unmutes; maximising means full screen.
- **Timer 100:** looks whether the pointer is over the window and tells the manager when it has left.
- **Opening a web page** (0x420): the program waits to lose the focus: that, or 8 seconds later not being in front, is success; still in front after 12 seconds is failure. Only counted after five seconds without a hitch in the timer.
- **Cursor** 0x5dc400: 0 arrow, 1 hand, 2 drag, 3 text, 4 no, 5 to 9 sizes, 10 wait, 11 and 12 none; outside the window the arrow. Own pictures (0x3e8) only with `CustomCursors`.

## Drawing by the program
- 0x5d5660 draws what is marked; pictures per second once a second and a mark for the pointer over it (0x5d4b60, 0x5d5000). While loading it draws less often (about every 35 ms).
- 0x5d4950 brings it to the window. If that fails, drawing is set up again at most once a second; wrong colour depth changes to full screen, a 3D failure turns 3D off.
- Pictures: 0x5e04e0 loads (from the shared cache first), 0x5e0720 copies a part. Shared ones: 0x5e14d0 compares names without case, a name beginning with `!` gives an empty picture; 0x5e1260 puts one in; 0x5e17c0 drops unused ones. 0x5e0c30, 0x5e0cc0 list of all pictures (0x5d99d0 and 0x5cc1c0 to 0x5cc380 free maps). 0x5dc7f0 deletes widgets given up, once no running update can still use them.

## Messages to the player, tools
- 0x5d5f10, 0x5d6000, 0x5d6170: message boxes; as a screen saver the text goes to `ScrError.txt` instead (0x5d5c30). As a screen saver (0x5d72c0) any key, button or the fourth mouse movement ends the program, the first second does not count. The game is not started that way.
- F11 (0x5ceaf0): `_screenshots\image` with the next free number, png, in the data folder. Shift+F11 (0x5cef00): folder `_dump\` with every picture, a small one of each, and a page with sizes and bytes.
- 0x5fd2a0 time table of measured parts, 0x604e50 and 0x604ee0 `mem_leaks.txt` (only if switched on; the switch is off), 0x602ea0 names of DirectX errors.

## Recording a session
0x5cd540 reads the file (mark 0x42beef78, version 2, random seed, product version, which must be the same), 0x5cdca0 writes it whole at the end.
- Times (0x5d88d0) in 4 bits: longer waits are filled with empty commands. Commands (0x5d89a0, 0x5d8aa0): short ones for the mouse nearby (6 bits each way) and buttons, long ones with 5 bits for all else. **Everything from outside is in it:** registry, files (yes or no and contents), clipboard, refresh rate (0x5e0eb0), texts and answers (0x5cdf30, 0x5ce040, 0x5ce0e0).
- Keys while it is played: `+` and `-` speed by 1.5, `=` normal, P halt, N one update, M next mark, L list of marks (0x5d6380, 0x5d6800), J jump to a time (0x5d6a20, 0x5d6de0), S music, 4 to 9 up to 120, 90, 60, 30, 10, 5 seconds before the end, 0 the end. 0x5d52c0 shows the time left. 0x5de610 removes the oldest file.

## Registry and files
- 0x5d1f20 writes, 0x5d2900 reads, 0x5d2db0 texts up to 1,023 letters, 0x5d2660 erases one value; below the current user, `\` in a name means a folder below. Without a key nothing happens.
- 0x5d3390 writes a whole file and makes its folders; 0x5d3ec0 exists? 0x5e0240, 0x5e0380 clipboard. 0x5e1970 gives the **desktop** folder (used for the picture of 0x535540).
- **Path from a folder** 0x625a70: *`..` and `.` are worked in at the start of a path only (`b\..\c` stays), a lone `..` at the end stays too; a drive letter wins; one kind of slash comes out; too many `..` give a broken path (`c:..\b`).* 0x626270 name with or without ending, 0x626390 folder with or without the last slash. 0x6065e0 full path by Windows.
- The archive functions 0x5cad60, 0x5cadf0, 0x5f4890, 0x5f4920, 0x627e60, 0x627ef0 are three copies of the same: the archive if there is one, else an ordinary file.
- 0x606e20 formats a text (up to 1,000,000 letters, longer gives nothing), 0x6070b0 fills in `%name%` (unknown: nothing), 0x607800 turns XML signs back.
- Shared cache, off in the game ([framework.md](framework.md)): 0x612550, 0x612940, 0x612ac0, 0x612380, sounds 0x62a600, 0x62aa20. Letters of a file: 0x612db0, freed 0x612e50.

## After a crash (0x5f6f40, 0x5f80a0)
1. Loads DBGHELP or IMAGEHLP (0x5f6f90). Walks the stack (0x5f8a30, or without them 0x5f8840 along the frames as long as addresses rise), gives section and offset (0x5f8e40) and file (0x5f8f40). 0x5f7fc0, 0x5f8030 free the tables of names.
2. Report: kind of error, address, stack, registers, Windows and DirectX version (0x5faf80), product, running time, full screen (0x5d4050). It goes to `crash.txt` (0x5f9520) **and to the clipboard**. A recording is ended and kept.
3. Window (0x5fa950, 0x5f93a0) with "send" and "close". Sending needs the player's click: a form for up to 8,191 letters (0x5fa600, 0x5f9440), then product, version, that text, report and recording go to the server set at the start (0x5f9620); 0x5f91e0 and 0x5f9030 show progress and offer another try.

## Network
**Transfer** 0x5ffec0, 0x5fffc0: plain HTTP over sockets in a thread. 0x601500, 0x6016b0 fetch, 0x600600 does it: 404 gives 3, another answer than 200 gives 4, given up 5, socket 6, no such host 7, no connection 8, cut off 9; lengths and pieces ("chunked") are understood. 0x600430 waits for the socket in steps of 100 ms so that giving up works.
- **Address** 0x601100: *kind, host, port (80 if none), path (`/` if none); `https` is taken apart but keeps port 80. It looks for `://` anywhere, so an address in the query of one without a kind is misread.*
- **Address from a page** 0x600060: *`http://...` as it is, `/...` from the host, else after the last slash; `https://...` is not known as a full address and is hung on.*

**Advertisements** 0x5fda20, 0x5fdb40: up to four, different ones first (0x5fe7a0); list 0x5fef10 read, 0x5ff230, 0x5ff030 written, 0x5ff3e0 each update, 0x5ffa20 shows a page through Internet Explorer. Not reached: the list `adlist.txt` is not delivered ([framework_widgets.md](framework_widgets.md)).

## Sound and music, additions to [framework_sound.md](framework_sound.md)
- 0x628140, freed 0x628470: shared sound card, 44,100 samples, 16 bits, stereo. 0x628fb0 decodes ogg whole; 0x62a120 time of a file; 0x62b3a0, 0x62b5b0 one instance. 0x62b110, 0x62b240 loudness of Windows itself, by the mixer.
- **BASS** 0x62bab0, 0x62c510: `bass.dll` missing: message and end. 0x62c640 starts it and puts Windows' own loudness back to what it was; freed 0x62c910. 0x62c9b0: names ending in wav, ogg or mp3 are read as a stream from the disk, all else whole from the archive as a module. 0x62ccd0 plays at the piece's highest volume. 0x5df120 chooses none, FMOD or BASS. 0x5e0a00 counts back what 0x5e0980 muted.
- **FMOD**, never used: 0x62dc90, 0x62e250, 0x62e390, 0x62e4d0 (0x62e460 frees its map); 0x62e570 turns a stream into a wav in `cached\`; 0x62f040, 0x62f1e0, 0x62f2a0, 0x62f360, 0x62f420, 0x62f4f0, 0x62f6b0, 0x62f750, 0x62f800, 0x62f910, 0x62fa10, 0x62fac0 do the same as their BASS twins (play, halt, go on, stop, stop all, louder, softer, all softer, volumes, plays?, update).

## Unknown
What the server does with a crash report; whether a second start really brings the first window up.
