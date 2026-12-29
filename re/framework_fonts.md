# Framework: fonts, text on a canvas, picture files

Read from the code. Lines marked * were run in the emulator (`tools/pixel_rules.py`, `tools/ways_fight2.py`) on small examples of our own and on files of the user's archive, of which only counts are kept.
Loading by the list: [resources.md](resources.md), [framework_drawing.md](framework_drawing.md). Marks and boxes of the game's texts: [text.md](text.md). Pixels: [framework_pixels.md](framework_pixels.md).

## The description file of a font
A font has layers; each has a picture with letters, and all are drawn for every letter. The file is a row of commands ending in `;`, words in any case (0x5a2c20, read once by 0x5a70e0). The archive has 20 such files with 23 layers.
They use 13 commands: `Define`, `CreateLayer`, `SetDefaultPointSize` and ten of the `LayerSet...` below. *All 20 load without an error; 3,080 letter widths and 323 pairs agree with our own reading of the files.*

| Command | Sets |
|---|---|
| `Define` | a name for a text or list; *it may be given again. A name never stands for a single number: 0x611070 reads the word itself, so `LayerSetHeight` with a name is an error* |
| `CreateHorzSpanRectList` | *a list of rectangles side by side, from a first one and widths* |
| `SetDefaultPointSize`, `SetCharMap` | size of the font; letters that are shown as another |
| `CreateLayer`, `CreateLayerFrom` | new layer, empty or a copy |
| `LayerRequireTags`, `LayerExcludeTags`, `LayerPointRange`, `LayerSetPointSize` | when a layer is used, the size it was drawn for |
| `LayerSetImage`, `LayerSetImageMap` | picture beside the file; rectangle of each letter, which must lie in the picture |
| `LayerSetCharWidths`, `LayerSetCharOffsets`, `LayerSetKerningPairs`, `LayerSetSpacing` | step, shift, correction for two letters, extra step |
| `LayerSetAscent`, `LayerSetAscentPadding`, `LayerSetHeight`, `LayerSetLineSpacingOffset`, `LayerSetOffset` | heights and place |
| `LayerSetColorMult`, `LayerSetColorAdd`, `LayerSetDrawMode` | colour x factor + addition, at most 255; 0 over or 1 added, else as the canvas |
| `LayerSetBaseOrder`, `LayerSetCharOrders` | what lies above |
| `LayerSetExInfo`, `LayerSetAlphaCorrection` | *two lists of texts, equally long*, kept; a switch handed on with each letter |

- Colours are four shares from 0 to 1 or one number (0x5a29f0). *Five shares are taken without a word; three run into the library's check for a wrong place in a list, which ends the program, without the box below.* A layer is found by its name in capitals (0x5a2880).
- An error (unknown command, wrong count or kind of values, lists of unequal length) shows a box with file and line (0x5a26b0) and ends the reading: *the font then counts as not loaded.*
  *Also errors: a layer made twice, a picture that is missing, a picture list for a layer without a picture, letters of more than one sign, a draw mode other than 0 or 1.* The code also has a message for a name that was not defined, but nothing ever switches it on.
- A freshly loaded letter picture is reduced to 256 colours if it has no more.
- Older form (0x5a7250, font record 0x5a7d20): one picture with all letters in a row and a text file with the width of the blank, the ascent, then letter and width. Capitals that are missing are taken from small letters and the other way round. Only for list entries with `image`; the archive's list has none.

## Layers in use (0x5a7f10)
Chosen anew when the point size (0x5aa300), the scale (0x5aa320) or a tag (0x5aa380, 0x5aa430, asked by 0x5aa5d0) changes, at the next use (0x5aa720): size within the range, all required tags there, none that is excluded.
*A layer whose range or tag does not fit is left out; an upper end of -1 is none; upper and lower case of a tag are the same.* At another size or scale the letter picture is stretched once and kept. Height and ascent are the largest of the layers in use. No font of this game's list has tags.

## Width and drawing
- **Step of a letter (0x5a9460):** per layer its width, and after another letter also spacing and pair correction; the widest layer counts. A text (0x5a93e0) is the sum; *all letters of a file in a row agree for the 20 files.* Letters shown as another: 0x5a9340.
- With a scale the parts are rounded one by one; the spacing is not scaled.
- **Drawing (0x5a97b0):** at most 4,096 letters times layers, the rest is left out. First everything is sorted into 256 heights (order of the layer + of the letter + 128), then drawn: *all letters of the lower layer first, then those of the upper; a negative order puts a layer below.* The y given is the base line.
- One table for all fonts, so drawing holds a lock.
- Life and copies: 0x5a7970, 0x5a7aa0, 0x5a7bf0 (shares the description), 0x5a7e70, 0x5aa280; description 0x5a2200, 0x5a2410; a defined value as text 0x5aa6a0. 0x5aa750 and 0x5ab190 are for the shared cache, which is off.

## Text on a canvas
- **0x5a0470 one line:** *left, 0 middle, 1 right; gives the width.* `^RRGGBB^` changes the colour, `^oldclr^` goes back, `^^` is the sign itself. *The colour stays changed after the end of the line; a code that is cut off ends the text there.* Switch 0x4a of the canvas turns codes off.
- **0x5a08f0 broken to a width:** *at the last blank that fits, else in the middle of the word; blanks at the break are dropped; a line may be exactly as wide as the box.* Gives the height.
  *The largest width it reports is that of the line with the letter that no longer fitted, after a line end even the box + 1: too large as a measure.* Lines outside the clip are not drawn.
- Canvas: 0x59e760, 0x59e6c0, 0x59e5c0, 0x59e8f0, 0x59e9b0 make, copy and keep its state.
- 0x59eb80 rectangle, *nothing with alpha 0.* 0x59ec40 frame: *covers one pixel more than asked in width and height; over the edge only the visible sides.*
- 0x59f180 picture, 0x59f2c0 part: ***nothing at all if the part reaches past the picture's right or lower edge.*** With a scale other than 1 it is stretched.
- 0x59fd40 box from nine parts: *corners a third of the picture, edges and middle repeated, not stretched.*

## Fonts of Windows
0x5baf70 (0x5baea0, 0x5baf20): height from points at 96 dots an inch, or the screen's; bold is weight 700. Width 0x5bb150, copy 0x5bb090.
0x5bb210 writes on a surface directly. For a picture in memory it writes once on white and once on black and works out alpha from the difference. Shadow: black, one pixel right and down.
Used by the framework's own buttons, dialogs and input lines when no font is given, and by the board for debug text.

## Picture files (chosen by 0x6370e0)
| Kind | Reader | Limits |
|---|---|---|
| png | 0x6320f0 | everything becomes 32 bits. *1,717 small files of the archive (7 of its 8 kinds; the 4 grey ones are larger) equal to our own reading. Interlaced ones come out wrong: 12 of 391 pixels right;* the archive has none |
| tga | 0x632340 | *only 32 bits with the top line first; others refused. Packed ones, or with remarks in the head, are taken and come out wrong.* None in the archive |
| gif | 0x632590 | *first picture only, its place in the frame is dropped; the clear colour becomes 0. All 8 files of the archive equal to our reading. Own small files: both signs, palette of the file or the picture, remarks and other blocks right; no picture before the end, or one without a size, gives nothing.* ***Two faults:*** *a picture in four passes with 2 to 4 rows loses one, because an empty pass is not skipped (0x632590 +cb2); that row is written past the picture's end; if the code table is full and not begun anew, everything after it is wrong (+b46).* None of the archive's files is like that |
| jpg | 0x636770 | grey or colour, always solid. *33 files have the size they state;* 12 of them compared once with Windows' own reader: at most 3 off |
| jp2, j2k | 0x636cd0 | needs `j2k-codec.dll` from the current folder (0x636b50), which the game does not bring along: not available |

- Writers: 0x636360 png (32 bits), for the picture of the screen (F11) and the info page. 0x633640 jpg, quality 40 for finished faces, 80 for the info page. *Up to 50 the colours are stored at half size, above in full; a smooth picture comes back within 9 at 40, within 3 at 80.*
- Errors: a damaged png or jpg gives no picture (jpg: 0x633450 jumps out); the next kind is tried only if the name has no ending.

## Unknown
Rounding of scaled letters was not compared; whether the game ever scales a font by itself. The writing of Windows fonts was only read.
