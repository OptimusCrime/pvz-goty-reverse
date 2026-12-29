# Starting a level

Read from 0x40e3f0 and checked by letting the original start every level and mode in the emulator: `re/levels.csv` (`tools/levels.py`),
one row each with scene, rows, waves, sun, seed slots, fog, allowed zombies, graves, plants and fixed seeds.
Values are for a new player who has bought nothing. Mode 43 (the garden) starts there, but stops while running. Not yet observed in the running game.

**Scene (board 0x5564)** in the adventure: 0 day (levels 1 to 10), 1 night (11 to 20 and 35), 2 pool (21 to 30), 3 fog (31 to 40), 4 roof (41 to 49), 5 roof at night (50).
Other modes also use 7, 8 and 9. Tests: night 1, 3, 5, 6, 8; pool 2, 3; roof 4, 5.

**Rows (0x5f0, six numbers):** 0 bare, 1 grass, 2 water. Pool and fog have six rows (1 1 2 2 1 1), the others five.
In the first adventure level 1 has one row and levels 2 and 3 have three, as has mode 38 (rows 1 to 3).

**Graves:** set per column, more of them in later levels (4 in level 11, 13 in level 20). Their generator does not use the ordinary
random numbers: its start is board 0x5634 + player number (0x20) + 101 x completed adventures + level. 0x5634 is the time when the program was started (app 0x990, 0x453899): the same graves again only until the game is closed,
except in the hammer levels (level 15, mode 30) and mode 45, which use the ordinary random numbers.

**Sun (0x5578):** 50; 150 in level 1 of the first adventure and in modes 61 to 70; 5000 in mode 31; 0 in modes 20, 24, 30, 51 to 60 and levels 15 and 35.

**Falling sun (0x416f60; * run with `tools/more_rules.py`):** first after 425 + random(276), then *min(425 + 10n, 950) + random(275), n being the number fallen, this one included.* It starts at x 100 + random(550), *y 60; mode 37 drops type 6.*
None at night (scenes 1, 3, 5, 6, 8), while the level is ending, on belts, in level 1 *of the first adventure* before the first plant (the lesson, board 0x559c at 1 or 2), or in modes 19, 23, 31, 42, 43, 49 to 60, 61 to 72.

**First wave:** after 1800; 5000 in level 2 the first time; 600 in survival after the first round. Belt and special levels differ, set when play begins (0x40f250):
200 in levels 5, 15, 25, 40, 45 and modes 17, 20, 21, 24, 25, 26, 30, 33, 47, 48; 100 in levels 10, 20, 30; 2400 in mode 27; 4500 in 28 and 41; 5500 in 34.

**Preset plants (0x43ec40, 0x40f250):** roofs start with type 33 on the first five columns in level 41, four in 42, three in 43 to 50 and the roof modes, eight in mode 27.
Modes 20 and 24 start with a full field of six types, 46 and 49 with type 3 on every square, 23 with two swimming zombies. Lawnmowers: `re/pickups.md`. More on the modes: `re/puzzles.md`.

**Fog (0x5ec):** 200 in the fog scene.

**Kinds of mode:** 0 adventure, 1 to 15 survival, 16 to 50 and 71, 72 special, 51 to 60 vases, 61 to 70 zombies played by the player.

## Fog (0x41dcf0, 0x41de90; run in the emulator)
Board 0x4e0: 9 columns of 7 numbers, 0 clear to 255 thick. First column with fog: 6 in level 31, 5 in 32 to 36, 4 in 37 to 40 (counted from 0), 6 in mode 41, 5 in fog survival. It goes to 200, all behind it to 255.
None in modes 21 and 47 (the storm) and level 40.

- Fog on a square comes back by 3 per update when 0x5ec is 0, by 1 while it is below 2,000, by 20 above; it goes by 6, 2 and 40. *At the start 0x5ec is 200, so it is full after about 220 updates.*
- *Type 25 clears everything up to 3 columns and 2 rows away, except the four corners. Type 22 clears its own square and the four next to it.*
- Type 27 sets the counter 0x5ec to about 4,000: the fog drifts to the right (1,065 - 80 x first column with fog: 585 pixels in level 31, 745 from 37 on) and comes back during the last 2,000, half way after about 2,600.

## Survival and other facts
From the code; the water list and the lines marked * were run in the emulator.

- Waves per round: 10 in modes 1 to 5 and 31, 20 in 6 to 15. Every tenth wave has a flag. *Won after 5 flags (first five modes) or 10, which is five rounds in both (0x416e10); the endless ones never.* In fog 0x5ec is set to 2,000 after each round.
- Last stand (mode 31): 5 rounds.
- *Rewards: every third round of mode 70, every tenth of mode 60: 70 % type 20, 15 % type 19, 15 % chocolate (24); 18 instead of a 19 or 24 that is not allowed (0x42d570).*
- Zombies that can come in a water row (0x546b30): 0, 1, 2, 4, 11, 14, 16, 26 to 29, 31, 33.
- Asleep by day: 8, 9, 10, 12 to 15, 24, 31, 42.
