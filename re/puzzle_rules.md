# Vases and zombie puzzles: rules

Read from the code. Lines marked * were run in the emulator (`tools/minigame_rules.py`, `tools/more_rules.py`, `tools/ways_plants.py`, `tools/ways_fight.py`). Contents, packets and prices: [puzzles.md](puzzles.md), `re/vases.csv`, `re/izombie.csv`.

## Vases (modes 51 to 60, level 35)
| Step | Rule |
|---|---|
| Place (0x42bff0, 0x42c130, 0x42d150) | grid items 7, look (0xc) 3 plain; *some plant vases are given look 4 afterwards (0x42c090).* Opening knows a look 5 too, nothing was found that sets it |
| Click (0x42d3a0, 0x42d330) | *the hammer's animation (0x61, 40 frames a second) starts, the vase opens 20 updates later (0x54 is 9 until then)*; other clicks wait meanwhile |
| Open (0x42d6b0) | *broken pieces by look (particles 0x59, 0x5a, 0x5b); a plant as a lying packet, a zombie at once, suns as coins of type 4* |
| Neighbours | the explosion of type 15 opens the vases within one square (0x42d9a0), type 23's blow the one it stands on |
| Round over (0x42d2e0) | *no closed vase and no zombie that still counts (dying ones do not)* |

- **Last round** (0x416dc0): modes 51 to 59 after one, level 35 after three, mode 60 never. Then 0x4285b0 as in the other puzzles.
- *Mode 60 gives an achievement when round 16 starts.*
- **Between rounds (0x42d570):** *a present in every tenth round of mode 60 and every third of mode 70, otherwise nothing special: 15 % a garden plant (coin 19; 18 before the adventure was finished once or with no room), 15 % chocolate (24, else 18), 70 % coin 20.*
- The pause is 0x561c, 500 down to 0. In level 35 the neighbour comes at 300, the board is cleared and 100 are left; with the neighbour talking the count stands still. *0x42da40 clears: suns and money are collected, packets, plants, zombies and vases taken away, presents and prizes (coins 18, 20) stay; 0x6c goes up by one.*
- Record: rounds done + 1 in modes 60 and 70, kept only if higher (0x416880).

## Zombie puzzles (modes 61 to 70)
| Step | Rule |
|---|---|
| Plants (0x42e2a0, 0x42e120) | placed at the start and stopped in their animation; type 4 is already armed |
| Zombie packet (0x42de00) | *walkers only right of the red line: from column 4 in 61 (to 65), 5 in 66 (67, 68, 70), 6 in 69; type 20 only left of it.* Any row; *the sun is paid at once. A right click or a place off the lawn puts the packet back; with too little sun it stays in the hand; on the wrong side of the line advice comes, once a board for each of the two kinds. With the test switch app 0x934 it costs nothing* |
| Brain (grid item 12) | 70 health. A zombie whose bite reaches x 20 stops and eats it (0x42f5c0; *type 16 has to go 15 further, type 3 with its pole 30; type 20 and those walking right never eat*); type 23's blow and the vehicles that crush plants (0x543820) flatten it at once (0x42f7e0, state 29 for 500 updates) |
| Money | *the first four brains give one, the fifth ends the puzzle; in mode 70 it gives one too, unless a present is due (0x42f660)* |
| Lost (0x42f080) | no zombie left (*a dying one still counts*), sun with that lying about below 50, and nothing still under way: *a type 17 in its jump (state 6, 7), a type 6 biting (10, 11), the explosion of a type 4 (effect 48). With 50 sun it goes on, with 49 it is lost* |

- A type 1 plant that is squashed or carried off pays the suns it still holds at once: health / 40 + 1 (0x42f780): *8 with 300 health, 1 with 39. A type 41 gives none.*
- *A bite takes 8 instead of 4 from plants 3, 23 and 30 if the zombie has not been hit for more than 500 updates (its 0x54 below -500; 0x5445f0 +1c4).*
- **Mode 70 (0x42e490):** 25 plants, new each round. *Types 1 and 8 are eight together: no type 8 in round 1, one in round 2, then drawn evenly from a range that rises: 2 to 4 in round 3, 3 to 5 in round 6, 5 to 7 from round 11 on.* The other 17:

| Share | Plants (type x number) |
|---|---|
| *1/2* | 21x2, 6x2, one each of 0 3 4 5 10 17 18 22 28 29 31 34 37 |
| *1/3* | 5x3, 21x3, 28x3, 34x3, one each of 7 18 22 31 37 |
| *1/6* | 4x4, 10x4, 6x3, 17x3, 21x3 |
| *from round 2 on, in one round of five, one of these instead* | 4x9 6x8; 5x9 28x4 7x4; 10x9 31x8; 21x9 29x8; 13x12 and five more type 1 |

  Every third round has a present as above, *round 11 an achievement*.
- Types 3 and 22 stand only in the last three columns before the line.

