# Particle systems and trails in detail

Read from the code. Lines marked * were run in the emulator (`tools/animation_rules.py`, `tools/ways_effects.py`, `tools/ways_animation.py`, `tools/ways_fight.py`, `tools/ways_fight2.py`). Short overview: [effects.md](effects.md). Fields and offsets of the definition: `definitions.csv`. 106 systems, one trail.

## Values over time
Nearly every field is a list of keys: time, low, high, curve to the next key, spread.
- *Value (0x448e90): in each key a value between low and high is chosen by a random number and the spread curve, then the two keys are joined by the curve of the earlier one. Before the first and after the last key that key counts. No keys: 0.*
- The random number is drawn once per field when the particle or emitter starts, so a particle keeps its share all its life.
- "Not given" is asked by the first key's curve being 0; given fields have at least 1.

| Curve | Course, t from 0 to 1 | Curve | Course |
|---|---|---|---|
| 0 | stays at the start | 7 | fast, slow in the middle, fast |
| 1 | straight | 9 | up to the middle and down again |
| 2 | t², slow start | 10 | 9 squared |
| 3 | 2t - t², slow end | 11 | 2u - u² of 9 |
| 4 | 5 applied twice | 12 | one sine wave, starts and ends at the start value |
| 5 | 3t² - 2t³ | 13 | sine of 5 |
| 6 | 7 applied twice | 8 | no case in the code; result not meaningful |

*All but 8 compared with these formulas. Asked at or beyond the end (0x51fe90), 9 to 13 give the start value, the others the end value.* The same curves move coins, seeds, screens and messages.

## System, emitters, particles
Pools of 1,024 each. A system starts all its emitters except those with CrossFadeDuration, which wait to be faded to. If the system pool is full, or the emitters do not fit, nothing is made. An emitter with DieIfOverloaded ends the whole system when a pool holds more than 900.

| Definition field | Meaning |
|---|---|
| SystemDuration | updates an emitter works; not given: ParticleDuration; at least 1 |
| SpawnRate | per second; x 0.01 per update, the rest carried on |
| SpawnMinActive, MaxActive, MaxLaunched | fills up to, stops at, stops for good; -1 for the first two: no limit. *MaxLaunched has no limit only if it is not given; a written -1 would launch nothing* (no file has one) |
| ParticleDuration | 100 if not given: put in on loading and marked as not given (0x523dd0), so going over (below) still takes CrossFadeDuration |
| LaunchSpeed | x 0.01 per update |
| LaunchAngle | degrees, 0 down, 90 right; not given or a single 0: any |
| EmitterRadius, BoxX, BoxY, Path | place by EmitterType (effects.md) |
| EmitterSkewX, SkewY | x + y x SkewX and y + x x SkewY, *both from the place before*: leaning boxes and ovals |
| EmitterOffsetX, Y | shift of the starting place |
| System- and ParticleRed, Green, Blue, Alpha | multiplied, each 0 to 1 and more |
| System- and ParticleBrightness | multiplies the three colours, not alpha |
| ParticleScale, Stretch | size; stretch only the height |
| ParticleSpinSpeed, SpinAngle | degrees: speed x 0.01 per update, and the change of the angle curve |
| Image, ImageRow, ImageCol, ImageFrames | cell of the picture; several frames and no animation: one at random |
| Animated | the frames once over the life |
| AnimationRate | rounds of frames x 0.01 per update, instead. A negative one hangs the program: the loop back into 0 to 1 adds 0 instead of 1 (0x5258a9). One file has the field, with 5 |
| ClipTop, Bottom, Left, Right | share of the picture cut off; *the rest is drawn half the cut further right or down than it was*. One file (`ZombieRise`, ClipTop) |

*Flags 2, 5, 8 to 11 run:* 0 any angle at start, 1 angle of launch, 2 whole pixels, 3 system loops, 4 particle loops, 5 particles stay when the emitter is moved, 6 starts at a random age, 7 DieIfOverloaded, 8 adds to the picture below, 9 fills the whole screen with its colour, 10 only without 3D, 11 only with 3D.
Not given: colours, alpha, brightness, scale and stretch 1, limits -1.

## Order of an update
**Emitter (0x525cd0):** age + 1 (it starts at -1, so the first is 0), time = age / (duration - 1), SystemFields, its particles, then new ones, each with its first update at once. *When its time is over all its living particles are taken away in that update, however young (0x525a40)*; only those being faded from stay, and the emitter is gone when they are. *With SystemLoops its age goes back to 0 and the particles live on.* The start itself makes one update, so a burst is there in the frame in which it is made.
**Particle (0x525680):** end of life?, time = age / (duration - 1), fields in file order, place + speed, turning, picture, age + 1.
At the end of its life: *ParticleLoops: age 0, from the place where it is.* Being faded from: waits. *OnDuration: goes over to the emitter of that name, in any case of letters; unknown or without a CrossFadeDuration: gone, as otherwise.*

*Fields, particle at (130, 140) with speed (3, 4), emitter at (100, 100):*

| Field (x, y) | After one update |
|---|---|
| Friction 0.1, 0.2 | speed 2.7, 3.2 |
| Acceleration 50, 100 | speed 3.5, 5 |
| Attractor 10, 20 | speed 2.8, 3.8: pulls towards the emitter + (10, 20) |
| MaxVelocity 2, 1 | speed 2, 1, each axis by itself |
| Velocity 50, 100 | place + 0.5, + 1 |
| GroundConstraint y 5, reflect 0.5, spin 200 | place y 105, speed 1.5, -2, spin 0.8 per update |
| Circle 100, 0 and 0, 100 | place + (-0.8, 0.6) and + (-40, 30): y counts per pixel of distance |
| Away 100, 0 and 0, 10 | place + (0.6, 0.8) and + (3, 4) |

- The bounce spin is CollisionSpin / 1000 x the speed downwards, in radians, and stays until the next bounce.
- Shake takes back the last offset and adds a new one. Its random numbers come from the particle's age x its address in memory, so they differ between runs and do not disturb the game's own random numbers; the C library's are reseeded.
- Position and SystemPosition add the change of the curve, so they go together with speed.

## Going over to another emitter (0x525b60, 0x526e40, 0x526f00)
Only to an emitter with a CrossFadeDuration; without one nothing happens. *The particle makes a partner in the new emitter, which lives its own ParticleDuration or, if none is given, CrossFadeDuration (at least 1).* The old one waits as long, held at its end. *Only the partner is drawn* (0x526980): place, size, stretch, angle and colour run from old to new. *A place, size, stretch or angle that only one side gives is taken from it unmixed; colours are always mixed*, as the emitter's white (255) already counts as given.
*Given (0x525e10): colours by a curve of system or particle, or a colour of the emitter that is not 1; the angle by a spin curve or flags 0 and 1; the place by EmitterRadius, OffsetX, OffsetY, BoxX or BoxY.* Read: the place also when the emitter has any Field (its count at +0xD8, 0x52604b).
*New part = partner's age / (CrossFadeDuration - 1), not limited: a partner that lives longer goes beyond its own values.* No file has that: the five emitters with a CrossFadeDuration (all `FadeOut`, 25 or 50 updates) give no ParticleDuration.
*When the partner is gone the old one goes too*, and the other way round. Emitters fade the same way, with a counter of their own (0x5c): *new particles are then made by the target's rates, each with a partner. If some are left in the update in which the counter runs out, the emitter goes on like that until the target ends.* The five in the files have no rates, so nothing new comes and all end together. *If the emitter pool is too full the system ends instead. A second order does not start the fading anew, but adds one more emitter of the target for each, which has nothing to do.*

## Drawing (0x526b10, 0x526590)
Emitters in file order; in each the newest particle first, so the oldest lies on top. Colour also x the emitter's (0x3c), scale x the emitter's (0x50); *from outside a replacement picture (0x54), a second, added pass (0x4c) and a fixed frame (0x60) can be set. Colours are cut off at 0 and 255; with alpha 0 nothing is drawn. Frame: the fixed one, else by AnimationRate, else by age if Animated, else the particle's own; beyond the last column or row the last. Flag 2 rounds the place, halves away from 0.* No picture: that of the particle it comes from; if there is none either, nothing, also with flag 9. The five systems with flag 9 carry a white picture of one pixel.

## Trail (0xEC)
- *A place is added only when it is at least MinPointDistance from the last (0x52a3dc); the newest MaxPoints stay, never fewer than 2 or more than 20 (0x52a360).* It lives TrailDuration, *then is gone, or begins its time again when it loops (0x52a430).*
- *Band (0x52a600): from two places on; half width = WidthOverLength x WidthOverTime, alpha = AlphaOverLength x AlphaOverTime x its colour's, picture stretched once over the whole length. "Over length" runs from the newest place (0) to the oldest (1). Between pieces the edge follows the bisector of the two directions (0x52a470); on a straight line that is nothing and the last direction is used; where the way turns straight back the band has no width. Alpha is kept between 0 and 255.*
- *If the oldest two places are the same, that piece is not worked out but still counted: its two triangles are whatever lay in memory, with colour 0.* It needs a MinPointDistance below 0 or places set from outside, so it should not happen in the game (inferred).

## Not known
A life of one update would divide 0 by 0: *a field with one key is not disturbed; with several the value is no number.* None of the 211 emitters in the files gives such a duration, and none uses OnDuration.
