# Drawing pictures without 3D, to the pixel

Read from the code; lines and entries marked `*` were also run in the emulator on made-up pictures and compared pixel by
pixel with the rules below (`python tools/blit_rules.py`, about 45 s). Nothing here was seen in the running game. What the
functions are for stands in [framework_pixels.md](framework_pixels.md); mirrored and stretched (0x599d00) and smooth
lines in [framework_textures.md](framework_textures.md).

## Which way is taken
| Function | Ways |
|---|---|
| 0x57bf40 over | "changing often", mixing, plain copy, or DirectDraw |
| 0x5824e0 over, mirrored | mixing only, from the right end of each row leftwards |
| 0x5865c0, 0x588420 added, and mirrored | one way |
| 0x596790 stretched | nearest pixel, smoothed, DirectDraw, or 3D |
| 0x58a850 turned on a surface | own way, 0x5b34d0 if the ground must stay in memory, or 3D |
| 0x5b34d0 turned in memory | one way |

- Each has its blocks twice for 16 and 32 bits, twice for pixels and colours by number, and again for white and coloured. *Pixels and numbers never differ.*
- None of the four straight ones cuts: place and part must fit, the caller sees to that. *Stretched and turned ones cut to the given rectangle on each side.*
- **DirectDraw** gets it if the source lies on a surface, the colour is white, nothing is half clear and it is drawn over: switch 0x1000000 (wait), with clear pixels also 0x8000 (key colour). *A locked ground is let go before and locked again after. 0x57bf40 copies by itself if only the source is in the card's memory (0x76); 0x596790 does not look at that.* 0x596790 does this only when asked for "fast", and first makes a surface for the source if it has none (0x573890).
- 0x58a850 goes to memory if the ground has half clear pixels or its switch 0x79, clear ones without 0x77, or if the interface's byte 0x38 is set. *Checked for half clear: same picture as 0x5b34d0, surface untouched.*
- 0x596790 smoothed: 0x5b7b80 fills a picture of the visible size, which is then drawn by slot 9 with colour and mode. *Same as doing the two steps one after the other.*

## The switch 0x731cca
- 0x562600 sets it with every surface: 1 if the mask of blue is smaller than that of green, and that smaller than that of red. So it means "red on top"; it only chooses faster blocks.
- Only 0x57bf40 ("changing often") and 0x58a850 ask for it. The other fast blocks ask for the green mask alone (7e0, 3e0), which is safe, as their source is already in the screen's layout.

## The sums
All divisions cut; `>>` drops bits. d = ground, a = alpha of the source, k = the bits of one colour in the layout.
**s** = colour x (a + 1) >> 8, cut to the layout's bits: worked out once and kept (0x5af690). **c** = colour of the whole x its alpha / 255, **a'** = a x its alpha / 255.

| Case | Per colour |
|---|---|
| Over, white * | a = 255: s; a = 0: left out; else (d x (256 - a) >> 8) + s |
| the same in 565 and 555 * | (d x ((256 - a) >> 3) >> 5) + s |
| Over, coloured * | (d x (256 - a') + s x c) >> 8; solid and colour's alpha 255: s x c >> 8 |
| the same in 565 and 555, all three c alike * | (d x ((256 - a') >> 3) + s x (c >> 3)) >> 5 |
| Changing often, 565 and 555, red on top * | d + ((s8 - d) x (a >> 3) >> 5), s8 = colour cut to the bits, not times alpha |
| Changing often, 32 bits, red on top * | d + ((colour - d) x a >> 8), red and blue in one number: a blue below the ground's takes 1 from red |
| Changing often, other layouts * | (colour x a / 256 + d x (256 - a) + 1/2) >> 8: the only sum that rounds |
| Added, white * | table[d + s]; coloured: table[d + (s x c >> 8)]; the table stops at the largest value |
| Stretched to the nearest * | as over and added, but always by 256ths: no short sums for 565 and 555 |

- "Changing often" = the source's byte 0x53, with white, and a source not on a surface.
- **Runs:** over and added go by the kept run lists. The first pixel decides for the run: clear ones are skipped, solid ones copied, black ones skipped when adding.
- **Unused bits:** white and over in 32 bits leaves the source's alpha in the upper byte, every other way a 0. Skipped pixels keep theirs. Bits that belong to no colour (555, 444) become 0. *
- The place when stretching: start and step in 65,536ths, cut to whole numbers; step = visible source / visible target. *

### How exact *
Largest distance from the exact mixture, in steps of the layout, 1,600 random pixels each:

| | 32 bits | 565 | 555 | 444 |
|---|---|---|---|---|
| Over, white | 1.8 | 3.0 | 2.3 | 1.8 |
| Changing often | 1.7 | 2.5 | 1.8 | 1.1 |
| Over, grey 160 with alpha 90 | 1.7 | 2.5 | 1.8 | 1.2 |
| Added, white | 1.0 | 1.0 | 1.0 | 0.9 |

- **Solid white is not always white:** changing often gives fefefe in 32 bits (blue first: fdfdfd), 30 of 31 in 565 and 555, 14 of 15 in 444. In grey 254 instead of white: fdfdfd, 30 of 31, 14 of 15. *
- So in 16 bits a picture gets darker by a step as soon as it is coloured at all, even by 254.

## Turned: 0x5b34d0 and 0x58a850 *
- **Box:** the four corners turned about the point (sums kept as short floats), cut to the clip by 0x5bd0d0, which gives the common part of two rectangles, or all 0; left and top are then cut to whole pixels, the width likewise. The turn is against the clock for a positive angle.
- **Place:** for each row the start is worked out anew, in 65,536ths; then cosine and sine are added per pixel, cut to whole 65,536ths.
- **Weights:** the fraction is made odd (lowest bit set), so no pixel ever counts whole. Alpha x weight >> 16 for each of the four; their sum A is at most 254.
- **Edges are lost:** where the source runs along a row, only places from 1.0 up to about size - 1.5 count; across it, from 0 to size - 1. *At angle 0 an 8 x 8 picture keeps columns 1 to 6 and rows 0 to 6.* Running backwards the limits are 0.5 and size - 2.5 along the width, 0 and size - 2.5 along the height.
- The sum of colour x alpha x weight is not rounded; it is cut to 8 bits, or to the layout's bits.

| | On a surface (0x58a850) | In memory (0x5b34d0) |
|---|---|---|
| Over | (d x (256 - A) >> 8) + sum | A = 0: left out; A over 250: solid; else mixed with the ground's alpha: N = 256 - ((256 - A) x (256 - ground's alpha) >> 8), colour = ((256 - A) x (d x its alpha >> 8) + sum) / N, new alpha N - 1 |
| 565, 555, white, red on top | (d x ((256 - A) >> 3) >> 5) + sum | - |
| Coloured | weights x colour's alpha >> 8, sum x (colour + 1) >> 8 | the same |
| Added | table[d + (sum x c >> 8)], white is no case of its own | the program's table of 512 at +0x11d; the ground's alpha stays |

- **Solid does not stay solid on a surface:** A is 254 at most and there is no limit like the 250 in memory. *White turned by nothing gives fdfdfd on black; 16 bits hide it.*
- **Slip in 0x5b34d0:** the first row of a part is found with top x width *of the part*, not of the picture. *A part that starts below row 0 and is narrower than its picture shows the wrong pixels.* 0x58a850 uses the picture's width and is right.
- Uneven: coloured, on a surface blue is cut to 8 bits before the colour is applied, red and green after; in memory only red is cut after. *One step of difference at most.*
- **Four blocks of 0x58a850 can never run:** they ask for 32 bits inside the part for 16 and the other way round (0x58c135, 0x58d61d, 0x590bc7, 0x592269; 6,679 bytes).

## What was run
Six layouts (32 bits, 565, 555, 444, and 565 and 32 bits with blue first), white, grey, coloured, solid and half clear colours; pictures with solid, black, clear and half clear runs, up to 600 long; pixels and numbers. No pixel differs from the rules.

| Function | Bytes run | Rest |
|---|---|---|
| 0x57bf40 | 25,948 of 26,001 | leaving when a lock or a picture is missing; the question whether a source "changing often" lies on a surface |
| 0x5824e0 | 16,598 of 16,608 | leaving |
| 0x5865c0, 0x588420 | 7,741 of 7,761; 7,719 of 7,739 | leaving |
| 0x5b34d0 | 18,029 of 18,089 | twelve jumps past a row that lies outside |
| 0x58a850 | 42,003 of 48,945 | the four dead blocks, the hand-over to 3D (79), jumps past a row |
| 0x596790 | 13,513 of 13,670 | 3D (53), handing on to memory (45), a fast stretch no input leads to (34), leaving |

Unknown: whether the game itself ever draws into these on a machine with 3D; how the layouts with blue first look on a real card.
