# How an animation plays and is drawn

Read from the code. Lines marked * were run in the emulator (`tools/animation_rules.py`). Overview with particles and trails: [effects.md](effects.md). File: [file_formats.md](file_formats.md). From picture to screen: [drawing.md](drawing.md).

## The parts
An animation is a list of named tracks, all with the same number of frames. A track is one body part, one marker without a picture, or one point where something hangs.
Frame (0x2C): x, y, skew x, skew y (degrees), scale x, scale y, flag f, alpha, picture, font, text. What the file leaves out is taken from the frame before (0x479540); the first starts at 0, 0, 0, 0, 1, 1, 0, 1.
Definition: tracks, count, frames per second, picture atlas. The table at 0x728a08 (kind, file, flags) has 144 kinds; flag 1 (41 kinds): no atlas, flag 2 (101, 120, 121, 122, 137): without 3D their untilted pictures are copied or stretched instead of drawn as triangles (0x47a0e0).

**Animation (0xA0)**

| Field | Meaning | Field | Meaning |
|---|---|---|---|
| 0x00 | kind | 0x5c | times ended |
| 0x04 | place, 0 to 1 | 0x60 | pool of the track records |
| 0x08 | rate, 12 unless set | 0x64 | hangs on something |
| 0x0c | definition | 0x68 | drawing order |
| 0x10 | loop kind, 2 unless set | 0x6c, 0x7c | added colour, on |
| 0x14 | gone | 0x80, 0x90 | overlay colour, on |
| 0x18, 0x1c | first frame, number of frames | 0x94 | place before this update, -1 none |
| 0x20 | frame of the base pose, -1 the first of the range, -2 none | 0x98 | picture filter, -1 none |
| 0x24 to 0x47 | 3x3 matrix: x at 0x2c, y at 0x38 | 0x9c | id |
| 0x48 | colour, four whole numbers | 0x58 | track records |

**Track record (0x60)**

| Field | Meaning | Field | Meaning |
|---|---|---|---|
| 0x00, 0x04 | updates of mixing left, altogether | 0x4c | own colour |
| 0x08 | kept pose | 0x5c | not cut off at the canvas's clip, whole 800 x 600 |
| 0x34 | shaking: each update a new offset (0x38, 0x3c) within +- this | 0x5d | goes at once when the next frame lacks it (set at first) |
| 0x40 | what hangs on it | 0x5e | does not take the animation's colour |
| 0x44 | replacement picture | 0x5f | no added colour |
| 0x48 | draw group: 0 shown, -1 hidden, others drawn on request | | |

## Time
- One update (0x479b20): place + 0.01 x rate / frames of the range. Then every track: mixing count, shaking, what hangs on it.
- *Loop kinds, both directions: 0 and 1 go round (the part beyond the end is kept); 2 and 4 stop at the end and are gone; 3 and 5 stop and stay.*
- *Frame at a place (0x47ad40): first + place x (frames - 1) for kinds 0, 2, 3; first + place x frames for 1, 4, 5, where the last frame therefore stands for one frame's time.* A round of kind 0 jumps from last to first: such parts end on the frame they begin with.
- Parts (0x47b250): a marker track; the frames from the first to the last with f = 0 are the range.
- Play a part (0x47bc70): place 0 (0.9999 when running backwards), count 0, rate only if it is not 0. 0x47b300 goes back to all frames.
- A moment has passed (0x47bbf0) if it lies between the last place and this one, also over the end of a round.
- Track by name (0x47afa0): upper and lower case are the same; **a name that does not exist gives track 0**, so callers ask 0x47b340 first or change the wrong track.

## Pose of a track
- *Between two frames (0x479f70): x, y, skews, scales and alpha in a straight line, skew too: 350 to 10 goes back through 180. Picture, font and text are the earlier frame's.*
- *Next frame not shown: it goes at once (0x5d set), or stays until that frame is reached (0x5d clear, 0x47b530).*
- Change of part (0x47b390): the present pose of each visible track is kept. *For the given number of updates the pose is new + (kept - new) x left / total (0x479da0). f, picture and text are the new one's at once.*
- *A kept skew more than 180 degrees from the new one is not mixed: that angle jumps. It is not turned the short way round.* Tracks that were hidden begin without mixing.
- Matrix (0x47a040): first column from skew x and scale x, second from skew y and scale y, then the place. Equal skews are a turn, different ones a slant. Then the animation's own matrix.
- Feet (0x47b970): change of x of `_ground` between the two frames x 0.01 x rate; the walker goes by that much.

## Drawing (0x47aeb0 a group, 0x47adf0 groups 0 to 17 in turn)
Tracks in file order, the first is furthest back. For each (0x47a310):
1. f below 0: nothing. Colour = track x animation (unless 0x5e) x canvas, each a x b / 255; alpha also x the frame's. Alpha 0: nothing.
2. Picture of the frame, or the replacement. A replacement keeps the middle of the picture it stands for, so one of another size stays centred on it. In an atlas the frame holds a place number 1 to 64 instead of a picture.
3. The picture cell is f as a whole number, counted round the columns; the rows are not used.
4. Drawn up to three times: plain (with the filter 0x98 if one is set), then added to what is there with colour 0x6c, then an all-white copy in colour 0x80 over it. The second makes things flash, the third washes them over.
5. No picture but a font and a text: the text, centred. Neither: a track named `fullscreen` fills the screen with its colour.
6. After its track, what hangs on it: it lies above that part and below the next ones. If the track itself was not drawn, only attachments marked for that (0x2c) are left out.

Draw groups are how a body is drawn in two goes, with something of the board between them. 0x47ba20 shows only `anim_glow`.

## Attachments (0x30C)
Sixteen places of 0x30: id, kind (0 particles, 1 trail, 2 animation, 3 attachment), matrix, 0x2c not drawn when its owner's track is not, 0x2d keeps its own colour. 0x300 count, 0x304 gone.
- Each update they get the owner track's matrix (0x47b170): the track now, relative to the base pose. So what is hung on in the base pose keeps its offset, and turns and grows with the part.
- Place, colour, scale, filter colours and the end are handed down to everything, through attachments in attachments. Dead ones are taken out; an empty attachment is gone (0x405fb0).
- 0x406650 sends attached particle systems over to their emitter `FadeOut`. 0x406d90 ends attached animations of kind 115 only.

## Attachers (0x47c130)
A track `attacher__NAME__PART[rate,hold]` hangs animation NAME on itself, frame by frame as its text says (0x47bce0).
- Without a rate 12; `hold` loop kind 3, `once` 2, otherwise 0. No text: what hung there goes. Another name: the old one goes, the new one is added.
- Another part of the same animation: mixed over 20 updates.
- Part `anim_walk`, an animation with `_ground` and a rate of exactly 12: the rate is set so that the feet match the way the owner's track goes while the text stays the same (0x47bf30). Any other rate is taken as written.

## Not known
The drawing of a track, attachments and attachers were only read, not run. Track flags 0x5c, 0x5e and 0x5f are set for zombies by 0x54ba00; no other place that sets 0x5e or 0x5f was found in the game's code.
