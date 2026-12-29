# Credits, weather and small parts of the board

Read from the code. Lines marked * were run in the emulator (`tools/credits_rules.py`, `tools/ways_screens.py`, `tools/ways_film.py`: the whole film). Course of the credits, their table and buttons: [screens_detail.md](screens_detail.md), clock and pause: [screens.md](screens.md).

## Credits: loading (0x4380d0)
- *The screen draws one black picture first (0x108 clear, draws counted at 0xdc); the first update after it loads everything in one go*, starts scene 0 and only then the song. *Nothing is read from the archive while it plays.*
- Loaded: the song, the pictures of all six backgrounds, *animations 120 to 139 and those of 14 plants, zombies and the sun (4, 5, 7, 13 to 18, 21, 22, 29, 57, 74)*. For each the atlas is built at once and, where the picture asks for it (0x44 bit 0x1000), its edges are filled.
- The tracks `Words` and `Words2` get another font: in scene 1 throughout, in scene 2 for the first 124 frames; so does every text of animation 138.
- The second drawing shows five backgrounds and the animations 130, 129, 123, 124 and 7 (0x439850: a new one at place 0, drawn and freed) and covers them with black. Probably this brings them to the graphics card before they are needed.

## Credits: the picture (0x439920)
From back to front: black, backgrounds, draw group 1, water, house, group 0, rays, smoke machine, group 2, masks, group 3, particles, fog, group 3 again, the brain (0xcc, at 0xd0, 0xd4).
Groups: 1 tracks beginning with the word Background, 2 the dancers, 3 the words and what stands in front (set in 0x438ff0).

*The table was compared with 12 drawn pictures. The film runs at 7 frames a second: scenes of 400, 384 and 330 frames, 5,717, 5,490 and 4,716 updates.*

| Scene | Frames | Drawn besides the animation |
|---|---|---|
| 0 | 204 to 263, 308 to 336 | moving water of the pool level |
| 0 | 308 to 336 | the house from inside and its mask, as when a level is lost |
| 1 | 0 to 123 | parts of the lawn by day, from 31 on also by night, seen through windows |
| 1 | 124 to 247 | rays; from 188 water, from 189 smoke machine and fog, *whose strength grows evenly from 0 to 1 by frame 249* |
| 2 | 0 to 123 | windows: day, from 31 night, from 62 pool with still water |
| 2 | 124 to 215; 217 to 298 | mask of the roof; rays |
| 3 | - | the names; no animation |

- *What frames set off (0x43a9c0): the burst (particle system 100, at (400, 300)) in scene 0 at 128 to 142 every 2, in scene 1 at 111.5, 115.5, 119.5 to 127.5 every 2, then to 243.5 every 4, and at 342, in scene 2 at 111, 115, 119, 121, 123 and 219 to 247 every 4. System 101 at 136.5 of scene 0, 102 at 120 of scenes 1 and 2, 104 with the smoke machine at 188 (it follows its track until 248), 0 at 332.75. Sound 85 from 330 to 336 of scene 0, 51 at 65 of scene 2. A scene begins when the animation of the one before is over.*
- A window is the rectangle of a background track: place from the track, size from its picture, and the large background is drawn cut to it. It is there only while the track is shown, so the frame limits in the code (125, 187, 249 ...) are wider than what is seen.
- **Rays (0x4391b0):** with 3D only. Two triangles that make one four-cornered picture *round the point: its corners lie a quarter turn apart on an ellipse with half axes 600 and 200*, added, white at half strength, at (600, 450) and (200, 450). Their angle in radians is the scene's time in seconds: a turn in 6.3 seconds.
- **Fog (0x439470):** the fog of the levels (0x41dff0) with 14 columns and 7 rows from (-15, 200), the same slow change of brightness, but by the scene's time and one strength for all.
- **Places of the song:** 0x43bdf0 also holds a place in the song for frames in the middle of a scene (10 further points), but its only caller (0x43a988) asks for frame 0, so they are left over.
- **Tongues (0x43bd00):** animation 123 hangs many times on others. *Only those on a track whose number leaves 1 when divided by four keep their tongue;* done anew each update, through everything attached.

## Credits: the names
- Two lists of texts, left at 0x11c and right at 0xe3c, their number at 0x118 (0x4397d0). Left column up to x 350, right one from 380 to 780, *each line 8 closer than its height* (0x43c4e0, 0x43c5a0). *The taller of the two counts.*
- A left text that begins with `^` is a heading: *centred on x 380, 29 high, the right one is not used (0x43c660).*
- They are cut off 10 above the button. White, without a shadow.
- *Scene 3 begins black: 50 updates quite black, then clear within 50 more (0x439760).* The buttons come at the same 50.

## Storm and rain
**Rain in front (0x42a690)**, only with 3D and not before the level is loaded: a picture of 100 x 100 in 9 columns and 7 rows, twice. The first layer moves 5 down and 1 left per update, the second is 1.5 times as large, 4.5 down and 0.9 left. While the board slides they are moved on by whole pictures, so that no gap opens.
**Drops on the ground (0x430090)**, three at a time, *the next after 10 to 20 updates, at x 40 to 740*:

| Animation* | y | Size | Alpha |
|---|---|---|---|
| 114 splash | 90 to 240 | 0.7 to 1.2 | 100 to 200 |
| 113 ring on the water | 290 to 410 | 0.7 to 1.1 | 50 to 150 |
| 114 splash | 450 to 580 | 0.7 to 1.2 | 100 to 200 |

**Lightning (0x42a980, 0x42a520):** black over the whole board, with a white flash on it; the panels in front are drawn afterwards and stay readable. State challenge 0x54, time left 0x58.
*Without a flash the black is complete.* During one it flickers by up to 32 of 255 either way, a new value every 6 updates.

| State | Course* |
|---|---|
| 5 | full flash at 300, dark again by 150, then a weak one (a third of the strength) that fades until 0 |
| 6 | one full flash that takes 300 to fade |
| 7 | nothing until 150, then one full flash that fades in 150 |

The white lasts half as long as the light: 75 updates, 150 for state 6.

## Loading before a level (0x43db80)
Once per board (intro 0x34). The time it took is kept at board 0x57b4 in ms. At its end the zombies of the street are placed.
- Always: animations of all zombie types in the wave list, of all plants owned, of the plant this level will give (first adventure), and mowers (8, on a roof 89; with a pool also 32 and 88).
- When needed: Dave 95, rake 112, coins 35, 116, 109 (from level 11 on), rolled grass 2, gates 102 and 103, hammer 97 (mode 30, level 15, all vases), rain 113 and 114, garden tools 105 to 108 and the snail 111, tree food 106.
- Mode 71 the pool, fog and roof pictures, the picture of the list of games and everything its made-up boards use; mode 72 the pool, the group `DelayLoad_Credits` and its first scene.

## Keys and clicks while Dave talks (0x4417f0, 0x441370)
Space, Enter or a click bring the next line, only while he is there (clock below intro 0x20 + 0x72cab8). Both functions do the same, *and so did every line of the table but 2407 when run (`tools/ways_screens.py`)*:

| Line | Then |
|---|---|
| 107, 2407 | the field fills with type 3 |
| 405, 2411 | the red line appears |
| 406 | graves may rise, earth flies up |
| 1503, 1553 | the question about a further slot: 750, 5,000, 20,000, 80,000 by those bought. Yes: paid, saved, line 1510 or 1560. No: counted at player 0x33c, line 1520 or 1570 |
| 2406 | he leaves, tutorial state 15 |
| 3200 | player 0x25c becomes 1005, both buttons of the board are free again (their 0x105) |
| after the last | level 50: he is carried off with a scream and the music fades in 50. Mode 50 its tune; *where plants are chosen tune 6*; no street: the music fades |

In the advert (71) a click does nothing; Space, Enter or Esc open the pause (dialog 48), whose second button goes to the menu. With the switch 0x915, which nothing sets, a click ends the present line there and Esc goes to line 3316; elsewhere Space, Enter, Esc or a click outside his talk skip the whole introduction.
The advert's lines carry times in braces, one for the pause (0x441d90) and one for the length (0x441ea0); without one it is 100.

More: [board_small_parts.md](board_small_parts.md).
