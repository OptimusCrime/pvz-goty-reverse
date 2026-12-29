# The garden: tools, moving, clock, snail and tree

Read from the code. What plants want, pay and drop, and the numbers of the snail: [garden.md](garden.md). The shop: [shop.md](shop.md).
Lines or cells marked * were run in the emulator (`tools/garden_rules.py`, `tools/ways_plants.py`, `tools/ways_play.py`, `tools/ways_play2.py`). Nothing here was observed in the running game.

## Places
| Garden (object + 8) | Spots | Takes | Next |
|---|---|---|---|
| 0 greenhouse, scene 7 | 32 in 8 x 4 (0x725120) | *every type* | 1 |
| 1 mushrooms, scene 6 | 8 loose spots (0x725320) | *every type* | 3 |
| 3 aquarium, scene 8 | 8 loose spots (0x7253a0) | *only 16, 19, 24, 43* | tree |

- A spot is hit in a box of 80 x 85. Spots are four numbers: x, y, column, row.
- *Gardens not owned are skipped (0x52f790): with only the tree, the first click goes there. From the tree (mode 50) it is back to the greenhouse.*
- *Full means 32 plants in the greenhouse. Those in the wheelbarrow, the mushroom garden and the aquarium do not count* (0x52bf60). When asked for the shop or a find, pots still lying on the ground count too.
- New plants always go to the greenhouse.
- *Pots stand in the greenhouse always, in the mushroom garden only under water plants that have grown past the sprout, in the aquarium never. The plant's size is 0.5 at age 1, then 0.75 and 1; the sprout (age 0, picture of type 51) and the pot are full size.*
- **Drawn (0x52b920):** *a plant that faces left is mirrored. Water plants (16, 19, 24, 43) stand in a pot of their own look. Colour sets: 15 for the sprout, except of a marigold (38), 17 for 19 and 24 in the aquarium, 18 for 9, else the plant's own.*

## The clock
The computer's own clock and local date are used, nothing counts while the game is closed.
- "Today" (0x52d300) is: less than an hour ago, or no later calendar day. *Served at 23:30, a plant is content at 0:10 and not at 0:31.*
- **A new day (0x52d400)** is looked for all the time, for full-grown plants last watered more than an hour ago and on an earlier day: *others start again at no waterings and no wish; water plants get a new wish at once.*
- **Clock put back:** *if one of a plant's four times lies in the future, all four are set to 0* (0x530940). *For the snail its waking time becomes 2 and the chocolate time 0* (0x52ef60). So nothing is gained, and nothing stays blocked.
- *After water a plant is thirsty again in 8 to 16 seconds, in the lesson always after 7:* the time stored is up to 8 seconds back (9 in the lesson).

## Tools
| Held | Slot | Tool | Effect |
|---|---|---|---|
| 9 | 6 | can, golden can | one plant; golden: all thirsty ones round the pointer |
| 10, 11 | 7, 8 | plant food, spray | one is used up |
| 12 | 9 | music | no stock |
| 13 | 10 | chocolate | plant or snail |
| 14 | 11 | glove | *picks the plant up (then held kind 3)* |
| 15 | 12 | for sale | asks for a price |
| 16 | 13 | wheelbarrow | puts in, or takes out |
| - | 14, 15 | tree food (mode 50 only), next garden | |

- *Slots are 70 wide and 72 high from x 30, or from 0 when all eight are there. Missing ones leave no gap.* Food, spray and chocolate stay visible at stock 0 but cannot be picked up.
  The sign needs the first adventure finished, the arrow any second place.
- A tool works on the plant the pointer has lit (plant 0x145). *With none lit it is put back unused.* The can also looks for a thirsty plant a little up and left.
- *Food and spray are taken from the stock at the click; the effect comes when the tool's animation ends, 79 updates later for food (0x52f520, 0x52dd10). Used on a plant that wants something else they are lost.*
- *The golden can waters what has its middle within 89 left to 70 right and 80 above or below of the pointer.*
- **Chocolate** (0x52bed0): *only full-grown plants whose wish was met today, not again within 300 seconds.* The snail takes it when none is working.
- **Look (0x52cfc0),** plant state: 0 thirsty, dry pot, also a sleeping plant that wants nothing; *0x2b wants nothing; 0x2c other wish; 0x2d served today, with a glow on the pot, or on the plant where it has none.* Night plants sleep in the greenhouse, *but not on the day their wish was met*.
- **Speed of the plants' movement (0x530540):** *10 to 15 pictures a second, 15 to 20 for 0, 5, 7, 18, 28, 38, 40 and 52, 12 for 4; twice that, at least 25, for 300 seconds after chocolate. The plant's other animations take over speed and moment of the body when it changes.*
- **Nothing done for 3,000 updates*:** tools and buttons are hidden until the pointer moves (challenge state 8).

**The row, drawn (0x41bbb0, 0x41b990).** *Each owned tool has a frame, 70 apart; the tool in hand leaves its frame empty, and the glove's stays empty while it holds a plant. Under food, spray, chocolate and tree food stands the number left. With none left the picture is darker: 96 of 255 for the two foods, 128 for spray and chocolate; the tree's food also while the tree is being fed.*
*The food flashes in step 0x1a of the lesson. The wheelbarrow shows its plant at the sizes it has in hand, and stands 7 lower with it. When the row slides away it moves up 72 in 50 updates.* The arrow stands at x 566 and can be hidden (0x105).
**Clicks (0x5302a0).** *Every click sets the clock for sliding away back to 3,000 and brings the row back. The right button taps the glass of the aquarium, with an empty hand on nothing; the left button never does. The glove does nothing to the wheelbarrow's slot in mode 50.*

## Moving and selling
- The wheelbarrow holds one plant. *In it the plant wants nothing, and it travels to every garden; set down in the wrong garden, on a taken place or beside all places it stays in. A glove plant is put in by a click on its slot if it is empty; the glove takes one out.*
- Moving keeps everything the plant had; *the pot goes along (0x52e170)*.
- **Selling (0x52c1d0):** the shopkeeper names the price and asks. *Yes: the money comes, the record goes, later records move up one and the plants on the board are renumbered. No: nothing changes.*
- **Leaving (0x530ed0):** *a tool under way takes effect at once; coins already picked up are counted; coins still lying are lost.* The snail's place is kept.

## The lesson
Starts with the shopkeeper on the first visit; a player without plants gets two sprouts of type 38, three waterings each. Board 0x559c:
0x16 take the can, 0x17 water, 0x18 go on, 0x19 to the shop (when one wants food), 0x1a feed (five free, filled up again when they run out), 0x1b once every plant has grown.

## Snail
- With an empty hand it can only be woken. *With chocolate in hand it stops* and shows a bubble *if it can have some*.
- Speed 6, with chocolate 12 and a trail of twelve pictures. Slower when nearly level with its goal.
- It takes coins within 20 pixels. *Only the coin it is already heading for counts as nearer: 20 pixels, and up to 40 more as its age goes from 3,000 to 6,000. The age of other coins does not matter (0x52e730).*
- It lives in the greenhouse only.
- Chocolate falls in levels only with a snail and fewer than 10 in stock (0x52bf30).

## The tree (mode 50)
Height is player 0x120; buying sets it to 1. Object: board 0x178, state 0x54, countdown 0x58, line 0xb8.

| State | Meaning |
|---|---|
| 0 | nothing, or being fed |
| 0xb | has grown: 120 updates, the number changes and jumps |
| 0xc | *its line after growing, 1,000 updates* |
| 0xd | silent: 700 to 1,000, at the start up to 1,500 |
| 0xe | *speaks by itself, 400 updates* (600 for a repeat) |

- *The clock runs only while the game is in play (app 0x91c is 3).*
- One food at a time; the stock falls at the click, it grows when the animation ends. Achievement 18 at height 100.
- *Food may be dropped in a box that widens with height: x 275 to 450 at 1, 155 to 460 from 12 on.*
- **After growing*:** line number height - 1, up to 49; 800 at exactly 100, 900 at 500, 1000 at 1,000, 1100 above that.
- **By itself:** *height 1 always 600. Otherwise a third each: a line from 101 on (ten of them); one from 201, 301 or 401 on by height* (five each; 12 and 50 are the limits); *500, the introduction to a repeat* (from height 5; *before that the second group again*).
- **Repeats*:** one of lines 2 to height - 1, at most 48. Before that, 1 in 47 each: 800 from height 100, 900 from 500, 1000 from 1,000.
- The number is drawn from height 50 on. First visit without food: five free.

**Typed words (0x41ea90)** need a height for three looks: 100, 500 and 1,000. Too small a tree gives a message in play and a buzzer. Which look is which: [board_life.md](board_life.md).

