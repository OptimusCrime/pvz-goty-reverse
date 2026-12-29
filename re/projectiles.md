# Projectiles

Read from the code and measured in the emulator (`tools/projectiles.py`, results in `re/projectiles.csv`). Not yet checked in the running game.

## Fields
| Offset | Meaning |
|---|---|
| 0x30, 0x34, 0x38 | x, y on the ground plan, height (negative is up) |
| 0x3c, 0x40, 0x44, 0x48 | speeds of those three, and gravity |
| 0x4c | y of its shadow, 67 below the top of the square it is over (0x474750; 12 less on the slope of a roof, 15 more for type 7); drawn there, and used to see when it reaches the ground |
| 0x58 | way of moving, see below |
| 0x5c | type |
| 0x60 | age |
| 0x68, 0x6c | angle and turning speed |
| 0x70 | started over a high square (kind 4 in the squares at board + 0x180, column * 6 + row): it is not stopped by one |
| 0x74 | what it may hit, the same bits as a plant's targets; 0 hits nothing |
| 0x78 | column of the last plant of type 22 it passed |
| 0x80, 0x84 | target of type 11: x and row |
| 0x88 | id of the zombie followed, way of moving 9 |

## Ways of moving (0x58), per update
| Value | Movement |
|---|---|
| 0 | x + 3.33 |
| 1 | thrown: all three speeds, gravity added to the vertical one; *in its first 20 updates it hits whatever it touches, after that only while falling and low enough* (0x4754a0; `tools/object_rules.py`). Low is 30 above the ground for types 2 and 10, 35 for 3 and 5, 32 for 12; *in water rows 40 lower, so 10 below it for types 2 and 10, 5 below for 3 and 5* (12: read). Types 9 and 11 never hit while rising |
| 2 | x + 3.33 and into the next row: the sideways speed shrinks by 3% each update |
| 3 | x + 3.33, up 0.5 during the first 60 |
| 4 | as 3, to the left |
| 5 | as 0, but gone after 75 updates |
| 6 | x - 3.33 |
| 7 | its own two speeds (five directions of plant type 29) |
| 8 | x + 0.4, height speed dying away, hits nothing |
| 9 | turns towards the zombie it follows, more sharply the older it is; speed 2; the row follows its position. *If that zombie is gone or dying it flies straight on* |
It is removed at x above 800 or when wholly left of 0, type 7 also at y above 600 or below 40.

## What each type does
Damage is exactly the table at 0x726888, measured on zombies with nothing, a head item and a shield:

| Type | Damage | Besides |
|---|---|---|
| 0, 4, 7, 8, 10 | 20 | |
| 1 | 20 | slows for 1000; not through a shield |
| 2 | 40 | |
| 3 | 80 | splash; hits the shield and what is behind it |
| 5 | 80 | as 3, and slows for 1000 |
| 6 | 40 | splash of a third in its own row only; ends slowness and freezing. Neither splash nor warming when it hits *types 12*, 22 or shields 1 and *3* |
| 9 | 75 | thrown at plants, not zombies; *on one square it hits a 35 first, then the plant, the pumpkin, what they stand on; a plant 37 throws it back* |
| 11 | 300 in the table | flies up, then comes down on its target: *1,800 to all within 115 pixels in three rows* by the code for explosions (0x4754a0), not the 300; shakes the picture |
| 12 | 40 | holds for 400, also through a shield; exceptions: zombies.md, 0xb0 |
| 13 | 20 | hits plants, not zombies; passes types 4, 8, 9, 16, 21, 46; *on one square it hits the pumpkin first, then the plant, what they stand on, never a 35* |

- **Damage flags (0x475240):** 1 (past the shield) when thrown, moving 6, or moving 7 to the left; 2 (shield and zombie both) for the splash types, *instead of 1 also when thrown; none for type 6 at types 12, 22 and shields 1 and 3*; 4 (cold) for types 1 and 5.
- **Splash reach (0x4752c0):** touching boxes in its own row and the rows beside it. *The others get a third each; if that is more than 7 times the full damage in all (once for type 6) they share that much equally*, at least 1 each (0x4753a0; `tools/more_rules.py`: type 3 gives 26 each to 22 others, 9 each to 60).
- **Which zombie (0x474d50):** of those in its row that it touches and may hit, the one furthest left. Type 25 counts in every row.
- Types 0 and 1 flying straight do not hit anything while they touch a plant of type 22 (0x474c40: more than 10 pixels, with their box 40 further on, and not the one they passed last), so it can change them first.
- Types 0 and 7 do not hit while 0x4c is more than 90 below their y.
- **Reaching the ground (0x4750e0):** types 0, 1, 6, 8 and 11 at 28 above 0x4c, type 7 at 23 above, type 4 at 0x4c itself. Types 0, 1, 4, 6 and 7 also stop at a high square unless they started on one *or move in way 6 or 9*.

## What plants fire
In `re/projectiles.csv`: type, way of moving, target bits and starting speed. Target bits: 1 ordinary, 9 short reach, 0xd thrown, 0xb followed.
One by one (0x546550; run, `tools/ways_zombies.py`): *1 those on foot, 2 flying ones, 4 a type 11 under water, 0x10 those that leap, are thrown or rise from the ground, 0x40 type 17 under the ground. Added to these, 0x20 also reaches the dying, burnt and flat, 0x80 only the player's own side.*
*No bit reaches a 20 on its way or one it carries, nor anything whose box starts past x 800.* What 8 stands for was not found.
