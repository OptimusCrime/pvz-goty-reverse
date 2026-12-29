# Players, cloud, compiled files and small helpers

Read from the code. Lines marked * were run in the emulator (`tools/draw_rules.py`, `tools/ways_screens.py`). Drawing: [drawing_details.md](drawing_details.md). Contents of the files: [user_file.md](user_file.md), [file_formats.md](file_formats.md).

## The list of players (app 0x948, 0x2c bytes, made in 0x471bf0)
A sorted map of whole player records: 0x1c the head node, 0x20 how many, 0x24 the next file number, 0x28 the next use number (0x473040).

| Function | Does |
|---|---|
| 0x4731f0 | adds a name with a number; *a name that is there already, whatever its case, changes nothing* |
| 0x473300 | finds or makes the record of a name; used when `users.dat` is read |
| 0x472b00, 0x472aa0 | *deletes by name without looking at case, answers 0 when there is none;* files and entry |
| 0x473970, 0x4746c0 | find; compare without case. *So the order is anna, Bob, mia, Zoe* |
| 0x471d30, 0x472f20 | first and n-th player: loads the file and gives a new use number |
| 0x473a80, 0x472040 | copy a whole record, for a new entry and into an old one |

0x4735e0, 0x4741b0, 0x473f70, 0x474540, 0x474670, 0x471c90 and 0x471ce0 keep the tree in order and free it ([containers.md](containers.md)).

## Loading and the cloud
- **Load (0x470120):** when the cloud is in use the file is first fetched to `userdata/`, read from there and erased again. The name in the cloud can be given apart from the player's number, which the repair below needs.
- **Repair:** cloud files but no list: files are counted (0x471bb0) and named (0x4987e0) one by one; each whose name begins like a player's becomes an entry with a made-up name and the number from the file name; then the list is written (0x4726b0).
- **Move to the cloud (0x470cd0):** the player, then the saved levels of modes 0 to 73, then the files on disk are erased. Whether the cloud took them is not looked at. A copy goes to `userdata_backup/` even when the upload fails (0x498440), but a saved level whose mark, version or build number differs is neither sent nor copied (0x490890) and yet erased.
- *A saved level goes up only if it begins with the right mark, version 2 and this build's own number (0x490890).* Others are silently left behind and erased with the rest.
- **Achievements (0x470b40),** *only once the service has taken the request (0x9e8): one that Steam has and the record has not is entered as earned and as shown. When all twenty mini-games of page 1 (modes 16 to 35) are won, number 16 is given; the limits for survival in the same loop never count.* Done once per loaded player (mark 0x6480), at loading or at the first update with the service there (0x4577a0).
- Names, descriptions and the service's names of achievements: table 0x7290d0, 12 bytes each (0x45bec0, 0x45bf60, 0x45c000).

## Compiled files (0x448da0)
Name + `.compiled` under `compiled` (0x448d20), read whole and inflated (0x448b10). *Refused: not all of it read; shorter than 8 bytes; another beginning; shorter than record and number; other checksum (0x448990 over the fields, 0x448940 over lists of choices); another size of a list's records; anything left over at the end. The file is closed and its memory given back each time* (`tools/ways_loading.py`). *A refusal ends the program with a message.*
The loaders of trails, particles and animations have messages of their own for a refusal and would go on (particles with two for each file), but 0x448da0 never comes back with one (read).
0x448880 walks the table of fields; only these have data after the record:

| Type | Function | Refused when |
|---|---|---|
| 3 text | 0x4486e0 | never; empty text points to a fixed one |
| 6 list | 0x4485e0 | the size of a record differs from the program's |
| 7 value over time | 0x448680 | never |
| 9 picture, 10 font | 0x448740, 0x4487e0, 0x448550 | the picture or font can not be had |

- *Values over time that are missing can get one key (0x448f90), one that is there stays. Trails: duration 100, all others 1 (0x52a060).* A new emitter record gets 0 with three ones and two empty texts (0x523d50).
- All trails (0x52a190) and 106 particle files (0x524470) are read while the title shows; animations only get empty places (0x47b7f0) and are read when needed.
- Freed at the end: *0x448ff0 by the same table and 0x479720 for animations with their atlas leave nothing behind and give nothing back twice* (all 107 particle and trail files, 12 animations); 0x47b910, 0x5245b0 and 0x52a2e0 do it for the whole lists.
- *0x47b660 reads an animation once. Ahead of time it does nothing when the program ends (0x365) or the window is closed (0x725974 asks 0x954); needed at once it asks only 0x725978 and does not use the answer.*

## Effects (app 0x940)
- 0x4499f0 makes the four parts with room for 1,024 each (particle part 0x527070); 0x449ca0 empties them (new board, next garden, credits); *0x449b50 frees them and clears 0x731c48* (by 0x526fe0, 0x527110, 0x47b580).
- 0x459460 adds an animation of a kind at a place with a depth; 0x47c750 takes the record, 0x479860 gives it 12 pictures a second, white, plays once; 0x4797d0 clears a track; 0x44b210 gives all back.
- 0x4799e0 builds the atlas at first use; sorting for it, *right for any number*: 0x478840, by inserting up to 32 (0x4790c0), else by parts (0x478990, 0x478df0) or a heap (0x478fc0, 0x479030); the empty picture 0x4781f0.
- 0x47bb60 hands colour and added light down to all that hangs on the tracks; 0x47c6c0 finds an animation of a kind inside another.
- Particle systems: 0x526bc0 moves all emitters, 0x526ce0 colours all or the one of a name, 0x524840 ends at once with all particles.

## Saved levels
0x490a40, 0x490b30, 0x490c20 and 0x490d10 write the pools of plants, projectiles, coins and mowers: three numbers, then the used records. Animations are stored by number (0x48fa40, -1 for none), pictures by their place in a list of 879 (0x48e100, 879 for none); that map is made anew when 0x731c84 says so and freed by 0x48e810.
0x4462f0 and 0x446370 set up reading and writing, 0x4463f0 ends both.

## Windows, pointer, dialogs
| Function | Does |
|---|---|
| 0x454e10, 0x4558f0, 0x455a80, 0x455040, 0x454f70 | options 2, players 29, new player 30, saved level 37, terms 52 ([dialogs.md](dialogs.md)); all centred, 52 an eighth from the edges |
| 0x456650, 0x4557e0 | makes a general dialog; opens one after looking up its texts |
| 0x454ec0, 0x454a80 | almanac (with a number: at once on the card of that enemy), shop |
| 0x4582b0, 0x458110 | browser: notice 11, then opened; if it fails the address goes to the clipboard and is shown |
| 0x45bbb0 | window or full screen; the box in open options follows |
| 0x45b1f0 | pointer by app 0x510: *0 own arrow, 1 hand, 2 grip, 3 text, 4 forbidden, 5 to 9 sizes, 10 wait, 11 and 12 none, else Windows' arrow* |
| 0x45c830, 0x45c8f0 | text field (32: a rename does not start with a capital), box to tick |

## Sums and texts
- **Money (0x45b6f0):** *times ten, commas between thousands, sign and pattern from the text file: 99,999 is shown as 999,990.*
- **Level name (0x458ec0):** *area and level, ten to an area, no more than area 6: level 51 is 6-1, 61 is 6-11.*
- Curve between two times (0x51ff50), numbers (0x51ff00) and with whole results, rounded (0x51ffa0): kinds in [particles.md](particles.md).
- Rectangles: common part (0x45caa0), do they meet, edges alone do not count (0x478800).
- Pots (0x470eb0): waterings wanted 3 to 5, facing by chance, everything else 0. Typed words are kept as key codes (0x52ad80).
- Texts: 0x445e30 find, 0x461e00 find the last, 0x446110 fill, 0x45c050 empty, 0x45c6a0 place in a text, 0x47c630 frees a pair, 0x529580 and 0x529810 lists of texts, 0x448090 frees an XML element, 0x51f6d0 a picture's times.
- Trees of the maps ([containers.md](containers.md)), turn left and right, new node, free: 0x44bea0, 0x447720; 0x449740, 0x4497d0; 0x4620a0, 0x4620f0, 0x462140; 0x522ed0, 0x522f20; 0x523020, 0x48f410; 0x523180, 0x5231d0, 0x523220; 0x48f890, 0x48f8e0; 0x4462a0, 0x447ed0.

## Not known
The move to the cloud was only read, not run.
