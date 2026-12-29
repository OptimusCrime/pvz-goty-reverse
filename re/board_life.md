# The board: rows, graves, waves arriving, squares and what is shown round them

Read from the code. Lines marked * were run in the emulator (`tools/board_rules.py`). Record and pools: [board.md](board.md); planning of waves: [waves.md](waves.md).

## Which row a zombie takes (0x411130)
Each row has a record of 16 bytes at 0x66c: weight, picks since it was last taken (L), the same for the time before (S).
- Weight 0 if the row is not allowed for the type. Otherwise 1, but 0.01 if this row's mower went this wave or the one before, 0.5 two waves after (not in the last wave). In portal levels the weight follows the way left through the portals;
  mode 21 leaves out row 5 for the first waves.
- *Chance of a row = share x (1.5 share (L + 1) + 0.25 share (S + 1) - 1), the factor kept between 0.01 and 100.* Share is the row's weight divided by all weights. So a row just taken is very unlikely and a neglected one soon nearly certain:
  *1,500 picks with five rows gave 294 to 307 each; the same row twice running in 0.5 %.*
- A rake waiting on the lawn takes the first zombie that may walk in its row.

**Allowed (0x411000).** Bare rows: none, except that mode 38 opens its own (0 to 4) at wave 5. *Water rows only for types that swim, and before wave 5 only types 11 and 14 (which use nothing else); after that also 0, 1, 2, 4, 16, 26 to 29 and 31.
Type 13 needs a row with ice. Type 8 needs both neighbouring rows, where there is no pool. Types 23 and 32 not in the top row. Types 12 and 13 not in raised rows (kind 3).*
Mode 31 counts its earlier rounds for the wave number.

## Starting a wave (0x416400)
All planned zombies come at once, each in its own row pick. Type 13 is replaced by four of type 0 when no row has ice left (trail shorter than 700). In level 45 and mode 48 the bungee types (20) bring the others down.
After it: the meter's flag rises for 100 updates if the wave was a big one, and the last wave starts a count of 200 (0x558c), after which the sleeping ones come out:

| Where | What comes (0x4161f0) |
|---|---|
| night, front yard | *one from every grave that is fully up (0x18 at 100); types 0 and 2 by their usual weights*, elsewhere also 4; those the player cannot have met yet are left out |
| pool | *two (levels 21, 22, 31, 32) or three of the lawn's six squares of water in columns 5 to 8*; points 3, 5 (levels 23 to 25, 33 to 35) or 7 |
| roof | *types 20 with a zombie each: two (levels 41, 42) or three; points 3, 5 (43 to 45) or 7; places from column 4 on* |

Not in modes 16 and 32. In mode 45 a grave gives something with a chance of wave / waves only. While the pool is frozen (0x5630 above 0) nothing comes out of it.

## Graves
- A square may hold one if it is lawn (kind 1) or raised ground (kind 4) and has no grave, crater or ladder yet. A new one starts at -random(50) and rises by one per update to 100, once 0x5dc is set; what is planted there goes.
- During a level (0x429920) new graves prefer empty squares by far: weight 100,000 against 1 for a square with a plant; columns 3 to 8.
- *The start number of their generator is 0x5634 + player number + 101 x rounds + level (other modes: 101 x round + mode).*
- Other fixed things: 2 crater, 3 ladder, 7 vase, 11 rake; craters and ladders have no picture before others in the same row.

## Squares
- *Columns are 80 wide from 40. Rows are 100 high from 80; with a pool 85 high; on the roof 85 high and 20 lower for each column left of the fifth. Raised ground is 30 higher.*
- Feet of a walking zombie on the roof: a quarter of the way it is left of 440 (0x420270).
- Who stands on a square (0x410830): four places, the pot or pad, the shell round it (30), the bean (35) and the plant itself; type 47 counts on both its squares.
- Type 47 needs two type 34 side by side, both or neither in pots. A type 34 with a shell cannot be used.

## Killing in a circle (0x421460)
Reach is a circle in pixels round the plant, and a number of rows up and down. Type 25 counts in every row. Those hit take 1,800 or are burnt; ladders within the same number of columns and rows go too. The answer is the number killed (achievements).
Burning a row (0x421000) shows twelve flames, one every 68 pixels, which end one after the other within 50 updates (0x4211f0).

## Ice on the ground
Edge per row at 0x624 (800 = none), time left at 0x63c, set by type 12. Counts down; at 0 the row is free again. The last 10 updates it fades.

## Looks by typed words (0x41ea90)
Words typed in play switch looks on and off for all present and later zombies and mowers: 0x5779 moustaches (an achievement), 0x577a mowers, 0x577b sunglasses, 0x577f another groan (sound 11 for 13), and with the tree at 1,000, 500 and 100 feet 0x577c sweets when a head falls, 0x577d dancing, 0x577e flowers at death.
Without the tree's height a message says so. The application keeps them (0x9d8 on), so they last until the program ends.

## Round the lawn
- *Left edges of the packets: 85 + 59n up to seven slots, 81 + 54n for eight, 80 + 52n for nine, 79 + 51n for ten;* on a belt 91 + 50n; mode 18 247 + 59n.
- Prices of the upgrades (40 to 47) rise by 50 for each of that type standing, in modes 11 to 15.
- **Meter (0x41a9c0):** at 600, 575; fills from the right by 0x5628 of 150. Flags at every full set of waves. Instead of it a count: 75 matches (modes 20, 24), 7 (mode 49), 2,000 sun (18), 1,000 sun (23), five brains (the zombie puzzles).
  Endless levels, the garden, the tree and the vases have none.
- **Name of the level (0x41b3c0):** right of the lawn at the bottom, moved left when there is a meter; with rounds or a streak where the mode counts them.
- **Tool tips (0x4123f0):** packets, tools, and while choosing plants the zombies walking on the street. A red line gives the first reason that holds: still loading, not enough sun, the plant to upgrade is missing. None while paused, while a dialog is open or a message fades.
- **Ground (0x419720):** by scene; in levels 1, 2 and 4 of the first round, and in mode 38, the grass is rolled out over 0x556c = 0 to 1,000.
- **Test text (0x41c370, 0x41d330):** five views at 0x5610: 0 off, 1 waves with time and threshold, 2 music, 3 memory, 4 frames round everything that can be hit. A key for it is not in the shipped program as far as read.
