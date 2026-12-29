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
Then come the parts at 0x43d060, 0x43ca70 and 0x495880 (not identified). Grid items are not in this function.
The order matters: a zombie acts on what the plants did in the same step, a projectile on where the zombies are after moving.

## Drawing

`Board_DrawSorted` (0x419d50) walks all six pools and two more kinds of objects (walkers 0x4206e0 and 0x420740), puts
everything into one list, sorts it, and draws it in that order.

## Creating objects

Each pool has its own allocator: zombies 0x4219d0, plants 0x421a80, projectiles 0x421b60, coins 0x421c40, grid items 0x421dc0.
The one for lawnmowers was not found this way; it is probably built into its caller. The small functions that call an allocator
and then initialise the record are the general way in: 0x411290, 0x4102a0, 0x410ba0, 0x40ff90.

## One update (0x4577a0)
1. Free every record marked gone, all pools (0x41f690). 2. Update the widgets, the board among them (0x419190). 3. Music.
4. Free finished effects (0x449d40). Two flags change the speed: at 0x731c3a one update in four frames, at 0x731c3b 20 per frame.

The board's own update runs the intro (application state 0x91c = 2) or the level (state 3), and stops early while paused (0x17c).
The emulator runs this whole order on levels started by the original's own code (`tools/world.py`).
