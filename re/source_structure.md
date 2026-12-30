# How the original's source was laid out

What the program still shows of its files and folders, and what we made of it. Static only.

## Seen in the image
- The path of its debug file (0x706550) ends in `games\Lawn\goty\cpp\Lawn\ReleaseFinal\PlantsVsZombies.pdb`: the game's project is called Lawn, the edition `goty`, C++ in a folder `cpp`. The rest of the path is a person's desktop and says nothing.
- No name of a source file is left: no assert texts with `.cpp`, no debug information.
- Class names of the framework in its type information (`re/vtables.tsv`), in a namespace `Sexy`; the game's own classes were compiled without.

## Order of the code (inferred: one file after another)
The linker puts the files down one by one. Behind the functions of a file come the copies of templates and small inline functions it was the first to need (strings, vectors, maps), so these copies mark where a file ends.

| Range | What | Order |
|---|---|---|
| 0x401000-0x54ba50 | the game | by the alphabet, one row for everything |
| 0x54ba50-0x561ea0 | framework: widgets, then their copies | nearly backwards: container, manager, widget, slider, scroll bar, list, link, edit field, tick box, button, dialog |
| 0x561ea0-0x5cad40 | framework: graphics, then their copies | DirectDraw, colour, Direct3D, its test, pictures, font, graphics, image, picture font, picture in memory, system font, shared picture |
| 0x5cb060-0x5f4890 | framework: the program itself, then its copies | one unit |
| 0x5f4890-0x627e60 | framework: everything else, then its copies | mostly backwards: XML, crash catcher, properties, timers, random numbers, network, system, files, resources, descriptions |
| 0x627e60-0x630480 | framework: sound | DirectSound, BASS, FMOD, common part |
| 0x6304d0-0x648020 | picture files, PopCap's program and licence client, buffer, triangles without 3D, archive reader, checksums, Ogg files | separate libraries |
| from 0x648020 | libpng, zlib, libjpeg, Tremor, then the C++ runtime | |

The game's row: achievements, almanac, attachments, award, board, challenge (all modes), choice of games, coin, continue dialog, credits, pointer, introduction, reading and writing players, definitions, effects, filters, buttons, main menu, items on the lawn, **application**, dialogs, mowers, messages,
music, options, name, plants, player, pool, list of players, shots, atlas, animations, resources, saved level, choice of seeds, packets, store, title, triangles, helpers, sounds, particles, texts, tooltip, trails, typed words, player dialog, garden, avatar, terms, zombies.

So the units of the game follow its classes, one or two each. Because board, animations, dialogs and zombies stand in one row by the alphabet, **folders inside the game can not be read from the program**: either there were none or the project listed the files without them. The framework's groups (widgets, graphics, program, the rest, sound) do show, each closed by its own copies.

## Ours
Folders by subject below `src/pvzre`, files named `<area>_<topic>.cpp` as before (names stay unique; the tester goes by their beginning). `tools/emutest.py`, `tools/build.py` take the beginning of a file's name or a folder.

| Folder | Beginning of the names |
|---|---|
| `game/` | what everything uses: `records.h`, `kinds.h`, `tables.h`, `originals.h`, random numbers, rectangles |
| `game/app/` | `app_` (program, modes, music), `dave_` |
| `game/board/` | `board_`, `grid_`, `mower_`, `message_` |
| `game/plants/`, `game/zombies/`, `game/projectiles/`, `game/coins/`, `game/seeds/` | `plant_`; `zombie_`, `boss_`; `shot_`; `coin_`; `packet_` |
| `game/modes/`, `game/garden/`, `game/intro/` | `mode_`; `garden_`; `intro_`, `tutorial_` |
| `game/screens/`, `game/dialogs/` | `screen_`, `menu_`, `store_`, `choice_`, `face_`, `credits_`; `dialog_` |
| `game/effects/`, `game/drawing/` | `animation_`, `atlas_`, `particle_`, `effects_`, `filter_`, `triangles_`; `draw_` |
| `game/saving/` | `player_`, `save_` |
| `framework/widgets/`, `framework/sound/` | `widget_`; `sound_` |
| `framework/triangles/`, `framework/graphics/` | `fill_` (triangles without 3D); `blit_` (pictures and surfaces, pixel by pixel) |

New ones: `framework/graphics/`, `framework/app/`, `framework/misc/` (texts, files, XML, properties), `framework/containers/` (the library's strings, vectors, maps and lists as the original's code lays them out).
