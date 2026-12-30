// Zombies: what they eat and crush, bites, water, changing sides (re/zombies.md, re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
using P = PlantKind;
namespace {
enum { kGridLadder = 3 };
enum { kSoundChomp = 5, kSoundChompSoft = 6, kSoundSplash = 19, kSoundGetIn = 52, kSoundFloop = 68 };
constexpr int kWater = 3;       // kind of a square
constexpr int kNeedsOverlap = 20;
inline int& g_soundMindControlled = *reinterpret_cast<int*>(0x72F7FC);
inline const char* const g_textPeashooterEaten = reinterpret_cast<const char*>(0x6FBAB0);

bool IsHardShell(P type) { return IsOneOf(type, P::WallNut, P::TallNut, P::Pumpkin); }
bool IsPlantable(Board* board, int column, int row) {
    if (static_cast<unsigned>(column) > 8 || static_cast<unsigned>(row) > 5) return false;
    return !IsNutLevel(*board->app) || Board_ShovelLesson(board->intro);
}
bool ReachesX(const Rect& a, const Rect& b, int least) { return Overlap(a.x, a.x + a.width, b.x, b.x + b.width) >= least; }
}

bool Zombie_CanEatPlant(Zombie* zombie, Plant* plant, int why) {
    if (IsNutLevel(*zombie->app) && why != kLeaps) return false;
    if (IsAbsent(*plant) || plant->type == P::TangleKelp) return false;
    Board* board = zombie->board;
    const int column = plant->column, row = plant->row;
    if (!zombie->inWater && column >= 0 && row >= 0 && board->squares[column][row] == kWater) return false;
    if (zombie->state == ZombieState::DiggerTunnels) return plant->type == P::PotatoMine && plant->state == PlantState::Plain;  // under the ground
    if (IsSpikes(plant->type)) return IsGiant(zombie->type) || zombie->type == Z::IceMachine || Board_IsWater(board, column, row) || Board_PotAt(board, column, row);
    if (why == kCrushes) {
        if (IsOneOf(plant->type, P::CherryBomb, P::Jalapeno, P::Blover, P::Squash)) return false;
        if (IsOneOf(plant->type, P::DoomShroom, P::IceShroom)) return plant->asleep;
    }
    if (zombie->state == ZombieState::LadderCarries || zombie->state == ZombieState::LadderPlaces) {  // with a ladder
        const bool forLadder = IsHardShell(plant->type) && !Board_GridItemAt(board, kGridLadder, column, row);
        if (why == kEats && forLadder) return false;
        if (why == kSetsLadder) return forLadder;
    }
    if (why != kEats && why != kLeaps) return true;
    // the one that stands around or above it comes first
    Plant* first = nullptr;
    if (IsPlantable(board, column, row)) {
        PlantsOn on;
        Board_PlantsAt(&on, board, column, row);
        first = why == kLeaps ? on.plant : on.around ? on.around : on.plant ? on.plant : on.under;
    }
    return !first || first == plant || !Zombie_CanEatPlant(zombie, first, why);
}
REPLACE(0x542F30, 8, Zombie_CanEatPlant, ecx, s0, s1)

Plant* Zombie_FindPlantInFront(Zombie* zombie, int why) {
    Rect bite;
    Zombie_BiteBox(&bite, zombie);
    for (Plant& p : Each<Plant>(zombie->board)) {
        if (p.row != zombie->row) continue;
        Rect box;
        Plant_HitBox(&box, &p);
        if (ReachesX(bite, box, kNeedsOverlap) && Zombie_CanEatPlant(zombie, &p, why)) return &p;
    }
    return nullptr;
}
REPLACE(0x5431F0, 8, Zombie_FindPlantInFront, s0, s1)

// Zombies of the other side; one that eats is reached a little earlier.
Zombie* Zombie_FindZombieToEat(Zombie* zombie) {
    if (zombie->state == ZombieState::DiggerTunnels) return nullptr;
    Rect bite;
    Zombie_BiteBox(&bite, zombie);
    for (Zombie& other : Each<Zombie>(zombie->board)) {
        if (other.turned == zombie->turned || IsOneOf(other.state, ZombieState::BalloonFlies, ZombieState::BalloonPops, ZombieState::DiggerTunnels, ZombieState::BungeeTarget, ZombieState::BungeeComes, ZombieState::BungeeRises) || other.heightKind == HeightKind::Hangs) continue;
        if (Zombie_IsDying(&other) || other.row != zombie->row) continue;
        Rect box;
        Zombie_HitBox(&box, &other);
        if (ReachesX(box, bite, other.eating ? 0 : kNeedsOverlap)) return &other;
    }
    return nullptr;
}
REPLACE(0x5432B0, 4, Zombie_FindZombieToEat, s0)

void Zombie_SquishAt(Zombie* zombie, int column, int row, int why) {
    for (Plant& p : Each<Plant>(zombie->board)) {
        if (p.row != row || p.column != column || (why == kCrushes && IsSpikes(p.type)) || p.type == P::Spikerock) continue;
        ++zombie->board->plantsCrushed;
        Plant_Squish(&p);
    }
}
REPLACE_VOID(0x543390, 12, Zombie_SquishAt, edi, s0, s1, s2)

void Zombie_CrushPlantAhead(Zombie* zombie) {
    Rect bite;
    Zombie_BiteBox(&bite, zombie);
    for (Plant& p : Each<Plant>(zombie->board)) {
        if (p.row != zombie->row) continue;
        Rect box;
        Plant_HitBox(&box, &p);
        if (!ReachesX(bite, box, kNeedsOverlap) || !Zombie_CanEatPlant(zombie, &p, kCrushes) || IsSpikes(p.type)) continue;
        Zombie_SquishAt(zombie, p.column, p.row, kCrushes);
        break;
    }
    if (!IsZombiePuzzle(*zombie->app)) return;
    if (GridItem* brain = IZombie_ZombieAtBrain(zombie->board->challenge, zombie)) IZombie_FlattenBrain(zombie->board->challenge, brain);
}
REPLACE_VOID(0x543820, 4, Zombie_CrushPlantAhead, s0)

void Zombie_UpdateEating(Zombie* zombie) {
    if (IsOneOf(zombie->type, Z::Bungee, Z::Giant, Z::RedEyedGiant, Z::IceMachine, Z::Catapult, Z::Boss)) return;
    if (Zombie_IsBouncing(zombie) || Zombie_BobsledPosition(zombie) != -1) return;
    if (IsOneOf(zombie->state, ZombieState::PoleRuns, ZombieState::PoleLeaps, ZombieState::RisesFromGrave, ZombieState::PaperLost, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::DiggerDizzy, ZombieState::DancerPointsFirst, ZombieState::DancerPoints, ZombieState::DancerWaits, ZombieState::DancerRises, ZombieState::DolphinWalks, ZombieState::DolphinDives, ZombieState::DolphinRides, ZombieState::DolphinLeaps, ZombieState::DolphinLeft, ZombieState::SnorkelWalks, ZombieState::SnorkelDives, ZombieState::ImpFlies, ZombieState::ImpLands, ZombieState::LadderPlaces)) return;
    if (IsOneOf(zombie->heightKind, HeightKind::Hangs, HeightKind::OnLadder, HeightKind::Sinks, HeightKind::LeavesWater) || Zombie_IsPulledUnder(zombie) || zombie->heightKind == HeightKind::Falls) return;
    if (!zombie->hasHead || Zombie_IsFlying(zombie)) return;
    if (zombie->age % (zombie->slowed > 0 ? 8 : 4) != 0) return;
    if (Zombie* other = Zombie_FindZombieToEat(zombie)) { Zombie_BiteZombie(zombie, other); return; }
    if (!zombie->turned) if (Plant* plant = Zombie_FindPlantInFront(zombie, kEats)) { Zombie_EatPlant(plant, zombie); return; }
    if (IsZombiePuzzle(*zombie->app) && IZombie_EatBrain(zombie->board->challenge, zombie)) return;
    if (zombie->eating) Zombie_StopEating(zombie);
}
REPLACE_VOID(0x543F40, 0, Zombie_UpdateEating, eax)

void Zombie_Splash(Zombie* zombie, bool goesIn) {
    constexpr int kAnimation = 32, kDrops = 22;
    const bool dives = zombie->state == ZombieState::SnorkelSwims;
    const float dx = dives ? -14.0f : 23.0f, dy = dives ? 70.0f : 78.0f;
    const double x = zombie->place.x + double(dx), y = zombie->place.y + double(dy);
    Animation* splash = App_AddReanim(zombie->app, static_cast<float>(x), static_cast<float>(y), zombie->drawOrder + 1, kAnimation);
    splash->scaleX = splash->scaleY = 0.8f;
    App_AddParticles(zombie->app, static_cast<float>(x + 37.0), static_cast<float>(y + 42.0), zombie->drawOrder + 1, kDrops);
    PlayVaried(zombie->app, goesIn ? kSoundSplash : kSoundGetIn);
}
REPLACE_VOID(0x544150, 4, Zombie_Splash, eax, s0)

// Those that wade: in the pool as soon as both feet are over water.
void Zombie_CheckEating(Zombie* zombie) {
    if (!IsOneOf(zombie->type, Z::Ordinary, Z::Flag, Z::Cone, Z::Bucket, Z::OwnFace, Z::Balloon, Z::PeaHead, Z::NutHead, Z::JalapenoHead, Z::GatlingHead, Z::TallNutHead)) return;
    if (zombie->state == ZombieState::BalloonFlies || zombie->state == ZombieState::BalloonPops || zombie->heightKind == HeightKind::Sinks || zombie->heightKind == HeightKind::LeavesWater) return;
    Board* board = zombie->board;
    const auto overWater = [&](int dx) { return Board_IsWater(board, Board_PixelToColumn(board, zombie->place.x + dx, zombie->place.y), zombie->row); };
    const bool wet = overWater(75) && overWater(45) && zombie->place.x < 680;
    if (!zombie->inWater && wet) {
        if (board->poolFrozen > 0) {
            zombie->frozen = board->poolFrozen;
            Zombie_SlowDown(zombie, true);
            return;
        }
        zombie->heightKind = HeightKind::Sinks;
        zombie->inWater = true;
        Zombie_Splash(zombie, true);
    } else if (zombie->inWater && !wet) {
        zombie->heightKind = HeightKind::LeavesWater;
        Zombie_ChooseWalkAnimation(zombie, 0);
        Zombie_Splash(zombie, false);
    }
}
REPLACE_VOID(0x5442F0, 4, Zombie_CheckEating, s0)

void Zombie_TurnToOurSide(Zombie* zombie) {
    PlaySample(zombie->app, g_soundMindControlled);
    zombie->turned = true;
    zombie->lastPortal = -1;
    if (zombie->type == Z::Dancer) {
        const int achievement = 20;
        const bool show = true;
        Achievements_Unlock(&achievement, zombie->app, &show);
        for (std::uint32_t& id : zombie->followers) id = 0;
        return;
    }
    Zombie* leader = zombie->board->zombies.Find(zombie->leader);
    if (zombie->type == Z::BackupDancer) {
        if (leader)
            for (std::uint32_t& id : leader->followers)
                if (id == zombie->id) { id = 0; break; }
        zombie->leader = 0;
    } else if (leader) {
        leader->leader = 0;
        zombie->leader = 0;
    }
}
REPLACE_VOID(0x5444E0, 0, Zombie_TurnToOurSide, esi)

void Zombie_EatPlant(Plant* plant, Zombie* zombie) {
    constexpr int kDamage = 4, kAdvice = 57, kSilverCoin = 4;
    if (zombie->state == ZombieState::DancerComesIn) { zombie->stateTime = 1; return; }  // a dancer that comes in stops here
    if (zombie->garlic) return;
    Board* board = zombie->board;
    if (Board_GridItemAt(board, kGridLadder, plant->column, plant->row) && zombie->type != Z::Digger) {
        Zombie_StopEating(zombie);
        if (zombie->heightKind == HeightKind::Ground && zombie->ladderColumn != plant->column) { zombie->heightKind = HeightKind::OnLadder; zombie->ladderColumn = plant->column; }
        return;
    }
    Zombie_StartEating(zombie);
    // what is about to go off is not eaten any more
    const bool goesOff = IsOneOf(plant->type, P::Jalapeno, P::CherryBomb, P::DoomShroom, P::IceShroom, P::HypnoShroom) || IsOneOf(plant->state, PlantState::PotLands, PlantState::LeafLands, PlantState::SquashLooks, PlantState::SquashJumps);
    if ((goesOff && !plant->asleep) || (plant->type == P::PotatoMine && plant->state != PlantState::Plain)) return;
    if (plant->type == P::Blover) { Plant_DoSpecial(plant); return; }
    if (zombie->slowed > 0 && zombie->age % 2 == 1) return;
    App& app = *zombie->app;
    if (IsZombiePuzzle(app) && plant->type == P::Sunflower && ((plant->health - kDamage) / 40 < plant->health / 40 || plant->health - kDamage <= 0))
        Board_AddCoin(board, plant->place.x, plant->place.y, kSilverCoin, 2);
    plant->health -= kDamage;
    plant->bittenTime = 50;
    if (IsZombiePuzzle(app) && zombie->flash < -500 && IsHardShell(plant->type)) plant->health -= kDamage;
    if (plant->health > 0) return;
    PlaySample(&app, g_soundGulp);
    ++board->plantsCrushed;
    Plant_Remove(plant);
    Beghouled_PlantEaten(board->challenge, plant);
    if (board->level < 2 || board->level > 4 || !IsFirstAdventure(app) || plant->column <= 4 || board->plants.live >= 15 || plant->type != P::Peashooter) return;
    Text text;
    String_FromC(&text, g_textPeashooterEaten);
    if (!board->adviceShown[kAdvice]) {
        board->adviceShown[kAdvice] = true;
        Message_Show(board->message, &text, 9);
        board->advice = kAdvice;
    }
    String_Free(&text);
}
REPLACE_VOID(0x5445F0, 4, Zombie_EatPlant, ecx, s0)

void Zombie_BiteZombie(Zombie* zombie, Zombie* bitten) {
    Zombie_TakeDamage(bitten, kPastShield | kNoFlash, 4);
    Zombie_StartEating(zombie);
    if (bitten->health <= 0) PlaySample(zombie->app, g_soundGulp);
}
REPLACE_VOID(0x5448C0, 0, Zombie_BiteZombie, edi, esi)

// The moment of a bite: its sound, and what some plants do to the one that bites.
void Zombie_Bite(Zombie* zombie) {
    if (zombie->state == ZombieState::SnorkelComesUp) return;
    Plant* plant = Zombie_FindPlantInFront(zombie, kEats);
    if (!plant) { PlayVaried(zombie->app, zombie->turned ? kSoundChompSoft : kSoundChomp); return; }
    if (plant->type == P::HypnoShroom && !plant->asleep) {
        PlayVaried(zombie->app, kSoundFloop);
        Plant_Remove(plant);
        Zombie_TurnToOurSide(zombie);
        ParticlesNear(zombie, 60, 40, 88);
        Zombie_DropFinalReward(zombie);
        zombie->speed = 0.17f;
        zombie->frameLength = 18;
        Zombie_SetAnimationSpeed(zombie);
    } else if (plant->type == P::Garlic) {
        if (zombie->garlic) return;
        zombie->garlic = true;
        zombie->garlicTime = 0;
        Zombie_SetAnimationSpeed(zombie);
        PlayVaried(zombie->app, kSoundChomp);
    } else if (IsHardShell(plant->type)) {
        PlayVaried(zombie->app, kSoundChompSoft);
    } else {
        App_PlaySoundGroup(zombie->app, kSoundChomp);
    }
}
REPLACE_VOID(0x540320, 0, Zombie_Bite, eax)

// The bitten plant or brain lights up; nuts lose crumbs.
void Zombie_ShowBite(Zombie* zombie) {
    constexpr int kLight = 25, kCrumbs = 35;
    if (zombie->state == ZombieState::SnorkelComesUp) return;
    if (IsZombiePuzzle(*zombie->app))
        if (GridItem* brain = IZombie_ZombieAtBrain(zombie->board->challenge, zombie)) { if (brain->light < kLight) brain->light = kLight; return; }
    Plant* plant = Zombie_FindPlantInFront(zombie, kEats);
    if (!plant) return;
    if (plant->type == P::WallNut || plant->type == P::TallNut) {
        BodyPlace place;
        Zombie_PlaceEffects(&place, zombie);
        float x = static_cast<float>(zombie->x + 37.0), y = static_cast<float>(zombie->y + 40.0 + place.bodyY);
        const auto move = [&](double dx, double dy) { x = static_cast<float>(x + dx); y = static_cast<float>(y + dy); };
        if (zombie->type == Z::Snorkel || zombie->type == Z::DolphinRider) move(-7, 70);
        else if (Zombie_WalksRight(zombie)) move(47, 0);
        else if (zombie->type == Z::Balloon) move(0, 47);
        else if (zombie->type == Z::Imp) move(24, 40);
        App_AddParticles(zombie->app, x, y, RowOrder(zombie->row, kLayerInFront), kCrumbs);
    }
    if (plant->glow < kLight) plant->glow = kLight;
}
REPLACE_VOID(0x540520, 0, Zombie_ShowBite, edi)
}  // namespace pvzre
