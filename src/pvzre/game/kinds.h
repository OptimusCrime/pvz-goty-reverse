#pragma once
// Kinds of plants, zombies and shots by the original's own numbers (re/plants.md, re/zombies.md, re/projectiles.md). The names are ours.

namespace pvzre {
enum class PlantKind : int {
    None = -1,
    Peashooter = 0, Sunflower = 1, CherryBomb = 2, WallNut = 3, PotatoMine = 4, SnowPea = 5, Chomper = 6, Repeater = 7, PuffShroom = 8,
    SunShroom = 9, FumeShroom = 10, GraveBuster = 11, HypnoShroom = 12, ScaredyShroom = 13, IceShroom = 14, DoomShroom = 15, LilyPad = 16,
    Squash = 17, Threepeater = 18, TangleKelp = 19, Jalapeno = 20, Spikeweed = 21, Torchwood = 22, TallNut = 23, SeaShroom = 24, Plantern = 25,
    Cactus = 26, Blover = 27, SplitPea = 28, Starfruit = 29, Pumpkin = 30, MagnetShroom = 31, CabbagePult = 32, FlowerPot = 33, KernelPult = 34,
    CoffeeBean = 35, Garlic = 36, UmbrellaLeaf = 37, Marigold = 38, MelonPult = 39, GatlingPea = 40, TwinSunflower = 41, GloomShroom = 42,
    Cattail = 43, WinterMelon = 44, GoldMagnet = 45, Spikerock = 46, CobCannon = 47, Imitater = 48, ExplodingNut = 49, GiantNut = 50, Sprout = 51,
    LeftRepeater = 52
};
enum class ZombieKind : int {  // re/tables.md
    Ordinary = 0, Flag = 1, Cone = 2, PoleVaulter = 3, Bucket = 4, Newspaper = 5, ScreenDoor = 6, Football = 7, Dancer = 8, BackupDancer = 9,
    DuckyTube = 10, Snorkel = 11, IceMachine = 12, BobsledTeam = 13, DolphinRider = 14, JackInTheBox = 15, Balloon = 16, Digger = 17, Pogo = 18,
    Yeti = 19, Bungee = 20, Ladder = 21, Catapult = 22, Giant = 23, Imp = 24, Boss = 25, PeaHead = 26, NutHead = 27, JalapenoHead = 28,
    GatlingHead = 29, SquashHead = 30, TallNutHead = 31, RedEyedGiant = 32, OwnFace = 33
};
enum class ShotKind : int {  // re/projectiles.md
    Pea = 0, SnowPea = 1, Cabbage = 2, Melon = 3, Puff = 4, WinterMelon = 5, FirePea = 6, Star = 7, Spike = 8, BossBall = 9, Kernel = 10, Cob = 11,
    Butter = 12, ZombiePea = 13
};

using CurveKind = int;  // the course of a number between two values, 0 to 13 (re/particles.md, animation_curves.cpp)

// Is it one of these?
template <class T, class... More> constexpr bool IsOneOf(T value, More... of) { return ((value == of) || ...); }
}  // namespace pvzre
