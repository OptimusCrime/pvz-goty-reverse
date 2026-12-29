# Belts, vases, zombie puzzles and other special modes

Measured by letting the original's own code run in the emulator (`tools/puzzles.py`, `tools/ways_fight.py`, `tools/ways_fight2.py`), rules marked (code) read from the instructions.
Not yet observed in the running game. Times in updates, plant and zombie types as in `re/tables.md`. Shares in percent.

## Conveyor belt (0x426800) — `re/belts.csv`
- **Where:** adventure levels 5, 10, 20, 25, 30, 40, 45, 50 (level 35 has vases, 15 the hammer) and modes 17, 21, 25, 26, 27, 33, 35, 46, 47, 48. Ten places.
- **Wait for the next packet:** 400 with up to 4 packets on the belt, 425 with 5 or 6, 500 with 7 or 8, 1,000 with 9. All times x 0.875 in level 50 and mode 35,
  x 1.5 in 26 and 46, x 2 in 21, x 3 in 27.
- **Which packet:** weighted choice from a list per level. The list is the share on an empty belt at the start; it then changes (code):
  - a kind that is on the belt four times gets weight 1, three times weight 5; the kind that came last gets half its weight. Not where the list has only two kinds.
  - type 11 only while there are more graves than such plants and packets.
  - types 16 and 33 (what others stand on) fall to weight 1 while the number on board and belt grows to 18 (type 16), 35 (type 33) or 45 (type 33 in mode 27) (0x426e74).
  - level 50 and mode 35: 32, 34 and 39 have a fifth of their weight with up to two free pots, a third with up to five; 33 gets 500 while the last enemy is in state 85.
- **First wave** in belt levels after 200, in 10, 20 and 30 after 100 (elsewhere 1,800, also in mode 46; mode 27 after 2,400; none in 35 and level 50).

## Slot machine (mode 18) — `re/slots.csv`
- **Reels:** types 0, 1, 3, 5, sun (56), diamond (57). Weights 100 each, 0: 200 falling to 100 with five of them on the board, 57: 30.
  The third reel gives half as much again to a picture already shown by one of the first two, except 57 (code).
- **Prizes:** *two alike: one packet of that plant, or 4 suns, or 1 diamond. Three alike: 3 packets, or 20 suns, or 5 diamonds. Order does not matter.*
- **End:** *2,000 sun, even while the reels turn; a message from 1,900, once.* *The hint to pull again comes only while the reels stand, no message is up and the level goes on; a prize is still given when the level is over.*
- **Text of a prize:** *while a flying message is up it waits as the next one, and that one is cut to its letters + 201 updates (field 0x294, letters + 100, and 101), never made longer; otherwise it stands for 750 (0x427370).*

## Vases (0x42c130) — `re/vases.csv`
- A vase is grid item 7: 0x44 what is inside (1 plant 0x40, 2 zombie 0x3c, 3 sun, number in 0x50: 1 to 3, drawn), 0xc its look (3 plain, 4 shows a leaf (inferred)), 0x4c how far the light has made it visible (0 to 50).
- Numbers and kinds are fixed per level; only the squares are random. Level 35 has three rounds with 15, 20 and 25 vases, modes 51 to 60 have 25 to 35 in the right five to seven columns.
- Mode 60 goes on for ever: the same 35 each time, but type 23 takes the place of type 0: one at the start, one more every ten rounds, nine at most.
- A plant comes out as a packet lying on the ground (coin type 16), a zombie stands there at once. Type 15's explosion opens the vases near it (0x42d9a0).

## Zombie puzzles (modes 61 to 70) — `re/izombie.csv`
- **Start:** 150 sun, 20 to 30 plants standing still in the left four to six columns. How many of each type is fixed, the squares are partly random; in mode 70 the types change too.
- **Packets 60 to 74** stand for zombies (0x42dc30): 60 type 0 (50 sun), 61 type 2 (75), 62 type 3 (75), 63 type 4 (125), 64 type 21 (150), 65 type 17 (125),
  66 type 20 (125), 67 type 7 (175), 68 type 16 (150), 69 type 6 (100), 72 type 8 (350), 73 type 23 (300), 74 type 24 (50). 70 (type 12) and 71 (type 18) are in no mode. *All fifteen run.*
- **Goal:** five grid items of type 12 at the left edge with 70 health each, bitten like plants. The first four drop coin type 1, the last ends the level (in mode 70 it drops one too, except in a round with a present).
- **Sun:** a type 1 plant gives one sun (25) each time its health falls below a multiple of 40, *at 276, 236, 196, 156, 116, 76, 36*, and one when it is eaten up: eight altogether; *carried off by a type 20 it gives those still in it at once*. The first comes after 24 health.

## Others
| Mode | Rule |
|---|---|
| 20, 24 | match three on 8 x 5 squares with types 0, 3, 5, 8, 29, 31. Upgrades: 7 for 1,000, 10 for 500, 23 for 250, new board 100, repair of a hole 200. An eaten plant leaves a hole. Details below |
| 19 | packets fall from the sky: first after the start value, then *every 500 + random(500)*, at x 100 + random(550); lasts like a coin. Kinds the player owns and that suit the scene, no upgrades, not 1, 9, 35, 37, 48 (code) |
| 23 | aquarium: two of type 11 swim. *Every 300 + random(701) each chooses a way: five times in seven any, once straight right, once straight left. Straight ones turn round at x 200 and 550; outside x 0 to 680 or y 100 to 400 and still going outwards it slows to 0.3 of its speed and chooses again within 100 (0x53da80).* Health 200, 10 less every 100; from 150 down they look for food *that is at least 15 updates old*, which gives 200 up to the maximum. *Food costs 5 sun, three pieces at most (other things lying about do not count), inside x 80 to 720 and y 90 to 430, both ends included; it sinks 0.15 per update and is lost at y 500. It is eaten within 50 pixels.* One sun per zombie after about 250, *then every 1,000 to 1,500*. *Zombie packet 100, trophy 1,000. Lost when none is left* (they live 2,000 without food) |
| 26 | four gates in two pairs (grid items 4 and 5) carry zombies, projectiles and mowers. One of the gates moves after 9,000, then every 6,000; warning 500 before; the old one fades for 120 |
| 28 | all rows iced from column 5 on, sleds can come at once; first wave after 4,500 |
| 29 | the level routine (0x418d70) runs a second time in every update: zombies, waves and all else twice as fast (code) |
| 46, 49 | the field starts full of type 3; in 49 eight squares hide an animal (grid item 8), to be found |
| 47 and level 40 | dark: lightning of kinds 5, 6, 7, each after 450 + random(101) or, as often, 450 + random(451); while a type 19 is on the board after 350 + random(101) (0x4271d0) |

## Match three (modes 20 and 24)
Read from 0x424a60 to 0x426520 and played by an automatic player, 360 moves (`tools/match3.py`).

- *Mode 20: dragging a plant 10 pixels or more swaps it with its neighbour on the longer way, if that makes a run; otherwise it only jumps 30 pixels that way, also at the edge of the field. If both ways are equal, up or down counts. From an empty square nothing happens.* Mode 24: a click turns the four plants round the point *clockwise*, if that makes a run; *otherwise they only twitch: each jumps 20 pixels clockwise. Nothing happens if one of the four is missing, right of column 6, below row 3 or once the level is over.*
- A run is three or more alike in a line. Each gives **one point; 75 win**, however long it is.
- **Suns** (type 4, 25 each) per run: its place in the chain (1, 2, 3 ... for runs that follow by falling) + length - 3, two more from length five on; never over five. So a run of three gives 1, of four 2, of five 5; a chain of three runs of three 1 + 2 + 3. *The run that brings the 75th point ends the game and gives none.*
- New plants fall in from above; the board is still again 80 updates after a plain move, 95 to 145 with a chain.
- The progress meter (board 0x5628) goes from 1 to 150 with the points.
- *The time without a move stands still once the level is over, lost or between rounds.*
- 1,500 updates without a move show a possible one. Without any left, all plants are replaced after 500; the same can be bought for 100.
- The first run opens the four packets; the fifth (repair) appears with the first hole *made after that, or with them if there is a hole already.*
