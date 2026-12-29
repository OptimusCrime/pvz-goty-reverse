# Special modes: what each one changes

Read from the code. Lines marked * were run in the emulator (`tools/minigame_rules.py`, `tools/more_rules.py`, `tools/ways_fight.py`, `tools/ways_fight2.py`); nothing here was observed in the running game.
Mode is app 0x918. Scene, waves, first wave, sun and zombie types of each mode: `re/levels.csv`. Belts, slot prizes, storm, aquarium: [puzzles.md](puzzles.md).
Vases and zombie puzzles: [puzzle_rules.md](puzzle_rules.md). Modes 43 and 50: [garden.md](garden.md). Modes 1 to 15: [level_end.md](level_end.md), [waves.md](waves.md).

## How a mode works
All modes share one record, the challenge (board 0x178), and the ordinary board; there is no class per mode. Each step asks for the mode number:
prepare (0x423280), start (0x422f20), every update (0x428200), wave begun (0x42a350), waves held back (0x42a0d0), click (0x425a50), pointer (0x425460), backdrop (0x428e80), weather (0x42a620: *rain in 19, 47 and level 40, lightning only in the last two*), may a plant go here (0x4290d0), zombie types (0x4293c0).

| Challenge | Meaning |
|---|---|
| 0x8, 0x14, 0x4a, 0x60 | match three: dragging (start in 0xc, 0x10), 9 x 6 bytes of holes, three upgrades bought (7, 10, 23), points |
| 0x50, 0x54, 0x58 | chain of runs, state, timer: the meaning differs per mode |
| 0x5c, 0x68 | time to the next belt packet, its last kind |
| 0x64 | red line shown (nut bowling) |
| 0x6c | rounds done (mode 31, vases, zombies) |
| 0x70, 0x74 | pulls of the slot machine, its animation |
| 0xa8, 0xac, 0xb4 | square under the pointer or of the hint; time to the next rain drops |

**At the start (0x423280):** *modes 1 to 5 and 31 tell of 5 flags, 6 to 10 of 10, 11 to 15 give another message,* by its name about having no end, *only before the first round and once; 20, 22, 24, 36, 40 give a message of their own, 23 once* (by the names: what to do).
*First wave after 200 in 17, 20, 21, 24, 25, 26, 33, 47, 48 and levels 5, 15, 25, 40, 45; after 100 in levels 10, 20, 30; 2,400 in 27, 4,500 in 28 and 41, 5,500 in 34. First packet of the belt after 400 in 17, 33 and level 5, where a type 3 lies on it already, else 200. Storm: state 5 for 400.*
Match three: 0x58 is set to 1,500 there, but the falling plants overwrite it at once (*state 2, 100*).

**Zombie types (0x4293c0):** where a mode has no list of its own: 0, 2, 4. Type 19 is added in most modes from the second adventure on. Modes 1 to 15 begin with 0 and 2 (4 too from 6 on); later rounds have 0, 2 (one time in five 5 in its place) and
*min(round + 1, 9) further kinds from the level's seed (0x429210): never 9, 10, 13, 19, 24, 26 to 31; 12 and 23 not before four flags are done, 32 not before ten (two and five rounds from mode 6 on); in modes 1 to 3 none above 11; 11 and 14 only with water, 8 and 17 not on a roof, 12 not on the plain night lawn, 20 only on a roof or in modes 11 to 15.* From mode 4 on 25 and 33 can be picked too, but their weight is 0: they take a place and never come.
**Points per wave** are multiplied by 4 in 17, 25, 33; by 2 in 21, 26, 46, 48; by 6 in 27. Level 40's 3 does not apply to its mode 47.
**Shared ends:** when the waves of 18, 20, 22, 24, 35, 36, 40, 71, 72 run out, the last wave comes again and again, types 1 and 33 replaced by 0. Picture, match three, slot, aquarium, hidden animals, vases and zombie puzzles end by 0x4285b0: *the prize falls (coin 8 the first time, 22 if it was the last one missing, later 18; 7 in the first adventure), once, and not if the level is ending already.*
Then every zombie takes 1,800 damage, but not in the zombie puzzles nor in 23, where the prize is collected at once.
**Graves in waves (0x42a350):** the last wave of modes 1 to 15 at night brings one more if there are fewer than 8 (modes 1 to 5) or 12. *Columns 4 to 8, a free square rather than one with a plant* (100,000 to 1).

## Mode by mode
| Mode | What is different |
|---|---|
| 16, 32 | zombies with plant heads: 16 types 26 and 27, 32 types 26 to 31. Big waves have no free type 0. *Mode 16: only 26 until type 27 comes in wave index 9* |
| 17, 33 | nut bowling, also level 5; section below |
| 18 | slot machine; section below |
| 19 | rain; no bank, packets fall (puzzles.md). *The drawn kind may be replaced by a type 16: 30 % with none, 1 % with 18 and more.* The storm is drawn without lightning |
| 20, 24 | match three; section below |
| 21 | zombies and their shadows are not drawn, except those in the street before the start. Row 5 is left out for the first waves. No fog in spite of the scene |
| 22, 36, 40 | a picture to plant; section below |
| 23 | aquarium (puzzles.md). Packet 58 buys a zombie, *refused only with more than 100 out; 59 is the trophy* |
| 25 | small zombies, also level 25; belt; waves 750 apart |
| 26 | gates; section below |
| 27 | columns: a plant goes into every free row of its column. Pots in eight columns. Starts at wave index 9 after 2,400; waves 750 apart; a fifth of the usual chance for money. *Every tenth wave (index 5, 15, 25) is ten of type 21, those with index 8, 18, 28 bring ten of type 15; the wave index 29 had 17 of type 0 and five of type 23* |
| 28 | *ice from x 400 for ever* in all rows but water; types 12 and 13; first wave after 4,500 |
| 29 | *every clock runs twice* |
| 30 | hammer, also level 15; section below |
| 31 | last stand; section below |
| 34 | *type 18, one to four per wave; big waves add type 0 and one type 1*. Roof at night; first wave after 5,500 |
| 35 | the last enemy (boss.md), level 50 as a game: no waves, belt starts 32, 20, 32, 14; nothing may be planted from column 8 on |
| 37 | falling suns are coin type 6 (50) instead of 4 (25); otherwise an ordinary day |
| 38 | rows 0 and 4 are bare: nothing can be planted there, yet zombies come in them from wave index 5 |
| 39 | large plants: *drawn 1.5 times as large; health of 3, 1 and 38 doubled (8,000; 600; 600), of 23 not; 1 and 38 give two suns instead of one, 41 stays at two; prices unchanged* |
| 41 | only type 16, in fog from column 6; first wave after 4,500 |
| 42 | an unfinished mode: six fixed packets (0 2 3 7 5 6), no waves, no falling sun; at 3,000 two sounds are played and nothing more happens. The player can not reach it; last section |
| 44 | shots are pulled down: *a type 0 shot hits the ground 34 pixels on, after 11 updates, instead of crossing the lawn; type 16 sinks to the ground after about 820 updates near x 530* |
| 45 | graves; every wave from index 6 on brings one more, big waves instead call zombies out of all graves: *6 up to the sixth wave, 18 at the end of twenty* |
| 46 | every square holds type 3 at the start; belt with type 0 only |
| 47 | storm at night, also level 40 (puzzles.md); zombies are seen only by lightning. *A further flash comes 350 + random(101) after the last while a type 19 is there* |
| 48 | types 20 carry the zombies in: *big waves (index 9, 19, 29) begin with five of type 20*; points doubled |
| 49 | hidden animals; section below |
| 71 | trial's advert, 72 the scenes behind the credits; last section |

## Nut bowling (17, 33, level 5)
- Plants only in columns 0 to 2; further right the answer is 7. *The red line is drawn at x 268 while 0x64 is set.* Belt: 3 (85) and 49 (15); mode 33 also 50 (15). No money from zombies.
- *Type 3 takes 900 from a head item, 400 from a shield, otherwise kills a type 0 at once; hit from the side (while it runs slantwise) the door of a type 6 does not help, the ladder of a 21 still does.* A shield in front keeps the zombie behind it unhurt.
- *It turns up or down by chance at each hit and back at the edge of the lawn, crossing one row in about 125 pixels.* *Its 2nd, 3rd and 4th hit give one to three coins of type 1, the 5th and each later one a type 2,* and an achievement; *up to level 10 of the first adventure they give nothing at all, so not in level 5 played for the first time.*
- *Type 49 explodes at the first zombie* (90 pixels, one row either way). *Type 50 rolls straight on and kills all in its way, items or not.*

## Slot machine (18)
*A pull costs 25 and needs an empty hand;* *the reels stop after 402 updates and the prize comes then*. State 0x54 is 4 while they turn. The packet won is good for one plant. *A message from 1,900 sun, the end at 2,000, even while the reels turn.*

## Match three (20, 24)
Every new plant is chosen so that it makes no run (0x425140). The first field is filled once; *later ones are thrown away once if they allow no move, and the second is kept whatever it is* (0x425360). States 0x54: 0 waiting, 1 and 2 falling and moving, 3 no move left: all replaced. Message from 70 points, end at 75.
Prices: 7 (for 0) 1,000, 10 (for 8) 500, 23 (for 3) 250, on the whole field and for all plants to come; new field 100, repair 200: it closes the first hole found, not one the player picks. In 24 the turning mark is shown for squares in columns 0 to 6, rows 0 to 3, *only while nothing moves, not in a pause and not if one of the four is missing (0x426520)*.

## Pictures (22, 36, 40)
A table per mode (22: 0x72abe0, 36: 0x72aa30, 40: 0x72ab08) names the plant of each square: *22 fourteen of type 29; 36 twelve of 3; 40 eight of 29, three of 3, four of 37*. Another plant there gets answer 6; types 16 and 30 are always allowed. In 36 the eyes (4,1) and (6,1) stay free (answer 1).
*Missing ones are drawn faintly (100 of 255).* *The end comes with the last plant*, however many waves are still to come (0x428800); eaten plants must be replaced.

## Gates (26)
Two pairs, grid items 4 and 5. A thing that comes within reach of one (zombies 45 pixels, shots 40, mowers 20) appears at the other; it remembers the column so that it is not sent back at once. *A type 0 that starts in row 1 left the lawn's far side in row 0 at x 103.*
*Once the level is decided they still carry things but do not move any more (0x42b0a0).* A new place is any free square of columns 0 to 9 outside the rows of the pair. *Moves after 9,000, 15,000, 21,000.* Only shots that fly straight are carried. *Plants look through gates for a target (0x42b4a0*; two at most, read). *Row a zombie starts in (0x42b2c0): weight 1 with a gate, 0.2 without, 0.01 if its way is under five columns.*

## Hammer (30, level 15)
- *Mode 30: 12 waves of 2,000 updates, 22,500 in all; 12 zombies in the first, about 20 in the middle, 33 to 50 before the last, which has 20 at once.* They rise from graves; from the second wave on each brings the graves up to 5, at least one more: *10 to 20*. Level 15 has 8 waves.
- *The first group comes at once when a wave starts, only the last wave waits 300*; none in the last 300 of a wave. The pause between groups falls from 100-200 towards 30-60 with (wave - 1) / 11: *before the last wave 37-73 in mode 30, but 62-124 in level 15 with its 8 waves*. Groups are of one, later two or three. *Type 2 from wave 5, type 4 from wave 7. Speed 0.5 to 1 at first, up to 3 later in mode 30, up to 2 in level 15.*
- *A blow hits the front-most zombie* within 45 pixels: *900 off a head item, otherwise the zombie; dying ones are passed over.* *A grave with a type 11 on it sends none (0x429b50).* *Type 0 one blow, 2 two, 4 three.* Suns and coins in reach are taken along. *The bank slides in with the first sun, as soon as it is on its way; in the vase levels too (0x428200).*

## Last stand (31)
5,000 sun, no falling sun, packets without waiting. *Until the start button (0x54 = 10) neither the waves nor types 1, 38 and 41 run.* Five rounds of ten waves, 750 apart, the last a big one; then the player may build again. Points of a wave: (2 (10 round + w) + 20)/5 + 1.

## Hidden animals (49)
*Eight squares: seven grid items in state 6 and one in state 13 that is a zombie (type 0), always in column 4 or beyond.* That one only rustles, it never looks out. No waves; the shovel is at x 600. *After 100 + random(401)* an animal rustles its plant or, just as often, looks out for 50.
Digging up its plant makes it flee to one of the four neighbouring squares with a plant and no other animal (50 updates); without one it is caught. The meter shows 150 x found / 7. *Following one animal at a time takes 37 or 38 plants for all.*

## Advert and credits scenes (71, 72)
**71 (0x445190)** follows the neighbour's lines 3300 to 3317, about 6,200 updates in all. *Each line carries its time and the pause after it, in which he is silent; nothing counts before he has come.*

| Line | Shown |
|---|---|
| 3305 to 3307 | *a thing hung on him: animation 0xb, 0x1a with three heads, 0x47*; the last two go with 3309 |
| 3312 | *board in the pool, tune 10, which has begun with 90 left of 3311* |
| 3313 | *board in the fog* |
| 3314 | *no plants, the list of games* |
| 3315 | *nothing but an effect (0x69) on a covered picture* |
| 3316 | *board on the roof* |
| 3317 | *covered; when its time is over both buttons can be pressed and he stays at this line* |

*The boards are made up on the spot and then played 100 updates ahead at once:*

| Function | Scene | Plants | Zombies |
|---|---|---|---|
| 0x442100 (mode 72) | pool | *28* | *16* |
| 0x442db0 | pool | *30* | *11* |
| 0x443800 | fog | *26* | *11* |
| 0x444250 | roof | *51* | *13* |

One zombie in five is made in its other look. *0x442100 leaves the sound off, the others switch it on again.*

**72 (0x4458e0, drawn by 0x4459f0)** goes by the clock at intro 0x8:

| Clock | What |
|---|---|
| *10* | *the board is made (0x442100)* |
| to 5,890 | *black; words from 1,000, in 300 up to full, out from 4,290 to 4,590* |
| 5,500 to 5,900 | *the title shrinks from five times its size to its own, on a half dark band; it stays to 11,890* |
| 5,890 to 11,890 | *the board slides evenly from 100 to -100* |
| *5,900* | *effect 0x51 and the sound of the huge wave* |
| *10,690* | *siren* |
| 10,890 to 11,890 | *the picture goes black and stays so; the tune fades in 250* |
| *13,890* | *the adventure starts* |

The sound is on only for these two sounds.

**Modes 42 and 71 in the bought game:** no way in was found. Both stand in the list of games on a hidden page that needs the switch 0x915, which is never set, and could be typed into the jump dialog 35, which nothing opens. Otherwise only the trial version starts 71, after level 25 (0x40a310).
