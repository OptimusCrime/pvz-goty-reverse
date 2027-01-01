#!/usr/bin/env python3
"""For tools/emutest.py: single states that were still missing after everything else, set last and only in some of the cases. `arg` holds the arguments by name, give(argument, value) sets one."""
import struct
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
NUDGES = {}
def new_numbers(b, pokes, rng): pokes[0x7E2E00, 4 * 624] = rng.getrandbits(32 * 624)  # the whole generator: single numbers do not reach far enough, and at its end it makes the same ones again
ALWAYS = ("Board_DrawTestFrames", "Board_LoadScenePictures", "Board_TryLoad", "Board_TrySave")  # these have no other states
def nudge(*names): return lambda f: (NUDGES.update({n: f for n in names}), f)[1]
def now(b, pokes, at): return pokes.get((at, 4), b.m.u32(at))

@nudge("Intro_AfterLost")
def late(b, pokes, arg, give, rng): pokes[arg["intro"] + 8, 4] = b.m.u32(0x73210C) + rng.choice((0, 1, 50))
@nudge("Intro_KeyDown", "Intro_MouseDown")
def talks(b, pokes, arg, give, rng):
    m = b.m; intro = arg["intro"]; app = now(b, pokes, intro)
    if rng.random() < .5:  # he has said his last line before the last battle
        message = now(b, pokes, app + 0x95C); pokes.update({(app + 0x868, 4): m.board, (app + 0x970, 4): 2411, (b.desk.answers["text exists"], 4): 0, (app + 0x918, 4): rng.choice((0, 0, 35)), (m.user + 0x50, 4): 50, (message + 8, 4): rng.choice((3, 0xFFFFFFFF))}); return
    pokes[app + 0x970, 4] = rng.choice((0x6A, 0x966, 0x6B, 0x967)); message = now(b, pokes, app + 0x95C)
    if message and rng.random() < .5: pokes[message + 8, 4] = 0xFFFFFFFF; pokes[app + 0x918, 4] = 0  # the next line is said first: 107 and 2407 come from the numbers before them
@nudge("Intro_UpdateLawn")
def boss(b, pokes, arg, give, rng): pokes[b.m.app + 0x918, 4] = 0x23
@nudge("MainMenu_Update")
def nobody_played(b, pokes, arg, give, rng):
    m = b.m; menu = next(iter(arg.values())); pokes[m.app + 0x918, 4] = 0; pokes[menu + 0x144, 4] = rng.choice((0, 1, 1)); pokes[b.desk.answers["is the file there"], 4] = rng.randrange(2); pokes[menu + 0xE4, 1] = 1; pokes[menu + 0xE8, 4] = rng.choice((450, 451, 500)); pokes[m.user + 0x58, 4] = 0
    if rng.random() < .3: pokes[menu + 0x144, 4] = 35; pokes[m.user + 0x36C, 4] = 1  # the last battle, with the shop in front of it
    if rng.random() < .3: pokes[menu + 0xE4, 1] = 0; pokes[menu + 0x138, 4] = 0x1FFFF  # the hand's animation is gone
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
def empty_lawn(b, pokes, arg, give, rng):
    """Nothing on the lawn, and no water: these puzzles are played on grass."""
    new_numbers(b, pokes, rng); pokes.update({(b.m.board + 0x180 + 4 * n, 4): 1 for n in range(54)}); pokes.update({(p + 0x141, 1): 1 for p in b.m.plants()}); pokes[b.m.app + 0x918, 4] = rng.choice((61, 62, 63, 70, 70, 70)); pokes[arg["challenge"] + 0x6C, 4] = rng.choice((1, 2, 5, 10))
@nudge("Store_BuyItem")
def poor(b, pokes, arg, give, rng):
    pokes[b.m.user + 0x54, 4] = rng.choice((0, 1, 10))
    if rng.random() < .5: give("item", 27); pokes[b.m.user + 0x54, 4] = 200000; pokes[b.desk.answers["any"], 4] = 1000; pokes[b.desk.answers["second dialog"], 4] = rng.choice((1000, 1001))  # bought, and then a question about it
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
@nudge("CrazyDave_UpdateTalk")
def his_own_animation(b, pokes, arg, give, rng):
    """Parts named as in his animation; no sound."""
    m = b.m; app = arg["app"]; at = m.u32(m.u32(m.u32(app + 0x940) + 8)) + 0xA0 * (now(b, pokes, app + 0x960) & 0xFFFF); data = m.u32(at + 0xC)
    if data: pokes[m.u32(data) + 12 * rng.randrange(m.u32(data + 4)), 4] = 0x6F1758
    pokes[app + 0x9E5, 1] = rng.randrange(2)
@nudge("Almanac_DrawZombies")
def nobody_shown(b, pokes, arg, give, rng): pokes[arg["almanac"] + 0x1C8, 4] = 0
@nudge("IZombie_Update")
def last_shots(b, pokes, arg, give, rng):
    """No sun and no zombie left, but a plant or an explosion still at work."""
    m = b.m; board = m.board; busy = rng.randrange(3)
    pokes.update({(m.app + 0x868, 4): board, (board + 0xB8, 4): 0, (board + 0x5578, 4): 0, (board + 0x5624, 1): 0, (board + 0x561C, 4): 0, (board + 0x5618, 4): 0xFFFFFFFF})
    pokes.update({(c + 0x58, 4): rng.randrange(1, 4) for c in b.places["Coin*"]}); pokes.update({(p + 0x3C, 4): 0 for p in b.places["Plant*"]})
    if busy == 1: pokes[rng.choice(b.places["Plant*"]) + 0x3C, 4] = rng.choice((6, 7, 10, 11))
    if busy == 2: pokes[rng.choice(b.places["Particles*"]), 4] = 0x30
@nudge("Plant_DoSpecial")
def other_pitches(b, pokes, arg, give, rng):
    m = b.m
    if rng.random() < .5: pokes[arg["plant"] + 0x24, 4] = rng.choice((27, 35)); pokes[arg["plant"] + 0x3C, 4] = rng.choice((0, 2)); pokes[arg["plant"] + 0x28, 4] = rng.choice((0, 4, 8, 9)); return  # already blown away; right of the lawn
    pokes[arg["plant"] + 0x24, 4] = 20; pokes[m.app + 0x9E5, 1] = 0; pokes.update({(m.u32(0x731C90) + at, 4): f32(rng.choice((0, 10))) for at in (0xB64, 0xD38)})
@nudge("SeedChooser_CheckWarnings")
def already_blown_away(b, pokes, arg, give, rng):
    """Balloons will come, and a plant against them stands on the lawn."""
    m = b.m; pokes[m.board + 0x6CC, 4] = 16; pokes[m.board + 0x557C, 4] = 5; pokes[rng.choice(b.places["Plant*"]) + 0x24, 4] = rng.choice((26, 43)); pokes[b.desk.answers["ask"], 4] = 1000
@nudge("Challenge_WaveStarted")
def graves_in_the_wave(b, pokes, arg, give, rng):
    m = b.m; wave = rng.choice((9, 10, 19)); pokes.update({(m.app + 0x868, 4): m.board, (m.app + 0x918, 4): rng.choice((48, 0)), (m.user + 0x50, 4): 45, (m.board + 0x5568, 4): 45, (m.board + 0x557C, 4): 30, (m.board + 0x5594, 4): wave})
@nudge("Beghouled_HintTurn")
def pots_and_shells(b, pokes, arg, give, rng):
    """Squares with nothing but what a plant stands on or in; some plants have flashed for long."""
    for p in b.places["Plant*"]: pokes[p + 0x24, 4] = rng.choice((0, 5, 16, 30, 33)); pokes[p + 0xBC, 4] = rng.choice((0, 300, 301, 400))
@nudge("Intro_Start")
def second_adventure(b, pokes, arg, give, rng): m = b.m; pokes.update({(m.app + 0x868, 4): m.board, (m.app + 0x918, 4): 0, (m.app + 0x94C, 4): m.user, (m.user + 0x50, 4): 5, (m.board + 0x5568, 4): 5, (m.user + 0x58, 4): rng.randrange(2)})
@nudge("Credits_LoadStep")
def names_of_parts(b, pokes, arg, give, rng):
    c = b.credits; at = b.scratch + 0xA0; pokes[at, 4] = int.from_bytes(b"Wx\0\0", "little"); names = (0x6EDF2C, 0x6EDF34, 0x6EDF34, 0x6EDF3C, at); pokes.update({(c.load_tracks + 12 * t, 4): rng.choice(names) for t in range(9)})
@nudge("Zombie_Initialise")
def beside_the_lawn(b, pokes, arg, give, rng):
    """The zombies of the menu and the street, and those that differ by mode or have a leader."""
    m = b.m; new_numbers(b, pokes, rng); kind = rng.choice((*range(33), 13, 15, 22, 22, 23, 30, 30, 32)); give("type", kind); give("wave", rng.choice((0, -2, -2, -3))); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 23, 51))
    if kind == 13: give("parent", rng.choice((0, m.zombies()[0])))
    if kind == 22: pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = 41
@nudge("LawnMower_Draw")
def halfway_down(b, pokes, arg, give, rng):
    """Going into the pool: neither its place nor its height is a round number, so every rounding shows."""
    mower = arg["mower"]; pokes[mower + 0xC, 4] = f32(rng.uniform(80, 500)); pokes[mower + 0x38, 4] = f32(rng.uniform(-60, 5))
@nudge("App_HasSavedLevel")
def file_there(b, pokes, arg, give, rng): pokes[b.desk.answers["is the file there"], 4] = rng.randrange(2)
@nudge("SeedChooser_UpdateToolTip")
def at_the_edge(b, pokes, arg, give, rng):
    """The row of packets so far to one side that the note would leave the window."""
    bank = now(b, pokes, now(b, pokes, arg["chooser"] + 0xD2C) + 0x15C)
    if bank: pokes[bank + 8, 4] = rng.choice((-400, 0, 900)) & 0xFFFFFFFF
@nudge("Zombie_UpdateType18")
def pole_at_tall_nut(b, pokes, arg, give, rng):
    """Just before a jump over the plant in front, and the moment in it at which a tall-nut is looked for."""
    z = arg["zombie"]; state, left = rng.choice(((0x1B, 0x46), (0x1B, 0x46), (0x15, 0), (0x18, 0))); pokes.update({(z + 0x28, 4): state, (z + 0x68, 4): left, (z + 0xB0, 4): 0, (z + 0xB4, 4): 0, (z + 0x64, 4): 0, (z + 0xEC, 1): 0}); x = rng.randint(80, 600); pokes[z + 0x2C, 4] = f32(x)
    for p in b.places["Plant*"]: pokes.update({(p + 0x24, 4): rng.choice((0x17, 0x17, 3)), (p + 0x1C, 4): now(b, pokes, z + 0x1C), (p + 8, 4): x + rng.randint(-60, 60), (p + 0x141, 1): 0})
@nudge("SexyAppBase_WindowProc")
def screen_rests_early(b, pokes, arg, give, rng):
    """Windows wants the screen to rest while the program still loads."""
    program = now(b, pokes, 0x731CDC)
    if program: give("kind", 0x112); give("what", 0xF170); pokes[program + 0x37D, 1] = 1; pokes[program + 0x56B, 1] = rng.randrange(2)
@nudge("Survival_NextRound", "ZenGarden_SellPlant")
def no_plants(b, pokes, arg, give, rng):
    """Not one plant on the lawn."""
    if rng.random() < .15: pokes[b.m.board + 0xC8, 4] = 0  # slots used in the pool of plants
