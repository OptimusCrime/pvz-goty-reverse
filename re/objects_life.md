# Loose objects: what happens to coins, fixed items, mowers and shots after their start

Read from the code. Lines marked * were run in the emulator (`tools/object_rules.py`). Values and movement at the start: [pickups.md](pickups.md), [projectiles.md](projectiles.md).

## A coin that was picked up (0x435dc0, 0x434bd0)
- Each update it goes 1/21 of the way that is left, on both axes, and shrinks when closer than 20 pixels; within 8 (sun) or 12 (money) it is added and gone.
  *From the middle of the lawn 86 updates for sun, 75 for money.* So the amount is not yet there when a click is judged; sun still flying counts for the packets (0x41f540).
- Goal: sun 15, 0; money 39, 558, elsewhere when the shop is open or in the garden; the three trophies for new modes (25 to 27) 35, 487, with a message, after setting the player's 0x34c, 0x350 or 0x364.
- Sizes: *type 5 half, 6 double*, all others 1.
- Sun picked up while a packet waits only for its price lets that packet flash.
- **Shown in the middle** (level prizes): 350 updates to the middle and 400 to grow to twice its size, by a double S curve. They end the level when picked up. What bursts out of them as well: 8 and 20 three of type 1; 18 two of type 5 (five in the late levels); 22 three of type 5; level 50 three of type 3.
- **Type 16** (a packet lying on the lawn) goes into the hand instead, and lies there again if it is put back.
- **Types 17 and 19** (a plant for the garden) shine for 200, then fade; with 32 plants in the first garden only a message. **Types 23 and 24** (chocolate) count at player 0x254, which starts at 1,001 for one.
- In level 11 of the first round the first money shows a hint.
- **Present** (0x436d30): what may not be clicked away: the prizes and the first money of level 11.
- Lying time: 750, or 1,500 for types 3, 17, 23 and those marked at 0xc9; a packet (16) in the vase levels and mode 18 1,500; in the garden everything 6,000.

## Fixed items (kind at 0x8, look or state at 0xc, column and row at 0x10, 0x14, count at 0x18)
| Kind | What | Course |
|---|---|---|
| 1 | grave | *rises 1 per update from its start to 100*; a type 11 sinks it over 400 |
| 2 | crater | *counts down 18,000*, half filled below 9,000, fades in its last 25; own pictures for night, water, roof |
| 3 | ladder | stays until plant or crater |
| 4, 5 | gates, round and square | open, stay, close by animation; drawn over the lawn |
| 7 | vase | *light from 0 to 50 when a type 25 stands on a neighbouring square, back when it goes*; at 50 its content shows |
| 8 | animal under plants (mode 49) | |
| 10 | the garden's snail | with a trail of twelve pictures when fed ([garden.md](garden.md)) |
| 11 | rake | see below |
| 12 | brain | flashes when bitten (0x4c); taken ones shrink away in state 29 |

**Rake (0x40ee20, 0x453380).** Bought in packs of three (player 0x24c); one is used up per level. *It lies in column 7*, in the vase levels left of the first vase, in a random row that is planted first. The first zombie that may use its row comes there.
When a zombie touches it, it swings for 200 updates; at 80 % of the swing whoever is there takes 1,800, once. *Gone 167 updates after the hit.*
It does not lie where graves cannot be, and not in modes 20, 24, 28.

## Mowers
- In water (0x45e400): between x 26 and 660 it dives, 2 pixels per update to 28 deep, and comes up at the other side. The one for water moves on its own animation.
- Flattened (0x45f0c0): lies flat for 500 updates, then goes; it does not take part any more.

## Shots
- **Size for hits (0x476c10):** the picture's size for most. Kinds 0, 1 and 13 begin 15 further left, their width grows by 15 as well; 3 and 5 are 60 wide and begin 20 further right; 6 is 10 narrower; 8 is 25 longer to the left; 11 is 230 x 230 round its middle.
- **Through a type 22 (0x476d00):** kind 0 becomes kind 6, kind 1 becomes kind 0; the column is kept, so one torch works once.
- **Small ones:** the shots 6 and 9 and those going up fly over type 24 on the ground (0x4750a0).
- Sound by kind and by the shield or helmet hit; pictures are turned by the way they fly for lobbed kinds and those going round.

## The last enemy, looks
Jaw and smoke from 50 and 20 % on (0x54a3f0); drawn in five layers so that legs, body and arm stand between the rows (0x54b4a0). When defeated it leaves to the left with its head hanging, and what stands below the ball is squashed (0x54a7e0).
The arm's bungees leave with it, those already on the way are removed (0x549e10).
