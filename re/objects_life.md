# Loose objects: what happens to coins, fixed items, mowers and shots after their start

Read from the code. Lines marked * were run in the emulator (`tools/object_rules.py`, `tools/more_rules.py`, `tools/ways_board.py`, `tools/ways_play.py`, `tools/ways_play2.py`). Values and movement at the start: [pickups.md](pickups.md), [projectiles.md](projectiles.md).

## A coin that was picked up (0x435dc0, 0x434bd0)
- Each update it goes 1/21 of the way that is left, on both axes, and shrinks when closer than 20 pixels; within 8 (sun) or 12 (money) it is added and gone.
  *From the middle of the lawn 86 updates for sun, 75 for money.* So the amount is not yet there when a click is judged; sun still flying counts for the packets (0x41f540).
- *Goal: sun 15, 0; money 39, 558, with the shop open 662, 546, in the garden or with the neighbour there 442, 558; the three trophies for new modes (25 to 27) 35, 487, with a message, after setting the player's 0x34c, 0x350 or 0x364; they stay until the message is gone.*
- Sizes: *type 5 half, 6 double*, all others 1.
- Sun picked up while a packet waits only for its price lets that packet flash.
- **Shown in the middle** (level prizes): *350 updates to the middle, quick at first and slowing down; 400 to grow to twice its size*, by a double S curve. They end the level when picked up.
  Money bursts out of some (0x435dc0): *type 8 one of type 3; 18 five of type 2; 22 five of type 3; any prize of level 50 three of type 3; in the vase levels 8 five and 18 two of type 2; in modes 60 and 70 20 one of type 3, 18 five of type 2, and there 19 and 24 lead to the next round too.*
- **Type 16** (a packet lying on the lawn) goes into the hand instead, and lies there again if it is put back. *In the last 300 of its time it blinks: half of every 60 updates it is a little clear.*
- **Types 17 and 19** (a plant for the garden) shine for 200, then fade; *with 32 plants in the first garden only a message*. **Types 23 and 24** (chocolate) *count at player 0x254, which starts at 1,001 for one.*
- *In level 11 of the first round the first money of type 1 or 2 shows a hint.*
- *Loose things move and age in states 3 and 5 only, in modes 71 and 72 always (0x435290).*
- **Marked coins** (0x436d30, asked once when a coin is made, kept at 0xc8): the types shown in the middle, 25 to 27, and money of types 1 and 2 in level 11 of the first round until some has been dropped there (board 0x5764). When it lands such a coin gets a marker effect and 0xc9 is set.
- Lying time (in mode 31 only while a round plays): 750, or 1,500 for types 3, 17, 23 and those marked at 0xc9; a packet (16) in the vase levels and mode 18 1,500; in the garden everything 6,000.


**Drawn (0x435560).**

| Type | Picture |
|---|---|
| 1, 2 | *the coin with a shine behind it* |
| 3 | *animation with the big glow* |
| 4 to 6 | *only their animation* |
| 7 | the packet of the level's prize |
| 8, 9, 18, 20 | *trophy, shovel, money bag at half size* |
| 10 to 15 | *almanac, keys, vase, can, taco, note* |
| 16 | the packet, clear by half while in hand |
| 17, 19 | *present; once taken the plant at 0.7 of its size. The glow is behind 17 always, behind 19 only once it is taken* |
| 21, 22 | *the trophy with the flower at 0.6* |
| 23, 24 | *chocolate with a glow* |
| 25 to 27 | *a present, open once taken* |

## Fixed items (kind at 0x8, look or state at 0xc, column and row at 0x10, 0x14, count at 0x18)
| Kind | What | Course |
|---|---|---|
| 1 | grave | *rises 1 per update from its start to 100*; *a type 11 sinks the stone by 10 to 40 pixels over 400, the earth before it stays (0x451f90)* |
| 2 | crater | *counts down 18,000, half filled below 9,000, fades in its last 25; own pictures for water by day and night and for the roof, there another from column 5 on; scenes 1, 3, 5, 6 and 8 have the night's water, 1, 3, 6 and 8 the night's ground, the roof looks the same by night; on water it moves up and down in 200 updates (0x452450)* |
| 3 | ladder | *goes with its plant (also when that is flattened), by a type 20 in its row, an explosion in reach (0x421460: type 2 one square, type 15 three), or when a type 31 within two squares takes it* |
| 4, 5 | gates, round and square | open, stay, close by animation; drawn over the lawn |
| 6 | food in the aquarium game | |
| 7 | vase | *light from 0 to 50 when a type 25 stands on a neighbouring square, back when it goes*; *its content shows through as the light grows, the front going from alpha 255 to 58* |
| 8 | animal under plants (mode 49) | |
| 9 | put down by the garden's tools and by feeding the tree | not followed further |
| 10 | the garden's snail | keeps a trail of twelve places, *only every second one is drawn, from alpha 60 for the newest down to 16; it lights up under the pointer (0x452280)* ([garden.md](garden.md)) |
| 11 | rake | see below |
| 12 | brain | flashes when bitten (0x4c); taken ones shrink away in state 29 |

**Rake (0x40ee20, 0x453380).** Bought in packs of three (player 0x24c); one is used up per level. *It lies in column 7, in a random one of the first five rows that is grass, so not in water*; *in the vase levels just left of the first vase*. The first zombie that may use its row comes there.
When a zombie touches it, it swings for 200 updates; at 80 % of the swing *one* zombie takes 1,800: the first in the list that still touches it, *also when three stand there*. *Gone 167 updates after the hit.*
None where graves cannot be (the vase levels excepted), *and none in modes 20, 24, 28*.

## Mowers
- The kind for water (0x45e400): between x 26 and 660 it dives, 2 pixels per update to 28 deep, and comes up at the other side; it has animations of its own for that.
- *An ordinary one in a water row sinks as soon as it is past x 50 (0x45e8f0): it gets no further and hits nothing beyond.*
- Flattened (0x45f0c0): lies flat for 500 updates, then goes; it does not take part any more.

- **Drawn (0x45ec90):** *standing ones are one kept picture, moving and flat ones an animation. The shadow goes with it by day and night (own picture), 1.2 times as high on the roof; flat ones and the diving one for water have none. That one is cut off below its waterline while it goes down or comes up. The typed word changes the look of the ordinary one only.*

## Shots
- **Drawn (0x476570):** *a picture for each kind, only 6 is an animation and 13 looks like 0. Sizes: 9 1.1, 10 0.95, 11 0.9, 12 0.8; 4 grows from 0.3 to 1 in its first 30 updates. Those that fly left (0x58 is 4) are mirrored, unless they are turned.*
- **Size for hits (0x476c10):** the picture's size for most. Kinds 0, 1 and 13 begin 15 further left, their width grows by 15 as well; 3 and 5 are 60 wide and begin 20 further right; 6 is 10 narrower; 8 is 25 longer to the left; 11 is 230 x 230 round its middle.
- **Shadow (0x476900):** *none for kind 4; 3 times as wide for 11, 1.6 for 2, 3, 5, 10 and 12, 1.4 for 6, 1.3 for 1. That of a lobbed one shrinks with its height, 200 in (200 + height). It lies 30 lower when the shot came from raised ground and is over flat ground, 30 higher the other way round.*
- **Through a type 22 (0x476d00):** kind 0 becomes kind 6, kind 1 becomes kind 0 (0x476e50); the column is kept, so one torch works once.
- **Raised zombies (0x4750a0, 0x474e90):** *kinds 0, 1, 4, 6 and 7 pass a zombie on raised ground (its 0xbe), unless they started on such a square themselves or move by 6 or 9. Kinds 2, 3, 5, 8, 10 and 12 hit it.*
- **Sound (0x475d60):** *kinds 10, 12, 6 (what it hits beside its target), 3 and 5 have one of their own instead of the splat. A helmet of kind 2 (0xc4) rings instead of the splat, kinds 1, 3 and 4 besides it; not with 10 and 6.*
- pictures are turned by the way they fly for lobbed kinds and those going round.

## A plant as a picture (0x46c4d0)
On packets, in hand and as preview: *48 looks like the plant it copies in colour set 1, for 4, 12, 16, 17 and 36 in set 16; 19 has set 17 unless another is given. In mode 39 types 1, 3 and 38 are 1.5 times as large, 20 further left and 40 higher. 52 is turned round, 50 is a nut 1.4 times as large. Packets of zombies show the zombie, 72 at 0.8.*

## The last enemy, looks
Other pictures of head and jaw below 80 and 50 % of its health (0x545dc0), *smoke below 50 %, a third cloud below 10 % (0x54b660). The smoke is made only when the head comes down (state 86)* and is taken away when the head is up again (90). When it breathes, an effect for fire or ice comes from its jaw (0x54a3f0). It is drawn in five layers so that legs, body and arm stand between the rows (0x54b4a0). Its ball is made by 0x54a5f0 and rolled by 0x54a7e0, which flattens the plants and mowers it meets, until x -180. Its defeat: [boss.md](boss.md).
When the arm goes up its bungees leave with it; one held fast by butter (0xb0) is removed on the spot, with what it leaves behind (0x549e10).
