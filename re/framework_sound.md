# Framework: sound and music

Read from the code. Lines marked * were run in the emulator (`tools/framework_rules.py`) with made-up sound buffers; nothing was heard.
What the game plays and when: [music.md](music.md). Which file is tried first: [resources.md](resources.md).

## What is used
| Part | Used |
|---|---|
| DirectSound for sounds | yes; the game takes an instance (slot 8) and does the rest with it |
| BASS for music | yes. The game loads its module files itself and starts tunes with BASS directly; of the interface it calls play (2), stop (3), volume of one piece (14); the program calls volume of all (17), update (19), stop all (6) |
| FMOD for both | never: the switch (program 0xf1) is only ever cleared, `fmod.dll` is not delivered |

## Sounds
256 places for files, 32 instances at once.

| Function | Rule |
|---|---|
| 0x629f00, 0x60e690 | by name: the place that has it, else the highest free one; from the list: the lowest free one (0x62a010), volume and position are put on |
| 0x62ace0 | an instance with the volume and position of the list; none if the file is not loaded |
| 0x628570, 0x62afe0 | free place: at most once a second all instances go that were given up, or remove themselves and have played out; else the first such or empty place. None free: no sound |
| 0x62af60, 0x62b090 | all removed; all stopped |
| 0x62b7d0 | from the beginning, once or repeated; may remove itself at the end |
| 0x5e08f0 | plays at once with a position |

- **Loudness (0x62b630):** program, own and list volume are turned into decibels one by one and added. *1 is 0 dB, 0.85 -1.46, 0.5 -6.05, 0.25 -11.38, 0.1 -16.82; from about 0.04 down silence.*
- **Pitch (0x62b8b0):** in half tones of the scale. *12 doubles the speed, -12 halves it; kept between 100 and 100,000 samples a second.*
- Volumes of the program: 0x5e0ab0 music, 0x5e0b40 sounds. While the program is muted 0 is handed on, but the number is kept. 0x5e0980 counts how often it was muted, by the user or by itself, so that both must end.
  0x5d71b0 is another switch, only for a key while a recorded session is played back.

### Kinds of files
- **wav (0x628740):** only plain samples. Two parts of PopCap's own are understood: `xor ` with one byte that is laid over the samples, and `dep ` with name and time of another file; if that one has changed, the wav is not taken.
- **Own copies (0x62a190):** a sound decoded from ogg, au or mp3 is written as such a wav (byte 0xf7) into `cached\` of the folder for own data; the next start takes it if the original is unchanged.
  Only names inside the folder of the program are looked for there.
- **au (0x629280):** one byte a sample (mu-law) or plain 8 bits. *The table is worked out and about right (loud values within 3 %), but the loudest value of all comes out as 1,020 instead of 32,124.*
  The two au files of this game (`diamond`, `tapglass`) are mu-law and do not contain that value.
- **mp3 (0x628cb0):** through FMOD, so never.

## Music interface (BASS)
Each piece has a record of 0x28 bytes: module 0, stream 4, volume 8, change per update 0x10, highest volume 0x18, "stop when faded" 0x20. All functions work for a module or a stream.

| Function | Rule |
|---|---|
| 0x62ce80, 0x62cf20 | stop one, all; *the volume is set to 0, the change per update stays* |
| 0x62cfc0, 0x62d0a0 | stop and free one, all |
| 0x62d160, 0x62d390 | halt one, go on with it |
| 0x62d1f0, 0x62d2c0 | halt all that play; go on with all that are halted |
| 0x62d420 | start at a place and get louder by a step each update, from the volume it had |
| 0x62d5e0, 0x62d670 | get softer by a step, one or all; *of a piece already silent 0x62d5e0 leaves the change alone but still writes "stop when faded"; 0x62d670 writes both* |
| 0x62da40 | each update: volume and step; at the top the change ends, at 0 too, then it stops if so asked |
| 0x62d770, 0x62d820 | volume of one; its highest volume, the present one is cut to it |
| 0x62d6f0 | all together, 0 to 100, modules and streams alike; older versions of BASS by another call |
| 0x62d900, 0x62d9a0 | plays?; gain of a module |
| 0x62db90 | place in the score: row in the upper half, position in the lower. The game keeps its three copies in step with it |

The game does not fade with this: tune changes and drums set the volume themselves ([music.md](music.md)).

**FMOD version (not reached):** 0x62efc0 loads a module, 0x62eb80 a stream, 0x62ec60 two streams as one, the first played once and the second repeated; both must have the same speed and kind. *A slip: the second is read from the place where the first one ends, not from its own start (seen in the emulator with a made-up library).*

**Our code:** all of it is rewritten: `src/pvzre/framework/sound/`. The bench for files is `tools/emusoundfiles.py`: wav, au and samples made up by chance, no file of the game.

## Unknown
How far the loudest value of the au table can be heard in other files; what BASS does itself (its own library, not looked at). Fades of the interface were read, not run.
