# Screens

From `re/screens.csv` and `tools/screens.py`. Names are ours, chosen from the evidence column there. Read from the image; not yet observed. Text between * was run in the emulator (`tools/ways_screens.py`).

The application object keeps the current screens in its own fields:

| Field | Screen | Object size |
|---|---|---|
| 0x868 | Board (a level being played) | 0x57d8 |
| 0x86c | TitleScreen | 0xe0 |
| 0x870 | MainMenu | 0x170 |
| 0x874 | SeedChooser | 0xd58 |
| 0x878 | AwardScreen | 0xdc |
| 0x87c | CreditScreen | 0x1b60 |
| 0x880 | ChallengeScreen | 0x1fc |

The almanac (0x910), store (0x250) and dialogs are made on demand; where they are kept is not established.

Showing the board (0x454260): the previous board is removed (0x453ff0), a new one is constructed, sized to the application's
width and height, added to the widget manager (pointer at 0x320) and given the focus (the last by position).

The board's update is 0x419190 and its drawing 0x41e590. Reading from the global pointer 0x731c50, field 0x868 gives the
current board in the running game: the first thing to confirm with the observer.

## How the screens follow each other
Read from the code (0x450ee0, 0x4575c0, 0x40a310, 0x463620, 0x45e0a0); the opening rules were run (`tools/unlocks.py`, `re/unlocks.csv`).

Whole ways through the screens, by mouse and keys, run in `tools/ways_journey.py`.

**Main menu buttons** (number, action): *100 adventure, 101, 102 and 110 the list on page 1, 3 and 0, 103 options, 104 help (award screen of kind 2),
105 quit, 106 players, 107 store, 108 almanac, 109 garden (mode 43)*, 111 to 114 slide the menu to the picture maker, to the side and back in 75 updates.
- *In the trial, once level 25 or a finished adventure is reached, the adventure button first asks (48): yes goes back to level 24 of the first adventure and drops the saved level, no does nothing.*
- *A saved level is opened behind the dialog "go on"; when the file can not be read the board is taken away and the level starts anew (0x454400).*
- *Adventure waits 450 updates while the hand comes up, then: a new player without a saved level gets mode 72 first; with player 0x36c set (by winning level 34, cleared by the shopkeeper's line 603) the store opens before level 35, which then begins anew; in the first adventure at level 45 without a garden plant the garden opens instead of the level.*
- *The three lists are closed, with a message, until their mark in the player's record is set (0x34c for 101, 0x350 for 102, 0x364 for 110), and
  open after the first adventure in any case. In the trial 102 and 110 stay closed.* The marks are given by picked up rewards.
- *From the store the player can go to mode 50 (the tree) directly. No button works while the menu slides.*

**After a won level** *(all rows run, 0x4575c0)*
| Played | Next |
|---|---|
| adventure, first time | award screen, after 50 the one of kind 1, then the credits |
| adventure, later | award screen only after 9, 19, 29, 39, 49 and 50 (50 for the second time on: kind 1), or for new achievements (kind 3), otherwise the next level at once |
| modes 1 to 15 with rounds left | next round on the same board |
| modes 1 to 70, first win | award screen (trophy); survival, mini-games *and modes 53 and 63* only after the first adventure |
| the same, otherwise | the list it came from; mini-games show the achievements page first if one was earned, puzzles and survival do not |

*Leaving the award screen, by the level now reached: 15 shows the almanac first, 25, 35 and 42 the store, 45 goes to the garden, 1 after a finished adventure the award screen of kind 1; the trial goes to mode 71 at 25, the first time without a menu button (then player 0x374 = 1). Other modes go back to their list, kind 1 to the credits, kind 2 to the menu (0x40a310).*

*Marks that make a list unlock something next time (0x4573e0): only after the first adventure, at a first win: survival 0x360 with up to 7 or with 10 and more trophies, mini-games 0x354 with up to 17; puzzles 0x358 and 0x35c. Mark 0x368 is set by the first finished adventure.*

**A lost level:** again, or back to the list (menu for the adventure). *Leaving a running level by its options (dialog 22) keeps it as a saved game; beginning it anew (23) makes a new board and saves nothing.* The next start asks whether to go on.

**What opens when (0x4325e0)**
- Before the adventure is finished: the first three of the mini-games and of survival, one more of each vase and zombie puzzle for a win, up to the third.
- After it: three plus one per trophy of the page for mini-games and survival; puzzles one after the other, by wins in their own group.
- Survival's last (mode 13) needs 10 trophies. *In the trial only the first three of each page are open, of the zombie puzzles none.* Page 2 holds modes that the menu has no button for; *all are open, but after the first adventure 11, 12, 14 and 15 only with 10 trophies of survival*.
- A survival trophy takes 5 rounds in modes 1 to 5 and 10 in 6 to 10; any other mode one win (0x45b460). Modes 60 and 70 do not count.

**Plants known** (0x459310): level 1 gives one, each won level one more except the fourth and ninth of an area (level 5 knows no more than 4, 10 no more than 9), 40 at most; 49 after the first adventure.
Types 40 to 47 must be bought besides (player 0x1ec on), type 48 too (0x20c).

## Players
The menu always has a present player (app 0x94c), chosen from the list (app 0x948). Up to four dialogs handle them: choose, new, rename, delete.
A name is trimmed and must be new. Deleting the present one makes another the present one or asks for a name. The last one is kept in the registry (CurUser).
If there are files in Steam's cloud and on disk, the player chooses (0x458c00): "local" moves all from disk to the cloud (0x455160), "cloud" keeps the cloud's; both erase the files on disk.

## Credits (0x4378b0)
Three animations (120, 121, 122) one after the other. A table (0x7292a8) of 16-byte entries holds the frames at which something changes. *The time comes from the system's clock, not from the song: with a clock that stands nothing moves.* Only when a scene is begun late (0x43bdf0) is the song told its place, from frame and scene; so picture and song stay together. Space, Enter and Esc pause (0x43c320, 0x43c210), a click does not.
