# From a picture in the game to the screen

Read from the code. Lines marked * were run in the emulator (`tools/animation_rules.py`). What an animation draws: [animation.md](animation.md); particles: [particles.md](particles.md).

## Two ways
Everything is drawn on an 800 x 600 canvas. With 3D acceleration (0x5e0e00 asks) triangles go to Direct3D (0x56e240, 0x56d6d0); without, the program fills them itself, pixel by pixel. The game code makes the same triangles for both.
Canvas: 0x08, 0x0c offset, 0x20 clip rectangle, 0x30 colour with switch 0x48, 0x44 mode (0 over, 1 added), 0x4b smoothing: the framework turns it on with 3D only (0x54f1e0), the board and nearly every screen then turn it on always (0x59eb60).

## Batches of triangles
A batch has one picture [0], room for 256 triangles (three corners of x, y, u, v, colour each), their count at 0x3c04 and the mode at 0x3c08. It is drawn (0x44a8a0) when it is full or the picture or mode changes, and before anything that hangs on a track. An atlas therefore makes a whole animation one batch.
- *One picture cell (0x44a9c0): four corners by a matrix, moved by half a pixel up and left, u and v as shares of the picture. Two triangles.*
- Cut off at the clip rectangle: left, right, top, bottom in turn, up to seven corners. *Place, u and v of the new corners lie in proportion on the edge (40 triangles compared with our own cut);* the colour too. With 3D and the whole screen as clip nothing is cut here.
- Before a picture is first drawn, invisible pixels at its edges get the average colour of their visible neighbours *in the rows above and below; the ones directly left and right do not count* (0x5210d0, 0x520f20), alpha stays 0. Otherwise smoothing would draw dark rims.

## Atlas (0x4785d0)
Made once per animation when it is first loaded, unless the kind says no. Takes pictures of one cell and at most 254 x 254; room for 64, not checked. *A small picture with several cells is not taken, yet its frames lose it (place number 0); a larger one stays a picture of its own.*
1. *Sorted, tall ones first, then wide ones.*
2. Width: root of the area together, at least the widest + 2, next power of two, at most 2,048.
3. *The first at (1, 1), each other at the first free place to the right of an earlier one, else below one, at least two pixels between. Height the next power of two* (6 to 64 pictures of random sizes).
4. *The frames' picture pointers are replaced by place numbers from 1.* Every value up to 1,000 is taken as such a number.

## Matrices
3x3, place in the last column. Multiply 0x5212b0, inverse 0x521180, from angle and scales 0x5209c0. Pictures without an animation:

| Function | Draws |
|---|---|
| 0x520960 | a cell as it is |
| 0x520ca0, 0x520bc0 | a cell scaled, from its corner; about its middle |
| 0x520d90, 0x520e60 | the whole picture scaled, from its corner; about its middle |
| 0x5200f0 | one fixed picture stretched to a size |
| 0x520a40 | a cell by any matrix; 0x520bc0 and 0x520ca0 end here |

## Colours and filters
- *Flashing (0x5213c0): grey 55 + 200 x |half - n mod period| / half, at most 255.* Used for whatever blinks to be noticed.
- *Two colours added and cut off at 255 (0x521420); multiplied, a x b / 255 without the rest (0x5214f0).* One value alone: 0x5214c0.
- Filtered pictures (0x44ba30) are made on first use and kept, one per picture and kind:

| Kind | Effect |
|---|---|
| 0 | *lightness x 1.8, colour strength x 0.2:* washed out |
| 1 | *lightness x 1.2, strength x 0.3:* less colourful |
| 2 | white, alpha as before (0x44b880): the overlay of an animation |

*Each pixel goes to hue, strength and lightness (0x44b270) and back (0x44b470); too bright values are cut off at 255. 126 pixels agree with our own sum within 1.*

## Water of the pool (0x4712b0)
Without 3D a still picture at (34, 278), one for day and one for night. With 3D three layers on a net of 15 x 5 fields:
1. the water itself from (35, 279), its texture places moved by sums of slow sine waves (rounds of 44 to 900 updates over all three layers, 0.002 to 0.04 of the picture); the edge of the net stands still;
2. shading in the same way;
3. patches of light from (45, 288): alpha 48 at night, by day 192 on the left half and 128 on the right, *32 at the left, right and top edge but not at the bottom*.

The light is a 128 x 64 picture worked out anew (0x471170): one 256 x 256 noise picture is read at two places that drift against each other, the mean shows only from 128 up and is strongest at 160.

## Triangles without 3D (0x63f110)
Each triangle is cut at the clip (0x63f050), then one of 62 functions is chosen from the table 0x731db0: number = 16 + 32 x format + options. Registered by 0x51ee30. *Which option leads to which function, and what it does, was run for ten of the combinations in 8888 and 888:*

| Option | Set when |
|---|---|
| 8 alpha | the picture has transparent parts, or smoothing is on |
| 4 corners | a corner's colour value is not 0 (a single quad: never) |
| 2 whole | the colour of the whole is not white |
| 1 smooth | mixes four neighbouring pixels |

| Options | 8888 | 888 | 565 | 555 |
|---|---|---|---|---|
| 0 | 4b4720 | 4b4720 | 4dd0c0 | 508740 |
| 1 | 49d560 | 49d560 | 4ddb20 | 5091a0 |
| 2 | 49e800 | 4b5120 | 4dee70 | 50a4f0 |
| 3 | 49f770 | 4b6ab0 | 4e09f0 | 50b2a0 |
| 4 | 4a0fe0 | 4b9760 | 4e3800 | 50c970 |
| 5 | 4a27b0 | 4bc230 | 4e64b0 | 50df80 |
| 6 | 4a49c0 | 4c01b0 | 4ea600 | 510050 |
| 7 | 4a6290 | 4c2ee0 | 4ed520 | 511740 |
| 8 | 4a8590 | 4c7090 | 4f18c0 | 513850 |
| 9 | 4a93f0 | 4c88d0 | 4f32d0 | 514550 |
| 10 | 4aaa50 | 4cb1b0 | 4f5d70 | 515a40 |
| 11 | 4ab970 | 4ccb70 | 4f7940 | 5167e0 |
| 12 | 4ad190 | 4cf820 | 4fa790 | 517ed0 |
| 13 | 4ae9a0 | 4d2370 | 4fd470 | 519520 |
| 14 | 4b0b70 | 4d6210 | 501510 | 51b5b0 |
| 15 | 4b2490 | 4d8fa0 | 5044c0 | 51ccc0 |

- 1, 3, 5 and 7 are never chosen: smoothing sets alpha as well.
- Adding is a global switch (0x731c86), not an option. In 888 and 565 it leads to a second function, called by the first. **In 8888 and 555 functions 2 to 15 return at once when it is set: nothing is drawn.** So with a screen of 15 bits and no 3D, flashes and other added light are missing. 8888 is no screen format (0x59cfa0).
- *Function 0 (and by the code 1) does not look at the switch: an opaque picture in plain white is copied, not added, when there is no 3D.*
- **Corners with a colour of the whole (6, 7, 14, 15): the colour counts twice**, once written into the corners before filling, once for each pixel. A triangle cut into a fan hands its first corner on, so that one gets darker with each part.
- *In 888, half-transparent pixels are mixed or added as expected. In 8888 adding leaves the ground unchanged.*

## Not known
Direct3D calls were only read as far as the hand-over. Water and the hand-over of batches were not run. Names of the options in the original.
