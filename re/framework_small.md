# The framework: the small functions, class by class

Read from the code. Statements marked * were run in the emulator and compared with our own statement of the rule (`python tools/framework_small_rules.py`). Nothing here was watched in the running game.
This fills the gaps between [framework_app.md](framework_app.md), [framework_input.md](framework_input.md), [framework_widgets.md](framework_widgets.md) and [framework_sound.md](framework_sound.md).
**Not reached** means: no direct call, and no call through a table that fits was found. Not looked at: beta login and licence (also 0x608030).
Every class has a small function that destroys and, if asked by the lowest bit, frees (first slot of its table). They follow one pattern and are not listed.

## Random numbers (object of 0x9c4 bytes: 624 numbers, place at 0x9c0)
| Function | Rule |
|---|---|
| 0x5fd530, 0x5fd550 | made with a seed; *without one, or with 0: 4357* |
| 0x5fd690, 0x5fd670 | *the usual twister with the seeding of 2002; the top bit is dropped, so 0 to 2,147,483,647* |
| 0x5fd840, 0x5fd860 | *whole number below n: the remainder of the division.* n is not checked: 0 would be a division by zero |
| 0x5fd880, 0x5fd8c0 | *number / 2,147,483,647 x n, rounded to a short float. The upper end itself can come out: the 65 highest numbers give exactly n,* one in 33 million; a negative n works |
| 0x6052f0, 0x605310, 0x605330 | the same three for the one shared generator (0x7e2e00) |
| 0x5fd570, 0x5cad40 | *counter of parts where no number should be taken, never below 0;* raised while drawing and while widgets are deleted. Nothing reads it but this function: it stops nobody |

Generators of their own (graves, level zombies, Dave's plants, a lightning flash) are seeded from the level, so the same level gives the same result.

## Matrix (3 x 3 floats, by rows)
0x5f6b40 leaves the memory as it is, 0x5f6d90 also sets the unit matrix (0x5f6b50), 0x5f6db0 copies. *Shift 0x5f6de0 and stretch 0x5f6eb0 are put in front (new x old): they act after what the matrix did before.*

## Program object
| Function | What it does |
|---|---|
| 0x5d5dd0, 0x5d5e30 | slots 27 and 28, before and after a message box of Windows: shows the ordinary screen (0x39c), then lets go of all keys and buttons |
| 0x5d8870 | all 255 key marks off, also Ctrl and Alt |
| 0x5d9a40 | slot 84: *keys with Alt that are swallowed: Enter and R* |
| 0x5cd520 | slot 97: may the window come back from the task bar? Not while Windows has switched it off (0x541) |
| 0x5d9e60, 0x5e1960, 0x5ddec0 | slots 86 and 98, "nothing done": keys and messages go on their way. The last: a yes or no of the properties, or the default |
| 0x5df110 | slot 52, asked with the program's folder before it becomes the current one: false, so it does |
| 0x5db280 | slot 89, more text for the crash report: empty here |
| 0x5d4000 | slot 39, first thing after a crash: music silent, window hidden, mark 0x364 |
| 0x5e01f0 | slot 47, second start: only if one copy is allowed (0xfc), calls the first by a message to all windows and ends |
| 0x5dd410, 0x5dd220 | one step of the loop until something was updated; steps until the end, a wait inside (0x366) is taken back |
| 0x5d47a0 | update with a fraction, not while minimised (0x53f) and only when counting by the refresh (0x654, never set) |
| 0x5dbfe0, 0x5ceab0 | loading thread, once, the main thread one step higher in priority; waiting for it in steps of 20 ms |
| 0x5dc1b0, 0x5dc190 | thread of the pointer, once |
| 0x5e0480, 0x5e04b0 | number of the pointer; own pictures allowed; both put it on at once |
| 0x5dc310, 0x5dc340 | window or full screen with 3D as it is; 0x5d46b0 gives the screen its size back |
| 0x5e0e00, 0x5e0dd0 | is 3D on; frees the 3D data of a picture |
| 0x5e0e20, 0x5e0e70 | 3D possible: a tester exists and noted no error (its text 0x78). Recommended (0x561dc0): no warning (0x94) either |
| 0x5ce820, 0x5ce840 | page not opened, opened; the second ends the program if that was asked (0x421) |
| 0x5cd500, 0x5e0850 | screen saver?; copy of a whole picture, used for fonts only |
| 0x5cc190, 0x637fe0 | end of the object; the second also deletes two helpers (0x740, 0x744) and nine texts |
| 0x5cdc60, 0x5cdc80, 0x5de920 | recording: file closed on every way out; list of marks freed |
| 0x5de140, 0x5de370, 0x5e14b0, 0x5d1e60, 0x60a4a0 | freeing only: entries of the program's maps (one text or two), an output file, a set of the resource list |
| 0x5d67d0 | *not run:* address of a hand-made dialog raised to a multiple of 4 |

**Dialogs:** 0x5ce720 adds under the window's own number, 0x5ce530 closes and deletes by number, 0x5ce590 counts. The buttons 1000 and 1001 reach the program as number of the dialog + 2000 or + 3000 (0x5ce750 press, 0x5ce7b0 release). 0x5ce560 closes a given window; no caller found.
**Deleting a widget** (0x5d6340): it goes on a list with the number of the present update and is deleted later (0x5dc7f0).
**Registry:** 0x5d2300 text, 0x5d2330 number, 0x5d2360 yes or no as number 0 or 1; 0x5d28d0 reads below the current user, 0x5d2e40 only accepts values of kind 4, 0x5d2e90 anything but 0 is yes. 0x5d3fc0 deletes a file; while a recording is played it only says yes.
**Sound:** 0x5e0890 plays once from the start; 0x5e0a90, 0x5e0b20 give the two volumes, 0x5e0960 muted? Not reached: 0x5e0960, 0x5e0bb0, 0x5e0be0 (Windows' own volume; the last writes the number over the one for sounds).

## Clocks, crash, small library parts
| Function | What it does |
|---|---|
| 0x5fcc90, 0x5fcd20, 0x5fcd40, 0x5fcd70, 0x5fccc0 | stop watch in ms with a fraction, by the fine clock: made, started, stopped, read (also while running) |
| 0x5fcda0, 0x5fd120, 0x5fd130 | speed of the processor, at least 1; time table of F2: on?; begin, all old parts dropped |
| 0x5f6f00, 0x5f6f20, 0x5f71f0 | catcher of crashes put in at the start, the old one back at the end; its library let go |
| 0x5cb000 | special folders of Windows by `shfolder.dll`, loaded for it |
| 0x6052a0, 0x6052c0, 0x605240 | lock made, freed; text to an attached debugger |
| 0x605490, 0x606580, 0x606670, 0x606c70, 0x606ca0 | folder for own data; current folder; three forwarders to the path functions of [framework_app.md](framework_app.md) |
| 0x605bc0, 0x605bf0, 0x605c20, 0x605c50 | forwarders: letters to one byte or two, plain copies |
| 0x606314, 0x60634f | language for grouping digits: if Windows' own fails, English (United States) |
| 0x6122f0, 0x612320 | *shape of the picture, brought to lowest terms: 800 x 600 is 4 : 3* |
| 0x612510, 0x612cc0, 0x612cf0, 0x612d30, 0x612d60 | shared cache there?; bytes and texts (length in 4 bytes, then letters) written and read, the place moves on |
| 0x637c10 | unpacks compiled definitions; data that end too early are an error (-5) |

**Archive, four copies:** each part of the framework has its own set, which does the same: the archive's shared object if there is one, else the C library.

| | close | seek | tell | read | other |
|---|---|---|---|---|---|
| general | 0x5caeb0 | 0x5caf10 | 0x5caf60 | 0x5cafa0 | |
| texts | 0x5f49e0 | 0x5f4a40 | 0x5f4a90 | 0x5f4ad0 | one letter 0x5f4b30, put back 0x5f4b70, end? 0x5f4bc0 |
| sounds | 0x627fb0 | 0x628010 | 0x628060 | 0x6280a0 | end? 0x628100; for ogg 0x628f20 (no seeking without a file), 0x628f50 |
| pictures | 0x631e80 | 0x631ee0 | 0x631f30 | 0x631f70 | the object 0x631d30, open 0x631dc0 |

## Reading texts and lists
- **Letters:** 0x612f80 one byte (a look whether it is above 0x7f has no effect), 0x6137e0 close, 0x613820 end? (letters put back count first), 0x613a10 puts one back.
- **XML:** 0x5f4c00, 0x5f4c90 made, freed; 0x5f4d00 starts at line 1 without an error; 0x5f6b10 from a text; 0x5f4cd0 notes an error; 0x5f6a50, 0x5f6a70, 0x5f6ab0, 0x5f6ad0 error?, its text, line, file.
- **Properties:** 0x5fb3c0, 0x5fb5e0, error text 0x5fcb80. **Descriptions:** 0x60fa30, 0x60fa80, 0x60faa0 pieces; 0x610340 keeps the first error only.
- **Resource list:** 0x60a110, 0x60a190 font entry; 0x60a1e0 lets go of the picture, 0x60a200 of the sound's place. 0x60a750 group loaded?; 0x60a970, 0x60a9b0 error text, error?; 0x60e550 drops a picture (the title); 0x60f3c0 finds a font.
  0x60f320, 0x60f340, 0x60f360 count pictures, sounds and fonts of a group, 0x60f380 all three (for the loading bar).

## Network
- **Transfer:** 0x6014b0 starts the thread (0x6010f0), not while a recording is played; 0x601750 sends a report; 0x6017b0 gives up, 0x600400 notes the error, 0x601b10 waits in steps of 20 ms; 0x601b40 result, 0x601b60 content, empty while it still runs (2).
- *An address with a name before the host (`http://me:word@host/`) is misread: the host becomes `me`, the port 0.*
- **Second transfer, through Windows (WinInet), used only by the beta login:** 0x601bd0, 0x601d00 made, freed (waits for its thread); 0x601df0, 0x602150 fetch, giving itself out as a browser; 0x601e30 back to the start; 0x602800, 0x602120 thread; 0x601f50, 0x601f70 give up, wait; 0x602e70 error; 0x601fa0 content from memory or from its file.
  - 0x6021c0 takes the address apart: *name and password before `@`, port, `https` with port 443. Without `://` nothing is found; without a path it stays empty; a name without `:` and a second `:` are error 8.*
  - 0x602880: 404 gives 3, another answer than 200 gives 4, cut off or no connection 6, error while reading 10, no thread or full disk 11, all well 0.
- **Advertisements, never run:** 0x5fd9d0, 0x5fe760, 0x5fdc20 (reads the list that is not delivered), 0x5ff780, 0x5feeb0.

## Widgets
| Function | Rule |
|---|---|
| 0x54bcd0, 0x54bd10 | own rectangle; *do two meet? Touching edges do not count* |
| 0x550fc0 | *is a point inside: left and top edge yes, right and bottom no;* not reached, the search uses the rectangle |
| 0x54c500, 0x54d410, 0x54d450 | is one behind the other; marks: the parent decides, without one the mark 0x3c is set |
| 0x54da30, 0x550990 | update: only counts (0x38) |
| 0x550330 | shown, hidden: redrawn in full, or what is behind it; then the mouse is looked at again |
| 0x5507e0, 0x550820 | size and place taken from another rectangle (not reached); new place, same size |
| 0x550860, 0x550950, 0x550970 | wants the focus (0x95); has it, lost it (0x67) |
| 0x550a30, 0x550320, 0x5503a0 | hand or arrow; every point counts; second drawing with an order number: the plain one |
| 0x550680 | colour by number, a default if there are fewer |
| 0x550d60, 0x550dc0, 0x550e20 | write a line, a paragraph, height of a paragraph; colour codes in the text are on (0x722b6e, never changed). The first is not reached |
| 0x550e50 | *digits of a number; negative ones give 1;* not reached, as its sister 0x550e90 |
| 0x54ba50, 0x555b60, 0x555ba0 | point moved; four margins of 0; colour from four numbers |
| 0x5ce810, 0x62fd00, 0x62fcf0, 0x62fd20, 0x62fd10, 0x550b90, 0x62fce0 | shared empty functions with 0, 4, 12, 16, 20, 8 bytes of arguments; the last says "false" |

**Manager:** 0x54e500 freed; 0x54bbf0 list of children freed. Flags of a round: 0x54e640 (without the focus of Windows some are added and taken away), 0x54f180 (a second set for what lies behind a modal one), 0x54ba60 puts them back.
0x54e6a0 topmost widget at a point, 0x54e6e0 the same but none if it is disabled. 0x54eb60, 0x54ebb0 mouse in and out, with the hand if 0x94 is set. 0x54ee30 modal with the usual flags. 0x54f090 Windows gave the focus back. 0x54e730 lets go of all buttons.
0x54f640, 0x54f690 one round of updates, whole or with a fraction. 0x54fb90 a move is a drag while a button is down; 0x54fd70 the pointer left; 0x54fdd0 the wheel goes **to the focus**, not to what is under the mouse. 0x54f6d0 takes out the widget at 0x7c at the next press.

**Buttons:** 0x559cc0 own copy of the font; 0x559d20 down = pressed, mouse over it and not disabled; 0x559d70 has a picture; 0x55a730 redrawn on disabling only with such a picture; 0x55a970, 0x55a9c0 move and press told to the listener. 0x555e70, 0x555e90 link: redrawn. 0x559810 box ticked?
**Slider:** 0x5514e0 *value cut to 0 to 1,* the listener is not told; 0x551de0 on release it is, always; 0x551e40 arrow again unless it is being pulled.
**Scroll bar:** 0x552b90 range, 0x552bd0 page, both cut the value again.
- *Place to value and back agree within half a pixel; in the direction across, or with a border, the track is centred.*
- *0x552c80 "at the end" is already true with one line missing; 0x552cd0 goes there.* Neither is reached.
- 0x553be0 release; 0x552ec0 draws the thumb; 0x553cd0 forgets the arrows when emptied; 0x551e70, 0x551ee0 the arrows themselves.
- Not reached: 0x5527f0 lying bar, 0x5528c0 picture of the thumb, 0x5528e0 pictures of the track (free, pressed), 0x552910, 0x552970, 0x5529d0 colours of the arrows.

**List:** 0x554710 text of a line, 0x554c00 changes one, 0x554c40 how many; 0x555a60 chosen line, in all linked columns; 0x555780 the bar moved, passed on to the next column; 0x555990 a press counts only over a line, 0x559690 the two kinds of press; 0x553f40, 0x553fa0 end; 0x554d10 colour. Not reached: 0x554cd0 colour by text, 0x555140 height wanted (lines x height + 8).
**Edit field:** 0x5563f0 new size, scrolled again; 0x556ce0 focus lost; 0x5595f0, 0x559620 text pointer in, arrow out; 0x559650 with a see-through background what is behind is redrawn too.
**Dialog:** 0x55b890, 0x55b8f0 fonts of title and text; 0x55c790 a single press of any button takes the window (0x14c) and the place inside it (0x150), 0x55c980 lets go; 0x55c9d0 update; 0x55c9f0 modal? Its two buttons 1000 and 1001 are told to the listener with the dialog's number (0x55ca90); on release the result is kept in 0x160 (0x55cae0).

## Sound
| Function | Rule |
|---|---|
| 0x628680 | *2333 x (log10(9v + 1) - 1) hundredths of a decibel, cut to whole; below -2,000 silence (-10,000). Not cut above 1: 2 would be +6.5 dB* |
| 0x62a010 | *lowest free place, -1 if none.* The list of resources uses this one, loading by name the highest |
| 0x62a050, 0x628660 | *places in use,* only for the F8 table; sound card there? (no caller found) |
| 0x62a0a0, 0x62a0e0 | *volume and position of the list, refused outside 0 to 255* |
| 0x629fb0, 0x62aef0 | one sound dropped with its name; all, only at the end |
| 0x6286e0, 0x62b360 | volume of all, put on running ones at once; card tied to a new window |
| 0x62b730, 0x62b860 | instance given up: stopped and marked (0x12); stopped and back to the start |
| 0x62b750, 0x62b770, 0x62b790, 0x62b7b0, 0x62b6f0 | own volume and position, those of the list; each put on at once |
| 0x62b970, 0x62b9d0 | plays? (never before the first start); given up? One that removes itself does so here, when asked, not by itself |
| 0x62ba30 | own volume; no caller found |

**BASS** 0x62ba50 a function missing in the library: message, end. 0x62c410 gain, 0x62c440 from the start, 0x62c460 module from row and position, 0x62c4c0 on, 0x62c4e0 with flags; 0x62c600 empty record (highest volume 1); 0x62c3e0, 0x62c5a0 the library goes with its last user; 0x62c8b0 map freed. **FMOD**, never reached: 0x62dc30, 0x62e220, 0x62e2e0, 0x62e340 are its twins.
0x627dc0, 0x627e10, 0x62fc70, 0x62fcc0: bare tables; the music one answers every call with nothing and stands in when no music is wanted.

## Pictures
0x631fd0, 0x632040 empty record, freed. 0x6320b0, 0x636580, 0x636660, 0x633450, 0x632550: reading for png, for jpeg (start, skip over several buffers, error jumps out) and one block of a gif (length, then bytes). 0x632070, 0x632090 give fields 8 and 0xc: height and pixels of a picture record, for fonts the space above the letters and the height.
**jpeg 2000**, library not delivered: 0x636c30 lets go of it, 0x636c60 its key text, 0x636c80, 0x636ca0, 0x636cc0 file access (closing does nothing).

## Unknown
What the widget at 0x7c would be. "No caller found" rests on a search by slot number, which cannot tell two classes with the same slot apart.
