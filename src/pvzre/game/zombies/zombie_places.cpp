// Zombies: where they are, their boxes, height above the ground, what can hit them (re/zombies.md, re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr float kRaised = 30;  // height of raised ground
constexpr int kOnLadder = 6;
}

bool Zombie_OnRaisedGround(Zombie* zombie) {
    if (!Zombie_IsOnBoard(zombie)) return false;
    return zombie->board->squares[Board_PixelToColumnMin0(zombie->board, zombie->place.x + 75, zombie->place.y)][zombie->row] == SquareKind::High;
}
REPLACE(0x544440, 4, Zombie_OnRaisedGround, s0)

float Zombie_PosYForRow(Zombie* zombie, int row) {
    if (!Zombie_IsOnBoard(zombie)) return 0;
    if (Zombie_OnRaisedGround(zombie)) {
        if (zombie->height < kRaised) zombie->heightKind = HeightKind::GoesUp;
        zombie->raised = true;
    }
    float y = static_cast<float>(Board_GroundHeight(zombie->board, row, static_cast<float>(zombie->x + 40.0)) - 30.0);
    if (zombie->type == Z::Balloon) y = static_cast<float>(y - 30.0);
    if (zombie->type == Z::Pogo) y = static_cast<float>(y - 16.0);
    return y;
}
REPLACE_VOID(0x546360, 4, Zombie_PosYForRow, eax, s0)

// Sets the height kind when it comes to raised ground or leaves it.
void Zombie_UpdateHeightState(Zombie* zombie) {
    if (zombie->heightKind != HeightKind::Ground || zombie->type == Z::Bungee) return;
    const bool raised = Zombie_OnRaisedGround(zombie);
    if (!zombie->raised && raised) { zombie->heightKind = HeightKind::GoesUp; zombie->raised = true; }
    else if (zombie->raised && !raised) zombie->heightKind = HeightKind::GoesDown;
}
REPLACE_VOID(0x5444A0, 0, Zombie_UpdateHeightState, esi)

// Into the water and out of it again.
void Zombie_UpdateFalling(Zombie* zombie) {
    float& height = zombie->height;
    if (zombie->heightKind == HeightKind::LeavesWater) {
        height = static_cast<float>(height + 1.0);
        if (zombie->type == Z::Snorkel) height = static_cast<float>(height + 1.0);
        if (height >= 0) { height = 0; zombie->heightKind = HeightKind::Ground; zombie->inWater = false; }
    } else if (zombie->heightKind == HeightKind::Sinks) {
        height = static_cast<float>(height - 1.0);
        const float deepest = static_cast<float>(static_cast<int>(static_cast<double>(zombie->size) * -40.0));
        if (height <= deepest) { height = deepest; zombie->heightKind = HeightKind::Ground; Zombie_ChooseWalkAnimation(zombie, 0); }
    } else if (zombie->heightKind == HeightKind::PulledUnder) height = static_cast<float>(height - 1.0);
}
REPLACE_VOID(0x53DEA0, 0, Zombie_UpdateFalling, edi)

void Zombie_UpdateFallingBodies(Zombie* zombie) {
    zombie->height = static_cast<float>(zombie->height - 1.0);
    if (zombie->state == ZombieState::PoleRuns) zombie->height = static_cast<float>(zombie->height - 1.0);
    const float ground = Zombie_OnRaisedGround(zombie) ? kRaised : 0;
    if (zombie->height <= ground) { zombie->height = ground; zombie->heightKind = HeightKind::Ground; }
}
REPLACE_VOID(0x53E020, 0, Zombie_UpdateFallingBodies, esi)

// Up as long as there is a ladder on its square, then it falls on the other side.
void Zombie_ClimbLadder(Zombie* zombie) {
    const float climbed = zombie->raised ? static_cast<float>(zombie->height - 30.0) : zombie->height;
    const int column = Board_PixelToColumnMin0(zombie->board, static_cast<int>(zombie->place.x + 5 + climbed * 0.5), zombie->place.y);
    if (!Board_GridItemAt(zombie->board, ItemKind::Ladder, column, zombie->row)) { zombie->heightKind = HeightKind::Falls; return; }
    zombie->height = static_cast<float>(zombie->height + 0.800000011920929);
    if (zombie->speed < 0.5) zombie->x = static_cast<float>(zombie->x - 0.5);
    if (zombie->height >= (zombie->raised ? 120 : 90)) zombie->heightKind = HeightKind::Falls;
}
REPLACE_VOID(0x53F9F0, 0, Zombie_ClimbLadder, esi)

void Zombie_IntroRoofOffset(Zombie* zombie) {
    const Board& board = *zombie->board;
    if (IsOneOf(board.scene, Scene::Roof, Scene::RoofNight)) zombie->height = static_cast<float>(Curve_WholeNumber(4000, 5000, board.intro->time, 200, 0, 2));
}
REPLACE_VOID(0x5492C0, 0, Zombie_IntroRoofOffset, esi)

// Where its body is hit, on the screen.
Rect* Zombie_HitBox(Rect* box, Zombie* zombie) {
    *box = zombie->boxes[0];
    if (Zombie_WalksRight(zombie)) box->x = zombie->place.width - box->width - box->x;
    BodyPlace at;
    Zombie_PlaceEffects(&at, zombie);
    box->x += zombie->place.x;
    box->y += static_cast<int>(static_cast<double>(zombie->place.y) + at.bodyY);
    if (at.clip > -100) box->height = static_cast<int>(static_cast<double>(box->height) - at.clip);
    return box;
}
REPLACE(0x546B80, 0, Zombie_HitBox, edi, ebx)

// Where it bites; wider while it leaps.
Rect* Zombie_BiteBox(Rect* box, Zombie* zombie) {
    *box = IsOneOf(zombie->state, ZombieState::PoleLeaps, ZombieState::DolphinLeaps) ? Rect{-40, 0, 100, 115} : zombie->boxes[1];
    if (Zombie_WalksRight(zombie)) box->x = zombie->place.width - box->width - box->x;
    BodyPlace at;
    Zombie_PlaceEffects(&at, zombie);
    box->x += zombie->place.x;
    box->y += static_cast<int>(static_cast<double>(zombie->place.y) + at.bodyY);
    if (at.clip > -100) box->height = static_cast<int>(static_cast<double>(box->height) - at.clip);
    return box;
}
REPLACE(0x546C10, 0, Zombie_BiteBox, edi, ebx)

bool Zombie_IsPulledUnder(Zombie* zombie) {
    if (zombie->heightKind == HeightKind::PulledUnder) return true;
    for (Plant& p : Each<Plant>(zombie->board)) if (p.type == PlantKind::TangleKelp && p.target == zombie->id) return true;
    return false;
}
REPLACE(0x546F80, 0, Zombie_IsPulledUnder, edi)

bool Zombie_SpikeHeld(Zombie* zombie) {
    for (Plant& p : Each<Plant>(zombie->board)) if (p.state == PlantState::KelpPulls && p.target == zombie->id) return true;
    return false;
}
REPLACE(0x53A990, 0, Zombie_SpikeHeld, edi)

// True when it does not get on: eating, held, in a state without steps, or a dancer while one of its group is stopped.
bool Zombie_SpeedNow(Zombie* zombie) {
    if (zombie->eating || Zombie_IsHeld(zombie)) return true;
    if (IsOneOf(zombie->state, ZombieState::BoxOpens, ZombieState::PaperLost, ZombieState::GiantThrowsImp, ZombieState::GiantSmashes, ZombieState::CatapultThrows, ZombieState::CatapultReloads, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::DiggerDizzy, ZombieState::DancerPointsFirst, ZombieState::DancerPoints, ZombieState::DancerWaits, ZombieState::DancerRises, ZombieState::ImpFlies, ZombieState::ImpLands, ZombieState::LadderPlaces, ZombieState::DancerArms1, ZombieState::DancerArms2, ZombieState::DancerArms3, ZombieState::DancerArms4, ZombieState::DancerArms5)) return true;
    if (IsOneOf(zombie->heightKind, HeightKind::StreetRoof, HeightKind::Hangs, HeightKind::Swims) || IsOneOf(zombie->type, Z::Bungee, Z::Boss)) return true;
    if (!IsOneOf(zombie->type, Z::Dancer, Z::BackupDancer)) return false;
    const Pool<Zombie>& zombies = zombie->board->zombies;
    const auto stopped = [](Zombie* z) { return z && (Zombie_IsHeld(z) || z->eating); };
    Zombie* leader = zombie->type == Z::Dancer ? zombie : zombies.Find(zombie->leader);
    if (!leader) return false;
    if (stopped(leader)) return true;
    for (std::uint32_t id : leader->followers) if (stopped(zombies.Find(id))) return true;
    return false;
}
REPLACE(0x53F010, 0, Zombie_SpeedNow, eax)

// The middle of its box after so many updates, for shots that aim ahead.
float Zombie_XAfter(Zombie* zombie, float updates) {
    float speed = zombie->speed;
    if (zombie->slowed > 0) speed = static_cast<float>(speed * 0.4000000059604645);
    if (Zombie_WalksRight(zombie)) speed = -speed;
    if (Zombie_SpeedNow(zombie)) speed = 0;
    Rect box;
    Zombie_HitBox(&box, zombie);
    const float way = static_cast<float>(static_cast<double>(speed) * updates);
    return static_cast<float>(static_cast<double>(box.x + box.width / 2) - way);
}
REPLACE_VOID(0x53EF80, 4, Zombie_XAfter, eax, s0)

// Whether something with these flags can hit it (the flags: Plant_TargetFlags).
bool Zombie_CanBeTarget(Zombie* zombie, int flags) {
    enum { kGround = 1, kAir = 2, kUnderWater = 4, kLeaping = 16, kDying = 32, kUnderGround = 64, kTurned = 128 };
    const ZombieState state = zombie->state; const Z type = zombie->type;
    if (!(flags & kDying) && Zombie_IsDying(zombie)) return false;
    const bool wantsTurned = (flags & kTurned) != 0;
    if (zombie->turned ? !wantsTurned : wantsTurned) return false;
    if (type == Z::Bungee && !IsOneOf(state, ZombieState::BungeeWaits, ZombieState::BungeeGrabs)) return false;
    if (zombie->heightKind == HeightKind::Hangs) return false;
    if (type == Z::Boss && !IsOneOf(state, ZombieState::BossHeadDown, ZombieState::BossHeadRests, ZombieState::BossShoots)) return false;
    if (type == Z::BobsledTeam && Zombie_BobsledPosition(zombie) > 0) return false;
    if (IsOneOf(state, ZombieState::PoleLeaps, ZombieState::ImpFlies, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::DolphinDives, ZombieState::DolphinLeaps, ZombieState::SnorkelDives, ZombieState::BalloonPops, ZombieState::RisesFromGrave, ZombieState::SledBreaks, ZombieState::DancerRises)) return (flags & kLeaping) != 0;
    if (type != Z::BobsledTeam) {
        Rect box;
        if (Zombie_HitBox(&box, zombie)->x > 800) return false;
    }
    const bool underWater = type == Z::Snorkel && zombie->inWater && !zombie->eating, underGround = state == ZombieState::DiggerTunnels, flies = Zombie_IsFlying(zombie);
    if (((flags & kUnderWater) && underWater) || ((flags & kUnderGround) && underGround) || ((flags & kAir) && flies)) return true;
    return (flags & kGround) && !flies && !underWater && !underGround;
}
REPLACE(0x546550, 4, Zombie_CanBeTarget, esi, s0)
}  // namespace pvzre
