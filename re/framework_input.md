# The framework: typing, lists, bars, windows of its own, and reading descriptions

Read from the code. Statements marked * were run in the emulator with made-up texts (`python tools/input_rules.py`, `tools/ways_fight2.py`). Nothing here was watched in the running game.
Widgets, manager, mouse and focus: [framework_widgets.md](framework_widgets.md), [framework.md](framework.md). The game's own windows: [dialogs.md](dialogs.md).

## Edit field (made 0x555eb0, freed 0x556070; the game's name field 0x45c830 is one)
Text 0xa4, cursor 0x104, other end of the selection 0x108 (-1 none), first letter shown 0x114, most letters 0x118, most pixels 0x11c (both -1: no limit), letter shown instead of the text 0x120, listener 0xfc.

| Input (0x557110; from 0x558e10 key, 0x558e80 letter) | Effect |
|---|---|
| letter | *Codes 0x20 to 0x7f, if the font gives it a width and the listener allows it; replaces the selection.* The code compares up to 0xff, but takes the letter as a signed number: *from 0x80 on nothing can be typed*. The game's name field has the same routine in its table, and its dialog lets only letters, digits and the blank through (0x463cf0), so accented letters should fail there too (inferred) |
| Left, Right, Home, End | *with Shift they select; without it Left and Right jump to the left or right end of a selection.* Up and Down do nothing* |
| Ctrl with Left, Right | *to the start of a word* (0x557090: letters, digits, `_`; *0xc0 to 0xff are meant too, but fail for the same reason*) |
| Backspace, Delete | *the selection, or one letter* |
| Ctrl+C, Ctrl+X | *the selection; without one the clipboard stays as it is. A field with stars gives the stars, not the text.* ***Copied is too much unless the selection starts at 0:*** *the end is used as the number of letters (0x557110 +146, +1e0), so `bc` of `abcdef` gives `bcd`; cutting takes out the right part, but puts the same wrong text in the clipboard* |
| Ctrl+V | *the first line only; letters without width or not allowed are left out, the rest goes in* |
| Ctrl+Z | *one step: text, cursor and selection change places with the stored ones, so a second one brings all back. After a text set by the program it empties the field* |
| Enter | listener slot 0 with the text*; the text stays* |

- **Limits:** *after every key the text is cut at its end: a letter typed in the middle of a full field goes in and the last one falls off.* Pixels: 0x556df0 takes letters off until the text fits, *8 px letters in 40 px: five*; with extra fonts (0x556220, emptied 0x556150) it must fit in each.
- *If the listener refuses the whole new text (its slot 3), the old text and cursor come back.*
- **Text set by the program** (0x556290): *cursor at the end and everything selected, so the first letter typed replaces it.* 0x556430 copies the font, 0x556310 makes the stars.
- **Mouse:** *the cursor goes to the nearer side of a letter, the text beginning 4 px inside* (0x558ec0). 0x559300 press, 0x559570 drag selects, 0x5593a0 release; a double press selects the word (0x559450), *between two words both of them*.
- **Scrolling** (0x559020): the width less 8 px is visible; it moves by ten letters after a key (first by one for a plain letter), by one with the mouse. *16 letters of 8 in 88 px: shown from the 11th.*
- Drawing 0x5564b0 (standard font Arial Unicode MS 10), cursor blinks every 41 updates (0x556d50). On a tablet a real Windows cursor is kept 10 px inside the window (0x556bb0, 0x556c50).

## List (made 0x553d20; used by the player list, see [dialogs.md](dialogs.md))
- **New line** 0x554820: at the end, or *before the first greater line, compared by code: digits, capitals, small letters.* Lists linked as columns (0x104, 0x108) get `-` in that line.
- **Sorting** 0x554270: *up or down, by code, so "10" comes before "9"; with a width at 0x110 the keys are filled up on the left with zeros and numbers sort properly.* All linked columns move along. 0x5546a0 frees the work space.
- **Line under the mouse** (0x555860): *(y - 4) / line height, the 3 px above still count as the first line, below the last line -1*; a hand if lines can be clicked (0x119). 0x5559f0 forgets it.
- 0x554750 page of the bar = (height - 8) / line height, at least 1. **Wheel** 0x555ac0: 5 lines per event, whatever the strength. 0x555230 draws only visible lines, left, centred or right (0xb0), and a frame if 0x10d.

## Scroll bar (made 0x5523d0, freed 0x552670) and slider (made 0x551420)
Off until there is something to scroll; 0x552780 can hide it then. 0x552d30 and 0x5530a0 draw thumb and track, 0x551f00 the arrows.

| Action | Effect (one update is 10 ms) |
|---|---|
| arrow pressed, held | *1 line at once (0x553710), the next at the 25th update, then 1 every update (0x553790)* |
| track pressed, held | *1 page at once (0x553a90), the next at the 25th update, then 1 every 5, until the thumb reaches the pointer (0x553850)* |
| thumb pulled | *follows without steps, value with a fraction, held at both ends (0x553c30)* |
| slider pressed beside the thumb | *value = place / width (0x551a30); not told while pressing*, only on release |
| slider thumb pulled | *(place - grip) / (width - thumb), 0 to 1; the listener hears only changes (0x551c90)* |

Slider drawing 0x551550 (track in three parts, the middle repeated), hand 0x551b90.

## Buttons, boxes, windows
- **Button** 0x559a90, 0x559c20: tells the listener on press, on release only if still over it (0x55aa20), and every update while held over it (0x55aaa0). 0x559e20 draws: pictures for up, over, down, disabled (0x559db0); the picture for "over" can fade in and out (0x55a780, 0x55a860); *without a picture for "down" that for "over", else the normal one, is drawn 1, 1 further. While "over" fades the normal one lies below it, at full it does not. A disabled button without a picture for that shows the normal one and never looks pressed.*
  *Without pictures: background colour 5, edges 3, 2 and 4, with 2 and 3 changed over when pressed, text colour 0, under the mouse 1, 1, 1 further when pressed. Text in the middle (0xc0 = 0), right (1) or left. 0x118 turns the pressed look round, 0x11a leaves out ground and edges, 0x119 all.*
- **Dialog button** 0x55cb30, 0x55cc20: border and middle stretched from one picture, text shifted by 1, 1 when pressed. **Check box** 0x5596c0, 0x559830: changes on press (0x559a00); 0x5597a0 tells the listener only if asked to. **Link** 0x555be0, 0x555c70: line 3 px under the text.
- **Dialog** 0x55ac00, 0x55b4f0: kinds 1 yes and no, 2 OK and cancel, 3 three buttons, 4 one. 0x55bae0 height needed, 0x55bd70 draws, 0x55b950 and 0x55b7f0 fonts, 0x55b690 colours also to the buttons. The buttons are not inside the dialog but beside it in the manager, kept in front (0x55c240, 0x55c2d0, 0x55c360).
- *Buttons share the width less 24 at each side (window margin), 8 px apart (0x55c400).* *A window can be pulled 8 px out of the screen at most (0x55c7f0).*
- **Waiting** 0x55ca10: runs the main loop until the result 0x160 is set (0x7fffffff: undecided), the dialog is gone or the program ends.
- Program side: 0x5ce160 new, 0x5ce200 opens (an open one with the same number is closed first), 0x5ce270 finds by number, 0x5ce300 closes (*a result of -1 becomes 0, the undecided 0x7fffffff stays*), 0x5ce5b0 puts in place: half the screen's width, a fifth of the height down.
- **Any widget:** 0x5503d0 and 0x5504d0 replace all colours, 0x5505d0 one (the list grows), 0x5506e0 reads. 0x550750 place; 0x550880 off and on, the mouse is looked at again; 0x5509b0 Tab and Shift+Tab; 0x550a80, 0x550b00 split the click number: 3 middle, below 0 right, else left. Writing 0x550ba0, 0x550c30 (shadow), 0x550e90 (digits from a picture); 0x551020 place less margins.
- **Placing beside another widget** 0x551090: *0x100 above, 0x200 below, 0x400 right, 0x800 left, 0x1000 and 0x2000 same left or right edge, 0x4000 and 0x8000 top or bottom, 0x10000 to 0x80000 stretched to an edge, 0x100000 and 0x200000 centred, 1 and 2 same width or height, 0x10 to 0x80 fixed numbers.* Lowest flag first.

## XML (0x5f4f60 file, 0x5f5050 next piece)
- Pieces: 1 start, 2 end, 3 text, 4 instruction, 5 comment (left out unless 0x65). Each knows its place, such as `A/B`. *`<B/>` gives start and end. Blanks and line ends in a text shrink to one blank; `&lt; &gt; &amp; &quot;` are turned back.*
- *Values may stand without quotes; `'` is **not** a quote, a value with a blank in it falls apart. The same name twice: the last counts. Between `"` also `<` and `>` are allowed.*
- *Errors, with the line: wrong or surplus end, `>` in a text, `<` in a tag, a sign below 0x20, end of file inside a tag.* ***A part never closed is not an error.***

## Properties (0x5fc750, from memory 0x5fcab0)
- 0x5fbb70: `String`, `StringArray` (0x5fb7f0), `Boolean`, `Integer`, `Double`, each with `id`; *without `id` it goes under the empty name.* *True: 1, on, true, yes; false: 0, off, false, no; any case. Integers may be written 0x1F; `7x`, `1.5` and nothing are errors.*
- *The first error ends the reading, but what came before stays set.* Only the first error is kept, with line and file (0x5fb430). *Parts inside a value are errors (0x5fb610); a second `Properties` part is read as well.*
- Kept in three maps (words, numbers, yes or no): 0x5de050, 0x5de210, 0x5de160 set, 0x5ddfb0, 0x5ddf20, 0x5dde30 read or give the default. 0x5dd8a0 loads a file: missing is an error only if asked, a signature can be asked for.

## Description files (fonts; 0x6101c0, 0x611e40)
- *Commands end with `;`, words with blank, tab, line end or comma. `( )` list, `name=value` or `name=(...)`. `'...'` and `"..."` keep all signs. `#` at the start of a line: note until its end; later in a line it is an ordinary word.* 0x611800 splits, 0x611d00 wants a word first.
- *Errors: list first, bracket never closed or surplus, bracket straight after a word, open quotes. The last command needs no `;`.*
- 0x610520 takes quotes off: *a doubled quote is one, `\` keeps the next sign.* 0x6106c0: quoted texts and numbers stay, any other word is looked up in capitals among the defined names; unknown is an error. Turned into text 0x610c00, 0x610ef0, number 0x611070, lists 0x611160, 0x611530, 0x6115a0, 0x6116d0. Pieces: one word 0x60fb10, list 0x60fd10 (copies 0x60fc30, 0x60fed0, 0x60fff0, 0x610140; freed 0x60fb90, 0x60fdc0, 0x6102a0).
- **Letters of a file** (0x613610): *`ef bb bf` UTF-8, `ff fe` or `fe ff` UTF-16, else one byte per letter. UTF-8 refuses too long forms, surrogates and a cut-off end (0x612fd0); letters above 0xffff lose their upper part (also 0x6132b0).*

## Resource list (0x60a2e0, a map freed by 0x60a500; 0x60d330, 0x60cc40; use: [resources.md](resources.md))
- Group needs an `id`; inside `Image`, `Sound`, `Font`, `SetDefaults` (0x60ca10: path and prefix for what follows). 0x60ac60: a path is needed, `!` in front keeps the default path away, `!program` marks a picture the program makes; no `id`: prefix and file name; twice the same: error. Only the first error is kept (0x60a9d0).
- 0x60f420, 0x60f670, 0x60f800: picture, sound, font or an exception (copied by 0x60f5f0).

## Unknown
Whether the sign rule above also hits letters typed in the running game (names with accents). 0x551090 has one caller, the player list (0x52b4d0).
