# Framework: pictures and Direct3D

Read from the code. Lines marked * were run in the emulator (`tools/framework_rules.py`); no Direct3D call was run.
What the game draws with this: [drawing.md](drawing.md). Where pictures come from: [resources.md](resources.md). The framework around it: [framework.md](framework.md).

## What the game calls
Every drawing goes through a canvas, which adds its offset, picks its colour (white unless colouring is on, 0x48) and hands over to the picture it draws on.

| Function | Draws | Callers in the game |
|---|---|---|
| 0x59f850 | part of a picture, stretched | 7 |
| 0x59f790 | whole, stretched | award screen, picture maker |
| 0x59f560, 0x59f6c0 | mirrored; mirrored and stretched | front of the lawn; shots, zombies |
| 0x59f900, 0x59f9a0 | whole or part at a place with a fraction | 7; 1 |
| 0x5a03e0 | a cell by column and row; nothing if there is none | 9 |
| 0x59fa30 | triangles | pool, trails |
| 0x59fb10, 0x59fbe0 | sets the clip (kept inside the picture); makes it smaller | 10; 6 |
| 0x59f080 | a line; only the check box without a picture, which the game does not have | none |
| 0x5a0e10, 0x5a0e90 | text broken to a width; height it needs | debug text; none |

- 0x59f560 does nothing if the part asked for is outside the picture to the right or below.
- Line cut (0x59ede0): *to the last pixel inside; 400 lines agree with our own cut.*
- Stretching without 3D (0x5b31b0): *the part of the source in proportion.* Mirrored (0x5b3330): *what is cut at the right is missing at the left of the source.* Turned (0x5b2f40): box around the four corners; the game turns by matrix, but without 3D pictures at a place with a fraction come here with the angle 0 (0x58a6b0).
- 0x567cd0 colour from one number; *0x5f6bb0 matrices, left times right;* 0x5f6c70 a point, 0x5f6ce0 three numbers, 0x5f6e30 a turn; 0x59e510 width of a letter by way of a text of one letter.
- Frame and filling by lines (0x5a1900, 0x5a1a10) end in filled rectangles.

## A picture in memory
Pixels at 0x38 (alpha, red, green, blue), or 256 colours at 0x48 with numbers at 0x4c; a fixed value after the last pixel shows writing past the end. Everything else is worked out from them and thrown away when they change:

| Field | Content | Made by |
|---|---|---|
| 0x58 | pixels in the screen's format, colour already times alpha | 0x5af690 |
| 0x5c, 0x60 | runs of equal alpha, for drawing and for adding | |
| 0x40 | texture (3D) | |
| 0x70 | DirectDraw surface | |

- 0x5ac450 changed: throws these away and counts up 0x3c. 0x5af4f0 looks for alpha: *0x51 some pixel is fully clear, 0x52 some is partly clear; without pixels it counts as clear.*
- 0x5b0360 new pixels, 0x5b0980 and 0x5b0a20 clear (to zero, so see-through).
- **Dropping the pixels (0x5b0100, for surfaces 0x573440):** once a texture or screen copy exists the pixels go; a picture marked `nobits` never keeps them. When they are needed again they are read back from the copy.
- Release of what was worked out: 0x5b01d0, 0x5b02f0 (the pixels are fetched back first), for all pictures of the program 0x5dbd30, 0x5dbdd0, made ready again 0x5dbed0. 0x573530 throws away all but the surface, the pixels too.
- 0x5a1800 copies cells and animation times, not pixels.
- 0x571f60 puts a picture on an existing surface; the only caller is F11 (picture of the screen).
- 0x5736a0 makes the first pixel's colour the clear one of a surface; its switch 0x77 is only ever cleared, so it never does.

**Cells that change by themselves (0x5a1460, 0x5a1340, 0x5a13e0, 0x5a11b0):** times per cell, total 0x3c. *Kind 2 runs forth and back without showing the ends twice: 4 cells, 6 frames 0 1 2 3 2 1. First and last time may differ.* The list may ask for it (`anim`); this game's list does not.

**JPEG:** read through the archive in pieces of 4,096 bytes (0x6366c0, 0x6365a0); a file that ends early gets an end mark and a warning. Written with quality 0 to 100 (0x633490 mixes two of twelve fixed tables in proportion):
only the web page of Shift and F11 and the finished faces of the picture maker.

**Loading an entry of the list (0x60dfe0):** shared cache (off), file, alpha file, alpha grid, look for alpha, switches, cells, drop the pixels. Animations fetch single ones by 0x60e570 and fonts by 0x60ef40: loaded on first use, but not those that came from outside.

**The list itself:** a group is loaded whole (0x60f1f0) or step by step (0x60f130 starts, each step loads one); 0x60f270 counts what of a group is still to load, without what came from outside.
0x60a8e0 lets go of a group's pictures, sounds and fonts (0x60a850 for one kind; an empty name means all), 0x60a570 and 0x60a7b0 of everything at the end. 0x60f990 puts another picture in the place of a listed one; the game uses it only to drop the title picture.
0x60b400 reads times and cells written with commas.
**Fonts (0x60e870):** three ways: a font of Windows, another font of the list (`!ref:`, a copy), or a description file; with tags one after the other added to it. 0x60a250 lets go of the font and its picture.
Description files are read word by word: 0x610490 a word is a value if it begins with a digit, a sign or a quotation mark, 0x610370 other names are looked up in capitals ([text.md](text.md)).

## Window and pointer
- 0x564c90 chooses where the program draws: main memory or the card. 0x5dc380 switches it later; no caller was found.
- The pointer can be a picture. 0x567b40 sets it, 0x567bb0 moves it (from the second thread), 0x566500 puts back what was behind it. 0x562930 blackens a surface.
- 0x5629f0 starts the 3D test if one of two switches of the program is set (0x667, 0x668), and keeps whether 3D can be used (0x38).

## Direct3D (version 7)
0x5688a0 takes DirectDraw's surface, 0x568480 sets the view to the whole canvas.
- **Start of a picture (0x568950):** no light, no depth, both sides, over by alpha, texture times colour, edges not repeated, no smoothing until asked for. Nothing is drawn while the window is minimised (0x540). 0x56d2e0: over by alpha, or added.
- **Textures:** 0x568220 and 0x568350 know four formats: 8888, 4444, 565, 8 bits with colours; 0x568b80 makes one. A large picture is several textures in a grid; 0x56a750 gives the one for a place, with the shares of it, cut at its edge.
- **Triangles across several textures:** 0x56b580 cuts one at the edges of a texture (its share 0 to 1, not the screen): left, top, right, bottom with 0x5c8330 and 0x5c8410; each edge (0x5c8d20, 0x5c9260) gives 0, 1 or 2 corners, new ones in proportion.

**The five tests** (0x571ad0) draw a picture in tiles of 64 (0x56ecf0, 0x56eb10; texture 4444: 0x56e850) on plain blocks (0x56e4f0), for the clip test on stripes, read the screen back (0x5707e0) and compare. Only a wrong colour is an error; an uneven one or a wrong clip is a notice:
- *0x56eda0 distance = sum of the squares of the three differences; more than 768 is a wrong pixel, so one colour may be off by 27.*
- 0x56ee30 counts wrong pixels against one colour and notes whether all are alike, 0x56ef00 against stripes of black and white one pixel wide.
- *0x5c84f0 is for screens of 32 bits, 0x5c86a0 for 16;* 24 bits end the test with an error.
- Screens of 565 come back with the low bits empty: *white red is f8, white green fc.*

## Shared cache (switched off, see [framework.md](framework.md))
0x59dc90 writes size, colours, pixels, cells and switches of a picture, 0x59d9b0 reads them. A block is announced to the second program with 0x612bf0, given back with 0x612780; 0x6128b0 names the files a copy depends on, for a picture all with the same beginning, with or without `_`.

## Unknown
What the drawing looks like on a card that fails one of the tests; whether any player's screen still uses 16 bits. The colour formats and the Direct3D states were read, not run.
