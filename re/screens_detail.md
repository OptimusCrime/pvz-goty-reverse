# What is on each screen

Read from the code; not yet checked in the running game. Lines marked * were run in the emulator (`tools/screen_rules.py`, `tools/ways_screens.py`). Which screen follows which: [screens.md](screens.md).
Places are (x, y) on the 800 x 600 screen, sizes width x height, times in updates of 10 ms. "Player" is the record of the present player.
Every screen begins with the framework's own widget constructor (0x54ffa0); buttons are added when the screen joins the widget manager and taken off when it leaves; the destructor frees them.

## Title (app 0x86c, 0x49c1f0 to 0x49d500)
| State (0xcc) | What happens |
|---|---|
| 1 | first maker's logo: *200 (150 with the partner's logo after it), fades in and out of 50, no fade out before the partner's; `DisplayPartnerLogoFirst` changes the two (0x49c460)* |
| 2 | partner's logo, only with `DisplayPartnerLogo` in `properties\partner.xml` (here false): *200, fades of 35, at first over the other one* |
| 3 | loading: in 100 updates the name falls from y -150 to 10 and settles at 15, the bar rises from 650 to 534 and settles at 529 |

- The bar is 314 wide at (240, 529). Its speed is guessed from the time used so far and corrected; *it waits at 99% for the loading thread*.
- *At 11, 32, 54, 72 and 90.6%* something pops up on it with a sound: four times animation 0, the last time animation 1.
- When everything is loaded a click or any key leads on. *With the cheat flag (app 0x915) and a player it goes on by itself (T: it waits all the same), a key ends the logos at once, and a key pressed while loading jumps:
  M menu, S, C, P the lists 0, 1, 3, U and I modes 71 and 72, R credits, Z mode 43.*

## Main menu (app 0x870, 0x44d1f0 to 0x451a00)
- Animation 101 carries everything: buttons take their places from its tracks (0x450360) and work only when the opening movement is over. The four stones have four-cornered hit areas.
- Shown: *almanac from level 15, store from level 25 or when mode 71 was seen (player 0x374), garden from level 45 except in the trial (0x4598e0); after a finished adventure all three. A list that is still locked has its stone darkened to 128 (menu 0xec to 0xee); the adventure stone has another picture before the first level (0xef) (0x44e6f0).*
- **Entering for a player (0x44eb90):** clears the list of killed types (0x72eb18), gives the achievements that follow from the record: 0 adventure finished, 1 all trophies,
  6 types *40 to 48* all owned, 10 second adventure far enough (level at 0x723d38), 18 tree at least 100.
  Without a player the dialog for a new one comes first. Player 0x368: a message once, right after the first finished adventure.
- **Adventure button:** music off, all buttons off, hand (animation 110) and sound 80, laugh at 125, the stone blinks 10 of every 20; goes on after 450. A click skips it only with the cheat flag.
  In the trial from level 25: asks whether to play again, then level 24, adventures 0, saved level removed.
- **Adventure stone:** *area at (486, 48) and level at (509, 50), a 10 at (509, 50) and (518, 51), one pixel on when pressed; nothing before the first level; in the trial 3-4 from level 25 or a finished adventure on (0x44f070).* **Sign:** *The player's sign goes through 0 opening, 1 waiting for a player (until dialog 30 is closed), 2 falling, 3 done (0x140); the buttons come on at the end of 0.*
- **Trophy** at *(50 to 134, 250 to 474)*: *silver after the adventure, gold with all 48 trophies; a tooltip over it, silver at (20, 495), gold at (32, 510) (0x44f780)*; leaves (particle system 82) with it. *The garden button, once shown, has a bubble if a plant needs something.*
- **Movement for its own sake:** six clouds, *pause 2,000 to 4,000*, some already on their way at the start; *grass every 200 to 400 updates at speed 3 to 12*; a click within 20 pixels of one of three flowers blows it off (sound 25).
- **To the side** (0x451a60, *75 updates*): picture maker, achievements, and a panel with the three lists (0x451a00 draws its background).
- **Typed words** switch the hidden looks (app 0x9d8 to 0x9de) *on and off*; 0x9d8 also gives achievement 19. *Two words each serve 0x9d8 and 0x9d9; one more only plays sound 9.* Three need a tree: *0x9db 1,000, 0x9dc 500, 0x9dd 100, otherwise a buzzer (0x450430).*
- With the developer flag 0x731c39 key U fills the record (2 adventures, 50,000 units = 500,000 money, all records 20 except modes 13, 50, 60 and 70), and 0x4511a0 makes six ready players.

## Achievements (0x401000 to 0x401940; to the side of the menu)
- 21 in two columns, *57 apart*: icons 56 x 56 at x 120 and 410 from y 178, *names at x 190 and 480*, texts 212 x 60 below. *Not earned ones are drawn at 32 of 255 (0x401160).*
- Below them *a hole of 70 pieces of 225 pixels with pictures of six other games (1,125, 2,250, 4,500, 6,750, 9,000, 11,250 deep) and one more at the bottom.*
- Scrolling: a speed that falls by one each update and is the way moved. Wheel, *Up and Down start with 30 (435 pixels in all), the button at (700, 450) with 22 (231); that one changes between down and up. It ends at the top and the bottom (0x401940).*
- *Back (120 to 249, 35 to 114) slides the menu back in 75 updates.*

## Lists of modes (app 0x880, 0x431870 to 0x433590)
Table 0x72a370: 72 entries of 24 bytes (mode, picture, page, row, column, name). Page (0x1e0): 0 survival, 1 mini-games, 2 hidden, 3 puzzles.
- Places: *x = 38 + 155 column, y = 93 + 119 row, on page 0 125 + 145 row; 104 x 115 each*. *Button 200 + i closes the list and starts entry i, one with a lock does nothing,* and asks if a saved level exists. Back (100) at (18, 568)*: to the menu (0x4334f0)*.
- Buttons to change the page (300 to 303, y 540) are made but only those of pages 1 and 2 can appear, and only with the cheat flag (0x432430): so without that flag the hidden page can not be reached.
- Below a name: *trophy if won, else the best number of flags in modes 1 to 15 and the longest streak in 60 and 70. The next one to open is dark (92) with a lock, those after it are empty frames.* *Only the one with the lock has a tooltip: first the adventure (always for 4 and 19, for 54 and 64 when those before are won), one more win in this list, or for 13 ten trophies of survival; none while a dialog is open or the pointer is outside (0x433590).*
- **Just opened:** player 0x360, 0x354, 0x358, 0x35c (survival, mini-games, vases, zombie puzzles) makes the last open one of its group unlock and clears the mark:
  100 updates shaking by up to 2 pixels, sound 86, 50 updates with the lock open: *in the first 25 the picture brightens from 92 to 255, in the last 25 the lock fades (0x432650)*.
  *One mark per opening of the list: with both puzzle marks set, 0x358 goes first and 0x35c waits for the next time.*
- Trophies counted at (739, 73) out of 10, 20 or 18. *Tune 6, except while mode 71 is being introduced.*

## Award (app 0x878, 0x407290 to 0x40a620)
| Kind (0xb8) | Used for |
|---|---|
| 0 | present, trophy or letter after a won level |
| 1 | letter before the credits |
| 2 | help, from the menu |
| 3 | new achievements only |

- *A letter instead of a present when the player is now at level 10, 20, 30, 40 or 50 (0x408570)*, and for kinds 1 and 2. *Letters fade in from black, the rest from white*, 180 updates; *they stop the music and play sound 86, the rest has tune 8.*
- *By the level now reached: 5 shovel, 15 almanac, 25 keys, 35 the store's first offer, 45 watering can, 1 after a finished adventure the silver trophy, the letters' levels a letter each, all others the new plant*: its packet at (350, 129), double size *(8 plants in 10 levels, none new for the levels ending in 4 and 9, up to number 40; 0x4592e0)*.
  *Other modes: the trophy and a text by the number of trophies (survival up to 7, exactly 10, else; mini-games up to 17, else; one text each for vases and zombie puzzles); with all of them the gold one (0x408fa0).*
- Heading at y 58, name at y 326, text (285, 361) 230 x 90. *Next button (100) at (324, 500) 156 x 42, 20 lower on letters, before the credits (325, 525) 190 x 73. Menu button (101) at (677, 16): not up to level 3 of the first adventure, not for kind 2, after other modes, after a finished adventure and at the trial's level 25 (unless player 0x374 is set); there the next button is the menu's or goes on.*
- **New achievements come first** (0xd8): *one under the other, 76 apart, the n-th starts at 150 + 100 n and slides up in 100 updates; each is marked as shown (player 0x39 + number) and saved. A button of their own (324, 515) comes with the last one; after it the award's own buttons, for kind 3 the next level, at level 1 after a finished adventure kind 1 (0x40a1e0).*
- Space, Enter and Esc do what the next button does. *The store opens with line 301 at level 25, 601 at 35, 3,100 at 42 ([shop.md](shop.md)); if it was left by its menu button (0x246) at level 25, the menu follows, at the others the next level starts all the same (0x40a310).*

## Credits (app 0x87c, 0x4378b0 to 0x43c660)
- Scenes (0xac) begin at 0, 57,142 and 112,000 ms of the song, then the scroll of names. *Each step makes as many updates as the clock is ahead, one per 10 ms rounded, none if it is not; with the names, or while 0xf8 is set, always one (0x43a7c0). If the scene is more than 10 s behind the song, the next scene begins* and the song is set to its start (0x43bdf0), *the names at 159,142*.
- Table 0x7292a8 has 268 entries of 16 bytes: frame, mouth 0 to 4, x, kind of hop. A brain hops from word to word (y 505 up to 485): kind 0 comes in from the left, 1 drops onto the first word, 2 hops on, 3 jumps off, 4 leaves to the right, 5 no brain. Blinks every 700.
- *The names move 0.25 per update and start again after their length + 120, 50 above the menu button.* The last scene starts black, stays so for 50 updates and is clear by 100 (0x439760); at 50 two buttons appear: menu (298, 554), again (10, 530).
- *Only Space, Enter and Esc pause, a click does not (0x43c320; dialog 48: go on or menu; the song goes on from its place, 0x43c210)*. A music volume under 0.1 is raised to 0.85 while they run and put back afterwards.

Unknown: who sees page 2 of the lists besides the makers.
