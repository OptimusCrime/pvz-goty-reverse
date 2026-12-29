# Packets, bank, shop, talk and garden: what is drawn where

Read from the code. Lines marked * were run in the emulator with the drawing itself replaced (`tools/draw_rules.py`). Nothing here was observed in the running game.
How a picture gets to the screen: [drawing.md](drawing.md). Players, cloud and small helpers: [data_details.md](data_details.md).

## A packet (0x495d30)
One function draws every packet: bank, choice, almanac, award, shop, vases, packets on the lawn. It gets place, type, copied type, shaded share, grey, whether the price is shown, and whether it is the price of now (endless rounds) or the fixed one.

*Background, a cell of one picture:* *0 type 48, 1 the upgrades 40 to 47, 2 all others, 3 to 8 the numbers 55, 54, 56, 57, 58, 59, which have no plant on them.* A copy (type 48 with a second type) shows the copied plant on background 0.

*Size and place of the plant, from the packet's corner:*

| Types | Size | x, y | Types | Size | x, y |
|---|---|---|---|---|---|
| all not named | 0.5 | 5, 9 | 28 | 0.45 | 12, 13 |
| 4 6 10 12 15 17 19 21 22 25 30 46 | 0.4 | 8, 13 | 41 42 | 0.45 | 7, 15 |
| 11 | 0.4 | 10, 16 | 43 | 0.45 | 8, 14 |
| 27 | 0.4 | 8, 18 | 35 | 0.55 | 0, 10 |
| 32 | 0.4 | 15, 15 | 39 44 | 0.35 | 18, 20 |
| 34 | 0.4 | 13, 15 | 23 | 0.3 | 12, 23 |
| 18 37 | 0.5 | 5, 11 | 47 | 0.26 | 6, 23 |
| 26 | 0.5 | 9, 14 | 50 | 0.375 | 52, 59 |
| 29 | 0.5 | 6, 9 | 31 | 0.5 | 5, 13 |
| 40 | 0.5 | 2, 9 | | | |

- Numbers from 60 on are the zombies' packets of the puzzles (*sizes 0.23 to 0.4, own places*). In mode 39 types 1, 3 and 38 sit lower, at (16, 35).
- **Shade:** the whole packet at grey 128, then its upper part again at grey 64, 68 x share + 2 pixels high. So the dark part shrinks upwards while the packet recharges.
- **Price:** right edge 32 from the left, below 54. A type 40 to 47 whose price rises in endless rounds shows its fixed price with a plus where the price of now is not asked for.
- At another size than 1 the price goes through the function for turned letters (below); above 1.8 without smoothing.

## Packets in the bank (0x4968b0)
| Situation* | Grey | Shade |
|---|---|---|
| ready and can be paid; belt; mode 18 | 255 | 0 |
| *cannot be paid* | 128 | 0 |
| *recharging* | 128 | what is left of the waiting time (1 if that time is 0) |
| *an upgrade without its plant on the lawn (0x421390)* | 128 | 0 |
| *modes 20 and 24, not ready* | 64 | as recharging |
| before play | from the bank (0x348) | 0 |

- *No price on a belt and in mode 18.*
- The packet a lesson speaks of (board 0x559c: 1, 5, 9, 0x1d) blinks with a period of 75 instead.
- **The reel of mode 18** (packet 0x3c time left, 0x40 next type, 0x44 share of the way): *two packets under each other, 70 apart, both grey 128, moved up by 70 x share,* cut off at the packet's frame.

## The bank (0x497cd0, made in 0x4976a0)
- 0x34c counts the belt, 0x348 is the grey before play (255 at the start). Ten packets of 50 x 70 are always made; 0x24 says how many are used.
- *The board behind the packets is 60, 76, 112 or 153 pixels wider with 7, 8, 9 or 10 slots* (0x498340, called again after a purchase); its right end is drawn apart.
- *Not drawn while plants are chosen (that screen draws it itself). Mode 18 has a picture of its own, with a second one over the packets at (189, -2).*
- *Sun is centred at (38, 78), never shown below 0, red for 10 of 20 updates while 0x5590 runs.* No sun on a belt.
- Belt: the band has six pictures, one more every 4th update; packets are cut off outside x 90 to 591.
- *Before play the bank takes the board's shift (0x40) back, so it does not follow when that slides or shakes; in play the shift stays.*

**The belt (0x4980e0, 0x4982f0, 0x498150):** packet 0x30 is how far it still has to go from the left end of its own place.
- *A new one starts at 515 - 51 x place, but at least 40 behind the one before it. All go one pixel every 4th update until 0.*
- *Taken away, the later ones move up one place and get 51 more to go, so nothing jumps. With ten on the belt a further one is dropped silently.*

## The shop's places (0x4997a0, 0x499ce0)
What is offered and when: [shop.md](shop.md).
- *Places 0 to 3 at (422, 206), 4 to 7 at (372, 310), 74 apart.*
- *Items 0 to 7 are drawn as packets of type 40 + item, 26 as packet 66; 10 to 12 show the marigold in its pot, 9 nothing. All others have a picture of their own, moved from the place by:*
  *8 (0, 0); 13 (-14, -4); 14 (-11, -2); 15, 16, 17 and 19 (-12, 3); 18, 25 and 27 (-8, 2); 20 (-24, 14); 21 (-7, 7); 22 (1, 7); 23 (0, 28); 24 (-5, 10); 28 (-11, -2); 29 (-1, 13); 30 (0, -9).*
  The seed slot (21) shows the number of slots one would have; plant food (14) and spray (15) carry a small number at (54, 62).
- Price label at 70 below, the price centred on it. "Coming soon" and "sold out" stand in red over the item, boxes of 60 x 70 and 50 x 70; the first hides the second.
- Under the pointer: items 0 to 8 get a frame, all others are drawn once more as added light (alpha 96, the seed slot 32).
- The shop's own coins are drawn by a second widget over everything (0x17c, 0x49a5a0).
- Building it (0x498920) loads the picture group, picks the marigold's colour and places the buttons: leave (366, 512), back (252, 402), on (596, 402). His arrival (0x49a9a0) loads the animations of all items first, those of 42 to 48 only after a finished adventure.
- 0x49aee0 and 0x49af40 add and remove the three buttons and the second widget; removing also ends the shopkeeper. 0x4991a0 frees them and the coins.
- 0x49c020 switches the buttons while he talks; the two arrows are never switched on for a player who may not turn pages.

## The shopkeeper's speech bubble (0x45abb0)
| Where | Bubble at |
|---|---|
| over the lawn | (285, 20) |
| shop | (105, -58), other picture |
| mode 71 | (415, 90) |

Text in a box of 233 x 144 at +25, +6. With the sign for shaking it moves 0 or 1 pixel both ways at each picture. The line "click to go on" at +139, +140 is missing with the sign for no click and in mode 71. He himself is drawn after the bubble.
Leaving (0x459b10) frees his animation, text and the four voices 95 to 98 (0x459d60); 0x459ce0 takes away what hangs on his hand.

## Letters through a matrix (0x5201c0)
For texts that are turned or scaled: packets, the tree's number, the menu's sign, flying letters of messages, texts inside animations.
*Each letter gives one piece per layer of the font: offset, picture part, colour (text colour x layer / 255 + layer, at most 255), and kerning to the next letter. Pieces are sorted by the layer's order (0 to 255) and drawn with the matrix, each about its own middle.
Without turning every piece lies exactly where the framework's plain writing (0x5a97b0) puts it: compared for all 20 fonts of the game, 3,220 pieces. The font's own scale (0x58) moves the pieces closer but does not make them smaller.
Room for 4,096 pieces, in plain writing too; what is beyond is left out without a word. A font that is not ready draws nothing* (`tools/ways_drawing.py`).

## Garden
Rules: [garden_life.md](garden_life.md).
- **Height of the plant in its pot (0x52e3b0),** pixels down *at full size / at half size:* *0 / -5 for 0 1 5 7 12 18 27 31 38 52; 0 / -2.5 for 4; 10 / -2 for 8 29; 10 / 1.5 for 9; 50 / 42.5 for 11; 5 / 2.5 for 13; -10 / -25 for 16;
  -18 / -28 for 19; -13 / -18 for 21; 0 / -1.5 for 22; -20 / -27.5 for 24; 0 / 0.5 for 25; 0 / -10 for 30; 3 / -2 for 32 39; all others 0.*
- **Wish (0x530a00):** bubble 50 right of the plant, in it can, food, spray or record player.
- **Free spots (0x52ff60):** marked with a picture at 1.7 times its size, only in the aquarium and only while a plant or the wheelbarrow is in hand (held 3, 5, 16).
- The glow of a content plant ends in 0x52d250. The menu's bubble asks 0x52ccf0 whether any plant is thirsty.
- **Each update (0x52f590)**, not while the shop is open: shopkeeper, idle count, new day, plants, tools, snail. In the lesson's step 0x18, as soon as a plant wants food (0x52cd80), the shop button appears and step 0x19 begins.
- Clicks on the talking shopkeeper (0x5301d0): after line 2102 a player without plants gets the two sprouts, at 2104 the arrow points at the can (0x530090); without a next line he goes.
- Snail: found by 0x52f750; goes in with 0x52ec40; 0x52eed0 sets 12 pictures a second within the hour after chocolate, else 6.

## Other pictures
- **Portal (0x452da0):** x 80 x column - 6, y of the row - 65; the second kind 4 further left and 25 lower. A new one gets its animation (0x66 or 0x67); the code can also move an existing one (*then without the 4 and 25*), but its two callers always make a new one; both play their opening with sound 82 and lose the old particles.
- **Before the first level (mode 72, 0x4458e0),** by the intro's clock in ms: at 10 the pool scene is built; from 5,890 to 11,890 the board slides from x 100 to -100; 5,900 particles 81 and a sound; 10,690 a sound; from 10,890 the music fades in 250 updates; 13,890 the adventure starts. 0x4441e0 puts the list of mini-games into the advert (71).
- **Place of a track's picture (0x47aba0):** the interpolated track, moved to the middle of the picture, then the animation's own matrix, less half a pixel. Used to find a zombie's body part (0x549170).

## Not known
What the pictures look like beyond their place; the shop's offsets of single items were read but not listed. Order of the two widgets of the shop when dialogs are open.
