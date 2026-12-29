# Small parts of the board: match three, puzzles, tree, records

Read from the code. Lines marked * were run in the emulator (`tools/credits_rules.py`, `tools/ways_board.py`, `tools/ways_fight.py`, `tools/ways_play2.py`). The modes themselves: [puzzles.md](puzzles.md), [minigames.md](minigames.md), [puzzle_rules.md](puzzle_rules.md).

## Match three, step by step (modes 20, 24)
The field is worked out on a copy: 9 columns of 6 numbers, the plant type or -1 (0x422ec0). Holes are in the challenge at 0x14, same order.

| Function | What |
|---|---|
| 0x425140 | plant for one empty square: drawn evenly from the six kinds (after upgrades 7, 10, 23 in their place), leaving out those that would make a run (not when the field already has one) |
| 0x425240 | fills all empty squares but holes that way, 8 x 5 |
| 0x4252a0 | makes the plants for it; they start above the field, the lower rows lower, and fall in |
| 0x4250f0 | is there a run anywhere; 0x4253e0 is there a possible move, by the rule of the mode |
| 0x4245d0, 0x4246e0 | *take a run away, across and down* |
| 0x4247e0 | *the next plant above falls into a gap, not into a hole*; 0x4248d0 does that for the field from the bottom up |
| 0x4241f0 | things begin to move: state and 100 updates; *the message about no move left (59) goes* |
| 0x425fc0, 0x4262b0 | hint in mode 20: tries a swap on the copy; if it makes a run, the three plants of that run flash, the one to be moved where it stands now |
| 0x426050 | hint in mode 24: *if turning a square of four makes a run, those four flash; one that already flashes longer keeps that* |
| 0x426420 | ends all hints: flashing cut to 25 |
| 0x425d20 | the button is let go before the first point: advice how to drag, once. *The first drag (0x4242e0) ends that advice: a plain one at once, a flying one after its letters + 101* |
| 0x424920 | the fifth packet (repair) is there while there is a hole; only with five packets |
| 0x426520 | *advice to repair, once a level: five packets, 200 sun (that on its way counts), a hole, no other message up, the level not over* |
| 0x428b30 | *draws the holes; in mode 24 the turning mark at the corner between the four*, half clear, *a turn in 1,000 updates, not over things lying about* |

A hint flashes for 300 (plant 0xbc).

## Vases and zombie puzzles
- 0x42d150: advice about the shovel, level 35 only, once per board. 0x42efd0: the goal, shown at the start of a zombie puzzle.
- 0x425950: *in the pause between the rounds of the vases a click or key moves the neighbour's talk on; at lines 2702 and 2801 the new vases are placed*, with a sound.
- 0x42d520: is a present due? *Every third round in mode 70, every tenth in 60, every round in the other modes*, never in the adventure (read); asked for the last brain.
- 0x42e300: puts a number of plants of one type on free squares, evenly drawn, in one row or in all, only left of the red line; fewer if there is no room. Types 3 and 22: [puzzle_rules.md](puzzle_rules.md).
- **A zombie from a packet (0x42dce0)** starts *30 left of its square's edge: column 5 at x 410; type 20 right on it, x 440*, with the column at 0x80.
- 0x42f720: a zombie bites a brain, one point a bite; at 0 it is swallowed and counted. 0x42f270: packets 60 to 74 are zombies.

## Gates (mode 26)
0x42b330 and 0x42b430 find the next gate to the left or right in a row, 0x42af10 the one on a square; closing ones (0xc at 2) do not count.
**Length of the way (0x42b3a0):** from column 10 left to the nearest gate, on from its partner, and so to the house. It stops counting at 40, so a circle does no harm.
*Gates of one pair at column 2 of row 0 and column 9 of row 1: row 0 is 17 long, row 1 only 3, a row without gates 10.* The weight of a row for new zombies follows from it.

## Other modes
- **Slot machine (0x4254f0):** *tool tip at the handle (55 by 80 from x 473 of the bank), with an empty hand and the reels at rest; too little sun (25*, that on its way counts*) adds the red line.* Its animation 98 is made with the challenge (0x422d50), which otherwise starts at 0, only the last belt packet (0x68) at -1.
- **Last stand (0x430320):** when all is quiet the button under the lawn comes back: at (300, 559) 210 wide before the first round, at (270, 559) 257 wide with another text later. While it plays 0x58 counts the updates.
- **Pots before a roof level (0x43fc80):** *level 41 has five full columns, 42 four, all later ones and other roof levels three; mode 27 eight.* Squares where nothing may stand are left out.
- **Upgrade packets (0x421390):** can be taken only if a plant for them stands; for 43 it must be free to be upgraded, for 47 two side by side. 0x421680: prices of upgrades rise in modes 11 to 15 only.
- **Arrow of the lessons (0x4144b0):** one at a time, particle effect 56, id at board 0x55a0; a new one ends the old.

## The tree (mode 50)
- **Drawing (0x4307a0):** back, six clouds, tree, front. *With food in hand over it the tree lights up: added white 128 below height 18, 48 from there, the front 32.*
- *What it says stands in a bubble at (400, 152) up to height 6, (395, 60) up to 11, (390, 52) from 12 on.*
- *The number, from height 50 on,* is centred on x 400 near the top. *While it grows it swells to 1.2 and back, between 55 and 20 updates before the end; until 30 the old number is shown.*
- 0x431730: a click with food feeds it and empties the hand. **To the shop (0x431650):** food still being given is used up first; the shop opens on the tree's page (3) with another text on its back button, and the tree's tune is set again afterwards.

## Records made and freed
- **Board (0x40bb00):** frees in this order: message, hand, held packet, bank, two buttons, the six pools, tool tip, font of the test text, intro, challenge, then its child widgets. With the intro the switch "sound off" (app 0x9e5) is cleared. The pools are looked at a second time, by then empty.
- **Hand (0x43c930):** 0x4c bytes, nothing held. In mode 30 and level 15 it owns the hammer, animation 97, which waits at the end of its blow (id 0x48).
- **Intro (0x43d630):** all 0, Dave's line (0x28) and the advert's line (0x3c) -1.
- **Tool tip (0x40be60):** its three texts are freed.
- 0x420400: does a circle touch a rectangle? Distance to the nearest edge or corner, squared; touching counts.

## Things hung on others
See [animation.md](animation.md). 0x406cd0 updates by id with a matrix, 0x406d20 with a place only; both forget an id that is gone. 0x406e10 ends hung particle systems of one kind, 0x406f90 finds the first hung animation, 0x406c40 frees the pool.

## Texts and scroll bars of the framework
| Function | What |
|---|---|
| 0x405dd0, 0x422000 | set or append so many letters; 0x405a10, 0x4218a0 the same from a part of another text. All four also work when the letters are the text's own (0x405900) |
| 0x405d10, 0x405bd0, 0x405c6b, 0x401a90 | room: make sure of it, move to a larger place (half as much again), its second half, back to the 15 letters inside |
| 0x43c810 | compares so many bytes |
| 0x40af10, 0x40ae70 | error record of the library (`logic_error`): made with a text, copied |
| 0x40a8b0 | puts one 24-byte entry into the award screen's list when it must grow |
| 0x43d3f0, 0x43d4a0, 0x43d5d0 | scroll bar of the almanac, a class of its own on the framework's: places the two arrow buttons at the ends (0xd4 their length, 0xd0 lying); keeps the value between 0 and maximum - page, switches bar and buttons off when there is nothing to scroll (hides them if 0xac is set) and tells its owner when the value changed; length without the buttons |

## Small leftovers
- **Plants on packets (0x4959b0):** *up to size 1 the types 4, 6, 12, 23, 27, 30, 32, 34, 39, 41, 44, 46 and 47 come ready made from one picture, cells 0 to 12 in the order 4, 6, 12, 23, 27, 30, 41, 47, 32, 34, 39, 44, 46. All others, and every larger size, are drawn from the animation. A type 48 uses a less colourful copy of the type it stands for if that is 4, 12, 16, 17 or 36, else a washed-out one* (0x44ba30; `tools/ways_fight2.py`).
- **Garden button in the opening (0x445780):** when the time of the opening (0x3c) is exactly 3315, a loop of animation 0x31 at (565, 360), 1.3 times as large, is drawn under the button.
- **Wave plan (0x40c5d0, 0x40c650):** planning starts from a cleared record: 36 numbers (0x40c5d0), then 34 more from 0x90 to 0x114.
