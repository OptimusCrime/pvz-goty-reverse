# A zombie from its arrival to its end

Read from the code. Numbers of states, speeds and attacks: [zombies.md](zombies.md). Lines marked * were run in the emulator (`tools/zombie_rules.py`, `tools/ways_zombies.py`, `tools/ways_fight.py`).

## One update (0x53f850)
1. Before play and while the level is lost only the zombies of the street, of the losing scene (0x6c at -2, -3, -4) and, before play, type 25 move; *in the introductions of modes 71 and 72 all do*.
2. State 2 counts down and is removed; 3 has its own routine; 1 goes on walking while it falls.
3. Otherwise: the countdown 0x68 (not while frozen or held), then the living part (0x53fd20): sounds, slow and freeze countdowns, height (0x64), the routine of its type (0x53faf0), walking, eating, loss of health without a head.
4. The flashes 0x54, 0x58, 0x5c count down; 0x74 fades it away and removes it at 0. Attached effects follow.

*It starts at x 780 to 819, 40 further in a big wave. Once the player has made faces, every type 1 is a type 33 instead, with one of them at random (0x160).*

## Height (0x64)
| Value | Meaning |
|---|---|
| 0 | on the ground of its row |
| 1, 2 | sinks into water to -40, comes up again (type 11 twice as fast) |
| 3 | pulled under by plant 19 |
| 4, 5 | up to 30, down from it: raised ground, square kind 4 |
| 6 | climbs a ladder: 0.8 per update to 90 (120 on raised ground), those slower than 0.5 are pushed 0.5 forward per update* |
| 7 | falls back to the ground, 1 per update, type 3 in state 11 twice as fast |
| 8 | on the roof in the street and losing scenes |
| 9 | hangs from a type 20, not drawn by itself |
| 10 | mode 23, swims |

**Water:** checked at x + 75 and x + 45, both must be water, and not past x 680. It then gets the ring and splashes; with ice on the pool it freezes at once instead (board 0x5630).
*Type 11 climbs out at x 25, a charmed one right of 640; without its head it dies as soon as it swims.*

## Walking
- *Slowed ones move at 0.4 of their speed or half their animation, type 12 as fast as before. In a dance group one slowed member slows all five, one held, frozen or eating member stops all.*
- It drifts up or down by at most 1 per update to the height of its row, so roofs and row changes look smooth.
- The ones that walk to the right (0x5408d0): charmed ones, 17 after it has come up, 19 on its way out.
- All that walk to the right are removed past x 850 (0x53fc60).
- *Without an animation there is no ground track to follow: types 8, 9, 13, 14, 16, 18, 11 in water and any in states 12 and 32 would go by their own speed 0x34, the others mostly stand (0x53f440).* It does not happen, as every type has one.

## Eating (0x543f40, 0x542f30)
- Looked for every 4 updates, every 8 when slowed*: *4 health a bite, 200 in 200 updates, 100 when slowed.* First an enemy of the other side, then a plant.
- *An enemy is bitten from an overlap of 20 on, from 0 if it is itself eating; never one that falls, flies, is under the ground, hangs from a 20 or is a 20 on its way.*
- Overlap of 20 pixels with the plant is enough. Not eaten: 19, a jumping 17, flattened or carried plants *(one that a 20 only holds is)*, *for those on land all that stands in the water,* 21 and 46 unless they stand on water or in a pot. Type 12 flattens neither those two (0x543820) nor *2, 17, 19, 20, 27 and an awake 14 or 15; the same holds for type 22, and in the zombie puzzles both flatten brains*; 23 and 32 flatten 21, while 46 only loses health. In bowling levels no plant is eaten, and charmed ones eat none.
- *A bite takes nothing from an awake 2, 12, 14, 15 or 20, from a type 4 that has come up, and from one in states 3, 4, 47 and 48, so for a while also from a new 16 or 33. Type 27 goes off at the first bite. A type 17 zombie under the ground bites only a type 4 that is not armed.*
- On one square the order is pumpkin, plant, then what they stand on.
- *Type 12 turns the one that bites it, if it is awake: it walks back at once.* A turned one counts as gone for the level's end.
- Type 36 gives a wry face and later a change of row; the first bite only starts it. Types without that face change row sooner (plants.md).
- Type 21 with its ladder does not bite plants 3, 23 and 30 but puts the ladder on them, one per square; the others, except type 17, then climb it (0x5445f0), *each only once per square*.

## The jumpers*
| Type | Over plant 3 | Over plant 23 |
|---|---|---|
| 3 | leaps, walks on without the pole | bumps into it, loses the pole, eats |
| 18 | bounces over and goes on bouncing | loses the device, eats |
| 14 | leaps, swims on without its dolphin | bumps into it, loses the dolphin, eats |

*Without a head none of 3 and 14 leaps. Type 3 also drops its pole at a brain.*

A leap over a ladder's square becomes climbing. In bowling levels type 3 jumps straight down.

## Losing things
| Part | When | Then |
|---|---|---|
| shield (0xd8): 1 door, 2 paper, 3 ladder | its health is 0 | 2: stands still, gasps, runs. *It gasps only if the hit did not skip the shield (flag 1).* Sounds of metal for 1 and 3, *not from hits with flags 2 or 8* |
| head item (0xc4): 1 cone, 2 bucket, 3 helmet, 4 hard hat, 7 bobsled, 8, 9 of the plant heads | its health is 0 | hair appears; 7: all four fall off and walk |
| arm | below two thirds | not while the hands hold door or paper, nor in states 29, 51 to 54, 58 and height state 10; *in water, leaping (12), bouncing and under water (59) it does come off* |
| head | below one third | this is where the coin falls and where the level may end, not at the last bit of health |

Both keep three looks, changing below two thirds and one third; *a heavy hit skips the middle one, and what is over goes on to the body (0x545ab0)*. *So do 12, 23 and 32 with their own health; 22 changes once, below two thirds.
The loss of the head ends a hold. With damage flag 0x10 no part is seen to fall, and heads of types 26 to 31 never are; 18 loses its device with the head, 1 its flag.* Flying ones, bobsledders in their sled, 12, 20, 22, 23, 25 and 32 lose no parts; 14 keeps its arm before it swims but can lose its head (0x53ee70, 0x53e830).

## Ends
- **Falls over (0x547d70):** state 1 if there is an animation for it; else gone at once. *14 only when it swims (55), 11 only in 60 to 62;* in 57 to 59 it is gone at once.
  *On land the body fades for 100 after the fall and is gone 249 after death, in water 10 and 106 (type 0). Types 23 and 32 shake the picture twice as they fall. With damage flag 0x10 no body stays, except of 23 and 32.
  One fall in a hundred is a very long one: at most five others left, not slowed, not before level 6 in the first adventure.*
- **Burnt (0x547660):** *with less than 1,800 health of its own (0xc8, what it wears does not count) it is gone; a charred figure stays if it was free on the ground, not after a leap, a fall, under the ground or in water; from 1,800 on it loses 1,800 (type 23: 3,000 to 1,200).*
  Flying ones, those without a head, 19, 20, 26 to 31 *and 13 in its sled* first stand black for 300 (state 2). Type 25 loses the 1,800 too, but is never gone this way.
- **Mown (0x5472c0):** *12, 14, 16 in the air, 17, 19, 20, 22, 23, 24 and 32 vanish at once with an effect;* so do those in water, in a sled, *in a leap, falling, burnt or rising. The others are flattened (state 3) and lose shield and head item, 5 and 18 the head too.* Type 25 is not touched.
- **Machines (0x543410, 0x543680):** *12 and 22 explode at once when their health is gone. A spiked tyre (damage flag 0x20) stops them first: they explode 280 later;* 12 stands on its hind wheel meanwhile, in one of four cases (left of x 600) differently.
- **After the loss of the level (0x549310)** *the winner is put in front of the house: by day or night at y 290 with its x kept, at the pool 80 further left, on the roof at x -180 and y 250 with height state 8; 12, 23 and 32 stand up to 30 lower, 7 and 12 at other x. Type 3 drops its pole. It is then drawn only after 1,500 of the losing scene.*
- Removing one (0x544fb0) stops its sound, takes the team of a sled or the prey of a 20 along and asks for the level's reward.

## Types with a plan of their own
- **Type 20:** target by weight among the squares, 10,000 for one with a plant, 1 for an empty one; *no graves*, no squares of kind 2, *no plants 11 and 47, no second one on the same square; if nothing is left it is removed. In the bowling levels plants count as empty squares.*
  *Of one square it takes 35 first, then the plant, the pumpkin, what they stand on; a leaping 17 and flat ones stay. A 43 taken leaves a 16.*
  *The last plant of types 1, 9 and 41 that no other is after is left alone: with one of them none was taken, with two one, with four three.*
  It falls 8 per update; the shadow of its target appears first. *Plant 37 beside the target throws it back: gone after 457 updates instead of 816, and the plant stays.*
- **Type 8:** walks in for a while, then calls four of type 9: above, below, 100 left and right, *only into rows that exist and are not water, in mode 38 into rows without ground only from wave 5; they are on its side.* Lost ones are replaced
  when it reaches beat 12 of the dance (0x54 of its count runs), unless it has lost its head, *is eating, frozen or held*, or is past x 700. *Charmed it lets its four go; a charmed 9 leaves the group.* Every beat is 20 updates, 23 beats a round, the same for all because it comes from the program's clock.
- **Type 17:** under ground to x 10, rises to a height of 20, turns; a taken pickaxe (plant 31) brings it up where it is, after 200.
- **Type 19:** turns and leaves when its own countdown ends, *only from state 0, and not if charmed or without a head*.
- **Type 13:** the sled keeps its row's ice alive; where the ice ends, 6 health per update. All four sit in one record group: 0xf0 the leader, 0xf4 to 0xfc the others.
- **Type 22:** takes the leftmost plant of its row that is at least 100 left of it, *never types 21 and 46; on one square in the same order as type 20.*
- **Type 16:** *in the zombie puzzles it lets go of its balloon over a brain; in mode 44 it sinks 0.1 per update left of x 720 and lands at -35.*
- **Graves:** *risen ones start 200 deep and need 150 updates, in water 150 deep and 50.* Then the state their type starts with.

## Looks
- Dressing (0x5388b0, 0x538bb0): the shared picture parts are hidden and shown per type; in water rows also the ring. The three typed words for moustache, sunglasses and dance change parts here (three moustaches at random).
- Colours: *frozen and slowed blue*, charmed reddish, *burnt black, just hit brighter; type 25 pulses below a tenth of its health; in mode 23 greenish below 100.*
- *Water* (0x541a40), portals *and the edge of the house* (0x548b90) *cut the picture off: in the losing scene the winner shows from x -123 on by day and night, from -172 at the pool, from -220 on the roof and there only above y 187.*
- *An old way to draw a zombie from one picture (0x540860, 0x540950) is left over. It is meant for a zombie without an animation, but every type is made with one, so it never runs; forced to, it asks for the cells of a picture at address 0.*
- *Frozen ones get a block of ice at their feet, one part behind and one in front (0x542a80), not in water and not type 25. What holds a zombie (0xb0) is drawn on its head (0x542bc0). A shield just hit shakes up to 3 pixels aside.*
- *Type 8 has a light above and below it (0x541800), its four have none: one colour up to 700 updates, then another every 100, five in all; none in states 0, 1, 40 and 41.*
- *Shadow (0x548c40): 1.5 times as large for 23 and 32, 0.8 for 8 and 9, 0.6 for 24; under a 20 it grows from 0.1 to 1.5 as that comes down.*
- No shadow while jumping (*states 12 and 52, and 14's leap*), *as the team of 13 jumps into its sled (18) and as 11 goes under (58)*, rising, falling over (*state 1 only*), in water, *pulled under, on the roof of the losing scene*, under ground, for 12, 22 and 25, *for a 20 thrown back*, and in mode 23. *It stays under a bouncing 18, a flying 24, and in states 2 (burnt) and 3 (mown).*
