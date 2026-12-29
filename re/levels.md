# Starting a level

Read from 0x40e3f0 and checked by letting the original start every level and mode in the emulator: `re/levels.csv` (`tools/levels.py`),
one row each with scene, rows, waves, sun, seed slots, fog, allowed zombies, graves, plants and fixed seeds.
Values are for a new player who has bought nothing. Modes 43 and 50 (gardens) do not start there yet. Not yet observed in the running game.

**Scene (board 0x5564)** in the adventure: 0 day (levels 1 to 10), 1 night (11 to 20 and 35), 2 pool (21 to 30), 3 fog (31 to 40), 4 roof (41 to 49), 5 roof at night (50).
Other modes also use 7, 8 and 9. Tests: night 1, 3, 5, 6, 8; pool 2, 3; roof 4, 5.

**Rows (0x5f0, six numbers):** 0 bare, 1 grass, 2 water. Pool and fog have six rows (1 1 2 2 1 1), the others five.
In the first adventure level 1 has one row and levels 2 and 3 have three.

**Graves:** set per column, more of them in later levels (4 in level 11, 13 in level 20). Their generator does not use the ordinary
random numbers: its start is board 0x5634 + player number (0x20) + 101 x completed adventures + level. The same player gets the same graves again.

**Sun (0x5578):** 50; 150 in level 1 of the first adventure and in modes 61 to 70; 5000 in mode 31; 0 in modes 20, 24, 51 to 60 and levels 15 and 35.

**Falling sun (0x416f60):** first after 425 + random(276), then min(425 + 10n, 950) + random(275), n being the number fallen so far.
None at night (scenes 1, 3, 5, 6, 8), while the level is ending, or in modes 19, 23, 31, 42, 43, 49 to 60, 61 to 72.

**First wave:** after 1800; 5000 in level 2 the first time; 600 in survival after the first round.

**Fog (0x5ec):** 200 in the fog scene.

**Kinds of mode:** 0 adventure, 1 to 15 survival, 16 to 50 and 71, 72 special, 51 to 60 vases, 61 to 70 zombies played by the player.
