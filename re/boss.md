# The last enemy (zombie type 25)

Read from 0x54ac10 and its helpers, and run in the emulator for 12,000 updates with five random starts. Lines and values marked * were run on their own (`tools/zombie_rules.py`, `tools/object_rules.py`, `tools/ways_play2.py`). Not yet observed in the running game.
Level 50 and mode 35. The intro puts it on the board (0x42aa60); there are no waves: the countdown stands still and it brings the zombies itself.

**Health:** 40,000 in level 50, 60,000 in mode 35. Stages (zombie 0x12c): 0 above 80 %, 1 above 50 %, 2 below. More arms are used in the later ones.

| State | What | Length |
|---|---|---|
| 78 | enters | to the start of play |
| 79 | waits, then chooses | 100 to 200, again as long while no counter is up |
| 80 | sets one zombie down in a random row *at x 600* | about 60 to 180 |
| 81 | stamps on two rows, columns 5 and up: plants there are squashed | about 100 |
| 82, 83, 84 | arm down, three type 20 on neighbouring columns, *the first of them 0 to 2*, arm up *when none is left or one is on its way up* | about 80, 400, 100 |
| 85 | throws a van: *plants on two rows and three columns are squashed, the first column 0 to 2, the upper row 0 to 3; so columns 5 and up are safe from it* | about 240 |
| 86 | bends down | about 480 |
| 87 | head down, waits | 500 |
| 89 | makes a ball | about 330 |
| 88 | head down, waits | 300 |
| 90 | head up again | about 380 |

**It can be hit only in 87, 89 and 88** (0x546550), *never in 86 and 90: the program compares the place of those two movements with one half, but a second test shuts them out anyway.* In every row.

**Choice in state 79**, the first that applies:
1. The stage has changed: bungees at stage 1, a van at stage 2.
2. 0x138 at 0: stamp, again after 5,500 to 6,500; with no plant within reach state 81 is over at once (*a leaping 17, flat and carried plants do not count; of several pairs of rows with a plant one is drawn*). It starts at -1 (never) and is first set by a van that lands from stage 1 on, 4,000 later.*
3. 0x134 at 0: a van one time in four (one in two in mode 35), otherwise bungees (59 of 240 and 123 of 240 in the emulator); again after 4,000 to 5,000. It too starts at -1; the bungees of point 1 set it, so this already repeats in stage 1.*
4. 0x13c at 0: head down, *again after 4,000 to 5,000*. 5,000 at the start; about 4,300 to 5,200 between two in the long runs.
5. 0x114 at 0: a zombie, again after 450 to 550 in stage 0, 350 to 450 in stage 1, 150 to 250 in stage 2. The first after 500.

When the van lands the counters start afresh: 500 to the next zombie, 5,000 to the head, from stage 1 on 4,000 to the stamp, at stage 2 6,500 for point 3.
The order, points 1 and 3 and the lengths were seen in the runs; the rest of point 2 is read from the code. *The order 1 to 5 also holds when all counters are at 0 together.*

**Zombies it brings,** by its age (0x60): *type 0 below 3,500 updates, 2 below 8,000, 4 below 12,500, then one of 2, 4, 7, 3, 15, 21, 12, 22, 18, 5, 6 and 23* (0x723ed0); *the first row never gets a 23* (150 draws).

**Balls (0x14c row, 0x150 fire):** fire or ice, one in two, in a random row. A ball rolls to the left, squashes the plants (not 21 and 46, 0x543390) and mowers on its way and is gone at x -180.
*A type 20 plant melts an ice ball in its own row only (0x54a1a0), a type 14 plant in any row puts out a fire ball (0x54a250); neither does anything to the other kind.*
**Cold:** it can be slowed or frozen only in 87, 88 and 89 (0x546460); its counters stand still while it is frozen. It ends when 80, 81, 82 or 85 starts, the slowdown also while the head rises (90). Butter never holds it (0x5471b0).
**Defeat (0x54ab40, 0x54b230):** *its health stops at 1, and it goes on as before until it is next in state 79, 87 or 88; only there it is looked at (run, `tools/object_rules.py`).* With the head down (87, 88) the head leaves (state 90) and every other zombie is removed and leaves its loot, *except those already dying, burnt or mown; a ball on its way goes too, slowdown and freezing end*; in state 79 it falls like any other zombie (0x547d70), which also ends in 0x54b230.
**Actions begin** in 0x5494b0 (79), 0x5497e0 (80), 0x549c30 (82), 0x549640 (85), 0x549f00 (86), 0x549fa0 (89).
