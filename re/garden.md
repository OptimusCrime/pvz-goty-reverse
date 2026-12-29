# The garden, the snail, the tree and the shop

Measured in the emulator with the game's own routines and a clock of our own (`tools/garden.py`, `tools/shop.py`, `tools/ways_plants.py`). Not yet observed in the running game.

## Plants
Game mode 43. A plant is 88 bytes in the player record from 0x388 on; 0x37c is their number, 32 fit into the greenhouse (those in the wheelbarrow and the other gardens are not counted).

| Offset | Meaning |
|---|---|
| 0 | type (38 marigold; shown as type 51 until its first plant food) |
| 4 | where: 0 first garden, 1 mushrooms, 2 wheelbarrow, 3 aquarium |
| 8, 0xc, 0x10 | column, row, facing |
| 0x18 | time of the last watering |
| 0x20 | colour |
| 0x24 | age 0 to 3 |
| 0x28, 0x2c | waterings so far, waterings wanted (3 to 5) |
| 0x30 | the wish of a full-grown plant: 3 spray, 4 music |
| 0x38 | time the last wish was met |
| 0x40 | time it last grew |
| 0x48 | time of its last chocolate |

**What a plant wants (0x52d4a0),** first match:
1. Nothing in the wheelbarrow; nothing for a night plant in the first garden once it has grown to age 1.
2. Nothing for an hour after growing.
3. Full grown and its wish met: nothing within the hour and on the same calendar day.
4. Water plants are never thirsty once they have grown to age 1 (as sprouts they are). In the aquarium they want plant food, elsewhere nothing; full grown a wish in any place.
5. Water until the count is reached, 8 to 16 seconds apart, 7 in the lesson.
6. Plant food, if not full grown.
7. Full grown: spray or music, one in two, drawn at the first watering.

**What it pays** (coins: 1 silver, 2 gold, 3 diamond):

| Done | Coins | Price afterwards | Marigold |
|---|---|---|---|
| each watering | 1 silver | | |
| age 0 | | 1,500 | 1,500 |
| grown to age 1 | 1 gold | 3,000* | 2,000 |
| grown to age 2 | 2 gold | 5,000 | 2,500 |
| grown to age 3 | 2 diamonds; marigold 1 | 8,000, night and water plants 10,000 | 3,000 |
| wish met | 3 gold for night and water plants, otherwise 1 | | |

So the fastest way to full growth is three plant foods an hour apart, about two hours and three minutes. After that one wish a day.

**Content plants drop coins** the rest of the day, full-grown ones only:

| Since the wish | Next coin after | Silver / gold |
|---|---|---|
| 1 minute | 1,800 to 3,000 updates | 91 % / 9 % |
| 20 minutes | up to 10,200, mean 6,000 | 94 % / 6 % |
| 40 minutes and more | up to 15,000, mean 8,400 | 98 % / 2 % |

Chocolate lasts 300 seconds: the counter runs twice as fast and the plant counts as just served, so a coin comes every 9 to 15 seconds whatever the time.

A new pot gets a random free place of 32 (8 x 4). While the shopkeeper speaks only the 18 not hidden by him are given.
Gifts are random among types 0 to 39 without 33 and 38.

## The snail (grid item 10)
Player 0x23c time it was last woken, 0x340 time of its last chocolate, 0x344 and 0x348 its place.

- Awake 180 seconds after being woken, 3,600 seconds after chocolate. Otherwise it crawls down to y 461 and sleeps.
- Goes for the nearest coin, counting a gold coin 40 and a diamond 80 pixels nearer, and the one it is heading for 20 to 60 nearer, more with its age; takes any coin within reach on its way. With no coins it goes to a random place of the garden, nearly always one with a plant, the likelier the closer that is to its own height. Coins still falling are not looked at.
- A coin 300 pixels away was taken after 1,100 updates, with chocolate after 420. Way crawled in 6,000 updates: 2,025 and 5,340 pixels.
- States: 19 and 21 crawl left and right, 20 and 22 turn, 24 goes in, 23 sleeps, 25 wakes.

## The tree (game mode 50)
Read from the code. Its height is the best result of mode 50. Each food makes it grow by one; at 100 there is an achievement.
It speaks 120 updates after growing; the line depends on the height: a new one for every height up to 50, then special ones at 100, 500 and 1,000, where typed words start to work, and above.
In between it speaks by itself after a silence of 700 to 1,000: new lines, or one it has said before ([garden_life.md](garden_life.md)).

## The shop
All 30 numbers are in [shop.csv](shop.csv): page, place, price, from when, how many. Bought numbers are player 0x1ec + 4 x item.
Items 0 to 8 are plant types 40 to 48. Item 9 is not on any page and only its price and limit are known. The rest: 13 golden can, 14 plant food (5 at a time), 15 spray (5), 16 music, 17 glove, 18 mushroom garden, 19 wheelbarrow, 20 snail, 21 seed slot (7 to 10), 22 pool and 23 roof mowers, 24 rake (3 uses), 25 aquarium, 26 chocolate (not sold), 27 tree, 28 tree food, 29 the copying seed.
- 10, 11 and 12 are three marigolds, each once a day.
- 14 and 15: stock is kept as 1,000 + number; no more with 16 or more. 28: with 10 or more.
- 10 to 12 are only announced until the first adventure is finished, 19 until there is a second garden, 28 until the tree was visited once ([shop.md](shop.md)).
- Money is kept in tens and stops at 99,999 (shown 999,990).
