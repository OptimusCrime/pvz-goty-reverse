# Plants: what each type does

From the code and from running all types in the emulator (`tools/plant_actions.py`, full log in `re/plant_actions.csv`).
What all plants share: [plant_life.md](plant_life.md). Not yet observed in the running game. Times are in updates. Health is 300 unless given (400 for 36, 4,000 for 49 and 50). Times "every" are the time in the table less random(15).

| Type | Does | Numbers |
|---|---|---|
| 0, 28 | shoots projectile 0 | every 136 to 150; 28 shoots backwards at 0 and both ways at 25 left: two to the back for each one forwards |
| 1, 41 | lets sun fall | first after 300 to 1250, then every 2350 to 2500; one, or two for type 41 |
| 2, 15 | gone after 100 | 1800 damage around it; 15 reaches further and leaves a hole |
| 3, 23, 30 | in the way | 4000, 8000, 4000 health |
| 4 | armed after 1500, risen after 106 more | 1800 damage |
| 5 | shoots projectile 1 | every 136 to 150, slows |
| 6 | eats the zombie | bites after 70 (state 10), 35 more (11), chews 4000 (13), swallows 234 (14). *Types 23, 25 and 32 are not eaten (0x4676c0): 40 damage* and free again after 105. *A type 18 that bounces and a type 3 with its pole get away at the bite unless frozen or held by butter* |
| 7 | shoots projectile 0 twice | 25 apart |
| 8, 24 | short reach, projectile 4 | about four cells; 24 stands in water |
| 9 | as 1 with small sun, after growing with full sun | grows after 12,000, takes 101 |
| 10 | cloud over about four cells | 20 damage to all in it, every 150 |
| 11 | removes the grave it stands on | 56 + 400, then money |
| 12 | is eaten: the zombie changes sides | |
| 13 | projectile 4, but hides when a zombie is near, see below | |
| 14 | gone after 100 | freezes every zombie that can be frozen (plant_life.md), 20 damage |
| 16, 33 | carry another plant | 100 to settle |
| 17 | jumps on a near zombie | 80, 45, 50; 1800 damage |
| 18 | one projectile in each of three rows | every 136 to 150 |
| 19 | pulls a zombie in the water under | took one 45 pixels away (0x466410), both gone 100 later, whatever its health; *types 11 (also under water) and 14 (also on its animal) that have come in from the right go the same way* |
| 20 | gone after 100 | 1800 damage in the whole row |
| 21, 46 | hurts what stands on it | 20 every 101; 46 has 450 health and hits twice |
| 22 | peas passing it change (0x4669b0) | type 0 becomes 6: 40 damage and 13 to a zombie 40 pixels further; type 1 becomes 0 |
| 26 | shoots projectile 8, hits what flies, see below | |
| 27 | gone after 50 + 200 | drives fog and flying zombies away |
| 29 | five of projectile 7 in five directions | every 136 to 150 |
| 31 | takes metal from one zombie | see below; free again after 1500 |
| 32, 34, 39, 44 | throw projectile 2; 10 or, one time in four, 12; 3; 5 | every 286 to 300; damage 40; 20 or 40; 80 with splash; 80 with splash and slowdown |
| 35 | gone after 169 | wakes a sleeping plant |
| 36 | the zombie that bites it changes rows | stops biting 70 updates after its first bite, 20 health lost, changes row 170 after it; over at 270. *So only types 0 to 6, 8, 9, 10 and 33, which have a wry face (0x53ff40); the others stop and change row 21 after the bite. In mode 38 the bare rows count as rows (0x540090)* |
| 37 | throws back what comes from above | within one square in every direction: bungee zombies leave with nothing (measured); *thrown balls too: a lying one opens for the ball, which waits while it rises (state 40) and is thrown off once it is open (41) (0x4754a0). Not while it is flat or carried off itself (0x420f80)* |
| 38 | lets money fall | first after 0 to 2,500, then as 1; *type 1, in one of ten cases type 2; lasts 6,000 after the last wave has come* |
| 40 | shoots projectile 0 four times | 17 apart |
| 42 | four spikes of damage all round | every 186 to 200 |
| 43 | shoots projectile 8 at any row | two per 150 |
| 45 | takes coins, five at a time | *pulls after 105*, in after about 160; *ready again after about 540*; see below |
| 47 | loaded after 500 + 125 | fires where the player says; lands 373 later, 1800 damage about a square and a half round the point in three rows; *loaded again 3,475 after firing (351 + 3,000 + 125)* |
| 48 | becomes the plant it copies after 200 + 120 | |

No action of their own in these runs: 25 and 49 to 52.

**Metal (0x468150).** Types 4, 6, 7, 15, 17, 18, 21 have some. Two rows up or down at most; the item's holder must touch a circle of 270 pixels round the
plant, 320 while it bites: x up to 430 in its own row and 385 two rows away (480 and 445 biting) for a plant at x 200. Behind the plant the same. A row counts
as 80 pixels more when it picks the nearest. *Ladders standing on plants within two squares are taken too, the nearest first, but only while no zombie has anything to take.*
*Left alone: charmed, headless, dying and rising zombies, those going into water, type 17 as it climbs out (while it digs it does lose its pick), 15 unless its box is running, 18 without its pogo.*
*What it holds is a number in 0xd8: 1 to 3 from type 4 by wear, 4 to 6 type 7, 7 to 9 type 6, 10 type 18 (12 without its arm), 13 type 15, 14 to 16 type 21, 21 type 17.*
Measured with `tools/plant_extras.py`, conditions with `tools/ways_plants.py`.

**Type 45 (0x468a40).** One chance in 50 per update while coins lie there. *It pulls coins of types 1 to 3 that are at least 50 updates old and not already on their way, the nearest first; while another one is in the first half of its pull it waits. They are worth 1, 5 and 100 tens of money. Then it rests 200 to 300.*

**Targets (0x46da60).** The plant goes through all zombies, takes those in its row (or its own rule for types 42 and 43), whose
kind it can hit (0x464e20, 0x546550) and whose rectangle meets its reach (0x46e500), and picks the one it prefers. *The one furthest left; type 43 the nearest of all rows, flying ones first. Types 4, 6 and 19 leave out those without a head* or being pulled under.
*For one that is eating, the reach of type 6 is 60 pixels longer, of type 4 30. Type 4 also leaves out a type 18 that still bounces and a type 3 before the end of its leap (states 11, 12), type 6 a type 18 in its bounce* (`tools/more_rules.py`).
*Type 4 sees a type 20 only over its own square, type 6 only over another one. A type 3 after its leap has to come closer to type 4: from 38 left of it instead of 78 (reach to 18 right of it, all of zombie x). Type 6 takes a type 17 on foot only from 30 right of it.*
**Timer (0x465be0).** At 0 the timer 0x58 is set to the time between actions less random(15). Types 7 and 52 act again at 25 left, 43 at 50, 28 both ways at 25.
**Producers (0x465d50)** *give nothing once the level is ending, in the garden, the tree, the zombie puzzles, modes 71 and 72, and in 31 before the start button. In mode 39 types 1 and 38 give two, 41 no more than its two.* For the last 100 updates before the sun falls 0xb8 makes them glow (inferred).

**Reach** (`re/plant_boxes.csv`, from the plant's place): most plants see everything from 60 pixels right of their place to the edge, in their row (80 high). Shorter: types 8 and 24 230 pixels, 10 340,
6 from 80 to 120, 4 the first 55, 17 from 20 to 65, 19 its own square, 21 and 46 from 20 to 50, 22 from 50 to 80. Type 42 sees one square round itself in every direction, 43 the whole lawn, 52 only to the left, 28 also to the left from 16 right of its place.

## States of single plants (0x466020 to 0x46d140, distances and times run in the emulator)
| Type | States (record 0x3c) |
|---|---|
| 4 | *0 for 1,500; 15 rises for 106; 16 ready* |
| 6 | *1 waits; 10 bites for 70; 11 for 35 when something was eaten, 12 for 35 when not; 13 chews for 4,000; 14 swallows, 234* |
| 9 | *23 small for 12,000; 24 grows for 101; 25 large* |
| 19 | *34 pulls down for 100, then it is gone* |
| 21, 46 | *18 stings for 100, again at once while something stands there* |
| 31 | *26 pulls something off, 217; 27 rests; 1,500 in all* |
| 33, 16 | *47 and 48 for 100 after being put down* |
| 34 | 39 the next shot is butter (0x465220) |
| 47 | *35 empty for 500 (3,000 after a shot); 36 loads for 125; 37 ready;* 38 shoots (0x46d1f0) |
| 3, 49, 50 in bowling | *3: after a hit 28 rolls to the row above, 29 to the one below; 49 goes off at its first hit, 90 round and one row to each side; 50 rolls straight on, twice as fast, 1,800 a hit* (0x4690c0) |
| 11 | 8 arrives; 9 for 400; then grave and plant go, and a reward falls |
| 13 | 1 shoots; 20 ducks for 130, 21 hidden, 22 comes up for 85. Hides from a zombie 190 left to 80 right of it, in its own and the two next rows; charmed and dying ones do not count |
| 17 | 3 looks at its target for 80; 4 jumps for 45, then aims again; 5 falls for 50; *6 lands, 10; 7 lies for 100, then it is gone*. Starts with a zombie of its row *58 left to 99 right of it, to 139 while that one eats; type 7 147 left to 85, type 24 118 left to 99; never with charmed, headless or pulled ones, a 3 in its leap, an 11 going under or a 14 before it swims. A 3 after its leap, a swimming 14, a 17 on its way back and all in vase levels are seen 60 further left, a 3 with its pole only once it is 18 left. The last enemy is taken from any row. The nearest one, but one already looked at stays the target. On water it is gone as soon as it has landed. The landing hits all in its row from 56 left to 28 right (type 7: 106 to 34)* (0x466b80, 0x466d70) |
| 26 | 30 low; 31 rises for 125 when something flies in its row; 32 high, shoots there; 33 comes down for 109 when it is gone |
| 15 | once awake: 2 for 100 (counter 0x50), then its effect |
| 27 | effect when counter 0x50 reaches 0 |
| 37 | 40 is put down, 41 settles, 0 lies |
| 48 | 0x54 runs down, 42 turns, then the copied plant takes its place |

Parts marked * in the table: `tools/state_rules.py`.
Distances are zombie x (0x2c) minus plant x, measured in steps of 10 with type 0.
