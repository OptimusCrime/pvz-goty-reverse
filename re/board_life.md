# The board: rows, graves, waves arriving, squares and what is shown round them

Read from the code. Lines marked * were run in the emulator (`tools/board_rules.py`, `tools/more_rules.py`, `tools/ways_board.py`, `tools/ways_scenes.py`, `tools/ways_play.py`). Record and pools: [board.md](board.md); planning of waves: [waves.md](waves.md).

## Which row a zombie takes (0x411130)
Each row has a record of 16 bytes at 0x66c: row, weight, picks since it was last taken (L), the same for the time before (S).
- Weight 0 if the row is not allowed for the type. Otherwise 1, but 0.01 if this row's mower went this wave or the one before, 0.5 two waves after (no longer once the last wave is out, in the modes whose waves do not end the level, 0x458f90). In portal levels the weight follows the way left through the portals;
  mode 21 leaves out row 5 (counted from 0) for the first four waves.
- *Chance of a row = share x (1.5 share (L + 1) + 0.25 share (S + 1) - 1), the factor kept between 0.01 and 100.* Share is the row's weight divided by all weights. So a row just taken is very unlikely and a neglected one soon nearly certain:
  *1,500 picks with five rows gave 294 to 307 each; the same row twice running in 0.5 %.*
- A rake waiting on the lawn takes the first zombie that may walk in its row.

**Allowed (0x411000).** Bare rows: none, except that mode 38 opens its own (0 to 4) at wave 5 (waves counted from 0 here). *Water rows only for types that swim, and before wave 5 only types 11 and 14 (which use nothing else); after that also 0, 1, 2, 4, 16, 26 to 29, 31 and 33.
Type 13 needs a row with ice. Type 8 needs both neighbouring rows, where there is no pool. Types 23 and 32 not in the top row, except in modes 11 to 15.* Types 12 and 13 not in raised rows (kind 3); no level sets that kind (0x40d9a0), so raised ground does not occur.
Mode 31 counts its earlier rounds for the wave number.

## Starting a wave (0x416400)
All planned zombies come at once, each in its own row pick. *Type 13 is replaced by four of type 0 when no row has ice that reaches left of x 700.* In level 45 and mode 48 type 20 brings all others down, except type 12.
After it: the meter's flag rises for 100 updates if the wave was a big one, and the last wave starts a count of 200 (0x558c; not in the modes of 0x458f90), after which the sleeping ones come out:

| Where | What comes (0x4161f0) |
|---|---|
| night, front yard | *one from every grave that is fully up (0x18 at 100); types 0 and 2 by their usual weights*, elsewhere also 4; those the player cannot have met yet are left out |
| pool | *two (levels 21, 22, 31, 32) or three of the eight squares of water in columns 5 to 8* |
| roof | *types 20 with a zombie each: two (levels 41, 42) or three; places from column 4 on* |

The code also counts points (3, 5 or 7) for pool and roof, but they never reach the choice (0x410cf0). *Not in modes 16 and 32.* In mode 45 it happens at every big wave except the last (0x42a350), with a chance per grave of (wave + 1) / waves. *While 0x5630 is above 0 (pool frozen) nothing comes from pool or sky.*

## Graves
- A square may hold one if it is lawn (kind 1) or raised ground (kind 4) and has no grave, crater or ladder yet. A new one starts at -random(50) and rises by one per update to 100, once 0x5dc is set; what is planted there goes.
- *New graves prefer empty squares by far: weight 100,000 against 1 for a square with a plant (0x429920).* Hammer levels (0x429920): nine at the start and more later, columns 3 to 8. Mode 45 (ordinary waves after the fifth) and survival at night (0x42a210): columns 4 to 8; survival adds one at the last wave of a round while there are fewer than 8 (modes 1 to 5) or 12.
- *The start number of their generator is 0x5634 + player number + 101 x rounds + level (other modes: 101 x round + mode).*
- Other fixed things: 2 crater, 3 ladder, 7 vase, 11 rake; craters and ladders have no picture before others in the same row.

## Squares
- *Columns are 80 wide from 40. Rows are 100 high from 80; with a pool 85 high; on the roof 85 high from 70, and 20 lower for each column left of column 5 (counted from 0).* Raised ground would be 30 higher.
- Feet of a walking zombie on the roof: a quarter of the way it is left of 440 (0x420270).
- Who stands on a square (0x410830): four places, the pot or pad, the shell round it (30), the bean (35) and the plant itself; type 47 counts on both its squares.
- Type 47 needs two type 34 side by side, both or neither in pots. A type 34 with a shell cannot be used.

## Killing in a circle (0x421460)
Reach is a circle in pixels round the plant, and a number of rows up and down. Type 25 counts in every row. Those hit take 1,800 or are burnt; *ladders within the same number of columns and rows go too.* The answer is the number killed (achievements).
Burning a row (0x421000) shows twelve flames, one every 68 pixels, which burn for 50 updates and then end one after the other within 50 more (0x4211f0).

## The pool by day
*Its lasting effect (kind 34 at 450, 295, layer 220,000; id at 0x5638) starts with the first update after the first picture, so it waits for drawing (0x419190); by night there is none.* The cold of a type 14 stops it for 300 updates (0x5630).

## Ice on the ground
Edge per row at 0x624 (800 = none), time left at 0x63c, set by type 12. Counts down; at 0 the row is free again. The last 10 updates it fades.

## Looks by typed words (0x41ea90)
Words typed in play switch looks on and off for all present and later zombies and mowers: *0x5779 moustaches (an achievement), 0x577a mowers, 0x577b sunglasses, 0x577f another groan* (sound 13 instead of 11), *and with the tree at 1,000, 500 and 100 feet 0x577c sweets* when a head falls, *0x577d dancing, 0x577e flowers* at death.
*A falling head (0x53e330) drops the moustache (effect 94), the glasses (95, only from the four known faces) and the sweets (96, not when mown).*
*Without the tree's height a message says so, in play only. Dancing changes the walk of types 0, 2 and 4 at once, but not of those held fast, dying or on the street.* *The application keeps them (0x9d8 on)*, so they last until the program ends.

## Round the lawn
- *Left edges of the packets: 85 + 59n up to seven slots, 81 + 54n for eight, 80 + 52n for nine, 79 + 51n for ten;* on a belt 91 + 50n; mode 18 247 + 59n.
- *Prices of the upgrades (40 to 47) rise by 50 for each of that type standing, in modes 11 to 15* (run with 40).
- **Meter (0x41a9c0):** *at 600, 575*; fills from the right by 0x5628 of 150. *Flags at every full set of waves; each goes up by 14 when its wave comes, while 0x562c runs from 100 to 0. Instead of them a count: 75 matches (modes 20, 24), 7 (mode 49), 2,000 sun (18), 1,000 sun (23), five brains (the zombie puzzles).*
  Before the first wave only in *modes 18, 20, 24, 35, 49, the zombie puzzles and level 50. Never in modes 22, 36, 40, 71, 72, the garden, the tree and the vases.*
- **Name of the level (0x41b3c0):** *at the bottom, its right edge at 780, with a meter at 593. Once there are any it also counts flags (modes 1 to 15 and 31) or the streak (60 and 70, one more in the pause between rounds).*
- **Tool tips (0x4123f0):** packets, tools, and while choosing plants the zombies walking on the street. *A red line gives the first reason that holds: still loading, not enough sun (not on a belt), the plant to upgrade is missing; in modes 20 and 24 also that it is bought already. A zombie of the street has its name and, with the almanac, an invitation to click, type 32 not.*
  *None while paused, while a dialog is open, once the picture fades at the end, while the neighbour talks, or with something in hand (packets still have theirs with the hammer or the cannon's aim).*
  *Zombie under the pointer (0x411c70): the one drawn lowest, only of the street (0x6c = -2), not one that is dying, nor types 26 to 31.*
- **Ground (0x419720):** *by scene; in levels 1, 2 and 4 of the first adventure the grass is rolled out over 0x556c = 0 to 1,000 (one row, three rows, the whole lawn). Level 3 and mode 38 have three rows of it from the start.*
- **Top layer (0x41e300):** *while the level stands still (0x5760) all is veiled in light grey (200, alpha 210) and what is in hand is not drawn. Meter and name only in play, at the tree always.*
- **Test text (0x41c370, 0x41d330):** five views at 0x5610: 0 off, 1 waves with time and threshold, 2 music, 3 memory, 4 frames. *Frames: plants green, their reach red when it is less than 800 wide, that of the second weapon pink (it differs for type 28 only, which has one to the left); zombies green with their bite red, dying ones none; mowers red, 50 x 80; of the shots only kind 11.* A key for it is not in the shipped program as far as read.
