# Coins, sun and lawnmowers

Read from the code and measured in the emulator (`tools/pickups.py`, results in `re/pickups.csv`; some lines with `tools/ways_board.py`). Not yet checked in the running game.

## Coins (one record for everything that can be picked up)
| Offset | Meaning |
|---|---|
| 0x24, 0x28 | position |
| 0x2c, 0x30 | speed |
| 0x34 | scale |
| 0x3c | time left while fading, 15 at the start |
| 0x40, 0x44 | where it was when picked up |
| 0x48 | y where it comes to rest |
| 0x4c, 0x50, 0x54 | age; picked up; time since then (types shown in the middle); before that the updates it has lain at rest |
| 0x58, 0x5c | type, way of moving |
| 0xc8, 0xc9 | gets a marker when it lands; has it, and stays 1,500 (see [objects_life.md](objects_life.md)) |

**Worth (0x4346f0):** type 1: 1 money, 2: 5, 3: 100; type 4: 25 sun, 5: 15, 6: 50; other types give neither. Money is shown times ten
(inferred from the amounts; not checked). Money stops at 99,999, sun at 9,990; *reaching 8,000 sun unlocks achievement 12* (0x41f4d0; `tools/more_rules.py`).
*30 coins of types 1 and 2 picked up in a row (board 0x5788) unlock achievement 11*; one that fades away starts the count again (0x434800).

**Ways of moving (0x5c)** for a type 4:
| Value | Movement |
|---|---|
| 0 | falls 0.67 per update to its resting height |
| 1 | falls 0.33 per update |
| 2, 3 | jumps up and falls with gravity (weaker for 2) |
| 4 | already picked up when it appears |
| 5 | slows down where it is, picked up by itself after 80 |
| 6 | enters from the right in a high arc |
| 7 | does not move |

*In way 3 it comes to rest between y 80 and 521; types 7 to 16 rest 30 higher, 21 and 22 start 100 higher and rest at y 400 at most.*
**Garden plants (type 17, 0x433c90):** *the kind is one of eight by the scene: day 0 to 7, night 8 to 15, pool 16 to 23, fog 24 to 31, roof 32, 34 to 37, 39; any of these in the endless levels, modes 60 and 70 and at night on the roof.*

**Staying:** 750 updates at rest, then fades for 15. Types 3, 17 and 23 stay 1,500. *In mode 31 they age only while a round plays (challenge 0x54 = 10), not while the player builds.* The types shown in the middle of the screen when picked
up (0x436cd0: 7 to 15, 18 to 22, 24) and 25 to 27 did not go within 5,000.

## Lawnmowers
| Offset | Meaning |
|---|---|
| 0x08, 0x0c, 0x14 | x, y, row |
| 0x20 | time of the slow part after hitting something |
| 0x24 | time since it was sent out, state 0 |
| 0x2c | state: 0 comes in (100 updates), 1 waits, 2 runs, 3 flattened (0x28 counts down) |
| 0x30, 0x31 | gone, visible |
| 0x34 | kind: 0 ordinary, 1 for water rows, 2 for roofs |

- **Placing (0x40f0c0; * all modes but 43 and 50 run, `tools/more_rules.py`):** *one per row that is not bare. None in modes 20, 23, 24, 31,* 43 and 50, *vase and zombie puzzles and mode 49. Exceptions: level 35 has them in every row, mode 38 in its first five even when bare. On a roof only*
  when bought (player 0x248). In a water row an ordinary one stands in unless the water kind is bought (player 0x244).
  They are made at x -160; the intro brings them to -21.
- **Start (0x45e750):** a zombie of its row touching its box (50 wide) starts it: with the mower at -21 a plain zombie at x -8. *Type 20 and
  those without a head do not start it, though they are hit once it runs, type 20 only while it is down (states 6 and 7). The kind for water takes its zombie away at once, the others mow it down.* Type 25, *zombies in state 3* (`tools/object_rules.py`) and those being pulled under water are never hit.
  Type 16 must overlap it by more than 20 pixels.
- **Speed:** 3.33 per update, 2.5 for kind 1. For 25 updates after the start, and 50 after each later hit, it is slower and speeds up again.
- It takes every zombie on its way and is gone past x 800; *an ordinary one in a water row sinks at x 50.*
- The wave number of the last use is stored per row at board + 0x608.
- Mowers in reserve: board 0x620 counts them; while there are any, a new one comes in for a used one (0x45ef20), *unless the level is won or ending (0x5624, 0x561c, 0x5618)*.
