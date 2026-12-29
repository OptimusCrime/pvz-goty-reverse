# The hand: clicks, tools and keys on the board

Read from the code; the lines marked * were run in the emulator (`tools/clicks.py`).

## The hand (board 0x150)
0x24 packet slot, 0x28 plant type, 0x2c real type of an imitated plant, 0x30 what is held, 0x34 lying packet, 0x38 garden plant, 0x40 cannon plant.

| Held | Meaning |
|---|---|
| 0 | nothing |
| 1 | packet from the bank |
| 2 | packet that lay on the lawn (coin type 16) |
| 3 | potted plant in the garden, taken with the glove |
| 5 | potted plant out of the wheelbarrow |
| 4 | never set by any function found |
| 6 | shovel |
| 7 | hammer (the levels with it begin with it and get it back after every put-back) |
| 8 | aim of the cannon (47) |
| 9 to 17 | garden tools in the order of the screen: can, fertiliser, spray, record player, chocolate, glove, sale, wheelbarrow, tree food |

## What is under the pointer (0x414c40)
The first that fits: menu button (16), second button (17), a packet in the bank (4; only with 0, 7 or 8 in hand), shovel (5), things lying about (3; the one drawn on top),
the snail (20; with chocolate or an empty hand), the tree (21; with its food), garden tools (6 to 15), a plant (1; not with 7 or 8 in hand), a vase (19), the handle of the slot machine (18). Nothing (0) while the board fades out.
Things lying about are a little larger than their picture: 15 more on each side for the usual sun (type 4) and in the hammer levels (there 30 more below); 20 higher for types 17, 19 and 25 to 27.
They can be clicked with 0 or 7 in hand only, lying packets (16) with an empty hand or in the hammer levels.

## Clicks (0x415430, 0x415a50)
Buttons work on release, everything else when the button goes down. The click count is negative for the right button, which puts back what is held.
- **Packet** (0x496c30): taken only if it is ready, can be paid and, for an upgrade, its plant stands somewhere. *Too little sun: nothing changes* and the sun number blinks for 70 updates.
  Sun that is on its way to the counter counts. *The sun is paid when the plant is placed, not when the packet is taken; the packet is not ready while in hand and is ready again at once when put back.*
- **Planting** (0x413250): the square comes from the pointer; types 11 and 35 look 15 to the right, 21 and 46 15 to the left.
  *If the plant may not stand there ([rules.md](rules.md)) the packet stays in hand* and the reason is shown, each once a level. In the hammer levels it goes back.
  *An upgrade takes the place of its plant*; 42 stays awake if the plant below was awake, and otherwise takes over its waking time (0x130). 3 and 23 replace a damaged one of their own type, 30 a damaged pumpkin;
  47 also takes the plant to its right, 43 the water plant below. Afterwards the packet begins to wait. *Prices and waits: 100 and 750 for type 0, 250 and 5,000 for type 40.*
  Mode 27 puts the plant into every row of the column where it can stand.
- **Shovel**: *one click takes one plant away, on an empty square nothing; in a pumpkin the plant inside goes first when the click is within 25 pixels of the middle or in the upper part; 25 to 50 away in the lower part the pumpkin goes. A 35 within 15 pixels goes before all.* No sun comes back. *Removing 43 leaves a lily pad only if a pumpkin is round it.* *The shovel is put back in every case.*
- **Cannon** (0x46c7e0, 0x413190): a click on a loaded one takes aim, the next one fires. Within 30 updates a second click nearer than 100 pixels is ignored; above y 80 it is dropped.
- A lying packet that is put back for the first time gets time back: its age becomes at most 1,200.
- With the developer switch at app 0x915, a click between two rounds (0x561c above 0, not in vases) starts the next at once. Nothing sets that switch.

## Keys (0x41f0c0)
Space pauses. Escape puts back what is held, else opens the options. Space and Enter start the next round of the vase levels, and go on with the talk in the garden and at the tree. Letters go to the typed words (0x41ea90).
Pausing (0x415ce0) stops the clock of the board, all sounds and the music.
