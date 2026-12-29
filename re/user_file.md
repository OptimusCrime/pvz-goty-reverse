# Player files

Read from the code. Lines marked * were run (`tools/app_rules.py`): *the original saved a filled record, `tools/userfile.py` read every byte of it with the same values, and the original loaded it back alike*. No real file was found on this PC; `users.dat` was only read.

`userdata/users.dat` lists the players, `userdata/userN.dat` holds one player, `userdata/gameN_M.dat` a saved level of
player N in game mode M (0 to 0x49; all are deleted with the player, 0x470860). 

**Cloud instead of disk:** when Steam's storage is there, already holds at least one file, and app 0xa14 is 0, players, list and levels go to the cloud under the names
without `userdata/` (0x4704f8, *0x472800, 0x4906f0*, 0x498440), and `userdata/` stays empty. Each such write leaves a copy in `userdata_backup/` (0x498440): the place to look for real files then.
Otherwise the file goes to disk, and with 0xa14 = 0 the program asks whether to move all to the cloud (dialog 56, 0x458a40). *Reading from the cloud makes a file in `userdata/` for a moment and erases it again* (0x470120, *0x472260 for the list; an empty file or a missing one is not made, 0x498620*).
*When the list is loaded (0x472260) and both sides have files, the question which to keep comes first (0x458c00). It turns the cloud off (0xa14 = 1) until answered, so the list is read from the disk* (`tools/ways_loading.py`).

After saving, the program reads the file back and compares it byte for byte (0x470430).

## users.dat (0x471e30)
Version 14 (4; *any other: the list stays as it was, no stop*), player count (2), then per player: name (2-byte length and bytes), use order (4), id (4).
*The next free number of each is worked out as the highest one found plus one.*

## userN.dat (0x46e930)
One routine reads and writes; offsets are those of the player record in memory (app 0x94c). Flags are one byte.

| File order | In memory | Meaning | Basis |
|---|---|---|---|
| 4 | - | version, 12; *any other stops the program with a message* | set |
| 3 numbers | 0x50, 0x54, 0x58 | level (starts at 1), money in tens (at most 99,999, shown as 999,990), times the adventure was finished | read |
| 100 numbers | 0x5c | per game mode, mode m at 0x58 + 4 m: 1 to 15 most rounds, 60 and 70 longest streak, 50 (0x120) height of the tree, else times won | read (0x416820, 0x416880, 0x4573e0) |
| 80 numbers | 0x1ec | shop purchases by item | inferred |
| 21 numbers | 0x32c to 0x37c | marks, below; the last is the number of garden plants | read from their users |
| 88 bytes per garden plant | 0x388 | room for 200 | set |
| 21 pairs of flags | 0x24, 0x39 | achievements: earned, shown | read (0x44eed0, 0x407290) |
| flag | 0x381 | terms of the picture maker accepted | read |
| number | 0x4848 | made-up zombie faces, 100 at most | read (0x470a90) |
| 18 numbers per face | 0x4870, 0x484c | *nine pairs: the choice (0x4870 + 4 i) first, then its colour (0x484c + 4 i)*; [almanac.md](almanac.md) | read |
| 20 flags, 1 flag | 0x646c, 0x380 | second: the notice that made-up faces are saved was read | first unknown |

Two checks on this reading: *the loader refuses files under 0x334 bytes (message, end)*, exactly the size of everything up to the garden
plants; and the arrays fill the memory between their neighbours exactly (200 x 0x58 from 0x388 ends at 0x4848, 100 x 0x48 from 0x484c at 0x646c).

Marks in the 21 numbers, from the functions that write and test them:

| In memory | Meaning |
|---|---|
| 0x334 | set with the three below by a developer key in the menu (0x450800) that cannot be reached, read by 0x4534c0, whose only caller (loading an animation, 0x47b660, through the pointer at 0x725978) drops the answer: no effect |
| 0x338 | the snail has been woken once: no hint any more |
| 0x33c | how often a further packet slot was refused at a level's start (0x4412ec, 0x441754, 0x441cd8), both offers together; none after two (0x43edd0, 0x43ee30) |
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

## Damaged files, saving and the cloud (`tools/ways_user.py`)
- *Twenty random players, from an empty one to 200 plants and 100 faces, came back from the original as they went in.*
- *Cut short at each of 1,208 places: before the end of the last garden plant a message and the program ends (0x4703fe). From there on the error is caught (0x4700cb) and the player is taken: numbers and plants as saved,
  everything missing at 0 (achievements, number of faces, flags). The start values (0x470980) leave out the faces: if their number was still read, that many are there with whatever the memory held.* Nothing tells the player, and the next saving makes the loss lasting (inferred).
- *The two counts are not checked: with 201 garden plants the last one lies over the first face, with 101 faces the last one runs over the flags and the memory behind the record; negative counts mean none.* `tools/userfile.py` refuses all of these.
- *Saving on the disk reads the file back; if it cannot be opened, has another size or differs in any byte, a message and the program ends.*
- *Saving to the cloud is not read back, and the answer of the service is not looked at: the copy in `userdata_backup/` is written either way.* So this folder may be newer than the cloud.
- *With an empty cloud or no service at all the file goes to the disk and the question of moving to the cloud follows; app 0xa14 = 1 stops both.*
