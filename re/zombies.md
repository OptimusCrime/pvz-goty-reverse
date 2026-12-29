# Zombies: states, damage, effects

Read from the code and checked by running the original functions in the emulator (`tools/zombie_states.py`, `tools/check_emulated.py`; lines marked *: `tools/more_rules.py`).
How a zombie arrives, walks, eats and ends: [zombie_life.md](zombie_life.md). Not yet observed in the running game. Times are in updates. All runs: `re/zombie_states.csv`. Yes/no tests: `re/predicates.csv`.
Starting values: `re/zombie_start.csv`; it leaves out type 13's head item (300, the first of the four only: the sled) and gives type 24 70 health, which holds only in the zombie puzzles (270 otherwise).
In level 25 and mode 25 all health is a quarter and the size half; in mode 23 all have 200 (0x536b00).

## States (0x28)
The emulator shows which type uses a state and for how long; the short descriptions are inferred from what the record does meanwhile.

Parts marked *: `tools/state_rules.py`.

| Type | States |
|---|---|
| any | 14 rises from a grave; 39 not on the board yet (type 17, read); 0 walks and eats; 1 dying (0x5481e0); 2 counts 0x68 down and is then removed; 3 own routine 0x548a50 |
| 3 | 11 fast walk; 12 leap over the first plant, 180, about 150 further left; 13 ordinary walk |
| 5 | 29 with shield; 30 shield lost, stands still for 164; 31 faster |
| 8 | 40 comes in, about 300; 41 for 38; 43 for 200, calls four of type 9 around it; 44 walks; 42 points, before calling again for a missing one (read, 0x53d4c0). Type 9 rises beside it in *50 for 150*, then 44 |
| 11 | 57 walks to the pool; 58 for 119; 59 under water; 60 comes up at a plant, 51; 61 eats; 62 goes under, 51. In mode 23 (0x53da80): 63 swims in any direction, 65 straight left or right, both 300 to 1,000; 64 slowly, first for 100 after eating; 66 eats |
| 13 | 17 pushes the sled for 500; 18 jumps in and rides; 19 for 150 when it breaks; then 0 (run) |
| 14 | 51 walks to the pool; 52 for 282; 53 rides; 54 leap over the first plant, 231; 55 swims; *56 walks on past the pool, x 10* |
| 15 | 15 with a random fuse (0x68); 16 for 110, then it is gone together with the plants near it |
| 16 | 73 flies (height 25, extra health 20); 74 for 118 when that health is gone; 75 walks |
| 17 | 32 under ground to x of about 10; 33 rises, 130; 36 for 350; 37 walks to the right and eats from behind. *Without its pickaxe: 34 for 200, 35 lands, 130, 38 walks on to the left* |
| 18 | 20 bounces, 80 each, *to a height of 49, over a plant 99*; 21 at a plant, 80; 27 bounce over the plant, 80; after losing its device 0 |
| 19 | 0; 91 turns round after a random time and leaves to the right |
| 20 | 4 target shown, falls; 5 for 187; 6 for 300; 7 for 63; 8 rises with the plant. It does not walk |
| 21 | 76 with ladder; 77 for 51 puts it on the first plant and loses its shield |
| 22 | drives to x of about 650, then 67 for 134 and 68 for 166 in turn: 75 damage per 300 to the plant |
| 23, 32 | 70 for 207: removes the plant in front of it. *69 for 142: throws a type 24, once, below half its health and from x 400 on (0x53b500); the 24 leaves its hand 105 later* |
| 24 | *71 flies for 99, 300 to the left; 72 lands, 25* |
| 25 | 78 at the start; 79 and 80 in turn |
| 30 | 92 walks; at a plant 93 for 95, 94 for 10, 95 for 100, then it is gone |

Eating takes 4 health from the plant every 4 updates (300 health last about 300). Type 26 to 31 carry a plant's head and act like that plant.

## Losing parts
Below two thirds of the full health the arm goes (0xbb), below one third the head (0xba). Without a head, health falls by itself:
on average one point in five updates, 3 points at a time when the full health is 500 or more; type 19 loses 10 only when its full health is below 500 (level 25 and mode 25; run, `tools/zombie_rules.py`). At 0 the zombie is in state 1.
Types 12 and 22 do the same below 200 health although they keep their head.
Types 12, 22, 23 and 32 lose no arm in the runs. Shield and head item change their look at two thirds and one third as well.

## Effects
| Field | Meaning | Values |
|---|---|---|
| 0xac | slowed: about half speed | 1000 from projectile type 1, *2000 from freezing; never shortened by a second hit* |
| 0xb4 | frozen: stands still | *random 400 to 600; 300 to 400 when already slowed or frozen; always 300 when 0xbd is set. What can be frozen also takes 20 damage* |
| 0xb0 | held: stands still | 400, from projectile type 12; *not without a head, not type 12, nor 3 in its leap, 13 in its sled, 16 in the air, 17 under the ground, 18 while it bounces or 20 on its way*, nor charmed ones, 25 and any other that cannot be frozen (0x5471b0, 0x5464e0) |
| 0xb8 | switched sides | walks to the right and fights the others |
| 0x51 | eating | 0 or 1 |
| 0x3c | time to the next sound | 500 to 1500, only a share of the zombies makes one |
| 0x54 | flash after a hit | 25, counts on below 0 |

Fire (plant type 20, projectile type 6) ends slowdown and freezing, *but not on types 12, 21 with its ladder and 22 or behind a door (shields 1 and 3).* Which types and states can be slowed or frozen is in `re/predicates.csv`:
*type 12 never, type 25 both but only in states 87 to 89, type 20 can always be slowed on the board but frozen only in state 6* (0x546460, 0x5464e0).

## Getting through (0x53fc60)
*The level is lost when the place (0x8) of a zombie with a head is at or below -100; -130 for types 8, 9 and 11; -150 for 3, 23 and 32; -175 for 7, 12 and 22.
One without a head takes 1,800 damage 70 pixels before its limit* (10, 13, 20 and 25 not run). In the zombie puzzles they are only removed.

## Walking (`tools/boxes.py`, re/zombie_walk.csv)
On an empty lawn, four random starts each; pixels per 100 updates. A row is 80 pixels to a square.

| Types | Speed | Slowed | Through after |
|---|---|---|---|
| 0, 2, 4, 5, 6, 10, 24, 26, 27, 29, 31, and 23, 32 | 11 to 18, drawn at the start | half | 5,000 to 8,900 |
| 1, 9, 33 | 22 | half | 4,100 |
| 8 | 22 | half | 3,500 |
| 3, 7, 15 | 32 to 33 | half | 3,000 (15 goes off first) |
| 11 | 20 | 0.4 | 4,200 |
| 12 | 12, slower the further it comes | not | 8,000 |
| 13 | 15 to 17 | - | 5,100 to 5,900 |
| 14 | 90 in the water | 0.4 | 1,450 |
| 16, 22 | 23 to 37, drawn at the start | 0.4 | 2,450 to 4,400 |
| 17 | 67 under the ground | not | - |
| 18 | 45 | 0.4 | 2,000 |
| 21, 30 | 38 to 39 | half | 2,300 |

The types slowed to half are moved by their animation's ground track, the ones slowed to 0.4 by a speed of their own (inferred from the two factors).

**Rectangles** (from the record's place 0x8, 0xc): most types are hit in x 36 to 78 and bite in x 20 to 70, all 115 high. Large ones: 12 and 22 are hit from 0 to 153, 23 and 32 from -17 to 108.
A plant is hit in x 10 to 70 of its square, *type 23 to 90, 30 in 0 to 100, 47 in 0 to 140* (`re/plant_boxes.csv`). Overlap of 20 pixels lets a zombie bite (0x5431f0).

## Attacks other than biting (`tools/zombie_attacks.py`)
Against type 3 plants with much health. A squashed plant keeps its place with flag 0x142 for 500 updates, then the record goes.

| Type | What | Numbers |
|---|---|---|
| 12 | squashes the plants it drives over (exceptions: [zombie_life.md](zombie_life.md)); ice behind it | the row's ice edge (board 0x624) follows at x + 118, never under 25 (500 on roofs); the ice lasts 3,000 after the last push (0x63c), *in mode 28 for good*. Speed falls from x 700 on |
| 15 | goes off at the end of its fuse (518 to 2,206 in 59 starts), *never without its head* | 110 after state 16 begins, *with a shake of the picture*. Plants whose hit box is within 90 pixels, and charmed zombies; a charmed one spares plants and hits the other zombies, 1,800 damage within 115 pixels and one row |
| 22 | throws at the leftmost plant of its row from x 650 | first ball 76 after stopping, then one every 300; 75 damage about 115 later; 20 loads, then it drives on. *A plant 37 beside the target throws the ball back, also one that was still lying* |
| 23, 32 | hits the plant in front (state 70) | squashed 134 after the blow begins, walks on after 207; type 46 only loses health and hurts it *by 20. A vase in the vase levels and a brain in the zombie puzzles start the blow too: it opens the one and flattens the other* |
| 23, 32 | throws its type 24 (state 69) | below half its health, once: leaves its hand after 110, on again after 143 |
| 26 | shoots projectile 13 to the left | one every 150, 20 damage; goes on while it bites |
| 28 | burns the whole row when its fuse ends (1,570 to 3,646 in 59 starts) | all plants of the row gone, *except a leaping 17 and carried ones*, and it too; *no zombie is hurt and ice stays* |
| 29 | four of projectile 13 | 17, 16 and 17 apart, every 150, *not without its head* (0x53bf40; type 26 has 0x53bbc0) |
| 30 | jumps on the first plant it bites | squashed 103 after, itself gone 100 later |

The throw, 21 runs with the big one placed by hand: the small one leaves 136 pixels left of it after 106 and lands at

| Big one at x | Lands at x |
|---|---|
| 850 | 183 to 246 |
| 700 | 165 to 222 |
| 600 | 143 to 197 |
| 500 | 106 |
| 420 | 77 |
| 400 or less | no throw |

*Nor does it throw while held or frozen, without its head or once the small one is gone. On a roof the small one flies less far: from 850 to 339, from 500 to 154. It takes a slowdown along.*
