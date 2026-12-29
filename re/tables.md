# Property tables

Found by looking for records whose first number counts upwards; columns named from the functions that use them.

| Table | Address | Record | Entries | Columns |
|---|---|---|---|---|
| Zombies | 0x723b18 | 0x1c | 34 | type, animation, cost in wave points, first level, first wave, weight, name |
| Plants | 0x726978 | 0x24 | 53 | type, 0 in the file (filled in later), animation, number of its picture on packets (inferred), sun cost, recharge time, 1 if it shoots, time between actions, name |
| Projectiles | 0x726888 | 0x0c | 14 | type, unknown, damage |
| Sounds | 0x727198 | 0x34 | 104 | number, pitch range (inferred), up to ten sound pointers, flags |
| Particles | 0x7286b8 | 0x08 | 106 | number, file |
| Animations | 0x728a08 | 0x0c | 144 | number, file, flags |
| Game modes | 0x72a370 | 0x18 | 72 | mode (1 to 72), picture, page, row, column (these four inferred), title |
| Waves per level | 0x72acb8 | 0x04 | 50 | number of waves |
| Zombies per level | 0x72ad80 | 0xcc | 33 | type, then 0 or 1 for each of 50 levels |

The numbers of particles and animations equal the numbers of compiled files in the archive (106 and 144).
Sun cost: 0x46dfa0 (with exceptions for modes 20 and 24). Recharge: 0x46e3a0. Type 48 takes both from the plant it copies.
