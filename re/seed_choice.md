# Choosing the plants

Read from the code; not yet checked in the running game. Text between * or lines marked * were run in the emulator (`tools/screen_rules.py`, `tools/ways_screens.py`).
When it comes, how long it slides, Dave's own picks and the list of questions before the start: [intro.md](intro.md). Here: the screen itself (app 0x874, 0xd58 bytes, 0x491b50 to 0x495570).

## Buttons
| Number | Place | Does | Shown |
|---|---|---|---|
| 100 | *(154, 545)* 156 x 42 | start, grey (64) *and without effect until all slots are filled* | always |
| 101 | (332, 546) 100 x 30 | random choice, starts at once | only with the cheat flag app 0x915 |
| 102 | (22, 561) 111 x 26 | look at the lawn | survival's later rounds |
| 103 | (560, 572) 111 x 26 | almanac | from level 15, *or in a later adventure* |
| 104 | (681, -10) 117 x 46 | options | always |
| 105 | (680, 572) 111 x 26 | store | from level 25 or player 0x374, *or in a later adventure* |
| 106 | (464, 515) | copying plant | if type 48 is owned |

Fields: 0xa0 start, 0xa4 lawn, 0xa8 store, 0xac almanac, 0xb0 random, 0xb4 menu, 0xb8 copying plant, 0xd28 app, 0xd2c board, 0xd34 clock, 0xd38 packets in flight, 0xd3c chosen,
0xd40 tooltip, 0xd44 type under the pointer, 0xd48 and 0xd4c pointer, 0xd50 state (1 = looks at the lawn), 0xd54 its timer.

## Packets
One record of 60 bytes per type from 0xbc on:

| Offset | Meaning |
|---|---|
| 0, 4 | place now |
| 8, 0xc | start and end of the flight on the clock 0xd34 |
| 0x10 to 0x1c | from x, y, to x, y |
| 0x20 | type |
| 0x24 | 0 flies up, 1 in the bank, 2 flies back, 3 in the choice, 4 type 48 under its button |
| 0x28 | slot |
| 0x2c, 0x30 | recharging and its count, kept from the round before in survival |
| 0x34 | copied type (type 48), else -1 |
| 0x38 | chosen by Dave |

- *Places: x = 22 + 53 column, eight across. Five rows from y 128, 73 apart; with the sixth row from y 123, 70 apart.* In the bank: the slot's x, y + 8.
- *The sixth row is shown (0x492940) after a finished adventure or as soon as one of the types 40 to 45 or 47 is owned. Type 46 is not asked for: a player in the first adventure who bought only that one does not see it.*
- *Up: 25 updates, back and moving up: 25 and 15. Any click while something flies first puts all packets in their places. A full bank takes no more.*
- *Not owned: only an outline. Grey 115: not allowed, or not advised here. The place that a chosen one has left shows it at 55. Nothing is drawn while a dialog 3 or 4 is open (0x492d60).* *Dave's can not be given back: a buzzer, and the red line of the tooltip blinks for 70 updates.*
- *In the trial (app 0x9e4 and others) types 17 and 18 are locked (0x492d20)*; a click asks about the full version.
- *Mode 31 forbids 1, 8, 9, 24 and 41: a click does nothing, without a sound.* Mode 22 begins with 29 chosen.
- *Start hands the packets to the bank in the order of the slots, with their recharge, and closes the choice (0x495370).*
- *The pointer is a hand over a plant and over a button in use; an arrow over Dave's plants, those that mode 31 forbids, and while the lawn is looked at. During steps 15 to 17 of the lesson, in mode 71 and with a dialog open it is left alone (0x4936e0).*
- *Nothing is drawn before the level is loaded (intro 0x34).*
- *If fewer plants are known than the bank has slots, neither start nor random does anything. No button works while a packet flies or the lawn is looked at.*
- If a slot is bought from here, everything is laid out again (0x495570).

**Red line of the tooltip,** the first that fits: not allowed in this mode, full version only, Dave's choice, sleeps by day, not advised for this level.

## Questions before the start (0x493c70)
Asked one after the other, but pool is skipped when sun was asked*; each with "yes" or "choose again"; the first refusal ends it*. Run with the answer "yes":

| Situation* | Asked |
|---|---|
| level 8 or later, by day or night, no sun maker; *not in later rounds of survival* (0x43ecc0) | sun |
| level 22, later adventure, neither sun maker nor pool plant | sun only |
| level 11, first adventure, neither 8 nor a sun maker | both: type 8, then sun (own text for this level) |
| later adventure, level 11 | sun only |
| level 21, first adventure, no 16 | own text for this level |
| pool without 16, 19 and 24; *not in later rounds of survival* | pool |
| roof in the first adventure, 33 not known yet | nothing |
| roof later, without 33 (not in the trial) | roof |
| type 16 is among the planned enemies (level 33) without 26, 27 and 43, *and no 43 or 26 stands on the lawn already* (0x493a40) | flying enemies |
| modes 22, 36, 40 without 29; 3; 3, 29 and 37 | what the picture needs |

*The upgrades are looked at last, in this order: 40 (on 7), 44 (39), 41 (1), 46 (21), 47 (34), 45 (31), 42 (10), 43 (16).* Not in modes 1 to 15.
A type copied by 48 counts as chosen (0x495330). Mode 31 is not asked about sun, but is about the pool*.

## Looking at the lawn, and the street
- Button 102 sets state 1 and the view goes to the lawn; *it takes 100, and a click there, Space, Enter or Esc from then on (timer 101 to 250) sets it to 251, and it comes back in another 100* (0x494c60, called by the board's mouse routine). *Without that it stays.*
- A click on an enemy in the street (not type 32) opens its almanac card, from level 15 or in a later adventure (0x459890).
- Esc is the random choice with the cheat flag. All other keys go to the board, so typed words work here.

## The copying plant (dialog 49, 0x4912d0 to 0x491a40)
- Types 0 to 39 that are owned, eight across, 51 x 71 apart, packets 50 x 70, the first at (half the width - 210, 114). The same greys and tooltips; the two buttons of the dialog are hidden.
- A click on one: type 48 (record 0xbfc) gets the type in 0x34, flies from its button into the bank, the dialog closes. A click beside them drags the dialog.
- While 48 is chosen its button is off. Coming back it forgets the type (-1).
- 48 can copy a type that is chosen itself: the dialog does not look at that.

The timer 0xd54 (0x4932d0): 1 to 100 the view goes out (the choice slides away in the first 40), it waits at 250, 251 to 350 it comes back (the choice slides up in the last 40), then state 0.
