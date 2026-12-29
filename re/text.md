# Texts and messages

Read from the code. The mark table was made by running its start-up code (0x6d2d40) in the emulator; names and marks were counted in the user's own archive. No text of the game is kept here. Lines and values marked * were run with texts and a font of our own (`tools/ways_texts.py`, `tools/ways_play2.py`).

## The text file (`properties\LawnStrings.txt`)
Plain text, one byte per letter. An entry is a line `[NAME]` and then its text up to the next `[`; *carriage returns are dropped, white space at both ends is cut, names are made capitals, and of two entries with one name the later counts* (0x5275e0, 0x527750).
So a text can never contain `[`. The file has 1,118 names, all different and in capitals. They are put into a map at app 0x694 (0x527810) and found by name (0x527b80); a missing one is shown as such.
*If the file is missing or nothing can be read from it the program shows an error box and goes on (0x527b00); an empty file is no fault* (`tools/ways_loading.py`). *0x527e40 tells whether `[NAME]` has an entry, without looking at the last letter.* *That is also so when an entry has an empty name or one without its end; the entries before it stay.*
Everywhere in the code a text beginning with `[` is a name to look up, anything else is shown as it is (0x527ca0, 0x527d50).
Values are put in place of a word in braces: 0x521a30 for text, 0x521af0 for numbers. For counts there are two entries, for one and for many (0x45b360).

## Marks inside a text (table 0x72cb48, 12 of 32 bytes)
A mark changes everything after it, until the next one. *The word in braces must only begin like the mark, in capitals; an unknown one is left out and does nothing.* Each has a font (none: keep; no mark has one), a colour (all four parts 0: keep, 0x527f30), a change to the line distance and flags.

| Mark | Colour | Lines | Flags |
|---|---|---|---|
| NORMAL | 40, 50, 90 | 0 | |
| FLAVOR | 143, 67, 27 | 0 | 1: line ends in the file count as spaces, several blanks as one |
| KEYWORD | 143, 67, 27 | 0 | |
| NOCTURNAL | 136, 50, 170 | 0 | |
| AQUATIC | 11, 161, 219 | 0 | |
| STAT, METAL | 204, 36, 29 | 0 | METAL 2 |
| KEYMETAL | 143, 67, 27 | 0 | 2 |
| SHORTLINE, EXTRASHORTLINE | kept | -9, -14 | |
| CREDITS1, CREDITS2 | kept | 3, 2 | |

**Flag 2** belongs to the almanac: before a zombie's text is drawn (0x4046d0) the marks with it get alpha 0 and a line distance of -17, so that hints about metal are invisible and take no room,
until the player knows more than 31 plants (0x459310), the magnet among them. In the trial they stay hidden.
Other words in braces are places for values or signs for Dave's mouth, hands and sounds ([intro.md](intro.md)).
Lines are broken at spaces to the width of the box (0x5282d0): *at the last one that fits, a word longer than the box in its middle; a line break at the very end counts as a line of its own.* *Place 0 is left, 1 right, 2 middle (0x527ff0), 3 to 5 the same with the whole centred in height* (0x5287c0).

## Messages over the lawn (board 0x158, 0x45f230 to 0x460350)
*One message at a time; a new one takes the place of the old. Nothing counts down while the game is paused.* The style decides time, height and look:

| Style | Updates | Height | Look |
|---|---|---|---|
| 1, 2 | 500, until taken away | 400 | dark band, 110 high |
| 3, 4, 5 | 500, 500, until taken away | 476 | dark band, 100 high |
| 6, 7, 8 | 1,500, 500, until taken away | 527 | dark band, 55 high |
| 9, 10, 11 | 500, 500, 1,500 | 476 | dark band, 100 high |
| 12, 13 | 1,500, 500 | 300 | dark band, 110 high |
| 14 | 250 | 550 | white, fades out in its last 17; in survival also the number of flags, *from the second round on* |
| 15 | 750 | 330 | red letters that fly in one by one |
| 16 | 750 | 93 | |
| 17 | 1,500 | 514 | dark band, 55 high |
| 18 | 250 | 476 | dark band, 100 high |

"Until taken away" is the value 10,000, which is never counted down. Texts on a band pulse with a period of 75 updates.
Style 15: *each line is centred, the next one a line's height lower (0x45f410). The letters draw together towards their places, half way at one and a half times their distance from x 400 (0x45f920); an animation that is gone ends the text there.* Letters are separate animations, 60 frames a second to come, and leave when as many updates are left as the text has letters plus 100;
a message that comes meanwhile waits (0x298, style 0x318): *the flying one is cut to letters + 201 updates, and of several only the last is shown*.
The number of the advice is kept (board 0x5604), so that only the one meant is taken away, *-1 takes any; flying letters are sent out as above instead* (0x40ff30). Most are shown once a level (flags from board 0x55c0: the callers ask for them; 0x40fe90 itself always shows the text and sets the flag).
