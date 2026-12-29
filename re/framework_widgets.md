# Framework: widgets, program loop, texts and files

Read from the code. Lines marked * were run in the emulator (`tools/framework_rules.py`); nothing was watched in the running game.
Overview, slots and the way of a message: [framework.md](framework.md). Pictures: [framework_drawing.md](framework_drawing.md). Sound: [framework_sound.md](framework_sound.md).

## The tree and its order
Every screen of the game is a widget. A container keeps its children in a list (+4) from back to front, sorted by layer (0x60). The game uses: add, remove, to the back, set focus, mark all (manager slots 3, 4, 12, 8, 10).

| Function | Rule |
|---|---|
| 0x54ba90, 0x54ffa0, 0x5500c0 | empty container; widget: visible, takes the mouse, not disabled; removal drops its colours and children |
| 0x54bd50, 0x54c600 | add: *a new child goes in front of all of its layer.* Then it is told its manager (slot 20), the mouse is looked at again, the parent is redrawn. A child already in the list is not added twice |
| 0x54c940, 0x54cb40 | *to the front or back of its own layer, never past another layer* |
| 0x54cd00, 0x54cf20 | behind or in front of another child: *only the place inside the own layer can change* |
| 0x54c000, 0x550170 | remove: the whole branch is told, children first; it is forgotten as focus, pressed, under the mouse and in stored modal entries (0x54e560) |
| 0x54bc20 | remove all; two switches: delete them too, and do the same inside them |
| 0x54d270, 0x54d330 | put into or taken from the manager, passed on to the children |
| 0x54bf10, 0x54c410 | is it a child here; which of two is met first in the tree |
| 0x54d1e0 | place on screen: own place plus that of all parents |

If the list changes while the children are being updated, a flag (0x28) and the kept place (0x2c) make sure that none is left out or called twice.

## Updating and drawing
- **Update (0x54da50):** flag 2 redraws, flag 1 updates the widget once per manager count (0x38 against 0x34), then the children from back to front. 0x54dca0 does the same with a fraction of an update; it does not look at the count.
- **Draw (0x54de80):** cut to the own size if 0x51 is set, own drawing, then visible children moved to their place. Second drawings wait in a list of the manager and are made in the order of their number (0x54e790), the rest at the end.
- **Whole screen (0x54f1e0):** only top widgets marked for drawing. Smoothing on with 3D, the fast way of stretching without.
- **Marking (0x54d8f0):** a child marks its parent, then all visible siblings in front that overlap it. A see-through one (0x50) goes the long way (0x54d490): the siblings behind are marked as well, back to the first
  opaque one that covers the spot. 0x54c530 marks everything below; 0x54e1f0 passes on a change of the system's colours.

## Mouse, keys, modal widgets (manager made by 0x54e2c0)
| Function | Rule |
|---|---|
| 0x54ead0, 0x54ef60 | place on the window to place on the canvas, by the two rectangles 0xe4 and 0xf4 |
| 0x54c1a0 | *front to back, children before parents;* a widget with a shape of its own is asked (slot 60) |
| 0x54f710, 0x54f810 | *leaving, entering, then the move with the place inside the widget.* Looked at again without a move after adding, showing, placing |
| 0x54f9d0, 0x54fbf0, 0x54f8c0 | *press: focus first if wanted, then the press. Dragging and release go to the pressed one, wherever the mouse is; it is told when the mouse leaves it* |
| 0x54fe20, 0x54feb0, 0x54ff20 | letter, key down, key up to the focus. *Tab with Ctrl held is kept from it;* the letter goes to the manager's 0x64 instead |
| 0x54efe0, 0x54f0e0 | focus: the old one is told first. *When the program loses the window all held keys are released, then the focus is told* |
| 0x54ea40 | a pressed widget that is removed or shut out gets its releases |

*A second button pressed while the first is held: the press goes to the first widget, but with a place counted from the one under the mouse.*

**Modal (0x54ed90, 0x54ec00, 0x54ee60):** dialogs. The old one, its flags and the focus are put on a stack; closing gives the focus back. *Widgets behind the modal one get no mouse and lose the focus; those in front of it still get the mouse.*
*All widgets go on being updated:* a dialog does not hold the game by itself, the board is halted by the game ([app_life.md](app_life.md)).

## Lists and sliders
**Slider with buttons:** used once, for long texts of the almanac, by a class of the game's own without the two buttons. It replaces 0x552a30, 0x5534e0 and 0x552f00.
- 0x552c10 sets the value, 0x5534e0 keeps it *between 0 and range less page;* the listener is told only of a change by the cut, and always by 0x552c10. If all fits, the slider is switched off.
- 0x552fa0 thumb = track x page / range, *at least 8; 0 if all fits.* 0x553020 its place, in proportion. *Range 100, page 50, track 80: thumb 40, value 25 at 20, 50 at 40.*
- 0x5536a0 share of the way to value; 0x5539d0 mouse before, on or behind the thumb; 0x552840 pictures of the buttons; 0x552a30 size, buttons at both ends, square if no size is given; 0x552f00 track without the buttons.

**List:** used once, for the players ([dialogs.md](dialogs.md)). Several lists side by side can be one table (0x104, 0x108); then all change together.
- Used by the game: 0x554dd0 remove a line, 0x5557e0 line under the mouse, 0x5551a0 slider and neighbour stay in front.
- In the program but not called by the game: 0x553ff0 sorting text (numbers filled up with zeros at the left, then the other columns), 0x554c60 find, 0x554d30 colour of a line, 0x554f40 empty, 0x555080 width needed (widest text and 16).

## The program object
| Function | What it does |
|---|---|
| 0x637ce0 | defaults: company name, session file `popcap.dmo`, advertisement list |
| 0x5de390 | command line without the program's own name (quoted or not) |
| 0x5ddd30, 0x5de2c0 | `properties\default.xml`; a number with a fraction from it |
| 0x5dd270 | one step: all waiting messages of Windows and one stored by the program, or else one pass of updates. Nothing once the program is closing (0x366) |
| 0x5d8760 | window gained or lost: sound off (if so set), focus, all buttons released |
| 0x5dc200 | window or full screen: a new window; 3D and full screen both by argument. The game's own version calls it |
| 0x5dc030 | second thread: every 10 ms the pointer; it draws it itself when the last picture is late |
| 0x5d86c0 | a second start: the first copy brings its window to the front |
| 0x5ce880 | open an address in the browser, once until it is done; 0x5d5e90 message box |
| 0x5d1ea0, 0x5ce930 | loading done 0 to 1 (title); product version from the file |
| 0x5d8fe0 | F8: 3D, screen updates, sounds, memory of the card, pictures by format |
| 0x5fd190, 0x5fd060, 0x5fce00, 0x5fcbc0 | F2: time between marked places of the program, by the processor's clock, whose speed is measured once |
| 0x5f72e0, 0x5f7210 | crash report: names from a `.map` file; none is delivered |

## Texts and files
- **Whole numbers (0x605d30, 0x605f00):** *decimal or `0x`; minus only before decimal ones; plus, blanks and letters are refused; too large wraps round.* With a fraction (0x6060f0): *no exponent.*
- **XML (0x607500, 0x5f4d40, 0x5f4e50):** *`lt gt amp quot apos`, also `nbsp`, `cr` (a line feed) and `#` with a number; an unknown one leaves `&`.* A second attribute of the same name wins.
- **Encodings (0x612ee0, 0x613950):** one byte, UTF-8 and three of UTF-16 (0x613440, 0x613510); 0x613870 reads from a text instead, 0x613a40 puts text back to be read first.
- 0x6057e0, 0x607cb0, 0x6058b0 case; 0x605980, 0x605a80 one byte to two and back (the upper byte is lost); *0x605c80 trims;* 0x607d80 finds without case; 0x606380 groups digits by the language set in Windows (the game: money);
  0x607010 fills numbers and texts into a pattern; *0x6055a0 for an address in the network;* *0x5fd8e0 number of a key by name* (the game: typed words).
- Files: 0x606b20 exists, 0x606b90 makes all folders of a path, 0x606cd0 and 0x606d60 last slash, 0x606870 deletes a folder with content (only before the web page of Shift and F11), 0x6054c0 folder for own data (Vista on, 0x6053f0; 0x605350 the old Windows line).

## Advertisements: in the program, not reached
0x5ff3e0 runs each update with four downloads, but its queue is filled only from `adlist.txt`, which is not delivered, and an empty list is not written. Never run therefore: 0x5fe030 (a line of the list), 0x5fdc40, 0x5fdd70, 0x5ff7e0,
0x5ff8a0, 0x5ff940 (are the files there, may it be shown). The transfer itself (0x6017d0 back to the start, 0x6018a0 result through a recorded session) serves also the crash report.
0x601e30, 0x601fa0, 0x602150: a second transfer used only by the beta login, see [framework_small.md](framework_small.md).

## Unknown
What the game would show for the widget at the manager's 0x64 (nothing was seen setting it on purpose); whether a player's Windows ever takes the ways for old systems. How the updates look with a fraction (0x54dca0) on a fast screen was only read.
