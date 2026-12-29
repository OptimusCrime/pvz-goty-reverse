# Framework: pixels by software and by Direct3D

Read from the code. Lines marked * were run in the emulator and compared with our own sums (`tools/pixel_rules.py`, `tools/ways_fight2.py`: random pictures, surfaces of our own in place of the card's). No call of DirectDraw or Direct3D was run.
Overview, picture fields, tests of the card: [framework_drawing.md](framework_drawing.md). Triangles filled by software: [drawing.md](drawing.md). Fonts and files: [framework_fonts.md](framework_fonts.md).

## Who draws
The table of the picture drawn **on** decides. The game's screen is a surface picture; pictures the game paints itself (filters, atlas, almanac cards, picture maker) go the same way or by memory:

| Ground | Way |
|---|---|
| the screen with 3D | Direct3D, 0x56d360 to 0x56e240 |
| surface without see-through pixels, no 3D | straight onto the surface, 16 or 32 bits; every other copy of the picture is then dropped |
| anything else | the memory functions 0x5ac4d0 to 0x5bad50 |

Asked for by 0x573920 (rectangle), 0x5766a0 and 0x57ae20 (line), 0x58a260 and 0x58a5e0 (picture, mirrored), 0x58a6b0 (place with a fraction), 0x58a850 (turned), 0x596790 and 0x599d00 (stretched, mirrored), 0x59ce30 (matrix), 0x59cfa0 (triangles).

## On a picture in memory
| Function | Does |
|---|---|
| 0x5b2e70 | mode 0 goes to 0x5b1950 (over), mode 1 to 0x5b0a90 (added) |
| 0x5b1950 over | *right within 4 of 255, on solid and see-through ground (compared where the result has alpha 32 or more), with a colour or without.* Solid white on a ground with alpha becomes fefefe |
| 0x5b0a90 added | *ground + colour x alpha / 256, at most 255; the ground's alpha stays* |
| 0x5b07a0 rectangle | *solid: writes the colour; else over, within 2. The mode is ignored: added gives the same* |
| 0x5ad9c0 line | level and upright ones are rectangles; else 0x5ac4d0 over, 0x5ad1d0 added: *both ends included, 200 lines equal to the usual stepping* |
| 0x5af300 smooth line | 0x5adbb0 shares each step between two pixels, *within 2 of the exact share*; **added draws nothing** (0x57ae10 is empty) |
| 0x5baad0 line with a cover value per pixel | *a cover of 0 does not move on in the ground: the rest slides left (255 0 128 0 0 255 255 255 fills five pixels in a row).* The surface version 0x59d140 moves on. No caller was found |
| 0x5ba5f0 stretched | "fast" 0x5ba380: *nearest pixel, nothing at all unless the colour is white; the mode is ignored.* Else 0x5b7b80: *smaller = mean of the area, larger = mix of four with corner on corner, within 3; colour and mode are ignored. From a picture reduced to 256 colours exactly the same as from its 32 bits* |
| 0x5b34d0 turned | *mix of four, within 4; loses the first and last column and the last row at angle 0: 12 x 12 becomes 10 x 11.* Wrong pixels for some parts of a sheet, see [framework_blits.md](framework_blits.md) |
| 0x5ba8b0 matrix (0x5ba690) | two triangles around the middle, half a pixel up and left: *turned by quarters, mirrored, doubled right to the pixel* |
| 0x5baca0 triangles (0x5ba960) | corner colours count as soon as one is not 0; *a corner of 0 is then see-through* |
| mirrored, mirrored and stretched | *nothing: the two places in the table hold empty functions, 0x5a1ab0 and 0x5a1a90* |

- ***The colour of the whole counts twice in a software triangle with corner colours:*** three white corners and a green of 128 give 62, without corner colours 127. With 3D a corner of 0 means the colour of the whole instead (0x56bd90).
- 0x5af960 and 0x5afd40 store for each pixel how many alike follow in its row (clear, half clear, solid; black or not), *at most 255*. 0x5b04f0 makes the pixels anew from colours and numbers, the screen copy or the textures.
- 0x5bad50 to at most 256 colours (0x5bbce0): *256 are kept exactly, 257 refused; the picture then stays as it was.*
- Life: 0x5abdc0, 0x5abe60, 0x5ac3a0, 0x5ac2b0; 0x5abed0 copies all that was worked out as well.

## On a surface
- 0x571ff0 makes one: only without half clear pixels. For clear ones a key colour is chosen that no solid pixel has. 0x5733b0 lets go, 0x57b190 reads it back to pixels, all solid. 0x571e60 counts locks. 0x571bd0, 0x571c80, 0x571d00 begin and end.
- 0x57bf40 over, 0x5865c0 added, 0x5824e0 and 0x588420 the same mirrored. *Off from the exact mixture by at most 1.8 steps in 32 bits, 3.0 in 565 (white, over).* Two surfaces, a white colour and nothing half clear are left to DirectDraw.
- 0x573a10, 0x575500 lines over and added (*both equal our stepping in 16 and 32 bits, in all directions; colours, solid or half clear, within 2 of 255 in 32 bits and within 11 in 16; nothing with the picture's switch 0x75*), 0x57b530, 0x57ba90 rectangles.
- **Not alike on both ways:** 0x576960 draws smooth lines on surfaces, but what 0x57ae20 hands to memory gets the plain line; mirrored and stretched (0x599d00) always takes the nearest pixel.
- 0x58a6b0 without 3D turns by the angle 0 (0x58a850). So the game does reach the turning code: through pictures at a place with a fraction (0x59f900, 0x59f9a0). *They lose their edge: 8 x 8 white pixels at a whole place leave 6 x 7, half a pixel further 7 x 7.*
- 0x596790 stretched: *here colour and adding do count, smooth or fast.* Every block for each colour format: [framework_blits.md](framework_blits.md); 0x599d00 and 0x576960: [framework_textures.md](framework_textures.md).

## With Direct3D
| Function | Does |
|---|---|
| 0x56d360, 0x56a940 | picture as its grid of textures, corners half a pixel up and left; with a matrix set 0x56b740, which cuts only if a corner is outside |
| 0x56d440, 0x56d540, 0x56d630, 0x56d6d0 | mirrored; stretched (smoothed unless "fast"); turned about a point; any matrix (the game's own call) |
| 0x56d940, 0x56dbb0, 0x56df70 | line as a strip of three corners, the third half a pixel past the end; rectangle; polygon |
| 0x56e240, 0x56bd90 | triangles, 100 at a time when the picture is one texture, else cut texture by texture |
| 0x56b070, 0x56b480, 0x56ae90 | cut at left, top, right, bottom; draw what is left of three corners or more; a new corner in proportion |
| 0x56a870 | smoothing on or off |

- **Textures (0x56cbb0, 0x569710):** *8888 exact; 4444 and 565 keep the upper bits. If the picture ends inside, the last column is doubled* and the last row too. There and back: 0x568c90, 0x568e30 (8888), 0x568ef0, 0x569100 (4444), 0x569200, 0x569400 (565), 0x5694f0, 0x5695b0 (colours by number, not run).
- **Back from textures (0x56ccf0),** only if nothing changed since: *8888 whole; from 4444 the alpha comes back as 255, so it is lost, colours up to 15 lower; from 565 up to 7.*
- **Size (0x569a10):** next power of two up to the card's limit, at most 1,024; if more than 64 would be empty, a smaller one and several textures. *Side 65: 128; 300: 256; 400: 128; 500: 512; 600: 64.* Flag 1: always the next power; flag 2: always 64.
- **Start (0x568590, 0x568030):** reads the card's limits. A card that states none gets 64. Slip: a smallest height under 1 sets the smallest width instead.
- 0x567f30 keeps a failed call as text, also in the registry (`Test3D`, `RuntimeError`); the next picture then turns 3D off. End: 0x56d020 one picture, 0x56d110 all, 0x568170.

## Setting up the screen
- 0x562b40 returns 0 or the step that failed: 1 clipper, 2 DirectDraw, 3 surfaces, 4 full screen, 5 display mode, 6 colour depth, 7 Direct3D (as text 0x5623e0; cause 0x562510). Only 16 and 32 bits are taken (0x562600).
- Full screen: a front and one back surface. With 3D and a desktop of another shape the desktop's size is kept, with bars left and right. Refresh rate: under 60 counts as 60, over 100 as 100.
- Window of another size than the canvas: 0x564a00 halves the picture up to three times and then goes to the window's size.
- **Each picture (0x565400):** ends the 3D scene; full screen: copy, bars, pointer, swap; window: copy. When it is to wait for the beam it waits up to 200 ms and copies the upper and lower half apart; after three failures it simply waits for the end of the picture.
- Pointer 0x566780, 0x566f60: 64 x 64, what was behind it is saved and put back, overlaps mended without flicker.
- 0x561ea0 and 0x562250 begin and end, 0x5650c0 lets go of all surfaces; 0x564f20, 0x564fa0, 0x5621e0 the set of pictures.

## Test of the card
0x571ad0: the kept result counts (0x56f200, 0x56f500) if version 2, both memory limits and the card are the same; else 0x56f8a0 looks at memory (too little: error, little: notice), age of the driver and the list of cards (0x56f680), then five pictures of plain blocks:

| Test | Draws | Must give |
|---|---|---|
| 0x570a00, 0x570c90 alpha | half red over blue | 7f007f |
| 0x570d60, 0x570ff0 added | 404040 on 404040 | 808080 |
| 0x5710c0, 0x571350 added with alpha | half 808080 on 404040 | 808080 |
| 0x571420, 0x5716f0 colour | red with a half clear colour over blue | 7f007f |
| 0x5717c0, 0x5719ac cut | stripes from (-2, -2) | stripes |

A wrong colour is an error: no 3D. Uneven colour or a wrong cut is only a notice. 0x56e5e0 fills the texture, 0x570660 stops a test at a failed call, 0x56f040, 0x56f160, 0x5704f0 begin and end.

## Unknown
What real cards made of all this: nothing here was seen on a screen.
