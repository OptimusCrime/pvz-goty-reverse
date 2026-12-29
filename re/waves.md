# Zombie waves

Read from the code. The rules under Planning were compared with 11,210 waves planned by the original function in the emulator:
no difference (`tools/check_waves.py`). Not yet observed in the running game. All divisions are whole-number divisions. Times are in updates.

## Board fields
| Offset | Meaning | Basis |
|---|---|---|
| 0x6cc | the plan: 50 places per wave, a zombie type each, -1 ends a wave | set |
| 0x54ec | one byte per zombie type: may appear in this level | set by 0x40df70 |
| 0x5568 | level | set |
| 0x557c | number of waves | set |
| 0x5594 | waves started so far | set by 0x416400 |
| 0x55b4, 0x55b8 | time to the next wave, and what it started from | set |
| 0x55bc | the pause before a big wave | set |
| 0x55b0, 0x55ac | health of the last wave at its start; the health below which the next wave comes early | set |

## Planning (0x40c7d0)
- **Number of waves:** by level from the table at 0x72acb8 (4 to 30) in the first adventure. Later rounds add 10, or use 20
  if the table gives fewer than 10; levels 10, 20 and 30 stay as they are, and level 15 always has 8. The other modes have their own numbers.
- **Big waves (0x40c560):** every 10th wave; in the first adventure with fewer than 10 waves, the last one. Never in level 1 the first time.
- **Points of wave w, counted from 0:** w/3 + 1; from the second adventure on, except level 5, 2w/5 + 1; modes 1 to 15 count
  the waves of the rounds done too: 2(those + w)/5 + 1, but w/3 + 1 in the first; mode 31 has (2(10 rounds + w) + 20)/5 + 1. A big wave has 2.5 times as many.
- **Multiplier**, applied after a big wave's first zombies are paid for: 4 in levels 5 and 25; 3 in 10, 20, 30 and 40; 2 in 45. By mode: 4 in 17, 25, 33; 2 in 21, 26, 46, 48; 6 in 27; mode 47 has none.
- **Big waves** first get min(points before the 2.5, 8) zombies of type 0 and one of type 1, except in modes 16 and 32.
- A type new in this level is placed in the wave with index (number of waves)/2 (index 6 for types 16 and 17) and again in the last wave, even if
  that spends more than the wave has. The last wave also gets every allowed type not drawn before (adventure only). Type 19 comes only in the middle wave, type 10 not at all this way.
- Level 45 and mode 48: big waves begin with five of type 20 and, the last one excepted, hold nothing else. Level 50 places types 23 and 25; 25 is not in its list of allowed types.
- The rest is drawn at random by weight (0x410de0) until the points are used up. Each zombie costs its table value.
  A type can be drawn if it is allowed in the level, w+1 is at least its first wave, and its cost fits the points left; modes 28, 34 and 41 ignore the last two.
  In modes 1 to 15 types 0 and 2 lose weight as rounds go on, down to a tenth and a quarter (rounds 10 to 50), 12, 23 and 32 have a largest number per wave that grows with the rounds;
  in 11 to 15 the first waves come earlier with every round and type 20 only in big waves.
- Types allowed for each level (0x410be0): first level reached, and the matrix at 0x72ad80 (a row per type: its number, then 50 levels). Type 19 has rules of its own.

## Running (0x4171f0, every update)
- After a wave starts, the next comes in 2500 + random(600), or 750 in level 25 and modes 25, 27 and 31. The first mostly comes after 1,800 ([levels.md](levels.md)). When the next wave is a big one: 4500, except in level 5
  and modes 17, 31 and 33. After the last wave of a survival level: 5500.
- The threshold is the new wave's health times a random share between 0.5 and 0.65. Once more than 400 have passed and the wave's
  health is at or below it, the remaining time is cut to 200. Before a big wave the threshold is 0: it comes early only when the current wave is gone.
- With 5 left before a big wave the message appears and the pause of 750 begins.
- Health of a wave (0x416350): zombies of that wave not gone, dying, switched sides (0xb8), of type 20 or with a leader (0xf0: sled teams, called dancers):
  0xc8 + 0xd0 + a fifth of 0xdc + 0xe4. So 0xc8 is the zombie's own health and the others are what it wears or carries (inferred).

## To observe
Read 0x557c and the plan at 0x6cc when a level starts, and compare each wave's cost with the rule above.
