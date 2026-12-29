# Planting, what zombies leave, achievements

Measured by calling the original's own routines in the emulator (`tools/rules.py`); lines marked * with `tools/more_rules.py` and `tools/ways_board.py`. Not yet observed in the running game.

## May this plant go here? (0x411520, eax = row; board, column, type) — `re/planting.csv`
| Answer | Meaning |
|---|---|
| 0 | allowed |
| 1 | not here: outside, taken, iced, bare ground, over a square blocked by an item of type 7 |
| 2 | type 11 needs a grave |
| 3 | types 16, 19, 24 need water |
| 4 | type 4 cannot stand on water, not even on a type 16 |
| 5 | on a roof only on a type 33 |
| 8 | an upgrade: needs the plant it replaces |
| 9 | there is a grave |
| 10 | there is a hole |
| 11 | on water only on a type 16 |
| 12 | types 21 and 46 stand on the ground only, not on water, roof or anything else |
| 13 | *type 35 needs a sleeping plant that is not waking yet (0x130); on a square that has a 35 already the answer is 1* |

Planting (0x413250) shows a text of its own for each of 2 to 13, none for 1. 6 and 7 come from 0x4290d0: 6 is the wrong plant for the picture (16 and 30 go anywhere), 7 is beyond the red line in nut bowling (columns 0 to 2 are free). See [minigames.md](minigames.md).
1 also stands for column 8 against the last enemy, squares (4, 1) and (6, 1) of mode 36, and in the zombie puzzles for zombies left of the line: free from column 4 (modes 61 to 65), 5 (66 to 68, 70) or 6 (69).
- **Type 30** goes over any other plant, except type 47. ***Types 3, 23 and 30** may be put over their own kind once it has lost more than a third of its health, if bought (player 0x260).*
- **Upgrades:** 40 over 7, 41 over 1, 42 over 10, 43 over 16, 44 over 39, 45 over 31, 46 over 21, 47 over two 34 side by side. With app 0x934 set, which was never seen to happen, they need no plant below.
- **Type 33** needs an empty square, ground or roof.

## Waiting for a packet (0x4981d0, 0x495880, 0x497560) — `tools/packets.py`
Run for all 48 plants in 13 kinds of level. A packet is ready one update after its counter 0x24 passes the wait 0x28.

| After planting | At the start | Types |
|---|---|---|
| 750 | ready | 0, 1, 5 to 11, 13, 16, 18, 21, 22, 26 to 29, 31 to 37, 39 |
| 3,000 | 2,000 | 3, 4, 12, 17, 19, 23, 24, 25, 30, 38 |
| 5,000 | 3,500 | 2, 14, 15, 20, 40 to 47 |

- All ready at the start: later rounds of survival, modes 20, 23, 24, 31, vases, zombie puzzles *and the hammer levels*.
- No wait after planting: modes 17 and 18, and mode 31 between its rounds.
- The code also has a start wait of 8,000 for upgrades in survival, but no type reaches it.
- Type 48 waits as long as the plant it copies (code).

## What a fallen zombie leaves (0x544c20, 0x420960) — `re/drops.csv`
Chances grow with the zombie's cost in wave points (`re/tables.md`), 1 to 10. Per point, of 30,000:
| Leaves | Chance |
|---|---|
| coin type 1 | 2,250 |
| type 2 | 236 |
| type 3 | 14, only once a packet slot was bought (player 0x240 at least 1), else these go to type 2 |
| type 17, a garden plant | adventure 24, survival and others 12, endless 3; none in the first adventure or with 32 garden plants |
| type 23, chocolate | three times the garden plant's, once bought (player 0x23c) and with fewer than ten |

- Nothing before level 11 of the first adventure; nothing from a zombie that has already left something, or once the level is ending as won (*the prize has come*, or 0x561c or 0x5618 is running). A lost level does not ask here; the zombies stand still then.
- *Mode 25 and level 25 (small ones): only one zombie in four leaves anything (0x459110). Mode 23 and zombie puzzles: nothing.* Mode 21 is not among them. Mode 27: chances divided by five.
- After 70 (board 0x5598) only the rewards below and the hammer's suns still come.
- *Bowling levels (level 5, modes 17, 33): no money, but garden plants and chocolate as elsewhere.*
- **Level 11, first adventure:** *something certain falls from wave 6 on (0x5594 above 5) if nothing has yet. Money is held back (0x420960) once what the player has, coins picked up and on their way (not those still lying), the new coin and 50 for each mower together would reach 750, 5,000, 20,000 or 80,000, with 0 to 3 packet slots bought.*
- **Hammer levels** (level 15, mode 30): three suns at once, *2,500 per point up to 200 sun, 1,200 up to 350, 600 up to 500, then 300.*
- **Type 19** always leaves four coins of type 3, unless one of the rules above says nothing.
- Level 22 and 36, first adventure: a note or a taco (coin 25, 26) *from the first zombie after wave 5, once; not if the player has it or one lies there.*

## Achievements (0x45bc00: number, player 0x24 + number)
| No. | Unlocked when |
|---|---|
| 0* | level 50 finished |
| 1 | every trophy, *and the adventure finished at least once* (0x45b510) |
| 2* | ten rounds of mode 70 done: when round 11 is set out (0x42e490) |
| 3* | fifteen rounds of mode 60 done: when round 16 is set out (0x42c130) |
| 4* | a type 4 kills at least one zombie |
| 5* | one type 2 kills ten at once |
| 6 | all of types 40 to 48 bought |
| 7* | pool level by day finished without types 0, 5, 7, 18, 28, 40 |
| 8 | five zombies hit by one rolling type 3 |
| 9* | roof level finished without types 32, 34, 39, 44; not on belts |
| 10 | *a type 19 met in level 40 of the adventure (not in the street before it)*, or the adventure finished past that level |
| 11 | *30 coins of types 1 and 2 picked up one after another in a level*; one that fades away starts the count again |
| 12* | 8,000 sun |
| 13* | projectiles of type 11 have killed two zombies of types 23 and 32 in one level (count 0x578c, 0x475893) |
| 14* | level in a scene by day finished with only types that sleep by day (and 35), *or with nothing planted at all* |
| 15* | level in a scene by night finished without those |
| 16* | every mini game finished (all of modes 16 to 35) |
| 17* | endless survival reaches 20 flags, that is ten rounds (0x416760) |
| 18 | tree of 100 |
| 19* | the mustache switch used |
| 20* | a type 8 zombie turned to the player's side |

None of 7, 9, 14 and 15 in hammer, vase and bowling levels and modes 16 to 50, 71 and 72; 15 also not in the zombie puzzles. The board keeps notes for these in 0x5784, 0x5785, 0x5788, 0x578c, 0x5790 and 0x5791. *Set by planting (0x4105a0): 0x5784 by types 0, 5, 7, 18, 28, 40, 0x5785 by 32, 34, 39, 44, 0x5791 by those that sleep by day; 0x5790 starts at 1 and is cleared by all others but 35. A 48 counts as what it copies.*
