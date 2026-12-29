# The board and its object pools

Read from the constructor (0x40b060), the pool-clearing functions and the walkers. Not yet observed in the running game.

The board is 0x57d8 bytes. It is a widget; 0xa4 points back to the application object. Everything that lives on a level
is a fixed-size record in one of six pools. The names in the pool headers are the program's own.

| Pool | Header at | Record size | Records | Id at | "Gone" flag at |
|---|---|---|---|---|---|
| zombies | 0xa8 | 0x168 | 1024 | 0x164 | 0xec |
| plants | 0xc4 | 0x14c | 1024 | 0x148 | 0x141 |
| projectiles | 0xe0 | 0x94 | 1024 | 0x90 | 0x50 |
| coins | 0xfc | 0xd8 | 1024 | 0xd0 | 0x38 |
| lawnmowers | 0x118 | 0x48 | 32 | 0x44 | 0x30 |
| griditems | 0x134 | 0xec | 128 | 0xe8 | 0x20 |

Pool header, 0x1c bytes:

| Offset | Meaning |
|---|---|
| 0x00 | pointer to the records |
| 0x04 | number of slots used so far; walkers stop there |
| 0x08 | capacity |
| 0x0c | index of the first free slot |
| 0x10 | live records (goes down by one per freed record) |
| 0x14 | upper half of the next id; each pool starts at a different value |
| 0x18 | the pool's name |

**Ids.** The lower 16 bits are the slot, the upper 16 bits are non-zero while the slot is in use. Looking up an old id gives
nothing, because the slot then holds another id. A free slot keeps the next free slot's index in the same field.
**Removal in two steps.** Walkers skip records whose "gone" flag is set, so an object can leave the game during a walk; its slot
is freed later.

Other parts made by the constructor: 0x150 (0x4c bytes), 0x154 (0x2c), 0x15c (0x350), 0x174 (0x4c), and the buttons at 0x160 and 0x164.

## Update order

`Board_Update` (0x419190) -> `Board_UpdateLevel` (0x418d70) -> `Board_UpdateObjects` (0x4165e0). The last one goes through
the pools in this order and updates every live record once: plants, zombies, projectiles, coins, lawnmowers.
Then come the glow of the packet in hand (0x43d060), the pointer (0x43ca70) and the seed packets (0x495880). Grid items (0x421300) and burning rows (0x4211f0) come before `Board_UpdateLevel`; the end of the level (0x40f3f0) after it.
The level stands still while 0x5760 is above 0.
The order matters: a zombie acts on what the plants did in the same step, a projectile on where the zombies are after moving.

## Drawing

`Board_DrawSorted` (0x419d50) makes a list of everything to draw, each with a layer number, sorts it (0x419b50: lower number first, equal ones by address) and draws it.
Every row has a band of 10,000 numbers. Within row r, layer = 10,000 x r plus:

| Added | What |
|---|---|
| 200,001 to 200,003 | craters; shadows of zombies and shots |
| 200,002 | ice of the row, the same for the whole row |
| 301,000 to 301,009 | graves and other fixed items, brains, vases, squashed plants |
| 302,000 + 800 + 5 x kind - x | plants, so those to the right are drawn first. Kind: 0 pot and lily pad (33, 16), 1 usual, 2 pumpkin (30), 3 coffee bean (35) |
| 302,800 | ladder |
| 303,003 to 303,009 | zombies: 303,004 most types, 303,008 types 8 and 9, 303,009 types 12, 23 and 32, 303,003 type 13, 303,007 type 17; type 20 only 301,007 |
| 305,000 | a jumping squash, a zombie without its head, a hit |
| 305,001 | the target of type 20 |
| 306,000, 306,001 | mowers, shots |
| 307,000 to 307,003 | flames and special effects, parts of the last enemy (0x419b80: four parts in layers of different rows, one at 347,002) |

Plants in the nut levels (5, 17, 33) have 305,000 instead of 302,000 and are drawn over the zombies.
Fixed layers above all rows (*run with `tools/ways_board.py`*): *500,000 fog, 500,003 storm (level 40, modes 19 and 47), 600,000 the money, 700,000 the progress bar, level name and buttons, 900,000 the fade at the end.*
*When the level is lost the front of the house is at 331,002, or at 301,004 on roofs (scenes 4 and 5)*, so the zombie that walks in is behind it.
*The background and the packets lie at 100,000 and 100,001; while plants are chosen, or while the level stands still (0x5760), the packets go to 800,000, over the seed choice. What is out of sight (0x18 at 0) is left out.*
Zombie numbers were read from new zombies in the emulator, plant numbers from planted ones; the others are from the code.

## Creating objects

Each pool has its own allocator: zombies 0x4219d0, plants 0x421a80, projectiles 0x421b60, coins 0x421c40, lawnmowers 0x421d20, grid items 0x421dc0.
The small functions that call an allocator
and then initialise the record are the general way in: 0x411290, 0x4102a0, 0x410ba0, 0x40ff90.

## One update (0x4577a0)
1. Free every record marked gone, all pools (0x41f690). 2. Update the widgets, the board among them (0x419190). 3. Music.
4. Free finished effects (0x449d40). Two flags change the speed: at 0x731c3a one update in four frames, at 0x731c3b 20 per frame; nothing sets either.

The board's own update runs the intro (application state 0x91c = 2) or the level (state 3), and stops early while paused (0x17c).
The emulator runs this whole order on levels started by the original's own code (`tools/world.py`).
