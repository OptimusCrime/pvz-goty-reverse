# Plants: what each type does

From the code and from running all types in the emulator (`tools/plant_actions.py`, full log in `re/plant_actions.csv`).
Not yet observed in the running game. Times are in updates. Health is 300 unless given.

| Type | Does | Numbers |
|---|---|---|
| 0, 28 | shoots projectile 0 | every 136 to 150; 28 has a second timer check at 25 for the other side |
| 1, 41 | lets sun fall | first after 300 to 1250, then every 2350 to 2500; one, or two for type 41 |
| 2, 15 | gone after 100 | 1800 damage around it; 15 reaches further and leaves a hole |
| 3, 23, 30 | in the way | 4000, 8000, 4000 health |
| 4 | armed after 1500, risen after 106 more | 1800 damage |
| 5 | shoots projectile 1 | every 136 to 150, slows |
| 6 | eats the zombie | states 10 (70), 11 (35), 13 |
| 7 | shoots projectile 0 twice | 25 apart |
| 8, 24 | short reach, projectile 4 | about four cells; 24 stands in water |
| 9 | as 1 with small sun, after growing with full sun | grows after a set time |
| 10 | cloud over about four cells | 20 damage to all in it, every 150 |
| 11 | removes the grave it stands on | 56 + 400, then money |
| 12 | is eaten: the zombie changes sides | |
| 13 | projectile 4, but hides (states 20, 21) when a zombie is near | |
| 14 | gone after 100 | freezes every zombie, 20 damage |
| 16, 33 | carry another plant | 100 to settle |
| 17 | jumps on a near zombie | 80, 45, 50; 1800 damage |
| 18 | one projectile in each of three rows | every 136 to 150 |
| 20 | gone after 100 | 1800 damage in the whole row |
| 21, 46 | hurts what stands on it | 20 every 101; 46 has 450 health and hits twice |
| 26 | shoots projectile 8, hits what flies | |
| 27 | gone after 50 + 200 | drives fog and flying zombies away |
| 29 | five of projectile 7 in five directions | every 145 to 150 |
| 32, 34, 39, 44 | throw projectile 2; 10 or sometimes 12; 3; 5 | every 293 to 300; damage 40; 20 or 40; 80 with splash; 80 with splash and slowdown |
| 35 | gone after 169 | wakes a sleeping plant |
| 38 | lets money fall | as 1 in time; type 1, in one of ten cases type 2; lasts 6000 after the last wave has come |
| 40 | shoots projectile 0 four times | 17 apart |
| 42 | four spikes of damage all round | every 200 |
| 43 | shoots projectile 8 at any row | two per 150 |
| 47 | loaded after 500 + 125 | fires where the player says |
| 48 | becomes the plant it copies after 200 + 120 | |

No action of their own in these runs: 19, 22, 25, 31, 36, 37, 45, 49 to 52. Several of them work on other objects (projectiles, plants beside them, metal), which was not set up.

**Targets (0x46da60).** The plant goes through all zombies, takes those in its row (or its own rule for types 42 and 43), whose
kind it can hit (0x464e20, 0x546550) and whose rectangle meets its reach (0x46e500), and picks the one it prefers.
**Timer (0x465be0).** At 0 the timer 0x58 is set to the time between actions less random(15). Types 7 and 52 act again at 25 left, 43 at 50, 28 to the other side at 25.
**Producers (0x465d50)** stop once the level is ending; for the last 100 updates before the sun falls 0xb8 makes them glow (inferred).
