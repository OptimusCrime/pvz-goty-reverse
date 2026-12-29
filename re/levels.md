# Starting a level

Read from 0x40e3f0 and checked by letting the original start every level and mode in the emulator: `re/levels.csv` (`tools/levels.py`),
one row each with scene, rows, waves, sun, seed slots, fog, allowed zombies, graves, plants and fixed seeds.
Values are for a new player who has bought nothing. Mode 43 (the garden) starts there, but stops while running. Not yet observed in the running game.

**Scene (board 0x5564)** in the adventure: 0 day (levels 1 to 10), 1 night (11 to 20 and 35), 2 pool (21 to 30), 3 fog (31 to 40), 4 roof (41 to 49), 5 roof at night (50).
Other modes also use 7, 8 and 9. Tests: night 1, 3, 5, 6, 8; pool 2, 3; roof 4, 5.

**Rows (0x5f0, six numbers):** 0 bare, 1 grass, 2 water. Pool and fog have six rows (1 1 2 2 1 1), the others five.
In the first adventure level 1 has one row and levels 2 and 3 have three.

**Graves:** set per column, more of them in later levels (4 in level 11, 13 in level 20). Their generator does not use the ordinary
random numbers: its start is board 0x5634 + player number (0x20) + 101 x completed adventures + level. The same player gets the same graves again.

**Sun (0x5578):** 50; 150 in level 1 of the first adventure and in modes 61 to 70; 5000 in mode 31; 0 in modes 20, 24, 51 to 60 and levels 15 and 35.

**Falling sun (0x416f60):** first after 425 + random(276), then min(425 + 10n, 950) + random(275), n being the number fallen so far.
None at night (scenes 1, 3, 5, 6, 8), while the level is ending, or in modes 19, 23, 31, 42, 43, 49 to 60, 61 to 72.

**First wave:** after 1800; 5000 in level 2 the first time; 600 in survival after the first round. Belt and special levels differ, set when play begins (0x40f250):
200 in levels 5, 15, 25, 40, 45 and modes 17, 20, 21, 24, 25, 26, 30, 33, 47, 48; 100 in levels 10, 20, 30; 2400 in mode 27; 4500 in 28 and 41; 5500 in 34.

**Preset plants (0x43ec40, 0x40f250):** roofs start with type 33 on the first five columns in level 41, four in 42, three in 43 to 50 and the roof modes.
Modes 20 and 24 start with a full field of six types, 46 and 49 with type 3 on every square, 23 with two swimming zombies. Lawnmowers: `re/pickups.md`. More on the modes: `re/puzzles.md`.

**Fog (0x5ec):** 200 in the fog scene.

**Kinds of mode:** 0 adventure, 1 to 15 survival, 16 to 50 and 71, 72 special, 51 to 60 vases, 61 to 70 zombies played by the player.

## Fog (0x41dcf0, 0x41de90; run in the emulator)
Board 0x4e0: 9 columns of 7 numbers, 0 clear to 255 thick. First column with fog: 6 in level 31, 5 in 32 to 36, 4 in 37 to 40 (counted from 0), 6 in mode 41, 5 in fog survival. It goes to 200, all behind it to 255.
None in level 40 and mode 47 (0x2f), the storm.

- Fog comes back by 3 per update. At the start of play it needs about 250 updates.
- Type 25 clears everything up to 3 columns and 2 rows away, except the four corners. Type 22 clears the squares next to it.
- Type 27 sets the counter 0x5ec to about 4,000: the fog drifts 745 pixels to the right and comes back during the last 2,000, half way after about 2,700.

## Survival and other facts
From the code; the water list was run in the emulator.

- Waves per round: 10 in modes 1 to 5 and 31, 20 in 6 to 15. Every tenth wave has a flag. Won after 5 rounds (first five modes) or 10; the endless ones never.
- Last stand (mode 31): 5 rounds.
- Rewards: every third round of mode 70, every tenth of mode 60.
- Zombies that can come in a water row (0x546b30): 0, 1, 2, 4, 11, 14, 16, 26 to 29, 31, 33.
- Asleep by day: 8, 9, 10, 12 to 15, 24, 31, 42.
