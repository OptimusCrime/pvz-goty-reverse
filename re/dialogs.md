# Dialogs

Read from the code; not yet checked in the running game. Text between * was run in the emulator (`tools/ways_screens.py`). Dialogs are widgets with a number; the application holds the open ones by number (find: virtual slot 0x124, open: 0x12c, close: 0x134).

## The common part (0x45cb20 to 0x45e080)
- Every kind has the same frame of small functions: it adds its buttons, fields and sliders when it joins the widget manager, places them when it is resized, takes them off when it leaves and frees them in its destructor.
- **Kinds:** 0 no button, 1 yes and no, 2 OK and cancel, 3 yes, no and cancel (200 wider), 4 one button with its own word. The words of the buttons can be changed after making it.
- **Results:** 1000 for yes, OK and the single button, 1001 for no and cancel; *the third button of kind 3 gives 1001 too (0x45cb20)*. App_AskDialog (0x455530) waits for the answer, all others go on and answer later (below).
- **Keys:** Space, Enter and Y give 1000, Esc and N 1001 if there is a second button. *So do the codes 0x79 (F10) and 0x6e (decimal key)*, probably meant as small y and n. Kind 3 has no keys. Dialog 19 also listens for typed cheat words.
- **Size** (0x45d0c0): width of the heading plus borders (36, 35, 46, 36) plus extra, rounded up to whole tiles of the frame, at least three; the height follows from the wrapped text (3 pixels between lines). Centred on the screen, can be dragged.
- *Buttons (0x45d5b0): two share the width at the left and right edge, three take a third each, one alone fills it; one alone and three only in whole tiles of 46 besides the ends.*
- Fields: 0x16c application, 0x170 button font, 0x174 picture cover, 0x17c, 0x180, 0x184 buttons, 0x188 tall foot, 0x189 text centred. The cover (0x45dbd0) is a small widget that plays one animation; 0x45dcb0 gives it animation 30, used by the pause.

## Numbers
| Number | Dialog | Buttons | Afterwards |
|---|---|---|---|
| 2 | options | own | below |
| 10, 16 | window mode or 3D not possible, or slow | 1 | |
| 11 | browser opens, or could not be opened | 0 or 1 | |
| 13 | leave the game | OK, cancel | yes: the window is told to close |
| 17 | lost level | below | |
| 19 | pause (board 0x17c, music and sounds stopped) | 1 | |
| 22 | leave a running level | yes, no | yes: app 0x9a8 = 4, level saved, menu |
| 23 | restart a level, from the options | yes, no | app 0x9a8 = 3, same mode anew |
| 25, 26 | store: not enough money; after buying a packet slot | 1 | |
| 46, 47 | store: buy it, or go to the tree?; garden: sell the plant? | yes, no | |
| 28 | warnings before a level | yes, choose again | see [seed_choice.md](seed_choice.md) |
| 29, 30, 32 | players, new, rename | own | below |
| 31 | delete a player | yes, no | |
| 33, 34 | *33: new name empty or in use; 34: other name in use (an empty one does nothing)* | 1 | puts the cursor back into the field of 30 or 32 |
| 35, 36 | jump to a level (cheat), and its complaint | own | mode as before, app 0x9a8 = 6 |
| 37 | go on with a saved level | below | |
| 39 | restart it instead, asked from 37 | OK, cancel | saved file erased, board removed, level begins |
| 48 | general questions, and the wait while a record loads | | |
| 49 | plant to be copied | none seen | see [seed_choice.md](seed_choice.md) |
| 50 | Dave offers a further packet slot before the level (0x440ed0, 0x441370) | yes, no | see [intro.md](intro.md) |
| 51, 52 | picture maker, its terms | own | below |
| 54 | delete a made-up face | OK, cancel | |
| 55 | told once that faces are saved | 1 | player 0x380 = 1 |
| 56 | after a save to disk: move all to Steam's cloud? (0x458a40) | yes, no | yes: done, files on disk erased (0x455160); no: app 0xa14 = 1, not asked again |
| 57 | cloud and disk both have files: which to keep (0x458c00) | three | *local 1000, cloud 1001; any other answer changes nothing and leaves app 0xa14 at 1.* The third gives 1001 too, so it seems to act as "cloud" (inferred) |

Answers of dialogs nobody waits for arrive at 0x458590 as 2000 + number (yes) or 3000 + number (no). *Numbers without a line of their own only close themselves.* Some numbers handled there seem unused:
*0 closes and shows the menu (yes only),* *20 closes and gives 100 sun (yes only), 5 closes and calls the program's end (no only), 7, 15, 21 and 42 only close; 5 and 6 do nothing on yes.* *20,008 (yes) and 10,008 (no) close themselves and dialog 8.* No code that opens them with a fixed number was found; they look like leftovers.

## Options (0x462290 to 0x463620; 0x198 = opened from the menu)
| Part | Place |
|---|---|
| music, sound | sliders (199, 116) and (199, 143), 135 x 40 |
| 3D (7), full screen (6) | boxes (283, 175) and (284, 206) |
| almanac (0), restart (2), menu (1) | (107, 241) 209 x 46, each 43 lower |
| back (1000) | (30, 381) |

From the menu everything is 5 to 20 lower; there the menu button is the credits (award screen of kind 1), only after a finished adventure.
- *Missing: restart from the menu, before play (except survival's later rounds), in modes 42, 43 and 50; almanac below level 15 of the first adventure, before play, in modes 43 and 50 and from the menu. From the menu in the first adventure and in the trial only "back" is left.*
- The music slider sets the volume directly, the sound slider times 0.65; a click is played when the sound slider is let go.
- *A box that can not be kept springs back after its dialog (10 for a window, 16 for 3D); a slow machine only gets a warning (16).* *Menu while the level runs or before a later round asks first (22), else it leaves at once. Restart asks (23) with words by the kind of mode.* The boxes take effect only when the dialog ends with back, Space, Enter, a restart or the credits (0x456700); Esc closes it (1001) without applying them, so a changed box is lost.

## Lost level (17, 0x45ddf0)
Heading: the mode's name where the caller asks for it. One button for another try (1000), and a menu button (number 1) that stays at the screen's (635, -10) while the dialog is dragged. Menu leads to the list of the mode or, in the adventure, to the menu.

## A saved level (37, 0x436e40 to 0x437460)
*Go on (0), start anew (1), cancel. Going on erases the file (not when the countdown board 0x561c is at 1), starts the rain (sound 49 in modes 19 and 47 and level 40) and the loops of the zombies again (0x437370).*
*Level 35 saved with one round done and that countdown at exactly 100 gets round 0 and 500 again;* what for is not known. *Cancel: menu, or the list of the mode.*

## Players (0x463940, 0x52afc0)
- List (29): *the present player first, the others in the order of their map, at most 8 in all, with fewer a last line for a new one (0x52afc0)*. Rows of 24, 200 high. *Rename (0) and delete (1), only with a name chosen,* OK, cancel; *a double click takes the name, a click on the last line opens the dialog for a new one at once (0x52b780).*
- Name (30, 32): 12 letters or 220 pixels; letters, digits and blank. The first letter typed becomes a capital, once. Enter is OK, Esc is handed on to the dialog.
- *30 can not be closed without a name while there is no player: cancel brings dialog 33 as well.*

## Picture maker's terms (52, 0x536040)
Text in a window (50, 130) 435 x 160 with a slider, box (500) at (400, 340), accept (501) at (450, 344), back (502) at (40, 344). The box is empty each time. *Accept without the box makes an arrow pulse by 3 per update (0 to 255 and back)* until it is ticked.
*Accept: player 0x381 = 1, saved, and the menu slides to the picture maker (0x536900).* Dialog 51 (0x535970) holds that one with a sample zombie that wears the face and is dressed again after each change.

## Tooltips (0x528c10 to 0x529160)
120 bytes: +0 bold heading, +0x1c text, +0x38 red warning, 0x54 and 0x58 place, 0x5c and 0x60 size, 0x64 visible, 0x65 centred, 0x68 left limit, 0x6c lower limit 600, 0x70 wrap width, 0x74 warning blinks 10 of 20.
The wrap width is that of heading or warning less 30, at least 100. *A line ends at the first blank past that width, so it can be longer than it, or at a line end in the text; a word is never cut (0x528c10).* *Kept on the screen: right of 0x68, within 800, below 0, above 0x6c; the warning is red, and black for 10 of every 20 updates while it blinks (0x529160)*; colour 255, 255, 200, black frame.

## Buttons
- Stone button (0x44bf50): left end, middle repeated, right end; pressed it has pictures of its own, all moves 1 pixel right and the text also 1 down. Off or invisible ones are skipped.
- 0x44c830 works out "over" and "pressed" from the pointer for buttons drawn by the board or the choice itself; *"pressed" is set while the mouse button is down, also when it went down elsewhere; both are clear while a dialog is open that the button does not belong to.*
- *Pictures of the framework's button (0x44c3b0): 0xac up, 0xb0 over, 0xb4 pressed, 0xb8 off, 0xc0 with flag 0x107, 0xbc laid over it bright while the pointer is on it. Pressed without a picture of its own it shows the other one 1 pixel right and down; the text always moves by 1. Between up and over 0x110 (0 to 1) mixes the two.*
- Constructors 0x44c0e0, 0x44cb30 and 0x44cbd0 only set starting values; 0x44c320 to 0x44ca60 set font, area and text.
- Picture button (0x44cca0): up, over, down and off pictures; *a missing down picture is replaced by over, then up, a missing over or off by up; the words move by one pixel only when it is down; held with the pointer beside it, it shows over; while it fades, over is drawn on top of up;* hit area (0x44d0e0) is the whole rectangle, clear parts included, or, with 0x164, four corners at 0x168.
