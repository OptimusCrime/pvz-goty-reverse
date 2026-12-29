# A zombie from its arrival to its end

Read from the code. Numbers of states, speeds and attacks: [zombies.md](zombies.md). Lines marked * were run in the emulator (`tools/zombie_rules.py`).

## One update (0x53f850)
1. Before play and while the level is lost only the zombies of the street, of the losing scene (0x6c at -2, -3, -4) and, before play, type 25 move; *in the introductions of modes 71 and 72 all do*.
2. State 2 counts down and is removed; 3 has its own routine; 1 goes on walking while it falls.
3. Otherwise: the countdown 0x68 (not while frozen or held), then the living part (0x53fd20): sounds, slow and freeze countdowns, height (0x64), the routine of its type (0x53faf0), walking, eating, loss of health without a head.
4. The flashes 0x54, 0x58, 0x5c count down; 0x74 fades it away and removes it at 0. Attached effects follow.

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

## Walking
- *Slowed ones move at 0.4 of their speed or half their animation. In a dance group one slowed member slows all five, one held, frozen or eating member stops all.*
- It drifts up or down by at most 1 per update to the height of its row, so roofs and row changes look smooth.
- The ones that walk to the right (0x5408d0): charmed ones, 17 after it has come up, 19 on its way out.
- All that walk to the right are removed past x 850 (0x53fc60).

## Eating (0x543f40, 0x542f30)
- Looked for every 4 updates, every 8 when slowed*: *4 health a bite, 200 in 200 updates, 100 when slowed.* First an enemy of the other side, then a plant.
- Overlap of 20 pixels with the plant is enough. Not eaten: 19, a jumping 17, flattened or carried plants, 21 and 46 unless they stand on water or in a pot. Type 12 flattens neither those two (0x543820) nor 2, 17, 20, 27 and an awake 14 or 15; 23 and 32 flatten 21, while 46 only loses health. In bowling levels no plant is eaten, and charmed ones eat none.
- On one square the order is pumpkin, plant, then what they stand on.
- *Type 12 turns the one that bites it, if it is awake: it walks back at once.* A turned one counts as gone for the level's end.
- Type 36 gives a wry face and later a change of row; the first bite only starts it. Types without that face change row sooner (plants.md).
- Type 21 with its ladder does not bite plants 3, 23 and 30 but puts the ladder on them, one per square; the others, except type 17, then climb it (0x5445f0).

## The jumpers*
| Type | Over plant 3 | Over plant 23 |
|---|---|---|
| 3 | leaps, walks on without the pole | bumps into it, loses the pole, eats |
| 18 | bounces over and goes on bouncing | loses the device, eats |

A leap over a ladder's square becomes climbing. In bowling levels type 3 jumps straight down.

## Losing things
| Part | When | Then |
|---|---|---|
| shield (0xd8): 1 door, 2 paper, 3 ladder | its health is 0 | 2: stands still, gasps, runs. Sounds of metal for 1 and 3 |
| head item (0xc4): 1 cone, 2 bucket, 3 helmet, 4 hard hat, 7 bobsled, 8, 9 of the plant heads | its health is 0 | hair appears; 7: all four fall off and walk |
| arm | below two thirds | not while the hands hold door or paper, nor in states 29, 51 to 54, 58 and height state 10; *in water, leaping (12), bouncing and under water (59) it does come off* |
| head | below one third | this is where the coin falls and where the level may end, not at the last bit of health |

Both keep three looks, changing below two thirds and one third. Flying ones, bobsledders in their sled, 12, 20, 22, 23, 25 and 32 lose no parts; 14 keeps its arm before it swims but can lose its head (0x53ee70, 0x53e830).

## Ends
- **Falls over (0x547d70):** state 1 if there is an animation for it; else gone at once. *14 only when it swims (55), 11 only in 60 to 62;* in 57 to 59 it is gone at once.
- **Burnt (0x547660):** *with less than 1,800 health of its own (0xc8, what it wears does not count) it is gone, charred if it stands free on the ground; from 1,800 on it loses 1,800 (type 23: 3,000 to 1,200).*
  Flying ones, those without a head, 19, 20, 26 to 31 *and 13 in its sled* first stand black for 300 (state 2). Type 25 loses the 1,800 too, but is never gone this way.
- **Mown (0x5472c0):** *12, 14, 16 in the air, 17, 19, 20, 22, 23, 24 and 32 vanish at once with an effect;* so do those in water, in a sled, in a leap, falling or rising. *The others are flattened (state 3).* Type 25 is not touched.
- **Machines (0x543410, 0x543680):** *12 and 22 explode at once when their health is gone. A spiked tyre (damage flag 0x20) stops them first: they explode 280 later;* 12 stands on its hind wheel meanwhile, in one of four cases (left of x 600) differently.
- Removing one (0x544fb0) stops its sound, takes the team of a sled or the prey of a 20 along and asks for the level's reward.

## Types with a plan of their own
- **Type 20:** target by weight among the squares, 10,000 for one with a plant, 1 for an empty one; no graves, no squares of kind 2, no plants 11 and 47, no second one on the same square.
  *The last plant of types 1, 9 and 41 that no other is after is left alone: with one of them none was taken, with two one, with four three.*
  It falls 8 per update; the shadow of its target appears first. *Plant 37 beside the target throws it back: gone after 457 updates instead of 816, and the plant stays.*
- **Type 8:** walks in for a while, then calls four of type 9: above, below, 100 left and right, only into rows that exist and have the same ground. Lost ones are replaced
  when it reaches beat 12 of the dance (0x54 of its count runs), unless it has lost its head, *is eating, frozen or held*, or is past x 700. Every beat is 20 updates, 23 beats a round, the same for all because it comes from the program's clock.
- **Type 17:** under ground to x 10, rises to a height of 20, turns; a taken pickaxe (plant 31) brings it up where it is, after 200.
- **Type 19:** turns and leaves when its own countdown ends, *only from state 0, and not if charmed or without a head*.
- **Type 13:** the sled keeps its row's ice alive; where the ice ends, 6 health per update. All four sit in one record group: 0xf0 the leader, 0xf4 to 0xfc the others.
- **Type 22:** takes the leftmost plant of its row that is at least 100 left of it, *never types 21 and 46*.
- **Graves:** risen ones start 200 deep and need 150 updates, in water 150 deep and 50. Then the state their type starts with.

## Looks
- Dressing (0x5388b0, 0x538bb0): the shared picture parts are hidden and shown per type; in water rows also the ring. The three typed words for moustache, sunglasses and dance change parts here (three moustaches at random).
- Colours: frozen and slowed blue, charmed reddish, burnt black, just hit brighter; type 25 pulses below a tenth of its health.
- Water, portals and the edge of the house cut the picture off (0x542a80, 0x548b90).
- The dance group has a light on it: from 700 updates on it changes colour every 100, five colours.
- No shadow while jumping (*states 12 and 52, and 14's leap*), rising, falling over (*state 1 only*), in water, under ground, for 12, 22 and 25, and in mode 23. *It stays under a bouncing 18, a flying 24, and in states 2 (burnt) and 3 (mown).*
