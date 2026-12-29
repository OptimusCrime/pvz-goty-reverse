# Libraries built into the program: libpng, zlib, libjpeg, Ogg and Vorbis

Read from the code; what is marked * was run in the emulator (`tools/library_rules.py`, on data made by Python and by the tool itself). 662 functions, 293 KB, 0x646140-0x68ea67, and two at 0x637a60.
The public name of each function stands in the notes column of `functions.csv`. Names were matched by the order inside each object file, error texts and numbers, tables, record sizes and calls: every object file fits without a gap or a function too many.
No source and no compiled copy of the libraries was at hand; what is said about their usual releases is from knowledge of them.

## Versions
| Library | Version | Certain | Inferred |
|---|---|---|---|
| zlib | **1.1.3** (1998) | version text, passed by libpng and by the unpacker 0x637c10 and compared on its first letter; both copyright lines; record of 0x38 bytes | - |
| libpng | **1.0.5** (1999) | version text, compared with the caller's (0x650dd0, 0x648740); knows none of the later parts (iTXt, sPLT, iCCP) | - |
| libjpeg | **6b**, 27 March 1998 | version text; number 62 with records of 0x1b0 (reading) and 0x168 bytes (writing) checked in 0x652d80 and 0x6538d0; 124 messages at 0x6ea580 | - |
| Vorbis | **Tremor**, the decoder with whole numbers; no version text | 64-bit products, 32-bit window and cosine tables, packets as chains of counted buffers, output shifted by 9 bits and cut to 16 (0x647e80) | the main line, not the low-memory branch (it keeps the books unpacked). Between about 2002 and early 2008: size checks added to the later security fixes are missing (below) |
| Ogg | the page reader that comes with Tremor, 50 functions, reading only | buffers with use counts (0x65c8d0 on), pages read byte by byte across them | same age as Tremor |

**Built** without optimisation, with stack guards. Functions nobody calls were dropped by the linker, so an absent function says nothing about the options.
Equal bodies were merged: one empty function 0x677070 stands for six or more, 0x653a40 destroys readers and writers, 0x66e8a0 is also libjpeg's release, 0x67bfa0 (gives 0) is also a coefficient step.

## Object files
Start of each file, number of functions, in brackets how many no case of the tool ran.

| Part | Files |
|---|---|
| zlib, packing | deflate 0x658750 13 (2); trees 0x66b490 19 (3); adler32 0x66e630 1; zutil 0x66e870 2 |
| zlib, unpacking | crc32 0x637a60 1; uncompr 0x637c10 1; inflate 0x65a600 5; infblock 0x66e8c0 4; inftrees 0x6830e0 4; infutil 0x683b70 1; infcodes 0x683d50 3; inffast 0x68add0 1 |
| libpng, shared | pngget 0x648020 1; pngset 0x6524f0 15 (6); png 0x6534d0 9; pngtrans 0x656810 7 (4); pngerror 0x657ec0 8 (3); pngmem 0x6628f0 6 |
| libpng, reading | pngrtran 0x6493a0 18 (10); pngread 0x650dd0 7; pngrio 0x6537e0 3 (1); pngrutil 0x664510 28 (10) |
| libpng, writing | pngwrite 0x648150 9 (1); pngwio 0x65e7c0 5 (2); pngwutil 0x65e920 31 (17); pngwtran 0x662a60 5 (4) |
| libjpeg, shared | jcomapi 0x658180 4; jerror 0x658460 6 (1); jmemmgr 0x669120 15 (5); jutils 0x66b270 5 (1); jmemnobs 0x67bf40 4 (1) |
| libjpeg, reading | jdapistd 0x650a40 3; jdapimin 0x652d80 5; jdmarker 0x653ca0 17 (1); jdmaster 0x663950 7; jdinput 0x6687f0 8; jdhuff 0x6727d0 7; jddctmgr 0x674920 2; jdsample 0x674ce0 10 (4); jdphuff 0x675740 7 (3); jdcolor 0x676af0 8 (3); jdcoefct 0x677370 9 (1); jdmainct 0x67b0c0 9 (1); jdpostct 0x67ba50 5 (3); jidctint 0x6896b0 1 |
| ... never used | jquant1 0x673890 16; jquant2 0x678a10 17; jdmerge 0x67a7d0 7; jidctred 0x687ac0 3; jidctflt 0x688430 1; jidctfst 0x688d20 1 |
| libjpeg, writing | jcapimin 0x6538d0 4; jcparam 0x657140 9; jcapistd 0x657cd0 2; jdatadst 0x6582a0 4 (1); jcmarker 0x66a540 18 (5); jcinit 0x66b370 1; jccolor 0x67bfb0 7 (4); jcmainct 0x67c9a0 3; jcmaster 0x67cc00 8 (2); jccoefct 0x67df90 6 (1); jcprepct 0x67e9a0 6 (2); jcdctmgr 0x67f150 4 (1); jcsample 0x67fc00 9 (4); jchuff 0x681b90 14 (2); jfdctint 0x68a590 1 |
| ... never used | jcphuff 0x6808d0 15; jfdctflt 0x68a220 1; jfdctfst 0x68aa40 1 |
| Ogg and Vorbis file | vorbisfile 0x646140 20 (1); framing 0x65c8d0 50 (2) |
| Vorbis | info 0x65af30 9; block 0x65bac0 11; synthesis 0x65e510 2; bitwise 0x66fe40 8 (1); sharedbook 0x670700 11; codebook 0x6717f0 8 (2); window 0x672460 2; res012 0x684b00 10 (1); mapping0 0x685640 6; floor1 0x686100 9; floor0 0x686e70 11 (11); mdct 0x68b490 8 |

## How the game uses them
| Use | Steps and settings |
|---|---|
| Unpack `.compiled` files (0x448ab0) | 0x637c10 in one go. *A stream cut off, or room one byte short: -5; damaged: -3; one that wants a preset dictionary: 2.* CRC 0x637a60 also serves the game's own checks |
| Read png (0x6320f0) | 0x650dd0, own reading function by 0x653860, 0x653670, 0x650fa0, 0x648020; then: small depths, palettes and clear colours in full (0x6493a0, called twice), missing alpha 255 behind the colour (0x656830), grey to colour (0x6493c0), blue first (0x656810); lines singly by 0x651b80, 0x651c90, 0x6520c0. **No gamma, no ground colour, no cut to 8 bits, no handling of interlace.** *A file with gamma 1.0, sRGB or bKGD gives the same picture* |
| Write png (0x636360) | 0x648740 to a C file (0x6537d0), 32 bits, 8 used bits stated per colour (0x652990), blue first; resolution (0x652910) only if asked for, and both callers give 0. *Line filter chosen anew per line among all five; packer at default level (6), window 32768, memory 8, strategy "filtered"* |
| Read jpg (0x636770) | 0x652d80, own source of 4,096 bytes (0x6366c0), 0x6531e0, 0x650a40, 0x650ce0 line by line, 0x6533c0. All settings as the library sets them: accurate whole-number transform, smooth enlarging of the colours, no palette. 1 part is spread to grey, everything else is taken as 3 bytes a pixel, so a file of 4 parts would come out wrong (read) |
| Write jpg (0x633640) | 0x6538d0, 0x657460, 0x6576c0 (YCbCr), PopCap's own step tables instead of the library's quality (0x633490), codes fitted to the picture (two passes), colours in full above quality 50, 0x658400, 0x657cd0, 0x657d90, 0x653b00. *Always plain, never progressive* |
| Read ogg (0x628fb0) | 0x647840 with four file functions, 0x647e10 (channels, rate), 0x6478a0 (length), 0x647e80 until it gives 0, 0x6476e0. Read in pieces of 1,024 bytes; always 16 bits |

- **Memory for jpg:** nothing is ever moved to disk (0x67bf60 always grants everything); the environment variable `JPEGMEM` is still asked for (0x66a340), as in the usual release.
- **Errors:** libpng prints to the error stream and jumps back into the reader (0x658110); libjpeg's exit is replaced by the game's 0x633450, its messages stay (0x658490).

## Checks
- *zlib: 36 streams of Python (stored, fixed, own codes, windows 512 to 32768) come out whole, also in steps of 3 bytes in and 5 out; CRC and Adler equal; nine kinds of broken codes are all refused with -3.*
- *Packing: three pictures packed by the original give **byte for byte** what today's zlib 1.3.1 gives with the same settings.*
- *png: 20 kinds of colour, depth and clear colour with all five filters equal to our reading. Wrong sums, an unknown capital-letter part or an early end: no picture.*
- *jpg: grey at most 0.5 off exact sums, colour 2.1 (1x1, 2x1, 2x2); restart marks and progressive files (without refinement) give the same picture. Cut inside the data: 15 of 21 lines right, the picture is kept. Arithmetic coding: refused.*
- *Vorbis: a stream built by the tool (two block sizes, two coupled channels) is at most 1.1 of 32768 off our own transform; the end mark shortens it to the sample; a page with one wrong bit is skipped and reported as a hole (-3).*
- *The game's 167 sounds: all open, all with the newer kind of floor; the 14 smallest give exactly the stated samples. 148 were made with libVorbis of June 2004, 18 of July 2002, 1 with aoTuV b5.*

## Changed by PopCap?
No change found. The results above, the order of the functions and all messages fit the plain releases. PopCap's own parts lie outside: file functions, jpg source and step tables, error exit. Not proven for code that never ran.

## Weak spots of these old versions
- *A png of 16 bits per colour is not cut to 8 and writes past the picture's memory (8 x 4 pixels: 41 bytes seen changed behind 128).* The archive has none; only own files could do it.
- zlib 1.1.3 can free a block twice: if building the first table fails for lack of memory, 0x66ea90 frees it and leaves the state so that 0x66e8c0 frees it again. *None of the nine broken streams led there.*
- Tremor does not check that a book's size times its width stays small (0x6717f0), nor a remark's length against the packet (0x65b3a0).

## Never reached from the game
Every function hangs on the call graph from the game's 45 entry points (calls and tables of addresses), so what is idle is so by its settings:
- 195 functions (85 KB) serve only the two writers: F11, Shift+F11 and the finished faces.
- **Idle for good, reading:** all palette making and merged enlarging, other transforms and sizes, gamma, ground, colour to grey, swaps, interlace.
- **Idle for good, writing:** every png part but IHDR, sBIT, IDAT, IEND; interlace, packing and swaps; packer levels 0 to 3 (0x6597d0, 0x659a10); progressive jpg, smoothing, restart marks, Adobe mark, grey and CMYK.
- **Only with other files:** 0x6875b0 and the rest of floor 0 (very old sounds), 0x685320, refinement scans 0x676200 and 0x676350, smoothing of unfinished progressive files 0x677d00, 0x676ef0 for CMYK. The archive's 72 jpg are all plain.

## Unknown
The exact day of the Tremor copy. The names of the small bit-reading steps 0x66fe40, 0x670320, 0x670390 are from memory of the source.
