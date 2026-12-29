# Small functions: sums, texts, lists, records and one-liners

Read from the code. Lines marked * were run in the emulator over a range of inputs and agree with the rule given here (`tools/small_rules.py`).
Lists, maps and pools and their owners: [containers.md](containers.md). "Stops" means the runtime's check for wrong use (0x6a05b2), which ends the program.

## Sums and geometry
| Function | Rule |
|---|---|
| 0x40aff0 | *nearest whole number, halves away from 0* |
| 0x471b80 | *next whole number below* (floor), not a rest: the caller subtracts it itself (animation frame 0x47ad40, drawing 0x56bd90 and 0x59f2c0) |
| 0x40b020, 0x46e860 | *distance of two points; length of a pair* |
| 0x476ed0 | *pair made one long; (0, 0) stays (0, 0)* |
| 0x422d30, 0x436e20, 0x46e890 | *sine; cosine; angle, first number up, second across* |
| 0x474710 | *same when closer than 0.000001* |
| 0x520010 | *random decimal between two numbers* |
| 0x4203d0 | *overlap of two rectangles across: smaller right end less larger left end, below 0 the gap* |
| 0x4019f0, 0x4980b0 | *point in x, y, w, h: left and top edge count, right and bottom do not.* The second is the seed bank's own place |
| 0x521bd0 | *point in four corners, all edges count; the corners must go clockwise on screen, the other way round nothing is inside* |
| 0x45ca20 | *day number for the shop: days since 1 January 2000 by the PC's local date.* *In the year 2000 itself one more, so its last day and the next share a number* |
| 0x4019c0, 0x4019e0, 0x4058a0, 0x401a20, 0x407280, 0x44b260 | set, clear, copy a rectangle; set two whole numbers; set or clear two decimals |

## Conditions of the game
| Function | Rule |
|---|---|
| 0x41fe40 | *the seed bank is wider by 0 up to 6 packets, then 60, 76, 112, from 10 on 153* |
| 0x4981b0 | *packets before the first empty place (type -1)*; only the belt asks (0x426902) |
| 0x414480 | *the hit is marked as a plant and given back, except type 11 outside mode 43: nothing* |
| 0x42b7c0 | *any hole in the field of modes 20 and 24: 9 columns of 6 bytes, rows 0 to 4, from challenge 0x14* |
| 0x43ecc0 | *between two rounds: modes 1 to 15, application state 2 (before play), challenge 0x6c above 0* |
| 0x52cd50 | *a plant with a garden number (0x13c not -1) whose wish is 1, water* |
| 0x52fd60 | *first potted plant with place 2, the wheelbarrow, or nothing* |
| 0x45b4e0 | *48 less the trophies of the pages 0, 1 and 3; with all records at 10 nothing is missing, at 5 five (modes 6 to 10)* |
| 0x47c680 | *whether the range of a named track is the one playing* |
| 0x47b9d0 | *whether the machine (type 12) stands on its second wheel in the frame after the present one:* it ends in particle effect 64, otherwise 63 |
| 0x44c810 | *a button may be used: 0x20 shown, 0x22 not off, 0x105 not hidden* |
| 0x4594e0, 0x459520 | *animation of a number, nothing if its place has a newer owner;* the second frees it |
| 0x406eb0, 0x407010 | attachment of a number: draws it; gives it back only if something hangs on it (0x300) |
| 0x4534a0, 0x4534c0 | the player asked to close (app 0x954); player number 0x334 is set. Without application or player: no |

**Three pointers at 0x725970** (name of the state, "stop?", 0x334) have stand-ins, 0x51f800 and 0x51f830 (a fixed name, no, no). WinMain puts in 0x45b9c0, 0x4534a0 and 0x4534c0.
Loading an animation (0x47b660) asks "stop?" when it loads ahead and gives up then. When it loads because the animation is needed it calls 0x4534c0 **and drops the answer**; the first pointer is never read. So player 0x334 has no effect.

## Texts (0x1c bytes)
| Do | Functions |
|---|---|
| compare | *equal 0x45c4c0, with plain letters 0x43c7e0; **not** equal 0x52b8b0, 0x470f10; order 0x45c5f0, 0x43c900; before 0x48e4a0;* empty 0x445df0 |
| make | *so many of one letter 0x52af00; the first n letters 0x460360;* empty 0x4058c0 |
| change | *to a length, filled up with a letter 0x446220 or with zeros 0x446250; one letter more 0x460390; letters more 0x421fe0;* whole other text 0x405880, 0x421880 |
| look | length 0x405940, 0x433960, 0x405eb0 (plain letters); *letter at a place 0x45c730*, 0x463e30: the place behind the last is allowed, further on stops; *last place of a letter 0x461c40; first within n letters 0x445ef0* |
| places | first 0x45c650, end 0x45c700, distance 0x45c2d0 |
| inside | set the length 0x401a70, copy and move with a check of the room 0x401a30, 0x405950, swap two letters 0x447a30, free 0x48e460; 0x498410 frees one at 0x10 of a record (app 0x9f8) |
| wide letters | the same with two bytes a letter: 0x446570 free, 0x4465a0 set, 0x446860 to its short form, 0x447be0 letters, 0x447bf0 length, 0x447bd0 one letter, 0x447ae0, 0x447b00, 0x447c20, 0x447c40 copy and move, 0x447a00, 0x447a20 room |

## Maps: node = left, parent, right, key, value, colour, head mark
| Node | Key and value from | Colour, mark | Serves | Functions |
|---|---|---|---|---|
| 0x18 | 0x0c number, 0x10 number | 0x14, 0x15 | saved files, picture numbers (0x7e3ef4), three maps of changed pictures (0x732640, 0x20 each, one per way of changing) | make 0x4465c0, 0x44bad0; free 0x446ce0, 0x44b5b0, a branch 0x44bc70; new head 0x4476e0, 0x44bef0; new node 0x447200, 0x447770; last 0x4479e0; mark 0x523150. For 0x7e3ef4 alone: empty 0x48e3a0, free 0x48e490, first key not smaller 0x48e7d0 |
| 0x24 | 0x0c letter, 0x10 rectangle | 0x20, 0x21 | fonts | one step on 0x523140; key and value 0x522b90; mark 0x522bb0; colour 0x523170; last 0x5234a0; first 0x5234c0 |
| 0x2c | 0x0c text | 0x28, 0x29 | names of loaded groups (a set) | one step on 0x522160; mark 0x522730; colour 0x522eb0; last 0x5234f0 |
| 0x30 | 0x0c text, 0x28 number or pointer | 0x2c, 0x2d | numbers of the properties file (app 0x6d4), resources by name. A third one at 0x7e2d38 is made at the start and never used | make 0x48e240, 0x48e4d0; one step on 0x523130; free 0x48e540, 0x47cf50; new head 0x48f460; key and value 0x48e580; mark 0x522930; colour 0x523010; last 0x48f990; first 0x523280 |
| 0x48 | 0x10 number, 0x18 forty bytes | 0x40, 0x41 | open music | key and value 0x461de0; mark 0x461ea0; colour 0x462090; last 0x462210 |
| 0x48 | 0x0c text, 0x28 text | 0x44, 0x45 | attributes in XML and of resources, texts of fonts | make 0x449080, 0x4492c0; one step on 0x449820; free 0x449160; empty 0x449620; new head 0x449650; mark 0x449300; colour 0x4496b0; last 0x449790; first 0x4497b0 |
| 0x64c0 | 0x10 name, then the record | | players (list + 4) | free 0x4742a0; empty 0x471df0 (also sets the next numbers to 1); free the two texts of an entry 0x472cd0 |

*Last and first node are the outermost to the right and left below a node.* The map itself: 0x18 head node, 0x1c count (0x45c270). Addresses in a node: 0x04 0x528c00, 0x08 0x4491c0, 0x0c 0x522740; its parent 0x522b80; the head 0x522ec0 and in it the top node 0x523160 and the last 0x523070.
Keys: 0x446d20 numbers without sign, 0x446f70 with, 0x522520 letters.
Places in them are owner and node: first 0x4491d0, 0x521f20, value 0x48e2e0 (from 0x0c), 0x4739f0 (from 0x10); *same 0x449690, not same 0x522140, places of two different maps stop.*

## Lists and arrays
| Element | Owner | Functions |
|---|---|---|
| number or pointer, node 12 | two lists of the application (0x888, 0x8a4) that are made and freed and never filled | new head 0x45c280, free 0x45c150 |
| two numbers, node 16 | the order of the attributes in an XML element (0xb4, 0xd0) | make 0x449090, new head 0x4491a0 |
| text, node 0x24 | part of the record of an advertisement (0x5fe030); the game shows none | at the end 0x45c180, before a place 0x45c2a0, new text 0x45c490 |
| text, 28 bytes | lines of lists, tool tips, tags of fonts, arrays in the properties | *0x5295d0 count, 0x5296e0 room, 0x5295f0 element;* 0x529630 one more, 0x529730 and 0x529920 put in between (room grows by half), 0x529c60 room, 0x529d70 fill, 0x529e60 and 0x529cc0 copy, 0x529f80 move up from the end, 0x529cf0 set all, 0x529890, 0x529e10, 0x529900, 0x529850 free |
| colour, 16 bytes | widgets, lists | *0x433950 count, 0x433930 element* |
| 24 bytes | award screen | fill with one 0x40a880, 0x40ad00; copy 0x40abe0, 0x40adb0, over old ones 0x40ac10 |

Lists: 0x14 head node, 0x18 count; first 0x521df0, end 0x5220c0, next 0x522110, 0x5220d0 (gives the old place), value 0x522b30. Arrays: 0x0c start, 0x10 end, 0x14 end of the room; places 0x5298e0, 0x529710, 0x529be0, 0x529c10; free 0x446830, 0x522700.
**One-liners kept from templates.** Numbers: copy 0x40ae00, 0x40ae20, 0x45c4a0; set to 0 0x45c4b0, 0x45c690; read 0x529e50; same 0x40ae10, 0x45c620; not 0 0x45c640. Pass an argument on: 0x4058e0, 0x4058f0, 0x407270, 0x529d60. Free a block: 0x40a8a0, 0x447110, by its field 0x40a7a0.
Places: make 0x522b60, their owner 0x40adf0, distance 0x45c470, the piece that ties them to the owner 0x5298c0. Replace every match in a text: 0x521c80. Jumps to "room for n": 0x40abd0, 0x4492f0, 0x462180, 0x523270, 0x5232a0, 0x5234e0; to freeing: 0x449940, 0x4906e0.

## Records, pools, files
- **Pools:** 0x4219a0, 0x421a50, 0x421b30, 0x421c10, 0x421cf0, 0x421d90 (board), 0x407140, 0x47c720 (effects) empty the pool, free its block and clear the header; 0x449c60 does it for trails and frees the header too. 0x5219e0 gives the blocks of all pools for small pieces back at the end of the program.
- **Start values** of records read from files: *0x4794c0 frame of a track, eight decimals -10000 ("as before"); 0x479500 track, 0x479520 animation (12 pictures a second), 0x523d30 field of an emitter, 0x523db0 particle file: all 0; 0x529ff0, 0x52a020 trail: 2 places at least, distance 1.* 0x479490 makes an empty frame on the stack.
- **Others:** *0x43d010 what the pointer holds: 80 x 80, hidden, no row, order 400000;* 0x4781b0 empty atlas (64 places); 0x44a860 empty batch (768 corners); 0x51f580, 0x51f660 records of a picture and of any resource; 0x447ff0 XML element (four texts, two maps, two lists); 0x5201b0 one of 4,096 letters waiting to be drawn (0x7aacc8, 0x38 bytes); 0x453e30 frees one of the ten secret words (app 0x9b0 to 0x9d4), 0x52ad40 enters its letters.
- **Animations and particles:** 0x4799b0 loads if needed and starts; 0x479970 frees with its tracks; 0x47b4f0, 0x47b510 read and set the other picture of a track; 0x4594b0 adds particles; 0x526ae0 draws the emitters of a system in turn.
- **Files:** reader 0x445f40, 0x445fa0 (file 0x04, bytes 0x08, own bytes 0x14), its error 0x445f10, 0x445f30, 0x445fe0; writer 0x447c70, 0x447cc0, *room doubled until it fits 0x447d00*; 0x446280 ends saving. 0x460510 reads n bytes from the archive or a file.

## Screens and widgets
| Function | What |
|---|---|
| 0x401b10 | a press with a number of clicks counts as a plain press |
| 0x40a1b0, 0x532ef0, 0x44bf30, 0x45c760, 0x45c770, 0x44bf40 | jump to the framework: taken off, put on, mouse up, down, move, end of a button |
| 0x40baf0, 0x402500, 0x491b40, 0x535f90, 0x523660, 0x433970 | empty listeners and functions; 0x523660 is what is left of the log. 0x433980: every letter is allowed |
| 0x40bad0, 0x43d3c0, 0x453a10, 0x471c70, 0x499180, 0x51f620, 0x51f640 | end an object and free it if asked |
| 0x437880 | keys go on to the dialog of the button; the bytes behind it are a second function, the button's end |
| 0x44c9d0, 0x44ca40 | text of the program put on a button; a pair set to 0, 0 |
| 0x45d500, 0x49afa0 | sound of a pressed button; in the shop not for the arrows (101, 102) |
| 0x49b050, 0x49a620 | button 100 ends the shop with result 1000; Dave says a line (time 0x1a0, 0x1a4) |
| 0x462b60, 0x52b590, 0x5365b0 | wanted height: that of the options picture; the plain dialog's and 190 (players) or 40 (continue, name, terms) more |
| 0x456790, 0x458290 | close the almanac (dialog 3) if open; dialog 11 goes when the browser has opened |
| 0x45bb90, 0x457370, 0x457390, 0x456940 | samples only with sound on; always no; developer keys; error of the resources |
| 0x52b8f0, 0x523630 | potted plant at 0.7 of its size; message box, over the window if there is one |

## Error paths (pieces of the function before them)
- **Loading a group of resources** (27 pieces, 0x480c0f to 0x48e0e7, one for each loader from 0x47cfa0 to 0x48bec0): any error counts as "not loaded".
- **Texts that grow** 0x405c43, 0x447915: too little memory for the generous size, so the exact size is tried; 0x405cd3, 0x4479ad: that failed too, the text is emptied and the error goes on.
- **New nodes and arrays** 0x40aa17, 0x45c3b0, 0x4744b1, 0x48f533, 0x522ff8, 0x523113, 0x529aa5, 0x529b58, 0x529dd9, 0x529f38: what was made is freed, the error goes on. 0x529aa5 and 0x529b58 also hold the ordinary way of 0x529920 when there is room.
- **Player files** 0x4700cb, 0x4703fe ([user_file.md](user_file.md)); 0x472634, 0x472656: the list is emptied, and the file is deleted if it came from the disk. Errors of the library: 0x405af0 to 0x405b50, 0x40ae30, 0x40af70, 0x40afc0, 0x40afd0, 0x447ac0; 0x405f80 makes each element of an array.

## Unknown
0x45b550 and 0x45b570 ask the licence client: left alone. 0x4541a0 jumps to 0x6389c0 (registration, left alone), 0x458580 to 0x63b5f0 ([framework_base.md](framework_base.md)). Who calls the button's 0x44ca40 was not found.
