#!/usr/bin/env python3
"""For tools/emutest.py: single states that were still missing after everything else, set last and only in some of the cases. `arg` holds the arguments by name, give(argument, value) sets one."""
import struct
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
NUDGES = {}
def nudge(*names): return lambda f: (NUDGES.update({n: f for n in names}), f)[1]
def now(b, pokes, at): return pokes.get((at, 4), b.m.u32(at))

@nudge("Intro_AfterLost")
def late(b, pokes, arg, give, rng): pokes[arg["intro"] + 8, 4] = b.m.u32(0x73210C) + rng.choice((0, 1, 50))
@nudge("Intro_KeyDown", "Intro_MouseDown")
def talks(b, pokes, arg, give, rng):
    m = b.m; intro = arg["intro"]; app = now(b, pokes, intro); pokes[app + 0x970, 4] = rng.choice((0x6A, 0x966, 0x6B, 0x967)); message = now(b, pokes, app + 0x95C)
    if message and rng.random() < .5: pokes[message + 8, 4] = 0xFFFFFFFF; pokes[app + 0x918, 4] = 0  # the next line is said first: 107 and 2407 come from the numbers before them
@nudge("Intro_UpdateLawn")
def boss(b, pokes, arg, give, rng): pokes[b.m.app + 0x918, 4] = 0x23
@nudge("MainMenu_Update")
def nobody_played(b, pokes, arg, give, rng):
    m = b.m; menu = next(iter(arg.values())); pokes[m.app + 0x918, 4] = 0; pokes[menu + 0x144, 4] = 0; pokes[menu + 0xE4, 1] = 1; pokes[menu + 0xE8, 4] = rng.choice((450, 451, 500)); pokes[m.user + 0x58, 4] = 0
@nudge("Zombie_PlayDeath")
def shown(b, pokes, arg, give, rng): pokes[arg["zombie"] + 0xAC, 4] = 1
@nudge("Hand_Draw")
def early(b, pokes, arg, give, rng): pokes[b.m.board + 0x5574, 4] = rng.choice((0, 10, 79, 80, 200))
@nudge("SeedChooser_MouseDown")
def on_the_button(b, pokes, arg, give, rng):
    m = b.m; board = now(b, pokes, arg["chooser"] + 0xD2C); q = now(b, pokes, board + 0x15C)
    if q: x, y, w, h = (now(b, pokes, q + at) for at in (8, 0xC, 0x10, 0x14)); give("x", x + w // 2); give("y", y + rng.choice((-1, 0, h // 2, h - 1, h)))
@nudge("Board_DropReward")
def fifth_level(b, pokes, arg, give, rng): pokes[b.m.user + 0x50, 4] = 5; pokes[b.m.app + 0x918, 4] = 0; pokes[b.m.user + 0x240, 4] = rng.randrange(3)
@nudge("ZenGarden_AnimationSpeed")
def no_effects(b, pokes, arg, give, rng): pokes[b.m.app + 0x940, 4] = 0
@nudge("Challenge_PlacePuzzlePlants")
def empty_lawn(b, pokes, arg, give, rng): pokes.update({(p + 0x141, 1): 1 for p in b.m.plants()})
@nudge("Store_BuyItem")
def poor(b, pokes, arg, give, rng): pokes[b.m.user + 0x54, 4] = rng.choice((0, 1, 10))
