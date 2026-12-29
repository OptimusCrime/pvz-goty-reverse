#!/usr/bin/env python3
"""For tools/emutest.py: single states that were still missing after everything else, set last and only in some of the cases. `arg` holds the arguments by name, give(argument, value) sets one."""
import struct
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
NUDGES = {}
ALWAYS = ("Board_DrawTestFrames", "Board_LoadScenePictures", "Board_TryLoad", "Board_TrySave")  # these have no other states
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
@nudge("Board_DrawTestFrames")
def frames(b, pokes, arg, give, rng):
    m = b.m; pokes[m.board + 0x5610, 4] = rng.choice((4, 4, 4, 4, 3)); pokes.update({(p + 0x24, 4): rng.choice((4, 6, 8, 10, 17, 19, 21, 22, 24, 28, 28, 42, 43, 46, 52, 1)) for p in m.plants() if rng.random() < .7}); pokes.update({(z + 0x28, 4): rng.randrange(4) for z in m.zombies() if rng.random() < .3})
    if rng.random() < .1: pokes.update({(q + 0x50, 1): 1 for q in b.places["Projectile*"]})
    if rng.random() < .1: pokes.update({(q + 0x30, 1): 1 for q in b.places["Mower*"]})
    pokes[m.app + 0x918, 4] = rng.choice((0, 0, 1, 17, 33)); pokes[m.user + 0x50, 4] = rng.choice((5, 6)); pokes.update({(q + 0x5C, 4): rng.choice((11, 0)) for q in b.places["Projectile*"]})
@nudge("Board_LoadScenePictures", "Board_TryLoad")
def scenes(b, pokes, arg, give, rng):
    m = b.m; pokes[m.board + 0x5564, 4] = rng.choice((0, 0, 0, *range(11))); pokes[m.board + 0x5568, 4] = rng.choice((1, 4, 5)); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 1, 0x26)); pokes[m.user + 0x58, 4] = rng.randrange(2)
    if rng.random() < .1: pokes[m.app + 0x94C, 4] = 0
    d = getattr(b, "desk", None)
    if "name" in arg: give("name", b.scratch); pokes.update({(b.scratch + 4, 4): 0x676E6F6C, (b.scratch + 8, 1): 0, (b.scratch + 0x14, 4): 4, (b.scratch + 0x18, 4): 15, (d.saved_level, 4): rng.randrange(2)})
@nudge("Board_TrySave")
def leaving(b, pokes, arg, give, rng):
    m = b.m; pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 0, 0x2A, 0x47, 0x48, 0x2B, 0x32)); pokes[m.app + 0x91C, 4] = rng.choice((3, 3, 3, 2)); pokes[m.board + 0x5618, 4] = rng.choice((0xFFFFFFFF, 0xFFFFFFFF, 0, 5)); pokes[b.desk.long, 4] = rng.randrange(2)
