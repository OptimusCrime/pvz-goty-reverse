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
| 21 numbers | 0x32c to 0x37c | marks, below; the last is the number of garden plants | read from their users |
| 88 bytes per garden plant | 0x388 | room for 200 | set |
| 21 pairs of flags | 0x24, 0x39 | probably achievements: earned, shown | inferred |
| flag | 0x381 | terms of the picture maker accepted | read |
| number | 0x4848 | custom zombie heads | inferred from the screens using it |
| 18 numbers per head | 0x4870, 0x484c | nine pairs, one from each half | set |
| 20 flags, 1 flag | 0x646c, 0x380 | second: the notice that made-up faces are saved was read | first unknown |

Two checks on this reading: the loader refuses files under 0x334 bytes, exactly the size of everything up to the garden
plants; and the arrays fill the memory between their neighbours exactly (200 x 0x58 from 0x388 ends at 0x4848, 100 x 0x48 from 0x484c at 0x646c).

Marks in the 21 numbers, from the functions that write and test them:

| In memory | Meaning |
|---|---|
| 0x334 | set with the three below by a developer key in the menu (0x450800) that cannot be reached, tested in 0x453380 (rake); meaning open |
| 0x338 | the snail has been woken once: no hint any more |
| 0x33c | how often a further packet slot was offered at a level's start, twice at most (0x43edd0) |
| 0x340 | time the snail last had chocolate |
| 0x344, 0x348 | place of the snail when the garden was left |
| 0x34c, 0x350, 0x364 | mini-games, puzzles and survival open in the menu; the first two come from rewards dropped at levels 22 and 36 |
| 0x354, 0x358, 0x35c, 0x360 | a game of that kind (page 1, vases, zombie puzzles, page 0) has just opened: shown once in the list |
| 0x368 | first adventure just finished: told once in the menu |
| 0x36c | level 34 won for the first time: the store opens once |
| 0x370 | snail placed for the first time |
| 0x374 | the trial's page (mode 71) seen; level 25 checks it |
| 0x32c, 0x330, 0x378 | no user found outside the file's own code |

0x344 to 0x374 are inferred from the names of the functions concerned, not from a file.
