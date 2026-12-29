# Maps, lists and arrays of the framework

The compiler made one copy of each operation per record type; about 1,000 functions between 0x55d240 and 0x642ec0 are such copies. `tools/containers.py` gives every one its role by the shape of its code
(same instructions, constants and call targets left out): one copy per shape was read, the others follow. The copies marked * were run against plain Python (`tools/container_rules.py`, 22 trees, 8 arrays, 5 lists: all as expected).
The game's own copies are in [containers.md](containers.md). Text = 0x1c bytes, wide text the same size.

## Layout
| Kind | Head | Record |
|---|---|---|
| array | +0x0c first, +0x10 behind the last, +0x14 end of the room | one after the other |
| list | +0x14 ring node, +0x18 number | node: next, previous, record at 8 |
| map, set | +0x18 ring node, +0x1c number | node: left, above, right, record at 0xc (at 0x10 when it holds a double), then black, then "is the ring node" |

- +0x00 of each holds a small block that points back: iterators (block, place) are checked with it, and a wrong one ends the program (0x6a05b2). Checked at every use, so this library build is slow but strict.
- *An array out of room takes half as much again: 1, 2, 3, 4, 6, 9, 13, 19, 28, 42, 63 records.* Taking out never gives room back.
- *Trees are red-black: root black, no two red in a row, the same number of black ones on every way down. Adding a key that is there changes nothing and returns the old place.*
- *Text keys go by bytes (capital letters first), 0x61f9e0 without case; one-letter keys are signed, so letters from 0x80 on come before all others.*

## Maps
Flag = place of the "ring node" mark in the node; it tells copies apart.

*All 24 copies of "take out" and all 20 of "put in at a place" were run on random trees of up to 60 records and compared with a sorted list after each of 5,618 steps: order, links, colours, equal heights, first, last and count are right in every one, and "take out" answers with the record that follows* (`tools/tree_rules.py`). The first word of an iterator stays 0; nothing checks which map it belongs to.

| Owner | Key | Value | Record | Flag | Add | Take out | Find |
|---|---|---|---|---|---|---|---|
| app 0x324 dialogs | number | dialog | 8 | 0x15 | 0x5e2540* | 0x616560* | 0x5e27c0* |
| app 0x46c all pictures; DDInterface 0xcf0; D3DInterface 0x40 | picture | none | 4 | 0x11 | 0x5bcbf0* | 0x5bc3d0* | 0x5e2b30* |
| app 0x48c shared pictures | two texts: name, kind | picture, users | 0x40 | 0x4d | 0x5e2c10* | 0x5e2e30* | with 0x5f3480 |
| app 0x694 texts of the program | text | wide text | 0x38 | 0x45 | 0x5e3520* | 0x5ee820* | |
| app 0x6b4 switches | text | yes or no | 0x20 | 0x2d | 0x5e3750* | 0x5bd320* | 0x5e3970* |
| app 0x6f4 broken numbers | text | double | 0x28 | 0x39 | 0x5e3a50* | 0x5ef2d0* | 0x5e3c70* (whole numbers) |
| app 0x714 lists of texts | text | array of texts | 0x34 | 0x41 | 0x614470* | 0x5efa80* | |
| XML element, attributes | text | text | 0x38 | 0x45 | 0x5bdbe0* | | 0x614350*, or add with 0x6140e0 |
| resources, groups (0x104) | text without case | list of resources | 0x38 | 0x45 | 0x61f9e0* | 0x624690* | or add with 0x615ef0 |
| resources, by name (0x24, 0x44, 0x64) | text | resource | 0x20 | 0x2d | 0x615cf0 | 0x623df0 | 0x615e50 |
| names of loaded groups (resources 0x04) | text without case | none | 0x1c | 0x29 | | 0x61e950 | 0x615600 |
| letter of a font (0x18) | letter | extra distance | 8 | 0x15 | 0x5bd8e0* | 0x5c5b00* | |
| font layer 0x70 | letter | place, size, distances | 0x44 | 0x51 | 0x5bded0 | 0x5c6560 | 0x5be0f0 |
| font data 0x98 | letter | letter drawn instead | 2 | 0xf | 0x5be1d0* | 0x5c6c60* | 0x5be3f0* |
| font data 0xd4; description files 0x68 | text | element or layer | 0x20 | 0x2d | 0x5be640* | 0x5bd320* | 0x5e3970* |
| font in use 0x10 | letter | place in the sheet | 0x14 | 0x21 | | 0x5c7450 | |
| archive 0x20 | text | file: archive, name, date, place, length | 0x4c | 0x59 | 0x641200* | 0x642440* | 0x641420* |
| BASS 0x04 | number | open music | 0x34 | 0x41 | in the game's part | 0x62fd30 | |
| FMOD 0x04 (never used) | number | open music | 0x30 | 0x41 | 0x6304d0* | 0x631620* | 0x6306f0* |
| windows moved out of the way (0x7e4f34) | window | its place | 0x14 | 0x21 | 0x5ec130* | 0x5f03e0* | 0x5e3e70* |
| debug screen: memory by width of picture | number | two sums | 0xc | 0x19 | 0x5ec970* | 0x5f1100* | |
| old demo files to delete | number | none | 4 | 0x11 | 0x5e52b0* | 0x5bc3d0* | |
| picture page (Shift+F11) | bytes, **largest first, the same number more than once** | picture | 8 | 0x15 | 0x5e8b10* | | |
| time table of measured parts | letters | times | 0x30 | 0x41 | 0x614b40* | 0x622a50* | 0x614dd0* |
| crash report: functions, segments | two numbers | text; number and text | 0x24, 0x28 | 0x31, 0x35 | 0x61d0a0*, 0x61d8b0* | 0x621480*, 0x621e90* | or add with 0x614690, 0x614880 |
| shared cache 0x2c | handle | entry | 8 | 0x15 | 0x616340* | 0x616560* | 0x616b00* |
| memory not given back (switched off) | address | who asked for it | 0x114 | 0x121 | | 0x6156b0 | |

The shared-picture map also holds the kind: the same name with another kind is another picture.

## Lists
| Owner | Record | Add last | Take out | Empty |
|---|---|---|---|---|
| widget container 0x04, its widgets | widget | with 0x55e4c0 | 0x55d2c0* | 0x55f7b0* |
| widget manager 0xc8, modal ones | 0x14: widget and what had the focus | 0x55d4c0* | last one 0x5bd060* | |
| input field 0xe0, further fonts to measure with; app 0x520, widgets to delete | 8 | 0x5e33e0* | | 0x55f7b0* |
| drawing state of a Graphics (0x5c) | 0x4c, whole state | 0x5bcff0* | last one 0x5bd060* | |
| app 0x344 dialogs from bottom to top | dialog | | 0x5e28a0 | |
| app 0x380 stored window messages | 0x1c | 0x5e2ac0* | 0x5e5f10* | 0x6250a0* |
| XML element, attributes in the file's order | place in the map | 0x614400* | | 0x55f7b0* |
| font data 0xb8 layers; font 0x38 layers in use | whole layer | 0x5c1300; 0x5c1ab0 | 0x5c9bd0 | 0x5c48b0; 0x5beaf0 |
| advertisements | entry | 0x61a130 | 0x615040, 0x615370 | 0x615120, 0x615450 |

## Arrays
| Record | Used for | Add last | Insert | Take out | Set the number |
|---|---|---|---|---|---|
| 1 | bytes of a Buffer (0x04) | 0x63cf50* | 0x63d020*, 0x63d110; a whole stretch 0x63d8b0 | 0x61ce00* | |
| 2 | letters given back to a text file | 0x613fb0*, 0x6178d0 | 0x61c480 | last one 0x614080*, 0x61c3e0* | 0x6177b0* |
| 4 | numbers: lists in resources, frame times, fonts | 0x55d5c0*, 0x5bd240* | 0x55e9e0*, 0x5bfaf0* | 0x55d6a0*, 0x61bb10* | 0x5bef90* |
| 8 | widgets drawn on top; doubles | 0x616200* | 0x61bde0* | 0x55faa0*, 0x61be80* | 0x55e640* |
| 12 | pieces of a texture | | 0x5c2140 | 0x5bf1e0* | 0x5bf0b0* |
| 16 | colours of a widget | 0x55dc30* | 0x55dcf0* | 0x55eb80* | 0x55ea80* |
| 0x1c | lines of a list, tags of a font | with the game's | | 0x55e2e0, 0x55e350 | |

"Range" functions copy, fill or make several records at once; 0x5c8950 and its 17 twins ask for the memory and refuses numbers that do not fit.

## Around them
- `FunctionEnd` and `FunctionCatch` are pieces of the function before them, split off by the compiler's error handling; their note says of which.
- `Std_...`: streams, number output and language settings of the C++ library. Only the debug pages, crash report and error texts use them; named by their place in the virtual tables, not read further.
- `Text_...`: parts of text functions (find, replace, append, between wide and narrow letters).
- Two that are no containers: 0x5bd0d0 common part of two rectangles (doubles), all 0 if there is none; 0x561dc0 tells whether the 3D test left neither of its two error texts; only then 3D counts as recommended (0x5e0e70).

Unknown: exact field order of advertisement entries and of the crash report's segment record (feature off, resp. needs a map file).
