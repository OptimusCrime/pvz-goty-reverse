# Special modes: what each one changes

Read from the code. Lines marked * were run in the emulator (`tools/minigame_rules.py`); nothing here was observed in the running game.
Mode is app 0x918. Scene, waves, first wave, sun and zombie types of each mode: `re/levels.csv`. Belts, slot prizes, storm, aquarium: [puzzles.md](puzzles.md).
Vases and zombie puzzles: [puzzle_rules.md](puzzle_rules.md). Modes 43 and 50: [garden.md](garden.md). Modes 1 to 15: [level_end.md](level_end.md), [waves.md](waves.md).

## How a mode works
All modes share one record, the challenge (board 0x178), and the ordinary board; there is no class per mode. Each step asks for the mode number:
prepare (0x423280), start (0x422f20), every update (0x428200), wave begun (0x42a350), waves held back (0x42a0d0), click (0x425a50), pointer (0x425460), backdrop (0x428e80), weather (0x42a620), may a plant go here (0x4290d0), zombie types (0x4293c0).

| Challenge | Meaning |
|---|---|
| 0x8, 0x14, 0x4a, 0x60 | match three: dragging (start in 0xc, 0x10), 9 x 6 bytes of holes, three upgrades bought (7, 10, 23), points |
| 0x50, 0x54, 0x58 | chain of runs, state, timer: the meaning differs per mode |
| 0x5c, 0x68 | time to the next belt packet, its last kind |
| 0x64 | red line shown (nut bowling) |
| 0x6c | rounds done (mode 31, vases, zombies) |
| 0x70, 0x74 | pulls of the slot machine, its animation |
| 0xa8, 0xac, 0xb4 | square under the pointer or of the hint; time to the next rain drops |

**Zombie types (0x4293c0):** where a mode has no list of its own: 0, 2, 4. Type 19 is added in most modes from the second adventure on. Modes 1 to 15 begin with 0 and 2 (4 too from 6 on); later rounds draw
min(round + 1, 9) further kinds from the level's seed (0x429210), never 9, 10, 13, 19, 24, 26 to 31, and with 23 and 32 held back for some rounds.
**Points per wave** are multiplied by 4 in 17, 25, 33; by 2 in 21, 26, 46, 48; by 6 in 27. Level 40's 3 does not apply to its mode 47.
**Shared ends:** when the waves of 18, 20, 22, 24, 35, 36, 40, 71, 72 run out, the last wave comes again and again, types 1 and 33 replaced by 0. Picture, match three, slot, aquarium, hidden animals and zombie puzzles end by 0x4285b0: every zombie is killed, the trophy appears.

## Mode by mode
| Mode | What is different |
|---|---|
| 16, 32 | zombies with plant heads: 16 types 26 and 27, 32 types 26 to 31. Big waves have no free type 0. *Mode 16: only 26 until type 27 comes in wave index 9* |
| 17, 33 | nut bowling, also level 5; section below |
| 18 | slot machine; section below |
| 19 | rain; no bank, packets fall (puzzles.md). While less than 18 type 16 are out, one falls instead of the drawn kind: 30 % with none, down to 1 %. The storm is drawn without lightning |
| 20, 24 | match three; section below |
| 21 | zombies and their shadows are not drawn, except those in the street before the start. Row 5 is left out for the first waves. No fog in spite of the scene |
| 22, 36, 40 | a picture to plant; section below |
| 23 | aquarium (puzzles.md). Packet 58 buys a zombie, at most 100 at once; 59 is the trophy |
| 25 | small zombies, also level 25; belt; waves 750 apart |
| 26 | gates; section below |
| 27 | columns: a plant goes into every free row of its column. Pots in eight columns. Starts at wave index 9 after 2,400; waves 750 apart; a fifth of the usual chance for money. *Every tenth wave (index 5, 15, 25) is ten of type 21, those with index 8, 18, 28 bring ten of type 15; the wave index 29 had 17 of type 0 and five of type 23* |
| 28 | ice from x 400 for ever in all rows but water; types 12 and 13; first wave after 4,500 |
| 29 | *every clock runs twice* |
| 30 | hammer, also level 15; section below |
| 31 | last stand; section below |
| 34 | *type 18, one to four per wave; big waves add type 0 and one type 1*. Roof at night; first wave after 5,500 |
| 35 | the last enemy (boss.md), level 50 as a game: no waves, belt starts 32, 20, 32, 14; nothing may be planted from column 8 on |
| 37 | falling suns are coin type 6 (50) instead of 4 (25); otherwise an ordinary day |
| 38 | rows 0 and 4 are bare: nothing can be planted there, yet zombies come in them from wave index 5 |
| 39 | large plants: *drawn 1.5 times as large; health of 3, 1 and 38 doubled (8,000; 600; 600), of 23 not; 1 and 38 give two suns instead of one, 41 stays at two; prices unchanged* |
| 41 | only type 16, in fog from column 6; first wave after 4,500 |
| 42 | an unfinished mode: six fixed packets (0 2 3 7 5 6), no waves, no falling sun; at 3,000 one sound is played and nothing more happens. How the player could reach it was not looked for |
| 44 | shots are pulled down: *a type 0 shot hits the ground 34 pixels on, after 11 updates, instead of crossing the lawn; type 16 sinks to the ground after about 820 updates near x 530* |
| 45 | graves; every wave from index 6 on brings one more, big waves instead call zombies out of all graves: *6 up to the sixth wave, 18 at the end of twenty* |
| 46 | every square holds type 3 at the start; belt with type 0 only |
| 47 | storm at night, also level 40 (puzzles.md); zombies are seen only by lightning. A further flash comes 350 + random(101) after the last while a type 19 is there |
| 48 | types 20 carry the zombies in: *big waves (index 9, 19, 29) begin with five of type 20*; points doubled |
| 49 | hidden animals; section below |
| 71 | trial's advert, 72 the scenes behind the credits; last section |

## Nut bowling (17, 33, level 5)
- Plants only in columns 0 to 2; further right the answer is 7. The red line is drawn while 0x64 is set. Belt: 3 (85) and 49 (15); mode 33 also 50 (15). No money from zombies.
- *Type 3 takes 900 from a head item, 400 from a shield, otherwise kills a type 0 at once; hit from the side (while it runs slantwise) a shield does not help.* A shield in front keeps the zombie behind it unhurt.
- *It turns up or down by chance at each hit and back at the edge of the lawn, crossing one row in about 125 pixels.* Its 2nd, 3rd and 4th hit give one to three coins of type 1, the 5th a type 2 and an achievement (not early in the first adventure).
- *Type 49 explodes at the first zombie* (90 pixels, one row either way). *Type 50 rolls straight on and kills all in its way, items or not.*

## Slot machine (18)
A pull costs 25; *the reels stop after 402 updates and the prize comes then*. State 0x54 is 4 while they turn. The packet won is good for one plant. A message from 1,900 sun, the end at 2,000.

## Match three (20, 24)
The field is filled at random again and again until it has no run and at least one possible move (0x425360). States 0x54: 0 waiting, 1 and 2 falling and moving, 3 no move left: all replaced. Message from 70 points, end at 75.
Prices: 7 for 1,000, 10 for 500, 23 for 250, new field 100, repair 200: it closes the first hole found, not one the player picks. In 24 the turning mark is shown for squares in columns 0 to 6, rows 0 to 3.

## Pictures (22, 36, 40)
A table per mode (0x72aa30, 0x72ab08, 0x72abe0) names the plant of each square: *22 fourteen of type 29; 36 twelve of 3; 40 eight of 29, three of 3, four of 37*. Another plant there gets answer 6; types 16 and 30 are always allowed. In 36 the eyes (4,1) and (6,1) stay free (answer 1).
Missing ones are drawn faintly. *The end comes with the last plant*, however many waves are still to come (0x428800); eaten plants must be replaced.

## Gates (26)
Two pairs, grid items 4 and 5. A thing that comes within reach of one (zombies 45 pixels, shots 40, mowers 20) appears at the other; it remembers the column so that it is not sent back at once. *A type 0 that starts in row 1 left the lawn's far side in row 0 at x 103.*
A new place is any free square of columns 0 to 9 outside the rows of the pair. *Moves after 9,000, 15,000, 21,000.* Plants look through up to three gates for a target (0x42b4a0); the row a zombie starts in depends on the length of its way (0x42b2c0).

## Hammer (30, level 15)
- *Mode 30: 12 waves of 2,000 updates, 22,500 in all; 12 zombies in the first, about 20 in the middle, 33 to 50 before the last, which has 20 at once.* They rise from graves; one more grave per wave: *10 to 20*. Level 15 has 8 waves.
- First group 300 after the wave starts, the pause between groups falls from 100-200 to 30-60. Groups are of one, later two or three. *Type 2 from wave 5, type 4 from wave 7. Speed 0.5 to 1 at first, up to 3 later.*
- A blow hits the front-most zombie within 45 pixels: 900 off a head item, otherwise the zombie. *Type 0 one blow, 2 two, 4 three.* Suns and coins in reach are taken along. The bank slides in with the first sun.

## Last stand (31)
5,000 sun, no falling sun, packets without waiting. *Until the start button (0x54 = 10) neither the waves nor types 1, 38 and 41 run.* Five rounds of ten waves, 750 apart, the last a big one; then the player may build again. Points of a wave: (2 (10 round + w) + 20)/5 + 1.

## Hidden animals (49)
*Eight squares: seven grid items in state 6 and one in state 13 that is a zombie (type 0), always in column 4 or beyond.* No waves; the shovel is at x 600. After 100 + random(401) an animal rustles its plant or, just as often, looks out for 50.
Digging up its plant makes it flee to a neighbouring square with a plant (50 updates); without one it is caught. The meter shows 150 x found / 7. *Following one animal at a time takes 37 or 38 plants for all.*

## Advert and credits scenes (71, 72)
0x445190 follows lines of the neighbour's talk that carry their times in themselves: held things, then made-up boards (*four of them, 0x442100, 0x442db0 in the pool, 0x443800 in the fog, 0x444250 on the roof, 20 to 45 plants and about 15 zombies each*), the list of games, two buttons at the end.
Mode 72 uses the first scene, slides the board and goes on to the adventure (0x4459f0 draws the words). Whether the bought game ever enters 71 is unknown.
