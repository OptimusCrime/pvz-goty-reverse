# Player files

Read from the code; no such file was found on this PC, so unchecked. Reader: `tools/userfile.py`.

`userdata/users.dat` lists the players, `userdata/userN.dat` holds one player, `userdata/gameN_M.dat` a saved level of
player N in game mode M (0 to 0x49; all are deleted with the player, 0x470860). When Steam is present and a setting (app 0xa14)
is off, the same data goes to Steam's cloud under the names without `userdata/` (0x498440, 0x498620).
After saving, the program reads the file back and compares it byte for byte (0x470430).

## users.dat (0x471e30)
Version 14 (4), player count (2), then per player: name (2-byte length and bytes), use order (4), id (4).
The next free number of each is worked out as the highest one found plus one.

## userN.dat (0x46e930)
One routine reads and writes; offsets are those of the player record in memory (app 0x94c). Flags are one byte.

| File order | In memory | Meaning | Basis |
|---|---|---|---|
| 4 | - | version, 12; any other stops the program | set |
| 3 numbers | 0x50, 0x54, 0x58 | level (starts at 1), money, times the adventure was finished | inferred |
| 100 numbers | 0x5c | best result per game mode | inferred |
| 80 numbers | 0x1ec | shop purchases by item | inferred |
| 21 numbers | 0x32c to 0x37c | various; the last is the number of garden plants | last one set |
| 88 bytes per garden plant | 0x388 | room for 200 | set |
| 21 pairs of flags | 0x24, 0x39 | probably achievements: earned, shown | inferred |
| flag | 0x381 | | unknown |
| number | 0x4848 | custom zombie heads | inferred from the screens using it |
| 18 numbers per head | 0x4870, 0x484c | nine pairs, one from each half | set |
| 20 flags, 1 flag | 0x646c, 0x380 | | unknown |

Two checks on this reading: the loader refuses files under 0x334 bytes, exactly the size of everything up to the garden
plants; and the arrays fill the memory between their neighbours exactly (200 x 0x58 from 0x388 ends at 0x4848, 100 x 0x48 from 0x484c at 0x646c).
