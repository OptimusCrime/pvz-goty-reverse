# Vases and zombie puzzles: rules

Read from the code. Lines marked * were run in the emulator (`tools/minigame_rules.py`). Contents, packets and prices: [puzzles.md](puzzles.md), `re/vases.csv`, `re/izombie.csv`.

## Vases (modes 51 to 60, level 35)
| Step | Rule |
|---|---|
| Place (0x42bff0, 0x42c130, 0x42d150) | grid items 7, look (0xc) 3 plain, 4 plant, 5 zombie. Some plant vases are given look 4 afterwards (0x42c090) |
| Click (0x42d3a0, 0x42d330) | the hammer's animation starts, the vase opens at its end; other clicks wait meanwhile |
| Open (0x42d6b0) | broken pieces by look (particles 0x59, 0x5a, 0x5b); a plant as a lying packet, a zombie at once, suns as coins of type 4 |
| Neighbours | the explosion of type 15 opens the vases within one square (0x42d9a0), type 23's blow the one it stands on |
| Round over (0x42d2e0) | no closed vase and no zombie that still counts |

- **Last round** (0x416dc0): modes 51 to 59 after one, level 35 after three, mode 60 never. Then 0x4285b0 as in the other puzzles.
- **Between rounds (0x42d570):** a present in every tenth round of mode 60 and every third of mode 70, otherwise nothing special: 15 % a garden plant (coin 19, only with room for it), 15 % chocolate (24, else 18), 70 % coin 20.
- The pause is 0x561c, 500 down to 0. In level 35 the neighbour comes at 300, the board is cleared and 100 are left; with the neighbour talking the count stands still. 0x42da40 clears: coins are collected, plants, zombies and the rest taken away, 0x6c goes up by one.
- Record: rounds done + 1 in modes 60 and 70, kept only if higher (0x416880).

## Zombie puzzles (modes 61 to 70)
| Step | Rule |
|---|---|
| Plants (0x42e2a0, 0x42e120) | placed at the start and stopped in their animation; type 4 is already armed |
| Zombie packet (0x42de00) | *walkers only right of the red line: from column 4 in 61, 5 in 66, 6 in 69; type 20 only left of it.* Any row; the sun is paid at once |
| Brain (grid item 12) | 70 health. A zombie whose bite reaches x 20 stops and eats it (0x42f5c0); type 23's blow and the vehicles that crush plants (0x543820) flatten it at once (0x42f7e0, state 29 for 500 updates) |
| Money | the first four brains give one, the fifth ends the puzzle (0x42f660) |
| Lost (0x42f080) | no zombie left, sun with that lying about below 50, and nothing still under way (plants in the middle of an attack, a certain effect): *with 50 sun it goes on, with 49 it is lost* |

- A type 1 plant that is squashed or carried off pays the suns it still holds at once: health / 40 + 1 (0x42f780).
- Mode 70: a new set each round. One of three general mixes, from the third round on one time in five a mix of only two or three kinds. The number of type 1 plants changes with the round.
  Every third round has a present as above, round 11 an achievement.
- Types 3 and 22 stand only in the last three columns before the line.

## Unknown
Which effect 0x42f080 waits for was not followed (particle 48), and the shares of the mixes in mode 70 were read but not drawn many times and counted.
