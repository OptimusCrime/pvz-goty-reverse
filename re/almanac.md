# Almanac and made-up zombie faces

Read from the code, except where a check is named (0x401b20 to 0x405880 and 0x530ff0 to 0x536050); not yet checked in the running game.

## Almanac (screen at app 0x910)
Three pages (0x1a8): 0 the entrance with one plant and one zombie, 1 plants, 2 zombies. The shown plant and zombie are real records and are updated each step, so they move as in a level.
- **Plants**: 49 places, eight in a row, 52 x 78 pixels, from (26, 92); type 48 has a small place at (20, 23). A plant is there if the player has it; type 40 if it was bought.
  A click shows its card: name, header and text by the plant's own name in the text file, cost, and recharge as a word: 750 short, 3,000 long, anything else very long.
- **Zombies**: 26 places, five in a row, 85 x 80 pixels, from (22, 86); type 25 has its own at (192, 486).

| Zombie | Place is there | Card is readable |
|---|---|---|
| usual | the player has reached the level where it first comes (definition +0xc); from the second adventure on all | that level is passed, or one of the type was killed at that level since the player was loaded |
| 9, 13, 24 at exactly that level | only after one was killed | as above |
| 19 (run, `tools/screen_rules.py`) | level 41 on, or after one finished adventure | second adventure: level 40 passed, or one killed there; after two always |
| 12 and above in the trial (run) | never | |

Killed types are 26 bytes at 0x72eb18, set when a zombie leaves loot (0x544c20) and cleared when another player is loaded (0x44eb90). They are not saved.
Names and texts not yet open come from two general entries of the text file. Text longer than its box gets a slider; the wheel moves it by 5 of 100.
The pictures of plants, zombies and mowers on cards and packets are drawn once and kept (0x477d20 to 0x478120).

## Made-up faces (picture maker, 0x5316a0; widget 0xf14 to 0xf6f)
A face is 18 numbers: nine colours (0x484c on), then nine choices (0x4870 on); -1 means nothing. A choice counts places of the pages, the clearing one included: part = n - n / 17 (0x533dc0). Choice 0 is the skin, only its colour counts.

| Choice | Part | Number | Table | Track of the zombie | Drawn |
|---|---|---|---|---|---|
| 1 | clothes | 12 | 0x7249f0 | none | not on the zombie |
| 2 | small things | 14 | 0x724540 | tidBits | 2 |
| 3 | accessories | 15 | 0x724bd0 | accessories | 4, one 10 |
| 4 | beard | 24 | 0x724180 | facialHair | 6 |
| 5 | hair | 16 | 0x723f00 | hair | 8 |
| 6 | glasses | 16 | 0x724770 | eyeWear | 10 |
| 7 | hat | 14 | 0x724e28 | hats | 12 |
| 8 | background | 5 | 0x725058 | none | first |

Each part has 40 bytes: picture, second picture for the lines (or none), place, offset of the lines, kind of colour, name of the track, order.
Lower orders are drawn first (0x534ac0). Only the first picture is coloured; the lines keep theirs.
There are 48 colours at 0x7aa898: 0 to 11 skin (kind 0), 12 to 29 bright (kind 2), 30 to 47 hair (kind 1); kind 4 has none.
A new face starts with skin 0, background 4 and nothing else. A page has 18 places (6 x 3): 17 parts and one that clears the choice; on the last page that one follows the last part. The background has none (0x533790).

- Steps (0xf5c): 0 choose, 1 and 2 slide in 180 updates to and from the finished view, 3 finished view, 4 look through the saved ones.
- Finished faces go into the user file, 100 at most (player 0x4848, 0x484c, 72 bytes each); one can be deleted. Each is also written as a picture file with its number (0x535540).
- **In levels**: when the player has at least one, every flag zombie (type 1) becomes type 33 and wears one of them, picked at random (0x536b00).
  Run in the emulator, without putting the pictures on: with no face types 0, 1 and 2 stay as they are; with three faces 30 of 30 flag zombies changed, 11, 12 and 7 for each face.
  Each part has a track of its own in the zombie; the table gives the start of the names. All are hidden (0x534de0), then for choices 2 to 7 that of the part is shown and coloured, with the one of its lines (`_line`) (0x5353a0).
