# The hand: clicks, tools and keys on the board

Read from the code; the lines marked * were run in the emulator (`tools/clicks.py`, `tools/ways_board.py`, `tools/ways_play.py`, `tools/ways_play2.py`).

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
The first that fits: menu button (16), second button (17), *a packet in the bank (4; only with 0, 7 or 8 in hand)*, shovel (5), things lying about (3; the one drawn on top),
*the snail (20; with an empty hand only while it sleeps, with chocolate only if its last was an hour ago or more)*, the tree (21; with its food), garden tools (6 to 15), a plant (1; not with 7 or 8 in hand), a vase (19), the handle of the slot machine (18). Nothing (0) while the board fades out.
*With chocolate in hand only plants that want it count. A shell with no plant in it counts in its lower part only, a pot or pad under it not at all. The can takes the plant under the pointer if it is thirsty, else a thirsty one near the spot 30 left of and 20 above it.*
*The shovel's place moves with the number of packets: x 456 up to six, then 516, 532, 568, and 609 with ten; always 600 in modes 18 and 49; 70 x 72 (0x40e2d0).*
Things lying about are a little larger than their picture: 15 more on each side for the usual sun (type 4) and in the hammer levels (there 30 more below); 20 higher for types 17, 19 and 25 to 27.
*They can be clicked with 0 or 7 in hand only, lying packets (16) with an empty hand or in the hammer levels.*

**Shape of the pointer (0x411a30):** *a hand over what can be clicked: buttons, things lying about, a packet only if it could be taken, a plant only if it is a loaded cannon and the hand is empty; shape 2 for plants in modes 20 and 24; the hammer over lawn and vases; the plain arrow while paused or fading.*
**Plants that light up (0x145, set by 0x411fa0):** *with 35 in hand the sleeping one it would wake, with 3, 23 or 30 the damaged one of that type it would replace, with a tool the plant it would take.* *The golden can lights every plant within its reach, thirsty or not. Type 11 is lit only in the garden (0x411e30). In the garden the pot is lit as well. A loaded wheelbarrow lights none.*

## What the hand looks like (0x43cb10, 0x43d170)
Places are those of the picture's upper left corner, from the pointer.

| Held | Picture |
|---|---|
| shovel | *10, -30* |
| can, golden can | *-3, 12; the golden one with a ring round its reach at -62, -37* |
| fertiliser, spray, tree food | *-15, 0; -9, -1; -15, 0* |
| record player, chocolate, glove, sale sign | *-17, 10; -2, -8; -17, 15; -17, -10* |
| wheelbarrow | *-20, -30 empty; -20, -23 with a plant in it, drawn at 0.6 of its size at age 1, at 0.5 at age 2, else at 0.4, so a sprout as small as a grown one* |
| a packet's plant | *-10, -25, moved by the height its type has on open ground (0x46b470); 11 and 35 then 30 lower, which leaves -35 and -15; in the zombie puzzles 65 to the left and 70 higher* |
| garden plant | *with its pot at -22, -38; without at -10, -10 in the mushroom garden and the aquarium* |
| cannon's aim | *a ring, only with nothing under the pointer and from y 80 down* |

- **Preview of a plant (0x43d060):** *the plant at alpha 100 on the square it would take, only in play, with the pointer in the window and where it may stand. Mode 27 shows one in every row of the column that is free. A garden plant has its pot only in the greenhouse.*

## Clicks (0x415430, 0x415a50)
*Putting back (0x415840) also takes the advice with the numbers 5 to 11, 23 to 26 and 28 off the screen, no other.*
Buttons work on release, everything else when the button goes down. The click count is negative for the right button, which puts back what is held. *With an empty hand it still takes a packet or a tool, but does nothing to coins, cannons and buttons.*
- **Packet** (0x496c30): taken only if it is ready, can be paid and, for an upgrade, its plant stands somewhere. *Too little sun: nothing changes and the sun number blinks for 70 updates, not on a belt. In level 1 a packet that waits or costs too much has a text of its own, and so has each upgrade; 47 asks for two 34 side by side. Each of these texts comes once a level, the two of level 1 only after its first advice (0x55c0). Mode 18 gives none from the bank and points at the handle, with a text only if none stands there; in modes 20, 23 and 24 the click buys at once.*
  Sun that is on its way to the counter counts. *The sun is paid when the plant is placed, not when the packet is taken; the packet is not ready while in hand and is ready again at once when put back.*
- **Planting** (0x413250): the square comes from the pointer; *types 11 and 35 look for the row 15 lower, 21 and 46 15 higher (0x41fe80, 0x41fed0); 35 also takes the row whose sleeping plant is up to 30 below or 50 above the pointer. Right of the lawn counts as the last column; above or left of it the packet is put back.*
  *If the plant may not stand there ([rules.md](rules.md)) the packet stays in hand* and the reason is shown, each once a level. *In the hammer levels it goes back, and so does a plant of the garden, to its own place (0x413250 + 0x9f0).* *In the picture modes 22, 36 and 40 a wrong plant brings advice 10*, whose text names the plant wanted there. *The refusal in the aquarium has a message of its own without a number, so it comes every time (0x413250 + 0x83c).*
  *Nothing is paid on a belt or for a packet that lay on the lawn; that one is gone after planting.*
  *An upgrade takes the place of its plant; 42 stays awake if the plant below was awake, and otherwise takes over its waking time (0x130).* *3 and 23 replace a damaged one of their own type, 30 a damaged pumpkin*;
  *47 also takes the plant to its right, 43 the water plant below.* Afterwards the packet begins to wait. *Prices and waits: 100 and 750 for type 0, 250 and 5,000 for type 40.*
  *Mode 27 puts the plant into every row of the column where it can stand; a new 3, 23 or 30 replaces the damaged ones of its type in every row.*
  *Sound and earth (0x4102e0): sound 7 with particles 0x15, in water sound 0x34 with particles 0x16; type 35 the sound alone. In the mushroom garden (scene 6) as on the lawn; in the greenhouse (scene 7) sound 0x5c alone, in the aquarium 0x34 alone. The earth lies 15 lower for type 16 and 30 lower for 33.*
- **Shovel**: *one click takes one plant away, on an empty square nothing; in a pumpkin the plant inside goes first when the click is within 25 pixels of the middle or in the upper part; 25 to 50 away in the lower part the pumpkin goes. A 35 within 15 pixels goes before all.* No sun comes back. *Removing 43 leaves a lily pad only if a pumpkin is round it.* *The shovel is put back in every case. Type 11 cannot be dug up.*
- **Cannon** (0x46c7e0, 0x413190): *a click on a loaded one takes aim, the next one fires. Within 30 updates a second click nearer than 100 pixels is ignored; above y 80 or with the right button it is dropped.*
- A lying packet that is put back for the first time gets time back: its age becomes at most 1,200.
- **Garden tools** (0x415120): *none while paused or before play, except in the shovel lesson. Fertiliser, spray, chocolate and tree food only while some are left, else a buzzer.*
- **Buttons:** *the press only makes a sound; the arrow in the garden leads to the next garden, the one at the tree back.* On release the first opens the options; *in the garden and at the tree it goes back to the menu and the second to the shop; in mode 31 the second starts the waves (the first in 10 updates).*
- With the developer switch at app 0x915, a click between two rounds (0x561c above 0, not in vases) *cuts the pause, and the ice in every row, to 2 updates.* Nothing sets that switch.

## Keys (0x41f0c0)
*Space pauses. Escape puts back what is held, else opens the options; not after a loss. Space and Enter start the next round of the vase levels while the neighbour has a line, and go on with the talk in the garden and at the tree. Before play the intro has the keys.* Letters go to the typed words (0x41ea90).
Pausing (0x415ce0) stops the clock of the board, all sounds and the music; *before play the sounds go on. The money is shown for 1,000 updates if there is some.*
