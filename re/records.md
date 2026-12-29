# Records of the object types

From the initialisers (0x536b00, 0x463e60, 0x474750, 0x433c90) and the update functions. Not yet observed in the running game.
"Set" means the code that writes the field shows its meaning; "inferred" means it follows from use only.
How often every offset is read and written: `re/record_fields.csv` (made from address ranges, so counts are approximate).

**Common start:** 0x00 application, 0x04 board (set). 0x08 and 0x0c position on screen, whole numbers (set).
0x10 and 0x14 width and height (coins set both to 60; inferred for the others). 0x1c row, 0x20 drawing order (inferred).

| Record | Offset | Meaning | Basis |
|---|---|---|---|
| Zombie | 0x1c | row | set |
| | 0x24 | type | inferred: compared with constants throughout |
| | 0x28 | what it is doing now | inferred: one of the most used fields |
| | 0x2c, 0x30 | exact position, floats | copied to 0x08 and 0x0c by the update |
| | 0x60 | age in updates | goes up by one at the start of every update |
| | 0x6c | wave it belongs to; negative values are special | set from the last argument |
| | 0xc8 | own health | inferred from the wave health sum |
| | 0xd0, 0xdc, 0xe4 | health of what it wears or carries | inferred from the same sum |
| | 0xec | gone | tested by the walker |
| Plant | 0x1c, 0x28 | row, column | set |
| | 0x08 | 80 x column + 40, outside the garden modes | set |
| | 0x24 | type | set |
| | 0x3c, 0x50 | what it is doing now, and the time left of it | inferred |
| | 0x40 | health, 300 at the start (some types change it) | goes below 0: the plant is removed |
| | 0x48, 0x5c | the last two numbers of the plant table: 1 if it shoots, and the time between actions | set |
| | 0x58 | time to the next action; starts at random between 0 and the time between actions | set |
| | 0x142, 0x4c | on its way out, and the time left until it is removed (200) | the update counts down and removes it |
| | 0x143 | asleep: its type's own update is skipped | set for types 8, 9, 10, 12, 13, 14, 15, 24, 31, 42 in the scenes that are not night (inferred) |
| | 0x130 | time to waking up | counts down, then clears 0x143 |
| | 0x141 | gone | tested by the walker |
| | 0x144 | stands on the board | set to 1 by Board_AddPlant; the update tests it first |
| Projectile | 0x30, 0x34 | exact position, floats | set |
| | 0x5c | type | set |
| | 0x60 | age in updates | goes up by one every update |
| | 0x50 | gone | tested by the walker |
| Coin | 0x24, 0x28 | exact position, floats | set |
| | 0x34 | scale, starts at 1 | inferred |
| | 0x4c | age in updates | goes up by one every update |
| | 0x58, 0x5c | type, way of moving | first set and compared with constants; second inferred |
| | 0x38 | gone | tested by the walker |

## What each plant type does in its update (0x469550)
Types not listed have no routine of their own here. After it, every type with 1 at 0x48 runs the shooting timer (0x465be0).

| Types | Routine |
|---|---|
| 1, 38, 41 | 0x465d50 |
| 4 | 0x4661d0 |
| 6 | 0x4676c0 |
| 9 | 0x465f20 |
| 11 | 0x466020 |
| 13 | 0x4667d0 |
| 14 | inline: state 2 for 100 updates, once |
| 15 | 0x467180 |
| 16, 33 | inline, state changes only |
| 17 | 0x466d70 |
| 19 | 0x466410 |
| 21, 46 | 0x466720 |
| 22 | 0x4669b0 |
| 26 | 0x467590 |
| 27 | 0x4672b0 |
| 31 | 0x468150 |
| 35 | 0x467310 |
| 37 | 0x467350 |
| 45 | 0x468a40 |
| 47 | 0x4673d0 |
| 48 | 0x46d140 |

## Zombies: starting values and damage
`re/zombie_start.csv` lists starting state, health, head item and shield for all 34 types (`tools/zombie_start.py`; it follows
the initialiser with a known type, so special modes can differ; type 25's health is worked out elsewhere).

**Damage (0x5462a0)** is taken in this order, the rest passing on each time: 0xe4 (only in states 73 and 74), the shield 0xd8/0xdc,
the head item 0xc4/0xd0, the zombie itself 0xc8. The damage flags change this: bit 0 skips the shield; bit 1 lets the full
damage through to what is behind it; in states 73 and 74, 0x54 is set to 25 unless bit 3 is set. Nothing happens in states 1, 2, 3 and 16 or when gone.

**Projectiles:** damage by type is in the table at 0x726888 (type, unknown, damage; 14 entries, types 0 to 13).
**Splash (0x4753a0):** the zombie hit takes the full damage, others in reach a third each. If those thirds together exceed
seven times the damage (once, for type 6), each is cut down in proportion, but never below 1.

**Ids** (allocators): the upper half comes from the pool's counter at 0x14, which goes up by one per new record and
returns to 1 after 0xFFFF, so it is never 0. A new record is cleared to zero first, except its id.
**A full zombie pool:** Board_AddZombie returns nothing when at most one free place is left.
