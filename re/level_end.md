# The end of a level

Read from the code; the lines marked * were run in the emulator (`tools/last_zombie.py` and single runs).

## The last zombie's reward (0x544900)
When a zombie dies, its place becomes the reward if all waves are out, no other enemy with a head is left, the level is not already ending and no reward has been given (board 0x5624).
Zombies with 0x6c at -2 or -3 (the street's and the made-up ones) never count. In hammer levels the wave countdown must also have run out; in vase levels every vase must be open;
against the last enemy only type 25 itself brings it.

| Level or mode | What it leaves* |
|---|---|
| first adventure, most levels | 7, the next packet |
| 4, 14, 24, 34, 44 | 9, 10, 11, 14, 13 |
| 9, 19, 29, 39, 49, always | 15 |
| 50 | 21 the first time, 18 later (read, needs type 25) |
| later adventures | 18 |
| modes 1 to 15 | nothing while rounds are left; the next round comes in 500 updates |
| mode 31 | ten coins of type 4 and the next round, four times |
| other modes | 8, the trophy; 22 if it is the last missing one; 18 if already won |
| modes 18, 20, 22, 24, 35, 36, 40, 71, 72 | nothing: they go on or end by their own goal ([puzzles.md](puzzles.md)) |
| 35, modes 51 to 60 | nothing until the last vase: trophy or sun by 0x429aa0 |

## After the reward is picked up (0x40f860, 0x40f3f0)
1. *The picture fades for 600 updates, 500 in levels 9, 19, 29, 39 and 49* (board 0x5618): to white, in those five to black. Then the board is finished (0x5614).
2. Everything of value lying about is picked up; money of types 1 to 3 only if it is already on its way to the counter.
3. *From 200 updates on, then every 40, a mower that is left leaves a coin of type 2,* from the bottom row up. Its sound rises with every mower. *Not in levels 1 to 10 of the first adventure.*
4. At 300 before the end a sound is played, except in the five levels above and between rounds.
5. If the player leaves earlier, 0x40f740 pays the same: every mower left, every coin lying about.

**With rounds left** (modes 1 to 15, 31, vase 60, zombies 70, level 35) 0x561c counts 500 down instead. Then the vase and zombie levels place the next set, mode 31 lets the player
plant again, and modes 1 to 15 are saved at 1 and go to the choice of plants (0x40e1c0). *Mode 31's board does not finish.*
Between the rounds of mode 31 (0x430460) all packets are ready again and the waits of types 13, 35, 26 and 27 become at most 200.

**Which modes have an end:** 1 to 5 after 5 flags, 6 to 10 after 10, counted over all rounds (0x416e10); 11 to 15 never.

## A lost level (0x4168f0)
- The rounds reached in modes 1 to 15 are kept if they beat the record, and the player is saved.
- Zombies beyond x -50, and those in states 14 and 50, are removed, so are types 23 and 32 near the house.
- Modes 23, 31, 60, 70 and the zombie puzzles show their message at once. All others play the walk into the house first ([intro.md](intro.md)).

## The meter for the waves (0x417760, 0x41a910)
- Board 0x5628 goes from 0 to 150 (the length in pixels). Each flag takes 12 of them, the rest is shared by the waves.
- Within a wave it follows the larger of two parts: time gone by, and health of the wave already lost, so that killing quickly moves it.
- It moves one pixel every fifth update, every update when it is more than a wave behind.
- No flags on it in level 1, the hammer levels, against the last enemy, in modes 20, 23, 24, 49, slot machine and zombie puzzles.
- Against the last enemy it shows the health lost by that one.

## Sounds and words of the waves (0x4170f0)
The first wave has its own sound, every flag wave the siren. With the last wave the words for it appear (effect 3), except in modes 31, modes without an end and rounds that are not the last.
