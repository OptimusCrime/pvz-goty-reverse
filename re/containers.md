# Lists, maps and pools: what each copy of a template serves

Read from the code; text between * was run in the emulator (`tools/ways_loading.py`). The compiler made one copy of a container's functions per element type, so the same few operations fill
about 150 functions. They follow the usual library behaviour; only element and owner matter. Text = 0x1c bytes (letters inside up to 15, else a pointer; length +0x14, room +0x18).

## Pools of the game (header 0x1c bytes, described in [board.md](board.md))
| Pool | Record | Places | Owner | Add | Empty |
|---|---|---|---|---|---|
| zombies, plants, projectiles, coins, lawnmowers, grid items | see board.md | 1024, 32, 128 | board 0xa8 to 0x134 | 0x4219d0 to 0x421dc0 | grid items 0x422410 |
| particle systems | 0x2c | 1024 | effects (app 0x940), first part +0x00 | 0x527340 | 0x44afb0 |
| emitters | 0xb0 | 1024 | same, +0x1c | 0x5273d0 | 0x44b040 |
| particles | 0xa0 | 1024 | same, +0x38 | 0x527460 | 0x44b0f0 |
| animations | 0xa0 | 1024 | effects +0x08 | with 0x459460 | 0x44b160 |
| trails | 0xec | 1024 | effects +0x04 | | 0x422410 |
| attachments | 0x30c | 1024 | effects +0x0c | 0x407170 | 0x4071f0 |

Records of the same size share functions: 0x422410 serves grid items and trails, 0x491000 particles and animations; emptying is separate for those two. Look up by id: plants 0x421b00, particles 0x5274e0; next used animation 0x421e40.
The saved level writes the effect pools with 0x490e00 (systems), 0x490f10 (emitters), 0x491000 (particles, animations), 0x4910f0 (grid items, trails), 0x4911e0 (attachments), see [saved_level.md](saved_level.md).

## Pools for small pieces
A second kind for pieces that come and go all the time: a global table at 0x72f900 (0x14 bytes each: free list, blocks, pieces per block, used, size; count 0x731c8c), one entry per **size**, shared by all owners.
*0x521950 finds or makes the entry (16 pieces per block), 0x447e90 adds a block when none is free. Nothing is given back before the end (0x5219e0).*

| Size | Used for |
|---|---|
| 12 | nodes of the lists of emitters and particles: 0x527240 puts in front, 0x5272c0 at the end |
| 0x60 per track | track records of animations (size depends on the animation) |

## Maps and sets
| Functions | Key | Value | Node | Owner |
|---|---|---|---|---|
| 0x446490 to 0x446da0, 0x447120 to 0x447410, 0x447820, 0x4477b0 | number or pointer | pointer or number | 0x18 | saved files: two maps, old number to record and back (0x4462f0, 0x446370) |
| 0x44bae0, 0x44bbe0, 0x44bcb0, 0x44b600 | picture | changed picture | 0x18 | three maps at 0x732640, 0x20 bytes each: grey, white and washed-out copies of pictures (0x44ba30) |
| 0x4490f0, 0x4491e0, 0x449310, 0x4496c0, 0x449830 | text | text | 0x48 | attributes of an XML element |
| 0x461c50, 0x461d50, 0x461eb0, 0x462190, 0x462230 | number | open music | 0x48 | music player (0x62c9b0) |
| 0x473490, 0x4735e0, 0x473a20 to 0x474610 | text without case | player record | 0x64c0 | player list (app 0x948) |
| 0x48e250, 0x48e860, 0x48ead0, 0x48ecb0, 0x48e9f0, 0x48f120, 0x48f4a0 to 0x48f550, 0x48f930 | text | number | 0x30 | numbers from the properties file (app 0x6d4); a second map of this kind at 0x7e2d38 is never used |
| 0x48e310, 0x48e3e0, 0x48e5b0, 0x48e630, 0x48ed40, 0x48ee30, 0x48ef00, 0x48f5c0 | pointer | number | 0x18 | the number of a picture (0 to 878) for saved levels (0x7e3ef4) |
| 0x521c90 | character | character | 0x18 | fonts: letters shown as others (0x5201c0) |
| 0x521d20, 0x522530, 0x522bc0, 0x522cc0, 0x5233b0, 0x523430 | character | letter's data | 0x24 | fonts |
| 0x521e00, 0x522750, 0x522f70, 0x5232b0 | text without case | none (set) | 0x2c | names of loaded resource groups |
| 0x521f30, 0x522940, 0x523080, 0x523330 | text | pointer | 0x30 | resources by name (manager 0x24, 0x44, 0x64) |
| 0x5288e0, 0x528b70 | text | text | 0x48 | texts of the program (app 0x694) |

**What each copy does.** *Every kind behaves as a sorted list with one entry per key: every answer, the order, first, last and count, and the rules of a red and black tree, after thousands of random steps.*

| Operation | Functions |
|---|---|
| put in, or find what is there | *0x446680, 0x447240, 0x44bae0, 0x461c50, 0x473490, 0x48e860, 0x48ed40, 0x521e00, 0x521f30, 0x522bc0* |
| the same with a guess at the place (*a wrong guess does no harm*) | *0x446920, 0x446da0, 0x473d50, 0x48e630, 0x522530* |
| value of a key, made with 0 if missing | *0x4465d0, 0x446780, 0x48e310, 0x521d20* |
| find; the end mark if missing | *0x461d50, 0x48e250, 0x48e3e0, 0x521c90, 0x5288e0* |
| first key not smaller (read) | 0x4743c0, 0x48e7d0, 0x48ecb0, 0x528b70 |
| take one out | *0x447410, 0x449310, 0x4735e0, 0x48f120, 0x48f5c0* |
| take a stretch out | *0x447120, 0x4491e0, 0x4742e0, 0x48e9f0, 0x48ee30* |
| next, the one before | *0x4477b0, 0x449830, 0x4744d0, 0x48f550, 0x523430; 0x447820, 0x462190, 0x474580, 0x5232b0, 0x523330, 0x5233b0* |

- *Letters of a font are compared with their sign: those above 127 come before all others. Names of players and of loaded groups ignore case, all other texts do not (capitals first).*
- *Wrong use stops the program: a place of another map, stepping past the end. Stepping back from the first gives the end mark. Taking out the end, and one entry more than would fit in 4 GB, are errors with a text of their own.*
- *0x446490 empties both maps and the list of a saved file and puts 0 for 0 into both. 0x446f80, which it calls, belongs to no map: it takes a stretch out of a list of numbers.*
- *Grey, white and washed-out copies are made once per picture and kind (0x44ba30); 0x44b600 deletes them all.*

## Lists, arrays, sorting
| Functions | Element | Owner |
|---|---|---|
| 0x4499b0 | number | checksum of definitions while it is worked out; emitters of a system that ends (0x524840) |
| 0x45c0f0, 0x45c300 | number or pointer | two lists of the application (0x888, 0x8a4), made and freed, never filled |
| 0x45c340, 0x45c3d0, 0x45c550 | text | part of an advertisement's record (0x5fe030) |
| 0x45c0c0, 0x45c5b0 | pointer | open dialogs (app 0x344) |
| 0x40a6b0 to 0x40aca0, 0x40ad40 | 0x18 bytes | the award screen's list; the empty array 0x40a6b0 also for tooltips and saved files |
| 0x4478a0, 0x447940, 0x447a40, 0x447b30, 0x447340, 0x447010 | wide letters | texts in Windows' own coding |
| 0x529d10 | 0x1c bytes | curves |
| 0x4225d0 to 0x422ca0 | 12 bytes | the board's drawing order (0x422480), sorted by depth |
| 0x4791f0 to 0x479420 | 20 bytes | pictures being packed into one large one (0x478df0) |
| 0x449950, 0x45c500, 0x523510, 0x523570, 0x5235d0, 0x40ac40, 0x405b70 | 16, 12, 44, 48, 36, 24, 1 bytes | room for so many elements; stops with an error when too many. 24, 36, 44 and 48 are also the nodes of the maps above |

**Texts:** 0x405f00 from letters, 0x405ed0 set, 0x40aee0 copy, 0x401ae0 free, 0x401a60 letters, 0x421e90 and 0x4498a0 join, 0x421f40 append, 0x433900 part, 0x43c890 compare, 0x445e00 find, 0x446170 append a letter so many times, 0x52af30 set to a letter so many times,
0x405980 cut out, 0x522170 replaces a part by a part of another text *or of itself* (`tools/ways_fight2.py`), 0x45c1b0 erase between two places, 0x461e00 last place of a text. *All of these do what Python's own do.* 0x528970 can put letters in for one, but its only user takes out one letter: *the carriage returns of the text file (0x527700).*

0x40ad40 moves elements of the award screen's list up, last first, to make room for a new one. The arrays of 36, 44 and 48 bytes: owner inferred from equal size and from their callers (fonts, loaded groups, resources).
