#pragma once
// Kinds of plants, zombies and shots by the original's own numbers (re/plants.md, re/zombies.md, re/projectiles.md). The names are ours.
#include <type_traits>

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

// What a zombie is doing (Zombie::state, re/zombies.md). 14 and up belong to single kinds.
enum class ZombieState : int {
    Walks = 0, Dying = 1, Burnt = 2, Mown = 3,
    BungeeTarget = 4, BungeeComes = 5, BungeeWaits = 6, BungeeGrabs = 7, BungeeRises = 8, BungeeHit = 9, BungeeHangs = 10,
    PoleRuns = 11, PoleLeaps = 12, PoleWalks = 13, RisesFromGrave = 14, BoxWinds = 15, BoxOpens = 16, SledPushed = 17, SledRides = 18, SledBreaks = 19,
    PogoBounces = 20, PogoHighFirst = 21, PogoHighLast = 26, PogoLeapsOver = 27, PogoLeapsFar = 28,
    PaperReads = 29, PaperLost = 30, PaperAngry = 31,
    DiggerTunnels = 32, DiggerComesUp = 33, DiggerPauses = 34, DiggerComesUpLate = 35, DiggerDizzy = 36, DiggerWalksBack = 37, DiggerWithoutAxe = 38, NotThereYet = 39,
    DancerComesIn = 40, DancerPointsFirst = 41, DancerPoints = 42, DancerWaits = 43, DancerWalks = 44, DancerArms1 = 45, DancerArms2 = 46, DancerArms3 = 47, DancerArms4 = 48, DancerArms5 = 49, DancerRises = 50,
    DolphinWalks = 51, DolphinDives = 52, DolphinRides = 53, DolphinLeaps = 54, DolphinSwims = 55, DolphinLeft = 56,
    SnorkelWalks = 57, SnorkelDives = 58, SnorkelSwims = 59, SnorkelComesUp = 60, SnorkelEats = 61, SnorkelGoesDown = 62,
    TankSwims = 63, TankTurns = 64, TankAlong = 65, TankSnaps = 66,
    CatapultThrows = 67, CatapultReloads = 68, GiantThrowsImp = 69, GiantSmashes = 70, ImpFlies = 71, ImpLands = 72,
    BalloonFlies = 73, BalloonPops = 74, BalloonWalks = 75, LadderCarries = 76, LadderPlaces = 77,
    BossEnters = 78, BossWaits = 79, BossSpawns = 80, BossStamps = 81, BossSendsBungees = 82, BossBungeesWork = 83, BossBungeesLeave = 84, BossThrowsVan = 85,
    BossHeadComes = 86, BossHeadDown = 87, BossHeadRests = 88, BossShoots = 89, BossHeadLeaves = 90,
    YetiLeaves = 91, SquashSits = 92, SquashRises = 93, SquashFalls = 94, SquashLies = 95
};
// How a zombie comes to be higher or lower than the ground (re/zombie_life.md).
enum class HeightKind : int { Ground = 0, Sinks = 1, LeavesWater = 2, PulledUnder = 3, GoesUp = 4, GoesDown = 5, OnLadder = 6, Falls = 7, StreetRoof = 8, Hangs = 9, Swims = 10 };

// What a plant is doing (Plant::state, re/plants.md).
enum class PlantState : int {
    Plain = 0, Ready = 1, GoesOff = 2, SquashLooks = 3, SquashJumps = 4, SquashFalls = 5, SquashLands = 6, SquashLies = 7,
    BusterArrives = 8, BusterEats = 9, ChomperBites = 10, ChomperCaught = 11, ChomperMissed = 12, ChomperChews = 13, ChomperSwallows = 14,
    MineRises = 15, MineReady = 16, SpikesSting = 18, ScaredyDucks = 20, ScaredyHides = 21, ScaredyRises = 22,
    SunSmall = 23, SunGrows = 24, SunLarge = 25, MagnetPulls = 26, MagnetRests = 27, BowlsUp = 28, BowlsDown = 29,
    CactusLow = 30, CactusRises = 31, CactusHigh = 32, CactusComesDown = 33, KelpPulls = 34,
    CannonEmpty = 35, CannonLoads = 36, CannonReady = 37, CannonFires = 38, ButterNext = 39,
    UmbrellaOpens = 40, UmbrellaOpen = 41, ImitaterTurns = 42, GardenStands = 43, GardenWants = 44, GardenHappy = 45, GardenSleeps = 46, PotLands = 47, LeafLands = 48
};

// What the pointer holds (Hand::holds): a plant to set down from 1 to 5, a tool from 6 on.
enum class Holds : int {
    Nothing = 0, Packet = 1, LyingPacket = 2, GardenPlant = 3, UsablePacket = 4, BarrowPlant = 5, Shovel = 6, Hammer = 7, CannonAim = 8,
    WateringCan = 9, Fertilizer = 10, BugSpray = 11, Phonograph = 12, Chocolate = 13, Glove = 14, MoneySign = 15, Wheelbarrow = 16, TreeFood = 17
};
// The step of the lessons on the lawn, in the garden and in the store (Board::lesson, re/tutorial.md).
enum class Lesson : int {
    None = 0, TakePacket = 1, PlantIt = 2, FirstStands = 3, SecondStands = 4, Flowers = 5, FlowersTaken = 6, FlowersMore = 7, FlowersDone = 8,
    MoreFlowers = 9, MoreTaken = 10, MorePlanted = 11, MoreDone = 12, SlotsStart = 13, SlotsPulled = 14, TakeShovel = 15, ShovelTaken = 16, DigOn = 17, AllDug = 18,
    BuySwimmer = 19, SwimmerBought = 20, BuyTrophy = 21, TakeCan = 22, WaterIt = 23, KeepWatering = 24, VisitStore = 25, FeedIt = 26, LeaveGarden = 27,
    PlantGraveBuster = 28, MoreGraves = 29, GravesDone = 30
};
enum class SquareKind : int { None = 0, Grass = 1, Bare = 2, Water = 3, High = 4 };  // Board::squares
enum class RowKind : int { Bare = 0, Lawn = 1, Water = 2, High = 3 };                 // Board::rowKinds; nothing walks in a bare one
enum class HeadItem : int { None = 0, Cone = 1, Bucket = 2, Helmet = 3, MinersHat = 4, Sled = 7, Nut = 8, TallNut = 9 };
enum class ShieldKind : int { None = 0, Door = 1, Newspaper = 2, Ladder = 3 };

// What the program shows (App::state, re/screens.md).
enum class AppState : int { Loading = 0, Menu = 1, Intro = 2, Playing = 3, Lost = 4, Award = 5, Credits = 6, GameChoice = 7 };

using CurveKind = int;  // the course of a number between two values, 0 to 13 (re/particles.md, animation_curves.cpp)

enum class ItemKind : int {  // GridItem::type, re/objects_life.md
    None = 0, Grave = 1, Crater = 2, Ladder = 3, RoundGate = 4, SquareGate = 5, AquariumFood = 6, Vase = 7, HiddenAnimal = 8, GardenTool = 9, Snail = 10, Rake = 11, Brain = 12
};
enum class CoinKind : int {  // Coin::type, re/pickups.md
    None = 0, Silver = 1, Gold = 2, Diamond = 3, Sun = 4, SmallSun = 5, LargeSun = 6, PrizePacket = 7, PrizeTrophy = 8, PrizeShovel = 9, PrizeAlmanac = 10, PrizeKeys = 11, PrizeVase = 12,
    PrizeCan = 13, PrizeTaco = 14, PrizeNote = 15, LyingPacket = 16, Present = 17, PrizeMoneyBag = 18, PrizePresent = 19, PrizeDiamond = 20, PrizeSilverFlower = 21,
    PrizeGoldFlower = 22, Chocolate = 23, PrizeChocolate = 24, MoreGames = 25, MorePuzzles = 26, MoreSurvival = 27
};

// What the shop sells (Player::bought, re/shop.md). The plants of the shop, 40 to 48, come first; counted wares hold 1,000 and the number left.
namespace wares {
enum : int {
    kFirstPlant = 0, kLawnMower = 9, kFirstMarigold = 10, kLastMarigold = 12, kGoldenCan = 13, kFertilizer = 14, kBugSpray = 15, kPhonograph = 16, kGlove = 17, kMushroomGarden = 18,
    kWheelbarrow = 19, kSnail = 20, kSlot = 21, kPoolCleaner = 22, kRoofCleaner = 23, kRake = 24, kAquarium = 25, kChocolate = 26, kTree = 27, kTreeFood = 28, kRepairKit = 29
};
}

// Is it one of these? An enum class only among its own kind.
template <class T, class... More> requires((std::is_convertible_v<More, T> || std::is_convertible_v<T, More>) && ...) constexpr bool IsOneOf(T value, More... of) { return ((value == of) || ...); }
}  // namespace pvzre
