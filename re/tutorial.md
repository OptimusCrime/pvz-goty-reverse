# The lessons of the first levels

State at board 0x559c, set by 0x418160, which also shows the text; timer 0x55a4. Timers were run in the emulator, the triggers are from the code.

| Level | State | Comes when | What it does |
|---|---|---|---|
| 1 | 1 | the level starts (sun 150) | arrow on the packet; no wave comes until state 4 |
| 1 | 2 | the packet is taken | text only; putting it back leads to state 1 |
| 1 | 3 | first plant | |
| 1 | 4 | second plant | next wave in 100 |
| 2 | 5 | the level starts | type 1 is asked for, reminder after 500 |
| 2 | 6, 7 | packet taken, fewer than three of type 1 | |
| 2 | 8 | three of type 1 | next wave in 1,000 if none has come |
| 2 | 9 to 12 | from the fifth wave with fewer than three of type 1 | same once more, reminder after 500, no effect on waves |
| slots (mode 18) | 13, 14 | start; first pull | |
| 5 | 15 | the lawn has preset plants | the shovel is shown |
| 5 | 16, 17 | shovel in hand; first plant dug up | |
| 5 | 18 | all are gone | the level goes on |
| 15 and mode 30 (hammer) | 28, 29, 30 | first sun collected; then after 1,500 and 400 | |

Taking a packet or a tool and putting it back switches between the paired states (0x4957c0, 0x415120, Board_ClearPointer).
