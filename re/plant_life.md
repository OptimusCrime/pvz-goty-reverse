# A plant from its placing to its end

Read from the code. What each type does: [plants.md](plants.md). Lines marked * were run in the emulator (`tools/plant_rules.py`, reach of 2, 4 and 15 `tools/more_rules.py`, conditions `tools/ways_plants.py`, `tools/ways_play2.py`, `tools/ways_fight2.py`).

## One update (0x46a260)
Only while the level is played (and in the garden, the introductions of modes 71 and 72, bowling levels before play). First the plant's own action (0x469550),
then its glow, recoil and blinking, then it goes if its health is below 0, then its animation.

A plant counts as "not there" for zombies, shots, sun and packets while it is flat (0x142), carried off (0x134 at 2), removed (0x141) or, for type 17, in the air (states 5 to 7).

## Asleep (0x143)
- *Types 8, 9, 10, 12, 13, 14, 15, 24, 31 and 42 are put down asleep in a level by day and awake by night.* All others stay awake (0x46e3d0 asked for every type).
- Asleep they do nothing, their animation stops or runs slowly and the letters above them move. Type 35 or the player's wake-up in the garden ends it (0x464b70). *It can not change while the plant is flat, carried off or gone, nor for a type 17 in the air (states 5 to 7).*

## Shooting
- An action needs a target in reach when its timer runs out (0x465220); the shot leaves some updates later, when the animation has got there: 0x90 counts down.
  *After the timer: type 0 at 34, 18 at 34 in all three rows, 40 at 32, 49, 65 and 82, 7 at 25 and again 144 later, 28 backwards at 25, both ways at 144, backwards at 169: twice as many to the back.*
- *Rows that do not exist or are bare are left out by type 18; only in mode 38 it shoots into the bare ones too (0x4655d0).*
- Type 42 hits everything round it at 126, 98, 70 and 42 of its count; type 10 its whole reach once.
- Type 29 has five fixed directions, speed 3.33: left, up, down, and right up and down at 30 degrees. It shoots when any of those would meet a zombie that goes on as it does now.
- *Types that throw aim 30 left of where the middle of the zombie will be in 50 updates* (0x53ef80: its speed now, slowed ones 0.4 of it), though the shot flies 120: *60 further left for a zombie in state 53 and a type 18 that still has its item, 40 for state 59; type 25 at the square of column 8; nobody there: x 700; never nearer than 40. Speed way / 120, upwards height / 120 - 7, gravity 0.115 (0x46d2a0).*

## Once and gone (0x46caf0)
| Type | Reach | Also |
|---|---|---|
| 2 | 115 pixels, *own and the two next rows* | *ten at once is an achievement* |
| 15 | 250 pixels, *all rows within three* | every plant of its square goes, the hole stays 18,000 updates |
| 4 | 60 pixels, *own row only* | |
| 20 | *own row only; type 23 loses 1,800* | ladders of the row go, the ice ends, slowed ones are warm again, the ball of ice of the last enemy melts |
| 14 | every zombie: frozen, *20 damage*; *only slowed: 16 flying, 18 bouncing, 3 in its leap, 20 falling, 15 going off; neither: charmed ones, 17 under the ground, 13 in its sled, 12* | the pool too for 300 (board 0x5630); the fire ball of the last enemy goes out |
| 27 | *flying zombies (state 73) are blown off to the right and removed, others stay, also one whose balloon has just burst* | *the fog stays away for 4,000* |
| 35 | *wakes what it was put on 100 later, if that is asleep* | |

All damage 1,800. The ground shakes for 2, 4, 15 and 20.

## Flattened (0x468f60)
*An awake type 2, 14, 15 or 20, and a type 4 in any state but 0 (so also while it still rises), goes off at once when something drives over it.* *A type 17 lies flat only in state 0; once it looks at a target (3) or jumps it is not touched.* Every other plant, *asleep ones of 14 and 15 too,* lies flat for 500 updates and is then removed; a ladder on it goes at once.
- *Type 21 stops one machine (12 or 22) and is gone. Type 46 loses 50 of its 450 health for each and lasts for nine;* it looks worn at 300 and 150.

## Upgrades (0x469860)
40 on 7, 41 on 1, 42 on 10, 43 on 16, 44 on 39, 45 on 31, 46 on 21, 47 on 34 with another 34 to its right. *Not 43 on a 16 that carries one already.* The plants that fit flash while such a packet is held, *for 47 both of the pair*.

## Its place
- Drawn a few pixels higher or lower by type; on a pot or lily pad moved up with it. On water it goes up and down with the waves, a round every 200 updates, each square at its own time.
- Raised ground (square kind 4) adds 30. *Plants of the short range (10, 21) do not reach a zombie on another height (0x465010). The other way there is no such check: a zombie still walking up already bites the plant above* (tried on one raised square of our own).
- *Shadow (0x46bab0): none for 11, 16, 19, 21, 24, 29, 43, 46, 47, a type 35 on a square with another plant or a 30, and one that is being carried off; another picture at night. Half size for 8, 37 and the small 9, larger for 10, 23, 30, 42 and 50.*
- *Flat it is drawn a quarter as high, 60 lower than it stood, type 33 45 and type 35 70.*
- *A 30 is drawn in two halves with the plant inside between them (0x46bee0).*
- *Its animations and particles end with it (0x468db0); numbers of things already gone are passed over.* Removing it (0x46de50) also removes a ladder, a zombie a type 19 has caught, and shakes the pot below.

## Blinking and looks
A blink every 400 to 799 updates, 1,000 to 1,999 for 3, 23, 49 and 50; none while it acts. Types 3, 23, 30 look worse below two thirds and one third of their health.
*A plant that is being held shows grey where it came from; type 49 is tinted red (0x4699b0).*

## The copying plant (0x46d010)
Type 48 is removed and the type in 0x138 takes its place, drawn in grey shades; *the types 4, 12, 16, 17 and 36 have a colour set of their own for that*.
