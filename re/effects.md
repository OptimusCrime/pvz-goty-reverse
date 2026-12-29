# Animations, particles and trails while the game runs

An overview, read from the code; what was run in the emulator is marked in the notes with the details, which count where they say more: [animation.md](animation.md), [particles.md](particles.md), [drawing.md](drawing.md). File formats: `re/file_formats.md`.
Kinds 0 to 143 and 0 to 105 are numbered in the tables of `re/tables.md`. All are updated 100 times a second.

## Animations (record 0xA0, `Reanim_…` 0x479540 to 0x47c750)
| Field | Meaning |
|---|---|
| 0x00 | kind |
| 0x04 | place in the frame range, 0 to 1 |
| 0x08 | frames per second, negative runs backwards |
| 0x0c | definition: tracks, count, rate |
| 0x10 | what happens at the end, below |
| 0x14 | gone |
| 0x18, 0x1c | first frame and number of frames of the range |
| 0x20 | frame of the base pose |
| 0x24 to 0x47 | matrix with place 0x2c, 0x38 |
| 0x58 | one record of 0x60 per track: mix with an earlier pose, attachment, replacement picture, hidden |
| 0x5c | how often the range has ended |
| 0x94 | place before this update |

- **One step (0x479b20):** the place grows by 0.01 x rate / frames.
- **At the end:** 0 and 1 start again, 2 and 4 stop there and are marked gone, 3 and 5 stop there and stay. In 1, 4 and 5 the last frame is held for one
  frame's time; in 0, 2 and 3 the place 1 is the last frame itself. All six were run in the emulator, forwards and backwards.
- **Named parts (0x47b250):** a track with a name like `anim_walk` draws nothing; the frames in which its flag is 0 are the range. Playing a part means setting 0x18 and 0x1c.
- **Change of part (0x47b390, 0x47bc70):** the present pose of every track is kept and mixed into the new one over the given number of updates: often none, otherwise mostly 10, 20 or 50. An angle that differs by more than 180 degrees is not mixed, it jumps to the new value.
- **Between frames (0x479f70):** place, skew, scale and alpha are mixed in a straight line, the picture is that of the earlier frame. If the track disappears in the next frame, it goes at once, unless its flag 0x5d is cleared.
- **Moment (0x47bbf0):** true in the one update in which the place passes a value, forwards only. This is how a blow, a shot or a throw is tied to the picture: the moment in the animation decides, not a counter.
- **Ground (0x47b970):** the track `_ground` has the speed of the feet: difference of its x between two frames x 0.01 x rate. A walking zombie takes its step from it (`re/zombies.md`).
- **Attached effects:** a text in a track such as `attacher__NAME__PART[rate][hold]` hangs another animation there (0x47bce0, 0x47c130). Particle systems are hung on by the code.

## Particles
A system (0x2C) has emitters (0xB0), an emitter has particles (0xA0). Names are those of the definition (`re/definitions.csv`).

**Emitter, each update (0x525cd0)**
1. Its time goes on; at SystemDuration it starts over (SystemLoops) or ends. All its curves are read at time / duration.
2. SystemFields move it. Each particle is updated or removed.
3. New ones (0x5258e0): SpawnRate x 0.01 are added to a rest that is carried over; then at least SpawnMinActive and at most SpawnMaxActive alive, SpawnMaxLaunched altogether.
4. When its time is over all its living particles are removed in that update, except those being faded from; it is finished when these are gone too.

**A new particle (0x5248e0)** has its own duration, a speed of LaunchSpeed x 0.01 per update and an angle: from LaunchAngle, or any if there is none. The place:

| EmitterType | Place |
|---|---|
| Circle | EmitterRadius away at the launch angle, any angle if none is given |
| Box | anywhere in EmitterBoxX by EmitterBoxY |
| BoxPath | on the edge of the box, at the part of the way EmitterPath: *down the left side first, then along the bottom, up and back along the top* |
| CirclePath | on the circle at EmitterPath, the angle outwards, *with LaunchAngle added to both* (no file uses the two paths) |
| CircleEvenSpacing | *the particles of one update share the circle evenly*, LaunchAngle added |

**A particle, each update (0x525680):** its Fields, then place + speed, then turning by ParticleSpinSpeed and the change of ParticleSpinAngle, then its picture by AnimationRate.
At the end of its time: ParticleLoops starts over, OnDuration (used by no file) goes over to the emitter of that name over that one's CrossFadeDuration.

**Fields (0x524fa0),** x and y are curves over the particle's time, drawn once per particle:

| Field | Effect per update |
|---|---|
| Friction | speed x (1 - value) |
| Acceleration | speed + value x 0.01 |
| Attractor | speed + (value - distance from the emitter) x 0.01 |
| MaxVelocity | speed kept between - value and value |
| Velocity | place + value x 0.01 |
| Position | place follows the curve |
| SystemPosition | same for the emitter, only as SystemField |
| GroundConstraint | below emitter y + value: back to that line, both speeds x CollisionReflect, y turned round, spin by CollisionSpin |
| Shake | place + a random part of the value, last one taken back |
| Circle | turns round the emitter: (x + distance x y) x 0.01 across the line to it |
| Away | same, along the line |

**Curves (0x448e90):** points of time, lowest and highest value and two shapes. Each field's random number stays the same all the emitter's or particle's life, so one particle has the same place between lowest and highest in every point.

## What hangs on what
An attachment (0x30C, 0x405f40 and on) has room for 16 effects of 0x30 bytes, each with its own matrix: 0 particle system, 1 trail, 2 animation, 3 another attachment.
They move with their owner. They end with it (0x406ae0) or lose their mark "attached" and go on alone (0x4069a0). The number is not checked when one is added.
A trail takes a new place only when it has moved far enough (0x52a360) and draws a band through its places (0x52a600); width and alpha have two curves each in the definition, over length and time.
