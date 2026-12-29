# The lessons of the first levels

State at board 0x559c, set by 0x418160, which also shows the text; timer 0x55a4. Lines marked * were run in the emulator (`tools/more_rules.py`, `tools/ways_board.py`, `tools/ways_play.py`, `tools/ways_play2.py`), the others are from the code.

| Level | State | Comes when | What it does |
|---|---|---|---|
| 1 | 1* | the level starts (sun 150) | arrow on the packet; with a plant already there, after 400; no wave comes until state 4 |
| 1 | 2* | the packet is taken | text only; putting it back leads to state 1 |
| 1 | 3* | first plant | the next sun falls in 200; back to 1 when the packet is ready and can be paid |
| 1 | 4* | second plant | next wave in 100 |
| 2 | 5* | the level starts | type 1 is asked for, reminder after 500; another text when the first wave is 750 away |
| 2 | 6, 7* | packet taken; planted, fewer than three of types 1, 9 and 41 | 7 goes back to 5 when the packet is ready and can be paid |
| 2 | 8* | three of type 1 | next wave in 1,000 if none has come |
| 3, 4, 6, 7 | 9 to 12* | *first adventure, from the fifth wave with fewer than three of these and the second packet ready and payable, while no other lesson runs* (0x4179d0) | same once more, reminder after 500, no effect on waves; once until the program ends or the player changes. 10 packet taken, 11 planted (back to 9 when the packet is ready), 12 three stand |
| slots (mode 18) | 13, 14* | start; first pull | |
| 5 | 15 | the lawn has preset plants | the shovel is shown |
| 5 | 16, 17* | shovel in hand; first plant dug up | |
| 5 | 18* | all are gone | the talk before the level goes on |
| 15 and mode 30 (hammer) | 28, 29, 30* | first sun has reached the counter; then after 1,500 and 400, or 30 as soon as a packet is taken | |
| mode 23 | 19 to 21 | the lesson of that mode | |
| garden and store | 22 to 27 | the lessons there; the menu button in 27 goes back to the adventure | |

*The first sun clicked in level 1 of the first adventure brings a text for 10,000 updates (advice 1), once (0x55c1, 0x436950).*
*In levels 2 to 4 of the first adventure a type 0 eaten in columns 5 to 8 gives a piece of advice, once a level (0x55f9), if fewer than 15 plants stand, the eaten one included (0x5445f0).*
*Putting a packet or the shovel back leads to the state before (Board_ClearPointer): 2 to 1, 6 and 7 to 5, 10 and 11 to 9, 16 to 15; with the packet not ready 6 goes to 7 and 10 to 11.*
*While a message flies in or out the text of a lesson waits its turn, and the flying one is cut short.* 0x4957c0 runs when a packet becomes ready or payable: it makes the packet flash and leads 3 to 1, 7 to 5 and 11 to 9.
