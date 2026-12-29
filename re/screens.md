# Screens

From `re/screens.csv` and `tools/screens.py`. Names are ours, chosen from the evidence column there. Read from the image; not yet observed.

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
