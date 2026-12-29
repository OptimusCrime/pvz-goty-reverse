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
| | 0x24 | type | inferred |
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

**Ids** (allocators): the upper half comes from the pool's counter at 0x14, which goes up by one per new record and
returns to 1 after 0xFFFF, so it is never 0. A new record is cleared to zero first, except its id.
**A full zombie pool:** Board_AddZombie returns nothing when at most one free place is left.
