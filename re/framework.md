# The framework under the game

Read from the code; nothing in this note was run in the emulator or watched in the running game. Class names come from the type information in the
image (`@Sexy`): it is PopCap's own published application framework. Function names are ours, one per row in [functions.csv](functions.csv).
Not looked at: registration, trial and activation, the PopCapDRM client (0x63e010 to 0x63e5f0), big numbers (0x642e70 to 0x644da0), beta login (0x607e40 to 0x60a080).

- The framework begins at **0x54ba50**. It was compiled **without optimisation**, the game's own code with optimisation over all files, so the style of a function
  tells which side it belongs to. Order in the image = order of the object files; the container templates each file needed follow behind a group.
- `python tools/framework_classes.py` gives every function without a name a class by these rules.

## Order in the image
| From | What |
|---|---|
| 0x54ba50 | WidgetContainer, WidgetManager, Widget, then the single widgets; 0x55d240 their lists |
| 0x561ea0 | DDInterface (window picture, cursor), Color, D3DInterface, D3DTester, DDImage (blitters, the largest functions), Graphics, Image |
| 0x5a1ac0 | fonts, MemoryImage, system font, shared pictures |
| 0x5cad60 | SexyAppBase; 0x5e1a70 to 0x5f4870 lists, maps and streams |
| 0x5f4890 | XML, matrix, crash report, properties, clock, random numbers, advertisements, HTTP, text and file helpers, resources, description files, shared cache, encodings |
| 0x627dc0 | DirectSound, BASS, FMOD, picture files, SexyApp, Buffer, triangles without 3D, archive |
| 0x646140 | libraries, up to 0x68c000 |

## Classes
| Class | Table | Class | Table |
|---|---|---|---|
| Widget | 0x6fbff4 | Graphics | 0x6fde84 |
| WidgetManager, WidgetContainer | 0x6fc114, 0x6fc194 | Image, MemoryImage, DDImage | 0x6fdd94, 0x6fdddc, 0x6fdcc4 |
| ButtonWidget, DialogButton, Dialog | 0x6fc38c, 0x6fc4b4, 0x6fc234 | DDInterface, D3DInterface, D3DTester | 0x6fde7c, 0x6fde6c, 0x6fde74 |
| Slider, Checkbox, EditWidget | 0x6fc8a4, 0x6fcd8c, 0x6fcc54 | Font, SysFont, ImageFont, FontData | 0x6fded4, 0x6fde8c, 0x6fdf4c, 0x6fdf08 |
| ListWidget, HyperlinkWidget | 0x6fc9cc, 0x6fcb2c | SexyAppBase, SexyApp | 0x6ff074, 0x70346c |
| ScrollbarWidget, ScrollbuttonWidget | 0x6fc5e4, 0x6fc77c | ResourceManager, Buffer | 0x701f84, 0x701f7c |
| DSoundManager, DSoundInstance | 0x702c44, 0x702c10 | XMLParser, PropertiesParser, DescParser | 0x701f48, 0x701fd4, 0x702058 |
| BassMusicInterface, FModMusicInterface | 0x702cfc, 0x702d54 | PakInterface | 0x703744 |

## Virtual slots worth knowing
| Class | Slots |
|---|---|
| WidgetContainer | 3 add, 4 remove, 7 remove all, 8 focus, 11 to front, 12 to back, 15 place on screen, 17 mark for drawing, 20 and 21 put into or taken from the manager, **22 update, 23 update with children**, 24 and 25 the same with a time step, **26 draw, 27 draw with children** |
| Widget, further | 31 show or hide, 32 to 36 colours, 37 disable, 38 hand cursor, 40 size and place, 43 and 44 second drawing above all others, 45 and 46 focus, **47 letter, 48 key down, 49 key up, 50 mouse in, 51 out, 52 move, 53 and 54 down, 55 to 57 up, 58 drag, 59 wheel**, 60 is this point part of it, 61 to 67 writing |
| MemoryImage, DDImage | 9 to 16 copy whole, turned, stretched, by matrix, triangles, mirrored; 20 drop the pixels; 25 pixels changed; 26 find out whether there is alpha; 31 pixels; 34 to at most 256 colours |
| SexyAppBase | 7 one pass of the loop, 8 one update, 11 make window, 12 cursor, 23 and 24 registry, 25 new dialog, 42 shut down, 45 command line, 48 start, 49 init, 53 to 63 sounds and volumes, 65 load a picture, 68 window or full screen, 72 to 79 dialogs, 85 debug keys, 91 draw what is marked, 92 bring it to the window, 95 handle stored messages |
| music interfaces | 1 load, 2 play, 3 stop, 4 pause, 5 go on, 6 stop all, 7 unload, 8 unload all, 9 and 10 pause and go on for all, 11 fade in, 12 fade out, 13 fade all out, 14 volume of one, 16 plays?, 17 volume, 19 update |
| DSoundManager | 2 load by name, 3 load as number, 4 release, 5 volume, 8 instance to play, 15 stop all; 256 sounds, 32 at once |

Widget fields: 0x20 manager, 0x24 parent, 0x38 count of updates, 0x3c marked for drawing, 0x40 to 0x4c place and size, 0x60 layer, 0x64 visible, 0x65 takes the mouse, 0x66 disabled,
0x67 has focus, 0x68 pressed, 0x69 mouse over, 0x84 margins, 0x95 wants focus, 0x98 and 0x9c next and previous for Tab.
Manager fields: 0x7c popup, 0xa0 focus, 0xa4 last pressed, 0xa8 under the mouse, 0xac modal, 0x108 and 0x10c mouse, 0x11c keys held.

## From a window message to a widget
1. `WindowProc` 0x5d78c0 puts mouse and key messages into a list; it answers only a few itself (focus, closing, painting); focus and closing go into the list too, and nothing after a close.
2. The loop takes them out in 0x5dd270 and gives them to 0x5d9e70. While a recorded session is played, 0x5d8aa0 takes them from the recording instead.
3. Mouse places are turned into places on the canvas (0x54ead0). The manager looks for the widget under them (0x54c1a0): front to back, children before parents, only visible ones that take the mouse, nothing below a modal one.
4. Another widget than before: slot 51 of the old, 50 of the new. A press makes it the pressed one and gives it the focus if it wants it; until the button is up it gets slot 58, wherever the mouse is. A press outside a popup closes the popup.
5. Keys, letters and the wheel (0x54fdd0) go to the widget with the focus only. Tab is handled in slot 48. Tab with Ctrl held never gets there: it goes to the widget at the manager's 0x64 (0x54fe20), which nothing was found to set.

**Update:** 0x5dd5a0, slot 7 (0x5dca10), slot 8 (0x5d4720), manager, slot 23 from the top widget down. **Drawing:** slot 91 (0x5d5660), manager 0x54f1e0: only top widgets that are marked, and those
overlapping them, slot 27, 26, then the second drawings by their number, then 0x565400 copies the picture to the window. Updates per second and time account: [app_life.md](app_life.md).

## Pieces with their own rules
- **Random numbers** 0x5fd5b0, 0x5fd690: the usual twister with 624 numbers, seed 4357 if none or 0 is given. The game uses the global one (0x6052e0, 0x6052f0, 0x605310, state at 0x7e2e00). A counter (0x731d70) is raised while drawing; it marks parts where no numbers should be taken, but nothing reads it.
- **Buffer** 0x63c200: data at +4, bits written 0x1c, read place 0x20, write place 0x24, both counted in **bits**; numbers least byte first, texts with a length of two bytes.
- **Shared pictures** 0x5e14d0: one picture per name and variant with a use count; unused ones go once per update (0x5e17c0).
- **Shared cache** 0x612410: pictures, fonts and sounds can come ready-made from a second program through the file mapping `SexyCacheData`. The game switches it off at the start (0x612530 from 0x456950) unless the developer flag, application 0x915, is set; nothing sets it.
- **Archive**: the parts that read files (sound, pictures, XML, application) each have a copy of the same small functions; they find the archive through a mapping named after the process number.
- **Sounds** 0x629840: tries wav, mp3 (needs FMOD), ogg and au in this order.
- **3D test** 0x571ad0: before 3D is used, the card's name is looked for in lists (`vhwb.dat` refused, `vhw.dat` allowed); neither file comes with the game, and then a driver file from 2002 on or a name with nvidia, radeon or ati will do (0x56f7a0). Then five drawing tests (alpha, additive, both, coloured, clipped) are read back and compared (0x571a30); the result is kept in the registry.
- **Crash report** 0x5f80a0: walks the call stack itself or with DBGHELP, writes `crash.txt`, copies the report to the clipboard, shows a window, and can send it.

## Libraries inside
| Library | Version | Evidence | Addresses |
|---|---|---|---|
| libpng | 1.0.5 | version text passed and compared (0x72284c) | 0x648020, 0x650dd0, 0x657ec0, 0x65e7c0, 0x664510 |
| zlib | 1.1.3 | version text and copyright line | 0x637a60, 0x658750, 0x66b490, 0x6830e0, 0x68add0 |
| libjpeg | 6b, 27-Mar-1998 | version text | 0x650a40, 0x652d80, 0x657140, 0x6687f0, 0x672e20, 0x687ac0 |
| Ogg Vorbis, decoder with whole numbers | Tremor, about 2002 to early 2008 (inferred), see [libraries.md](libraries.md) | `vorbis` header text; 32-bit fractions such as 0x5a82799a in the transform 0x68b570; no version text | 0x646140, 0x65af30, 0x66fe40, 0x684b00, 0x68b490 |
| MD5 | - | start values 0x67452301 and so on | 0x645070 |
| loaded at run time | - | `bass.dll`, `fmod.dll` (the older FSOUND functions), `j2k-codec.dll` | 0x62bab0, 0x62dc90, 0x636cd0 |

## Unknown
Nothing larger that was read on purpose is open; each part names its own gaps. Container copies: [framework_containers.md](framework_containers.md).
