# Pictures, sounds and fonts: the resource list

Read from the code (`Pictures_…`, `Resources_…`, framework 0x60a570 to 0x60f1f0, 0x6370e0, 0x629840) and counted in the archive. Lines marked * were run in the emulator (`tools/pictures.py`, `tools/audit_framework.py`); nothing was watched in the running game.
File formats: [file_formats.md](file_formats.md). Sound kinds with random pitch: [music.md](music.md), table 0x727198.

## The list (`properties/resources.xml`, read once by 0x60d780)
`ResourceManifest` holds groups (`Resources id=`), each with `SetDefaults` (folder and start of the name for what follows), `Image`, `Sound`, `Font`. 30 groups, 691 pictures, 168 sounds, 20 fonts.

| Kind | Attributes the program knows | Used in this list |
|---|---|---|
| picture (0x60b480) | `a4r4g4b4`, `a8r8g8b8`, `nopal`, `ddsurface`, `minsubdivide`, `noalpha`, `nobits`, `nobits2d`, `nobits3d`, `alphaimage`, `alphagrid`, `alphacolor`, `variant`, `rows`, `cols`, `anim` and its times | cols 56, a8r8g8b8 14, rows 11, minsubdivide 11, alphagrid 9, ddsurface 9, nopal 1 |
| sound (0x60b0b0) | `volume`, `pan` | none |
| font (0x60c3b0) | `image`, `tags`, `size`, `bold`, `italic`, `underline`, `shadow`; path `!sys:` a Windows font, `!ref:` another font | plain files |

A path that begins with `!program` is a picture made by the program. An error in the list (a name twice, an unknown element) stops the program with a message (0x5ddda0).

How the list is read (`tools/ways_lists.py`; the original read the whole list of the archive and holds the same 879 records as Python's own reader):
- *`SetDefaults` holds on through later groups until another replaces it, each of its two parts by itself. Without `id` the name is that of the file. A path beginning with `!` stays as written.*
- *The words without a value count by being there: `nopal="false"` is the same as `nopal="1"`. `nobits3d` counts with 3D drawing only, `nobits2d` without it only.*
- *`rows` and `cols` are 1 when missing, `alphacolor` is hexadecimal and white when missing, a sound's `volume` is a fraction (-1 when missing) and `pan` a whole number.*
- *Moving pictures (`anim` none, once, loop, pingpong): the larger of `rows` and `cols` is the number of frames; pingpong runs there and back, both ends shown once, and overrules `framemap`; times come from `perframedelay`, then `begindelay` and `enddelay`, and `framedelay` (at least 1) fills the gaps.* The game's list has none.
- *Faults: a name twice within a kind, an unknown element or group, a missing path or group name, text between the elements, an end too early. What came before stays read; the first fault is kept with its line. Another top element is a fault too, yet all is read.
  A group may come twice and is joined. With the manager's switch 0x101 a later entry replaces the earlier one;* nothing in the game sets it (read).

## Groups
| Group | Content | Loaded |
|---|---|---|
| `Init` | 3 pictures | before the window shows anything |
| `LoaderBar` | 5 pictures, 1 font, 3 sounds | first step of the loading thread |
| `LoadingFonts`, `LoadingImages`, `LoadingSounds` | 17 fonts and 1 picture, 367, 165 | loading thread |
| `DelayLoad_Background1` to `6`, `BackgroundUnsodded` | 2 to 5 pictures each | by the scene of the board (0x40d5a0), credits all six |
| `MushroomGarden`, `GreenHouseGarden`, `GreenHouseOverlay`, `Zombiquarium` | 1, 1, 1, 3 | garden pages and mode 21 |
| `TreeOfWisdom` | empty | |
| `Almanac` 18, `Store` 24, `ChallengeScreen` 8, `AwardScreen` 1 | | with their screens; the almanac and the lists also by others |
| `ZombieNote`, `1` to `4`, `ZombieFinalNote`, `ZombieNoteHelp` | 1 each | award screen of that kind |
| `Credits` | 10 pictures, 2 fonts | credits, credits' intro |
| `Zombatar` | 220 pictures | together with the main menu, whether used or not |

- **Load (0x5215c0):** *everything of the group in the order of the list, then a generated function per group (0x47c7d0 chooses) puts the pointers into fixed global variables. A second request returns at once: the names of loaded groups are remembered. After a failure they are not, and asked again it goes on with what is missing. The end of the program (0x365) stops it in between without a message* (`tools/ways_loading.py`).
- **Dropped: never.** No code of the game calls the function that empties a group. Only the title picture is let go; all else stays to the end.
- *0x4578f0 loads a group piece by piece and counts progress, only for what it fetched itself; 0x521790 fetches one entry, going past those that are there already or marked 0x7c,* 0x60eff0 the next one of the list not loaded yet, whichever of the three kinds.
- *Missing file: in the loading thread a message, and loading stops (0x56d). In a group loaded later (0x5215c0) the program ends after the message* (0x5ddda0, 0x5d4700).
- *A closed window (0x954) or the end (0x365) stops 0x4578f0 and nothing follows. The stop mark 0x56d stops it too, but the generated function is asked all the same, and what is not there yet gives the message.*

- *All 30 generated functions ask for exactly the names of their group in the list, 879 together, and each name has a variable of its own; an unknown group is refused.* `tools/pictures.py write` puts the table into `analysis/`, and `tools/dump.py` then shows the names in the code.
- A second table (0x725990) holds the address of all 879 variables, for finding a picture's number.
- **Loaded but used nowhere, 18 pictures** (no code but the loaders, no other table and no definition file names them; `tools/pictures.py unused`): six buttons of a "quick play" that is not in the game, seven of the picture maker (among them part 7 of its accessories),
  three parts of zombies (types 18, 12 and 20 by their names), one of water and a font's picture that its font loads itself.

## How a picture is found (0x6370e0)
1. A name with an ending is tried only as that kind; one without in the order `.tga`, `.jpg`, `.gif`, `.jp2`, `.j2k`, `.png`.
2. Then the separate alpha: first `_name`, then `name_`. Its blue channel becomes the alpha; one of another size is dropped without a word.
3. Alpha alone is enough: the picture is then one colour (0x7230dc, white unless `alphacolor` says otherwise).
4. `alphaimage` names another file for the alpha (0x60dd70); `alphagrid` uses one cell for all cells of a sheet (0x60da20). Here a wrong size is an error.

In the archive, for the 691: 639 png alone, 35 jpg alone, 13 with a separate `name_` file, 2 gif, 1 alpha alone, and 1 not there (`partner_logo`). Ten of the font pictures use `_name`.

## Pictures outside the list (0x4481c0)
Animations and particles name their pictures. The name is looked up in the list first; if it is not there four pairs (0x729218) are tried in order, each cutting off as many letters as its start has, without comparing them:

| Start cut off | Folder |
|---|---|
| `IMAGE_` | the main one, then `particles\` |
| `IMAGE_REANIM_` | `reanim\`, then `images\` |

`reanim/` has 1,668 pictures that are not in the list (15 of them separate alphas), `particles/` 36. Names used: 107 in the list, 1,552 from `reanim/`, 32 `particles/`, 12 `images/`;
two have no file (`IMAGE_PROJECTILE`, `IMAGE_SUN`). A name without file only fails that definition.

## Sounds (0x629840)
256 places. Tried: `cached\` + name + `.wav`, then `.wav`, `.mp3` (if switched on), `.ogg`, `.au`. Of the 168 files 166 are ogg and 2 au. Volume and position from the list, then the program's volume.

## The archive (0x447f20 to 0x460510, 0x527510, 0x527580)
Files are opened through one interface object that programs with the same process number find through shared memory (`gPakInterfaceP_` and the number). Archive first, then the ordinary file.
The same few functions exist up to three times: the interface object 0x447f20, 0x4603a0, 0x527510; open 0x447f90, 0x460410, 0x527580; close 0x460470; seek 0x4604b0; tell 0x4604e0; read 0x460510.

**A picture entered by the program itself (0x5216b0):** a new picture record (0x134 bytes) goes into the resource list's map of pictures under its name, so later requests find it. Its record is freed by 0x51f720 and 0x51f4c0: name, path and texts, then the picture's own data.

## Unknown
What `variant` does here (never used; `nobits` drops the pixels once a texture or screen copy exists, 0x60dfe0, 0x5b0100); whether `minsubdivide` changes anything visible (it makes fewer, larger textures, [framework_textures.md](framework_textures.md)).
