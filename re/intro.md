# Before a level starts, and when it is lost

Times and Dave's lines come from the original's own code run in the emulator (`tools/intro.py`, `re/intro.csv`); so do the street and Dave's choice (`tools/daves_picks.py`, `re/daves_picks.csv`). Text between * was run too, with every condition tried both ways (`tools/ways_screens.py`). The rest was read.
The intro (board 0x174, 0x43ee90, 0x440780) counts in milliseconds, 10 per update, and does everything by that clock.

## Timetable of a usual level
| ms | What happens |
|---|---|
| 0 | the player's name before the house |
| 1,500 to 3,500 | the view moves to the street, the board to 380 left of its place; *from the house, 220 right of it, that is 600 pixels* |
| 4,000 to 4,250 | the seed choice slides up; the clock stands still at 4,250 until the player starts |
| 4,260 to 4,750 | it slides away |
| 4,500 to 6,000 | the view goes back to the lawn |
| 6,000 on | what the level needs, one after the other: new lawn 2,000 (first adventure, levels 1, 2 and 4), graves rise 1,000 (night levels), fog rolls in 1,400, last enemy 4,000 |
| 6,050 to 6,550 | mowers drive in, the lowest row first, 50 apart, 250 each |
| end | *the starting words, 1,830; none in levels 1 and 2 of the first adventure, 5, 15 and 35, modes 17, 23, 30, 31, 33, 46 and 49 to 70 (0x43ee90)* |

*Up to the stop at 4,250 this was run with the program's own plant choice and widget manager (level 9, `tools/ways_scenes.py`). The clock begins only once the board has been drawn (0x5588), and stands while a line of Dave's is open (app 0x970).*
A usual level takes 8,380 besides the choice, a night level 9,380, a fog level 9,780, level 50 18,880. Dave adds 2,500 at the front and stops the clock while he talks.
*Skipping (0x43f950) goes to the choice when there is one, else to the end at once: the street's zombies, the last enemy, the bank in its place and the starting words come without their time; what Dave still had to say is run through.*
*From the start of play the shovel is there, but not in levels 1 to 4 of the first adventure, 5 and 15, nor in modes 17, 20, 23, 24, 30, 33, 43, 50 and 61 to 70 (0x4406c0).*
No street and no choice: levels 5, 15 and 35 and modes 17, 23, 30, 33, 42, 43, 46, 49 to 71.
A street but no choice (0x40f180): levels 1 to 7 of the first adventure, where the bank is filled with the plants known, the levels with a belt (0x41fa00):
10, 20, 25, 30, 40, 45 and 50, and modes 18 to 21, 24 to 27, 35, 47, 48 and 72 (belts, slot machine, swapping plants and other games with their own packets). The clock then runs on without stopping at 4,250. Dave speaks in mode 50 while the tree is below 1,000 and in 51 until it is won, in 61 every time (0x43f412).

## Who stands in the street (0x43e690)
About ten zombies. Every type of the level's waves is there at least once, except 1, 19 and 33 *and, in levels 26, 27, 29 and 30, 13*; the others share the places by how often they come.
Type 19 is there in the storms (mode 47, level 40), type 13 only in mode 28; pool and fog always have one of type 10; 13 and 20 count once.
*Eight to thirteen in most levels, 5 in level 1, 14 to 18 in levels 10, 20, 25, 30 and 40, three of type 20 in level 45 and mode 48, none in level 50 and mode 35. Mode 31 also shows types that its waves do not have.* Types 12, 23 and 32 need more room (0x43d910): *12 only in the last column and not in the top row; 23 and 32 with the places before and above free, so never in the first column or top row.*
*Nobody stands at the top of the last column, on a roof at the top of the first, with a pool anywhere in the first. 3 and 13 also not in the first column and at the top of the second (with a pool all of it), 16 in fog not in the last.*

## Choosing plants (0x491b50 to 0x495570)
- As many packets as the bank has slots; all must be filled. A click moves a packet up in 25 updates, a click on it brings it back and the others move up in 15.
- In later adventures Dave has chosen three (0x492690): each plant that suits the level is equally likely, and the choice is fixed by player, level, level seed
  and number of adventures, so another try has the same three. Never: 40 to 48, 27 (except in fog or when type 16 comes), 22 on the roof, 37 (except where types 20 or 22 come), and what does not fit:
  - by day 8, 9, 10, 12, 13, 14, 15, 24, 31, 42 (they sleep), 11, 25 without fog, 33 without a roof, 16, 19, 24, 43 without water, 21 and 46 on a roof, 35 by night.
  - 35 among the chosen ones takes the first reason away (0x492cc0).
- The random button (0x494020), there only with the cheat flag app 0x915, fills the free slots from all owned plants without looking at any of this, except 48, and starts at once.
- Mode 22 begins with type 29 already chosen.
- Survival's later rounds: the choice comes again; packets still recharging keep the time they had.
- Questions before the start (0x493c70), each can be refused:
  no sun maker (1, 9 or 41); pool without 16, 19 or 24, *not asked when the question about sun came*; roof without 33, if it is known, not in the trial; type 16 comes and there is no 26, 27 or 43;
  an upgrade without its plant (not in survival): 40 on 7, 41 on 1, 42 on 10, 43 on 16, 44 on 39, 45 on 31, 46 on 21, 47 on 34;
  level 11 without 8; modes 22, 36 and 40 without what the picture needs. Sun is not asked about in mode 31 and survival's later rounds.

## Dave
States (app 0x964): 1 comes in, 3 stands, 4 talks, 5 talks with something in his hand, 6 stands with it, 2 leaves. Line numbers count up by one until the next is missing (0x459550).
*A click, Space or Enter goes on; Esc does nothing. With the cheat flag these four skip the rest once he is done.* What single lines set off: [credits_and_board_details.md](credits_and_board_details.md).
Words in braces inside a line choose mouth, movement, sound, silence and what he holds (0x459db0). *Without such a word the length decides, not counting the braces: below 23 characters the short talk (sound 95), below 52 the middle one (96), else the long one (97).* *In states 3 to 6 he blinks every 400 to 800 updates.*
The bank begins with six slots. In the first adventure he offers the seventh in levels 13 to 24 except 15, 20 and 21 (750), the eighth in 16 to 24 except 20 and 21 (5,000), when the player has the money; after two refusals in all no more (0x43edd0, 0x43ee30). Further slots cost 20,000 and 80,000.
*When the introduction is skipped nothing is asked, no lesson begins and level 50 has no scream; the other effects of his lines come all the same (0x440ed0).*

## A lost level (0x440940, 0x440990)
| ms | |
|---|---|
| 0 | music stops, all zombies are let go |
| 1,500 to 3,500 | the view moves 220 pixels to the house |
| 5,100 and 5,600 | a sound |
| 6,000 | the picture comes; *its words are seen from 7,000 to 8,000* |
| 11,000 | *the dialog; only in modes 1 to 15 with the rounds done. Before that a click does nothing without the cheat flag* |
