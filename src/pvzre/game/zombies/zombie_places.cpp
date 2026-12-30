// Zombies: where they are, their boxes, height above the ground, what can hit them (re/zombies.md, re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr float kRaised = 30;  // height of raised ground
constexpr int kNoHeight = 0, kSinks = 1, kComesUp = 2, kPulledUnder = 3, kGoesUp = 4, kGoesDown = 5, kOnLadder = 6, kFalls = 7, kHangs = 9;
}

bool Zombie_OnRaisedGround(Zombie* zombie) {
    if (!Zombie_IsOnBoard(zombie)) return false;
    return zombie->board->squares[Board_PixelToColumnMin0(zombie->board, zombie->place.x + 75, zombie->place.y)][zombie->row] == 4;
}
REPLACE(0x544440, 4, Zombie_OnRaisedGround, s0)

float Zombie_PosYForRow(Zombie* zombie, int row) {
    if (!Zombie_IsOnBoard(zombie)) return 0;
    if (Zombie_OnRaisedGround(zombie)) {
        if (zombie->height < kRaised) zombie->heightKind = kGoesUp;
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
    if (zombie->heightKind != kNoHeight || zombie->type == Z::Bungee) return;
    const bool raised = Zombie_OnRaisedGround(zombie);
    if (!zombie->raised && raised) { zombie->heightKind = kGoesUp; zombie->raised = true; }
    else if (zombie->raised && !raised) zombie->heightKind = kGoesDown;
}
REPLACE_VOID(0x5444A0, 0, Zombie_UpdateHeightState, esi)

// Into the water and out of it again.
void Zombie_UpdateFalling(Zombie* zombie) {
    float& height = zombie->height;
    if (zombie->heightKind == kComesUp) {
        height = static_cast<float>(height + 1.0);
        if (zombie->type == Z::Snorkel) height = static_cast<float>(height + 1.0);
        if (height >= 0) { height = 0; zombie->heightKind = kNoHeight; zombie->inWater = false; }
    } else if (zombie->heightKind == kSinks) {
        height = static_cast<float>(height - 1.0);
        const float deepest = static_cast<float>(static_cast<int>(static_cast<double>(zombie->size) * -40.0));
        if (height <= deepest) { height = deepest; zombie->heightKind = kNoHeight; Zombie_ChooseWalkAnimation(zombie, 0); }
    } else if (zombie->heightKind == kPulledUnder) height = static_cast<float>(height - 1.0);
}
REPLACE_VOID(0x53DEA0, 0, Zombie_UpdateFalling, edi)

void Zombie_UpdateFallingBodies(Zombie* zombie) {
    zombie->height = static_cast<float>(zombie->height - 1.0);
    if (zombie->state == 11) zombie->height = static_cast<float>(zombie->height - 1.0);
    const float ground = Zombie_OnRaisedGround(zombie) ? kRaised : 0;
    if (zombie->height <= ground) { zombie->height = ground; zombie->heightKind = kNoHeight; }
}
REPLACE_VOID(0x53E020, 0, Zombie_UpdateFallingBodies, esi)

// Up as long as there is a ladder on its square, then it falls on the other side.
void Zombie_ClimbLadder(Zombie* zombie) {
    constexpr int kLadder = 3;
    const float climbed = zombie->raised ? static_cast<float>(zombie->height - 30.0) : zombie->height;
    const int column = Board_PixelToColumnMin0(zombie->board, static_cast<int>(zombie->place.x + 5 + climbed * 0.5), zombie->place.y);
    if (!Board_GridItemAt(zombie->board, kLadder, column, zombie->row)) { zombie->heightKind = kFalls; return; }
    zombie->height = static_cast<float>(zombie->height + 0.800000011920929);
    if (zombie->speed < 0.5) zombie->x = static_cast<float>(zombie->x - 0.5);
    if (zombie->height >= (zombie->raised ? 120 : 90)) zombie->heightKind = kFalls;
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
    *box = IsOneOf(zombie->state, 12, 54) ? Rect{-40, 0, 100, 115} : zombie->boxes[1];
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
    if (zombie->heightKind == kPulledUnder) return true;
    for (Plant& p : Each<Plant>(zombie->board)) if (p.type == PlantKind::TangleKelp && p.target == zombie->id) return true;
    return false;
}
REPLACE(0x546F80, 0, Zombie_IsPulledUnder, edi)

bool Zombie_SpikeHeld(Zombie* zombie) {
    for (Plant& p : Each<Plant>(zombie->board)) if (p.state == 34 && p.target == zombie->id) return true;
    return false;
}
REPLACE(0x53A990, 0, Zombie_SpikeHeld, edi)

// True when it does not get on: eating, held, in a state without steps, or a dancer while one of its group is stopped.
bool Zombie_SpeedNow(Zombie* zombie) {
    if (zombie->eating || Zombie_IsHeld(zombie)) return true;
    if (IsOneOf(zombie->state, 16, 30, 69, 70, 67, 68, 33, 34, 35, 36, 41, 42, 43, 50, 71, 72, 77, 45, 46, 47, 48, 49)) return true;
    if (IsOneOf(zombie->heightKind, 8, 9, 10) || IsOneOf(zombie->type, Z::Bungee, Z::Boss)) return true;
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
    const int state = zombie->state; const Z type = zombie->type;
    if (!(flags & kDying) && Zombie_IsDying(zombie)) return false;
    if (zombie->turned != ((flags & kTurned) != 0)) return false;
    if (type == Z::Bungee && !IsOneOf(state, 6, 7)) return false;
    if (zombie->heightKind == kHangs) return false;
    if (type == Z::Boss && !IsOneOf(state, 87, 88, 89)) return false;
    if (type == Z::BobsledTeam && Zombie_BobsledPosition(zombie) > 0) return false;
    if (IsOneOf(state, 12, 71, 33, 34, 35, 52, 54, 58, 74, 14, 19, 50)) return (flags & kLeaping) != 0;
    if (type != Z::BobsledTeam) {
        Rect box;
        if (Zombie_HitBox(&box, zombie)->x > 800) return false;
    }
    const bool underWater = type == Z::Snorkel && zombie->inWater && !zombie->eating, underGround = state == 32, flies = Zombie_IsFlying(zombie);
    if (((flags & kUnderWater) && underWater) || ((flags & kUnderGround) && underGround) || ((flags & kAir) && flies)) return true;
    return (flags & kGround) && !flies && !underWater && !underGround;
}
REPLACE(0x546550, 4, Zombie_CanBeTarget, esi, s0)
}  // namespace pvzre
