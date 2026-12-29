# Music and sounds

Read from the code (`Music_…` 0x460540 to 0x461c30, `Sound_…` 0x523670 to 0x523dc0). Text between * under Tunes and Sounds was run in the emulator (`tools/ways_screens.py`, the files `tools/ways_loading.py`). Not heard: nothing here is observed in the running game.

## Files (0x460bf0, 0x460d20)
| Handle | File | Use |
|---|---|---|
| 1 | `mainmusic.mo3` | loaded for the title; *if a score can not be read there is no music at all (0x41 = 1) (0x460b20)* |
| 2 | same file, opened again | the drums, silent at first |
| 3 | `mainmusic_hihats.mo3` | cymbals |
| 4 | `ZombiesOnYourLawn.ogg` | credits, loaded when needed, *once* |

- *0x4605a0 goes by the end of the name, case aside: wav, ogg and mp3 become a stream, whose bytes stay in memory (0x731c60), anything else a module, whose bytes go back at once.*
- *If copy 2 or 3 or the credits' tune fails, the music is off (0x41 = 1), yet the next file is still tried. The bar moves 3,500 for each of the two either way.*
- *A copy that is not loaded is not started (0x460ee0). Only the credits' tune is started as repeating; modules get their own flags.*

One module file holds twelve tunes; a tune is a start position in it. Before a start the channels that do not belong to the tune are set to volume 0 (0x4609a0),
so that the three copies play different parts of the same score:

| Tune | Copy 1 | Copy 2 | Copy 3 |
|---|---|---|---|
| 1 | 0 to 23 | 24 to 26 | 27 |
| 3 | 0 to 17 | 18 to 28 | 18 to 24, 29 |
| 4 | 0 to 15 | 16 to 22 | 23 |
| 5 | 0 to 17 | 18 to 20 | 21 |
| others | all 30 | all 30 (tune 2) | |

## Tunes (0x461020)
| Tune | *Start position* | *Copies* | Played |
|---|---|---|---|
| 1 | 0 | 1, 2, 3 | day |
| 2 | 0x30, drums 0x5c | 1, 2 | night |
| 3 | 0x5e | 1, 2, 3 | pool |
| 4 | 0x7d | 1, 2, 3 | fog |
| 5 | 0xb8 | 1, 2, 3 | roof |
| 6 | 0x7a | 1 | choosing plants, almanac |
| 7 | 0x98 | 1 | main menu, shop |
| 8 | 0xdd | 1 | garden (mode 43), tree (50), prizes, their shop |
| 9 | 0xb1 | 1 | vases and zombie puzzles |
| 10 | 0xa6 | 1 | nut, hammer, small zombie and bungee levels, mode 29 |
| 11 | 0xd4 | 1 | levels 10, 20, 30, mode 27 |
| 12 | 0x9e | 1 | level 50, mode 35 |
| 13 | file 4 | 4 | credits |

*At the start copy 1 is loud, 2 and 3 are silent; only in tune 2 copy 2 starts loud as well.*
Choice for a level: 0x461910. In the storm levels the music stops altogether.

## Drums that follow the fight (0x461410)
Tunes 1 to 5, not in mode 72. State at music 0x24:

1. **0**: silent. With **ten zombies or more** on the board (*without charmed, headless and dying ones*, nor those of the street; 0x40c050), or when asked (0x4613f0, for instance by a wave), state 1 for 400.
2. **1**: tunes 1, 3, 4, 5: the cymbals (copy 3) come in over the 400, the drums (copy 2) at once at the first change of bar with 100 or less left*. Tune 2: the drums come in at the next bar, then the music goes out over 400*.
3. **2**: loud for at least 800, then until there are **fewer than four zombies**.
4. **3**: the cymbals go out over 800, the drums in 50 from the next bar on*. Tune 2: 1,100: the drums go out over the first 800, the music comes back in the last 400*.

Lines marked * were run (`tools/app_rules.py`, with a made-up clock for the score).

A bar is 32 rows of the score.
The copies drift: every update 0x461360 compares their row with the first *and sets their tempo to 155 less or more by one, from 3 rows on by two; from 129 rows on, or while the board is paused, nothing (0x461810).*
Fading out: *0x44 counts down from 0x48, volume in proportion, then all stops.* *A pause stops every copy and keeps the position of the first (0x38), in tune 2 also of the second (0x3c), for the credits' file in bytes; going on starts from there (0x461ad0).*

## Sounds
104 kinds (table 0x727198, `re/tables.md`), each with up to ten recordings and *eight places to play at once. No free place: the sound is dropped.
A kind that began less than ten updates ago is not started again, unless it repeats (0x5237c0).* Each call shifts the pitch by a random part of the range in the table.

| Flag | Meaning | Kinds |
|---|---|---|
| 1 | *repeats until released* | 14, 33, 49 |
| 2 | *one at a time, uses are counted* | 14, 33, 100 |
| 4 | *halts while the game is paused and goes on from there* | 14, 33, 49, 54, 100 |
| 8 | *takes over a new volume while it plays* | 59 |
| 16 | *never the same recording twice in a row* | 95, 96, 97 |

25 kinds have several recordings, 12 and 13 the most (9); in 3, 34, 38, 41, 66 and 72 one is listed more than once, so it comes more often. 57 kinds change their pitch.
*Zombie type 8 plays sound 100 when it calls its four for the first time, only with at most 15 zombies on the board, counted as for the drums; the four come in any case, and later calls are silent (0x53d4c0).*
Sound off for everything: application 0x9e5.
