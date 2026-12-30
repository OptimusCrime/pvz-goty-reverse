// The conveyor belt: what comes next, and when (re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);

namespace {
using K = PlantKind;
struct Share { K type; int weight; };
struct Shares { const Share* first; int count; };
template <int n> constexpr Shares Of(const Share (&list)[n]) { return {list, n}; }

constexpr Share kLevel10[] = {{K::Peashooter, 20}, {K::CherryBomb, 20}, {K::WallNut, 15}, {K::Repeater, 20}, {K::SnowPea, 10}, {K::Chomper, 5}, {K::PotatoMine, 10}};
constexpr Share kLevel20[] = {{K::GraveBuster, 20}, {K::IceShroom, 15}, {K::DoomShroom, 15}, {K::HypnoShroom, 10}, {K::ScaredyShroom, 15}, {K::FumeShroom, 15}, {K::PuffShroom, 10}};
constexpr Share kLevel30[] = {{K::LilyPad, 25}, {K::Squash, 5}, {K::Threepeater, 25}, {K::TangleKelp, 5}, {K::Jalapeno, 10}, {K::Spikeweed, 10}, {K::Torchwood, 10}, {K::TallNut, 10}};
constexpr Share kLevel40[] = {{K::LilyPad, 25}, {K::SeaShroom, 10}, {K::MagnetShroom, 5}, {K::Blover, 5}, {K::Cactus, 15}, {K::Starfruit, 25}, {K::SplitPea, 5}, {K::Pumpkin, 10}};
constexpr Share kBoss[] = {{K::FlowerPot, 55}, {K::MelonPult, 10}, {K::Jalapeno, 12}, {K::CabbagePult, 10}, {K::KernelPult, 5}, {K::IceShroom, 8}};
constexpr Share kOnlyPeas[] = {{K::Peashooter, 100}};
constexpr Share kBowling[] = {{K::WallNut, 85}, {K::ExplodingNut, 15}};
constexpr Share kBowling2[] = {{K::WallNut, 85}, {K::ExplodingNut, 15}, {K::GiantNut, 15}};
constexpr Share kSmall[] = {{K::LilyPad, 25}, {K::WallNut, 15}, {K::Peashooter, 25}, {K::CherryBomb, 35}};
constexpr Share kStorm[] = {{K::LilyPad, 30}, {K::Cactus, 10}, {K::Peashooter, 20}, {K::PuffShroom, 15}, {K::CherryBomb, 25}};
constexpr Share kBungees[] = {{K::FlowerPot, 50}, {K::Chomper, 25}, {K::Pumpkin, 15}, {K::CherryBomb, 10}};
constexpr Share kGates[] = {{K::Peashooter, 25}, {K::Repeater, 20}, {K::Torchwood, 10}, {K::Cactus, 15}, {K::WallNut, 15}, {K::CherryBomb, 15}};
constexpr Share kColumns[] = {{K::FlowerPot, 155}, {K::MelonPult, 5}, {K::Chomper, 5}, {K::Pumpkin, 15}, {K::Jalapeno, 10}, {K::Squash, 10}};
constexpr Share kStormyNight[] = {{K::Peashooter, 25}, {K::WallNut, 15}, {K::KernelPult, 5}, {K::Squash, 15}, {K::LilyPad, 30}, {K::IceShroom, 10}};
constexpr int kMostShares = 8;

Shares SharesOf(const App& app, int level) {
    switch (level) {  // the board's level, whatever the mode
        case 10: return Of(kLevel10);
        case 20: return Of(kLevel20);
        case 30: return Of(kLevel30);
        case 40: return Of(kLevel40);
        default: break;
    }
    if (IsBossLevel(app)) return Of(kBoss);
    if (app.board && app.mode == Mode::NutsOnly) return Of(kOnlyPeas);
    if (app.mode == Mode::NutBowling2) return Of(kBowling2);
    if (IsNutLevel(app)) return Of(kBowling);
    if (IsSmallZombieLevel(app)) return Of(kSmall);
    if (IsStormLevel(app)) return Of(kStorm);
    if (IsBungeeLevel(app)) return Of(kBungees);
    if (app.mode == Mode::Gates) return Of(kGates);
    if (app.mode == Mode::Columns) return Of(kColumns);
    if (app.mode == Mode::StormyNight) return Of(kStormyNight);
    return {nullptr, 0};
}
float Slowness(const App& app) {
    if (IsBossLevel(app)) return 0.875f;
    if ((app.board && app.mode == Mode::NutsOnly) || app.mode == Mode::Gates) return 1.5f;
    if (app.mode == Mode::StormyNight) return 2;
    if (app.mode == Mode::Columns) return 3;
    return 1;
}
// The fuller the belt, the longer to the next one.
double Pause(Bank* bank) {
    int full = 0;
    while (full < bank->count && bank->packets[full].type != K::None) ++full;
    if (full > 8) return 1000;
    if (SeedBank_PacketsUsed(bank) > 6) return 500;
    return SeedBank_PacketsUsed(bank) > 4 ? 425 : 400;
}
// Less of what there is enough of on the lawn and on the belt.
int WeightNow(Challenge* challenge, const Share& share, int kinds) {
    constexpr int kStraight = 1, kBossHeadDown = 0x55;
    const Bank& bank = *challenge->board->bank;
    const K type = share.type;
    int onBelt = 0, weight = share.weight;
    for (int i = 0; i < bank.count; ++i) if (bank.packets[i].type == type) ++onBelt;
    if (type == K::GraveBuster) {
        const int graves = Board_CountGraves(challenge->board);
        if (graves <= Board_CountPlants(challenge->board, type) + onBelt) return 0;
    } else if (type == K::LilyPad) {
        weight = Curve_WholeNumber(0, 18, Board_CountPlants(challenge->board, type) + onBelt, weight, 1, kStraight);
    } else if (type == K::FlowerPot) {
        const int there = Board_CountPlants(challenge->board, type);
        weight = Curve_WholeNumber(0, challenge->app->mode == Mode::Columns ? 45 : 35, there + onBelt, weight, 1, kStraight);
    }
    if (IsBossLevel(*challenge->app)) {
        if (IsOneOf(type, K::MelonPult, K::KernelPult, K::CabbagePult)) {
            const int pots = Board_CountUpgradeable(challenge->board, K::FlowerPot);
            if (pots <= 2) weight /= 5;
            else if (pots <= 5) weight /= 3;
        }
        if (type == K::FlowerPot && Board_FindBoss(challenge->board)->state == kBossHeadDown) weight = 500;
    }
    if (kinds <= 2) return weight;
    if (onBelt >= 4) return 1;
    if (onBelt == 3) return 5;
    return type == challenge->lastPacket ? weight / 2 : weight;
}
}  // namespace

void Challenge_UpdateConveyor(Challenge* challenge) {
    if (!IsPlaying(*challenge->board)) return;
    SeedBank_MoveBelt(challenge->board->bank);
    if (--challenge->beltTime > 0) return;
    const float slowness = Slowness(*challenge->app);
    challenge->beltTime = static_cast<int>(slowness * Pause(challenge->board->bank));

    const Shares shares = SharesOf(*challenge->app, challenge->board->level);
    Weighted choice[kMostShares];
    for (int i = 0; i < shares.count; ++i) choice[i] = {static_cast<std::uintptr_t>(shares.first[i].type), WeightNow(challenge, shares.first[i], shares.count)};
    const PlantKind next{static_cast<int>(WeightedPick(choice, shares.count)->value)};
    SeedBank_AddToBelt(challenge->board->bank, next);
    challenge->lastPacket = next;
}
REPLACE_VOID(0x426800, 4, Challenge_UpdateConveyor, s0)
}  // namespace pvzre
