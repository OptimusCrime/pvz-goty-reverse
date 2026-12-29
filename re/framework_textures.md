# Framework: textures, mirrored and smoothed drawing by format, 256 colours, small helpers

Read from the code. Lines marked * were run in the emulator (`tools/texture_rules.py`) and compared with the rule as stated here; surfaces, textures and the card were stand-ins of our own, no call of DirectDraw or Direct3D was run.
Overview: [framework_drawing.md](framework_drawing.md), [framework_pixels.md](framework_pixels.md). Fonts: [framework_fonts.md](framework_fonts.md).

## The texture record (picture 0x40, 0x4c bytes)
| Field | Content |
|---|---|
| 0x0c, 0x10 | pieces of 12 bytes: texture, width, height; row by row |
| 0x18 | palette of the card, only with format 8 |
| 0x1c, 0x20 | size of the picture when the pieces were made |
| 0x24, 0x28 | pieces across, down |
| 0x2c, 0x30 | size of a full piece (64 at first) |
| 0x34 | the picture's change count (its 0x3c) when it was last copied |
| 0x38 | bytes in textures: 4, 2 or 1 for each pixel, 1,024 for a palette |
| 0x3c, 0x40 | picture size in full pieces, with a fraction |
| 0x44, 0x48 | format (0 = none), switches of the picture (its 0x44) |

Made 0x569c40, let go 0x569d00 and 0x569d70.

**Pieces (0x569ea0, size 0x569a10):** *640 sizes under four limits agree with this:*
- Side of a full piece: next power of two; if more than 64 of it would stay empty, halved until the rest of the side is 64 or more, or itself a power of two. At most the card's limit and 1,024, at least its smallest.
- The last column, last row and the corner take the next power of two of what is left. If the card limits how narrow a texture may be, the short side is doubled until it fits.
- Switch 1 (`minsubdivide` in the list): always the next power of two, so fewer and larger pieces. Switch 2: always 64 x 64; no word of the list sets it.
- *800 x 600: 4 x 10 pieces of 256 x 64, the last 32 x 32, 1.01 times the pixels of the picture; with switch 1 one texture of 1,024 x 1,024, 2.18 times. 65 x 65: 128 x 128, 3.88 times. 400 x 300: 4 x 2 of 128 x 256. 300 x 100: 256 x 128 and 64 x 128.*

**Format (0x56a270),** in this order; 0x731314 says what the card takes (1, 2, 4, 8). *All 384 mixes of card, switches and picture agree:*
1. 1 = 8888. 4 = 565 instead if the picture has neither clear nor half clear pixels, the card takes it and switch 8 (`a8r8g8b8`) is not set. So solid pictures lose their low bits unless the list says otherwise.
2. 8 = colours by number, if the picture has them and the card takes them; red and blue are swapped for the palette. If the palette cannot be made, 8 is switched off for the whole program.
3. Still 1, and switch 4 (`a4r4g4b4`) is set and the card takes it, or the card does not take 8888: 2 = 4444.

8 is only left in 0x731314 if the card reports a further ability (0x568590, bit 0x80 of its texture abilities; by the header files of Direct3D: alpha in palettes).

**When it is made anew (0x56a6e0, before each use):** size, change count and switches are compared.
- *Nothing differs: nothing happens. Only the change count: all pieces are copied again, whole, into the same textures. Size, format or switches: everything let go, new pieces.*
- A texture that cannot be made sets the format to 0: the next use tries again.
- *Slip: if only the colours of a picture by number change, a new palette is made and kept, but no texture gets it and the old one is not given back; 1,024 bytes are counted once more.* So the new colours would not be seen.

At the start (0x568590) 0x568450 collects the formats of the card, 0x568560 keeps its first depth format (not "the devices"); a depth buffer is described with it but never made.

## Mirrored and stretched on a surface (0x599d00)
16 blocks: 16 or 32 bits a pixel, white or with a colour, over or added, source as pixels or by number. *All 16 run, 160 pictures in five layouts (32 bits, 565, 555, 444, 565 with blue first), 20,440 pixels, all as below. Not run: the branch to Direct3D, and the exits for nothing left after the clip and for a surface that cannot be locked.* The call for "smooth" is ignored.
- **Which pixel:** steps in 1/65,536, cut: source width x 65,536 / drawn width. Drawing starts at the right end with the left end of the source and goes left; what is cut off on the right is missing on the left of the source.
- **Source in the screen's format first (0x5af690):** each colour x (alpha + 1) / 256, cut to the bits of the format; alpha stays in the top byte. a is that alpha, or a x the colour's alpha / 255.

| Way | Each colour, always cut, never rounded |
|---|---|
| over, white | ground x (256 - a) / 256 + source |
| over, coloured | (ground x (256 - a) + source x colour x colour's alpha / 255) / 256 |
| added, white | ground + source, held at the top by a table |
| added, coloured | ground + source x colour x colour's alpha / 255 / 256, held the same way |

- Alpha 0 leaves the ground alone. Added asks the pixel's alpha only, not the colour's.
- *Against the exact sum: at most 2.1 of 255 with 32 bits, 1.8 steps of the format with 16 bits; always too dark, as every division cuts.*
- *With 32 bits and white the source's alpha ends up in the unused top byte of the screen.*

## Smoothed line on a surface (0x576960)
Eight ways through (four formats, solid or half clear), each for flat and steep lines. *All run: 388 lines between quarter points in the same five layouts, every pixel as below; only the exit for a surface that cannot be locked was not run.*
- Colour first: value x mask / 256, cut: *white becomes fe in 32 bits, 30 of 31 and 62 of 63 in 565.*
- Ends are cut to whole points, the slope comes from the uncut ones. Drawn downwards. Along the longer side, one step at a time: the pixel gets 255 - share, the next one below (steep: the next one in the direction of travel) the share. The first and last point get one pixel only.
- Share at the start: distance from the whole point across **times** down, so 0 as soon as one of the two is whole.
- With alpha: share x (alpha + 1) / 256.

| Format, told by the mask of green | Mix |
|---|---|
| 32 bits | (colour x s + ground x (256 - s)) / 256 |
| 555 (3e0) and 565 (7e0) | both shares cut to 32 steps, each product cut by itself, then added |
| any other 16 bits | as 32 bits, for each mask |

- *White on black starts with fd in 32 bits, 1d 3c 1d in 565; white over white makes it darker: down to fe, and 1c 3b 1c in 565.*
- Odd cases. No caller was found for the smoothed line (table place 6, looked for in all functions of game and framework), so the game should never show them:
  - *Both ends inside the same pixel (but not level or upright): the loop counts down from 0 and does not end; it writes on past the picture.* The memory version 0x5adbb0 has the same loop (read).
  - *A line whose uncut ends rise while the cut ones are level: one to two rows too low (1 5.5 to 10 5.25: rows 6 and 7).*
  - *Steep lines to the left: from the last column the left half of the pair is missing; ending between 0 and 1 a pixel appears in the last column of the row above.*
- "Added" is an empty function (0x57ae10).

## To 256 colours (0x5bbce0)
*Nothing is rounded or merged: every different value of 32 bits gets the next number in order of first appearance; the 257th ends it with "no".* 32 of 32 pictures agree. Alpha counts, so clear pixels of different colour are different colours. A sorted list is only for finding them again. 0x59d110 is the same for surface pictures and drops the surface.

## Small helpers
| Function | Does |
|---|---|
| 0x5699a0, 0x5699d0, 0x56f000 | *next power of two; is it one; highest bit set (0 for 0)* |
| 0x56abe0, 0x56ac60, 0x56aca0, 0x56ad50, 0x56add0 | list of corners (32 bytes each) for cutting: *100 inside the record, then twice the room from the heap*; copy, let go, room, add, assign |
| 0x56ae30, 0x56d4e0, 0x56e310 | *a number of a corner: 0 x, 1 y, 2 z, 3 u, 4 v, else 0*; picture at a place with a fraction (a shift as matrix, always smoothed); end of the picture, empties the kept error text |
| 0x56e360, 0x56e3a0, 0x56e3d0, 0x56e420, 0x56e440, 0x56e4b0, 0x56e580 | small picture of the card test: pixels 0x04, width 0x08, height 0x0c; upright stripes one pixel wide, black first |
| 0x56f130, 0x571aa0, 0x5704c0, 0x570610, 0x570630 | tester: delete, both memory limits (0xb0, 0xb4), formats of the card, keep a text as error (answer no) or as notice (yes) |
| 0x570455, 0x570483, 0x570c4e, 0x570fae, 0x57130e, 0x5716ae, 0x571973 | a failed call inside a test: end the picture (not in the first), keep the text as error. The thrown error: 0x561e20, 0x561e60, 0x570760 |
| 0x5bc250, 0x5bc350 | is `d3d8.dll` there, and which card and driver does it name |
| 0x561e80, 0x568140, 0x5621b0, 0x5625e0, 0x5650a0 | lock given back; delete; picture of the screen (0xce8); forget a picture's texture |
| 0x567c90, 0x567d40, 0x567d90, 0x567dd0, 0x567e40, 0x567e70, 0x567ed0 | colour: black; from a number with alpha beside it; from three numbers; from a list of three; to a number; equal; not equal |
| 0x571c50, 0x571d80, 0x573890, 0x5733b0, 0x57b150, 0x571de0, 0x571e20, 0x571f00 | surface picture: delete, first values, surface (made when asked for), let go (pixels fetched first if nothing else has them), changed; is it the screen with 3D; lock given back when the last user is done |
| 0x573410, 0x573600, 0x573630, 0x573660, 0x5738c0, 0x57b0e0, 0x57b100 | make again; drop what was worked out (not while 0x74 is set); drop it all; memory of the card or not (0x76); triangle fan, 3D only; look for alpha, only without a surface; new empty picture |
| 0x59e3c0, 0x59e400, 0x59e430, 0x59e480, 0x59e4a0, 0x59e4c0, 0x59e4e0, 0x59e500, 0x59e5a0, 0x567e10, 0x567e20 | font: ascent 0x04, its padding 0x08, height 0x0c, extra line 0x10; below the line = height - ascent, line = height + extra; the bare font has width 0. 0x567e10 gives the first field of any record |
| 0x59e730, 0x59e8c0, 0x59e970, 0x59ea30, 0x59ea50, 0x59ea70, 0x59eaa0, 0x59eac0, 0x59eae0, 0x59eb00, 0x59eb20, 0x59eb40, 0x59eb60 | canvas: delete, back to the state kept last, read and set font 0x40, colour 0x30, mode 0x44, colouring 0x48, fast 0x49, smoothing 0x4b |
| 0x59ec10, 0x59edb0, 0x59fbb0, 0x59fc60, 0x59fac0 | filling, frame, clip, smaller clip from a rectangle; clip = whole picture |
| 0x59f130, 0x59fc90, 0x59fcc0, 0x59fd00, 0x5a03a0, 0x5a0890 | text if there is a font; shift; scale about a point (the shift is added to it); box from a whole picture; cell by number, row by row; piece of a text, at most to a given end |
| 0x5a1030, 0x5a1090, 0x5a10c0, 0x5a1250, 0x5a12c0, 0x5a12e0, 0x5a1a00, 0x5a1a80, 0x5a1aa0 | picture: one cell; copy takes size, cells and times, **not the name**; width 0x24, height 0x28; line, triangle fan and turned are empty here. Screen format, all 0: 0x5a0f60, 0x5a0fe0, 0x5a1010 |
| 0x5abe30, 0x5af640, 0x5af670, 0x5b0260, 0x5b0280, 0x5b02b0, 0x5b0490, 0x5b2ee0 | memory picture: delete; state clear and half clear by hand; 0x53; drop texture, and the rest; make again (numbers, pixels dropped); new empty; at a place with a fraction = turned by 0 |
| 0x5baea0, 0x5baf20, 0x5baef0, 0x5bb120, 0x5bbc90, 0x5a7a70, 0x5a9780, 0x5aa240, 0x5aa340, 0x5aa360 | Windows font for the only program or a given one, delete, copy; font of letters: delete, width without a neighbour, text, point size in use 0x18, of the description 0x94 |

**A shared picture (0x5bbf80, 0x5bbfb0, 0x5bc000, 0x5bc030, 0x5bc080, 0x5bc0a0, 0x5bc130, 0x5bc170, 0x5bc1b0, 0x5bc1e0, 0x5bc200, 0x5bc230):** counted entry 0x00 (count at its 0x04), or a picture of its own 0x04, 0x08 whether that is deleted with it. The own one comes first. When a count reaches 0 only a flag of the program is set (0x4ac): the picture goes later. Copying (0x5bbfb0) takes both without owning; assigning (0x5bc130) takes the shared one only.

**Layers of a font (0x5a1b30, 0x5a1d90, 0x5a7000):** 0x04 kept texts, 0x24 name, 0x40 and 0x58 required and forbidden tags, 0x70 letters, 0x90 factor (white), 0xa0 addition (0), 0xb0 picture, 0xbc a text the loader gives with it (**not** taken over by `CreateLayerFrom`), 0xd8 mode (-1 = the canvas), 0xdc shift, 0xe4 spacing, 0xe8 and 0xec point range (-1 = any), 0xf0 point size, 0xf4 ascent, 0xf8 its padding, 0xfc height, 0x100 height from the letters, 0x104 line, 0x108 order (a new layer: above all before it), 0x10c alpha correction (on).
- A letter not yet known is entered empty when asked for (0x5a1fe0): width 0, no picture. Letter: 0x5a1ac0, 0x5a2150, 0x5a21d0; maps let go: 0x5a1d20, 0x5a2330, 0x5a23a0, 0x5a7770.
- The description is counted (0x8c; 0x5a2630, 0x5a2650) and deleted with its last font (0x5a2300).
- A layer in use (0x5a76f0, 0x5a7740, 0x5a77d0, 0x5a7890): layer 0x04, picture 0x08, 0x0c whether it is its own, stretched one; a copy of the font then copies that picture too.

## Unknown
Which formats and limits real cards report. What a card does with a surface of any other layout than the five tried.
