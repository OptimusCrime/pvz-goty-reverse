# The shop

Read from the code. All prices and places: [shop.csv](shop.csv). Text between * or cells marked * were run in the emulator (`tools/garden_rules.py shop`, `tools/ways_screens.py`). Nothing here was observed in the running game.

## Pages
- *Page 1 always, 2 from level 42, 3 from level 45, 4 when the first adventure is finished* (0x49afd0). *In a later adventure all pages are shown at every level.* The arrows only appear from level 42 *or in a later adventure*; *they skip hidden pages and go round.*
- Eight places a page (0x4992d0): four at x 422 + 74i, y 206, four at x 372 + 74i, y 310. Click box 50 x 87.
- Turning a page closes the trunk and shakes it for 50 updates; opening takes 150. *It jumps by one pixel up or down at random, with the buttons, and lies still for the last 35 (0x49aad0). Then the buttons come on, unless a line waits for a click.* While it is shut nothing can be bought, *nor in the first 120 updates of the shop* (store 0x180, 0x49be60).
- *The background is the night one at levels 11 to 20, 31 to 40 and 50; while the trunk is shut or moves no items are drawn (0x49a030).*

## What can be had
Asked in this order (0x499ce0):
1. **Not offered yet (0x499630):** nothing is drawn and the pointer finds nothing. *Until the first adventure is finished: 2 and 3 before level 35, 5 and 6 before 41, 23 before 42, and 4, 7, 8, 29 altogether.*
2. **"Coming soon" (0x4994a0):** drawn with price and these words, has a line, can not be bought: *marigolds before the first adventure is finished, the wheelbarrow without a second garden, tree food until the tree has been visited once* (its first visit sets the stock).
3. **Sold out (0x499530):** in the table.

| Item | *Paid* | *Written into the record* | *Sold out at* |
|---|---|---|---|
| 0 to 8 plants 40 to 48 | 0: 5,000 | 1 | 1 |
| 9 (on no page) | 2,000, 5,000 | one more | 2 |
| 10 to 12 marigolds | 2,500 | day number, and a sprout in the greenhouse | bought today; or 32 plants in the greenhouse |
| 13 golden can | 10,000 | 1 | 1 |
| 14 plant food, 15 spray | 750, 1,000 | 1,000 + number, five more | 1,016 |
| 20 snail | 3,000 | the time | 1 |
| 21 seed slot | 750, 5,000, 20,000, 80,000 | one more | 4 |
| 24 rake | 200 | 3 uses | while any is left |
| 27 tree | 10,000 | 1, and height 1 | 1 |
| 28 tree food | 2,500 | 1,000 + number, one more | 1,010 |
| others | not run | 1 (read) | 1 |

- *So food and spray can be bought at 15 and end at 20; tree food ends at 10.*
- *Each of the three marigolds has its own day; next day it is there again.* Their colour is drawn anew after each purchase, 2 to 12. Marigold pots lying on the ground count towards the 32.
- The mushroom garden, the aquarium and the tree are not filled or visited by themselves; after the tree the shop asks whether to go there (store 0x245).

## Buying (0x49b2c0)
1. *Too little money: a dialog, nothing else.*
2. A dialog asks. *No: nothing changes.*
3. *The price is taken, the record written*, the player saved.
4. Item 29 brings a line of the shopkeeper (*3400*). All nine plants owned: achievement 6 *and line 4000*, *with store 0x248 set*: what he says next then follows by itself.

Money is in tens throughout.

## The shopkeeper's talk
- **Pointing** at an item gives its line, *from 120 updates after opening on, not while the trunk moves or a line waits for a click* (table at 0x49a920): *items 0 to 8 lines 2,000 to 2,008,* 9 2,009, *marigolds 2,010, the seed slot 2,011 to 2,014 by how many are owned, the others 2,019 to 2,033. It stays 100 updates after the pointer has left and until the voice has ended. The hand shows only over what can be bought now.*
- **By himself:** *one of lines 2,015 to 2,018, never the one before again. Three weigh 100; the fourth 20, and only after the first adventure.* The first wait is 200 updates, *then 500 to 1,000; 500 after a talk that was clicked through.*
- **First line on entering** (store 0x1c8, set by 0x49c0e0; *said when the trunk is still*): the trunk is shut and the buttons are off until all of it was clicked through; *a click, space or enter goes on, Esc does not (0x49bbc0)*.

| When | Line |
|---|---|
| shop at level 25 | 301 |
| level 35 | 601: *always* on leaving the award screen, *from the menu only while player 0x36c is set as well* |
| level 42 | 3100 |
| the garden's lesson | 2600 |

- *Lines 303, 606, 2601 and 3100 open the trunk (3100 when it is clicked away).*
- *Line 603 clears player 0x36c, saves and drops a bag of coins* at (80, 520).
- *Lines 902 and 1002 give 1,000 of money.*

## Store object
| Offset | Meaning |
|---|---|
| 0x16c | application |
| 0x170, 0x174, 0x178 | buttons: leave, back, on |
| 0x180 | updates since opening; below 120 nothing can be bought |
| 0x1a0 | how long he has been talking |
| 0x1a4 | waits for a click |
| 0x1a8, 0x1ac | wait for the next idle line, the last one |
| 0x1b0, 0x1b4 | page, item under the pointer |
| 0x1b8, 0x1bc | trunk moving, trunk open |
| 0x1cc | offer everything regardless of level; set to 0 at the start and by nothing else |
| 0x1d0 | the marigold on show, colour at 0x1f0 |
| 0x228 | its own coins |

## Not used in this edition
The trial version's branches are still there (0x499440, item 30, store 0x246 and 0x247): items hidden and a page with an offer to buy the game. Read only in outline.

