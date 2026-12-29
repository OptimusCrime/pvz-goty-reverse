# Records of the object types

From the initialisers (0x536b00, 0x463e60, 0x474750, 0x433c90) and the update functions. Not yet observed in the running game.
Meanings come from the code that writes and reads each field; "inferred" is marked where only use shows it. Fields of shots, coins and
mowers in full: [projectiles.md](projectiles.md), [pickups.md](pickups.md). How often every offset is read and written: `re/record_fields.csv` (made from address ranges, so counts are approximate).

**Common start:** 0x00 application, 0x04 board. In zombies, plants, shots and coins 0x08 and 0x0c position on screen (whole numbers),
0x10 and 0x14 width and height, 0x1c row (not coins), 0x20 drawing order. Mowers and grid items have their own order.

| Record | Offset | Meaning |
|---|---|---|
| Zombie | 0x24, 0x28 | type; state ([zombies.md](zombies.md)) |
| | 0x2c, 0x30 | exact position, floats; the update copies it to 0x08 and 0x0c |
| | 0x34 | walking speed |
| | 0x3c, 0x60 | time to the next sound; age in updates |
| | 0x50, 0x51 | set for one new zombie in five: another groan and face; eating |
| | 0x54, 0x58, 0x5c | flash after a hit on body or head item (25), flash of the shield (25), shaking of the shield (12; *not after a hit with flag 2*) |
| | 0x64, 0x68 | kind of height; countdown of the state |
| | 0x7c | *column of the last ladder it climbed* |
| | 0x160 | *type 33: which of the player's faces* |
| | 0x6c | wave it belongs to; -2 the street while plants are chosen, -3 made up for pictures |
| | 0x70 | has already left something |
| | 0xac, 0xb0, 0xb4 | time left slowed, held, frozen |
| | 0xb8, 0xba, 0xbb | on the player's side; has its head; has its arm |
| | 0xc4, 0xd0 | head item and its health |
| | 0xc8, 0xcc | own health, full health |
| | 0xd8, 0xdc | shield and its health |
| | 0xe4 | health of the balloon (states 73 and 74) |
| | 0xec | gone |
| | 0xf0, 0xf4 to 0xfc | leader and the others of a group (types 8, 13); for type 20 the zombie it brings |
| Plant | 0x1c, 0x28, 0x24 | row, column, type. 0x08 is 80 x column + 40 outside the garden |
| | 0x3c | state ([plants.md](plants.md)) |
| | 0x40, 0x44 | health (300, some types more), full health; below 0 the plant is removed |
| | 0x48, 0x5c | from the plant table: 1 if it shoots; time between actions |
| | 0x4c | time until a flat or used up plant is removed (*200 at the start, 500 when flattened*) |
| | 0x50, 0x54 | time to the special effect; countdown of the state |
| | 0x58, 0x90 | time to the next action; time until the shot leaves |
| | 0x130, 0x143 | time to waking up; asleep. Asleep from the start by day: 8, 9, 10, 12 to 15, 24, 31, 42 |
| | 0x134 | type 20 has hold of it (1), carries it off (2) |
| | 0x138 | the type that type 48 copies |
| | 0x141, 0x142, 0x144 | gone; flat; stands on the board (set by Board_AddPlant, tested first by the update) |
| Projectile | 0x30, 0x34, 0x5c, 0x60, 0x50 | exact position, type, age, gone |
| Coin | 0x24, 0x28, 0x34, 0x4c, 0x58, 0x5c, 0x38 | exact position, scale, age, type, way of moving, gone |
| Grid item | 0x08, 0x0c, 0x10, 0x14 | type, state, column, row |
| | 0x18, 0x1c, 0x20 | counter (graves: how far up), drawing order, gone |
| | 0x3c, 0x40, 0x44, 0x4c, 0x50 | vase: zombie, plant, what is inside, light, amount of sun |

**Seed packets** are not a pool: the bank (board 0x15c) has the number of slots at 0x24 and ten packets of 0x50 bytes from 0x28 on. In a packet: 0x08, 0x0c place, 0x24 time waited,
0x28 time to wait, 0x2c slot, 0x30 distance still to go on a belt, 0x34 type, 0x38 copied type, 0x3c and 0x40 slot machine: time left to turn, next picture, 0x48 ready, 0x49 waiting, 0x4c times used.

## What each plant type does in its update (0x469550)
Types not listed have no routine of their own here. After it, every type with 1 at 0x48 runs the shooting timer (0x465be0).

| Types | Routine |
|---|---|
| 1, 38, 41 | 0x465d50: countdown and what falls out |
| 4 | 0x4661d0: under the ground, then armed |
| 6 | 0x4676c0: bites, chews, swallows |
| 9 | 0x465f20: grows |
| 11 | 0x466020: takes away its grave |
| 13 | 0x4667d0: hides from near zombies |
| 14 | inline: state 2 for 100 updates, once |
| 15 | 0x467180: charges, then its effect |
| 16, 33 | inline: back to state 0 from 48 and 47 when 0x54 has run out |
| 17 | 0x466d70: looks, jumps, lands |
| 19 | 0x466410: pulls a zombie under |
| 21, 46 | 0x466720: shoots all in reach |
| 22 | 0x4669b0: sets passing shots on fire |
| 26 | 0x467590: rises for flying zombies |
| 27 | 0x4672b0: effect after its animation |
| 31 | 0x468150: takes metal |
| 35 | 0x467310: removed when its animation has run |
| 37 | 0x467350: opens against 20 and thrown things |
| 45 | 0x468a40: collects coins |
| 47 | 0x4673d0: loads and fires |
| 48 | 0x46d140: turns into the copy |

## Zombies: starting values and damage
`re/zombie_start.csv` lists starting state, health, head item and shield for all 34 types (`tools/zombie_start.py`; it follows
the initialiser with a known type, so special modes can differ; type 25's health is worked out elsewhere).

**Damage (0x5462a0)** is taken in this order, the rest passing on (*but with both shield and head item, which no type has, the head item gets the full damage again*): 0xe4 (only in states 73 and 74), the shield 0xd8/0xdc,
the head item 0xc4/0xd0, the zombie itself 0xc8. The damage flags change this: bit 0 skips the shield; bit 1 lets the full
damage through to what is behind it; in states 73 and 74, 0x54 is set to 25 unless bit 3 is set. Nothing happens in states 1, 2, 3 and 16 or when gone.

**Projectiles:** damage by type is in the table at 0x726888 (type, unknown, damage; 14 entries, types 0 to 13).
**Splash (0x4753a0):** the zombie hit takes the full damage, others in reach a third each. If those thirds together exceed
seven times the damage (once, for type 6), each is cut down in proportion, but never below 1.

**Ids** (allocators): the upper half comes from the pool's counter at 0x14, which goes up by one per new record and
returns to 1 after 0xFFFF, so it is never 0. A new record is cleared to zero first, except its id.
**A full zombie pool:** Board_AddZombie returns nothing when at most one free place is left.
