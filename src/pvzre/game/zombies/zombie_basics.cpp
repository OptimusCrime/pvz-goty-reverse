// Zombies: new records, what can be asked of one, stages of damage, groups (re/zombies.md, re/zombie_life.md).
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
bool Board_RowInUse(Board* board, int row);
namespace {
// How badly something is damaged: 2 below a third, 1 below two thirds.
int ThirdsLost(int health, int full) { return health < full / 3 ? 2 : health < 2 * full / 3 ? 1 : 0; }
}

Zombie* Zombie_Construct(Zombie* zombie) {
    zombie->place = {};
    zombie->visible = true;
    zombie->row = -1;
    zombie->drawOrder = 400000;
    zombie->app = g_newRecordsApp;
    zombie->board = zombie->app->board;
    zombie->boxes[0] = zombie->boxes[1] = {};
    return zombie;
}
REPLACE(0x536A90, 0, Zombie_Construct, eax)

// The yeti comes from the second time through on, in that one only from its level.
bool Zombie_AllowedInLevel(ZombieKind type, int level) {
    const ZombieRow& row = g_zombieRows[static_cast<int>(type)];
    if (type == ZombieKind::Yeti) {
        const Player* player = g_app->player;
        if (!player || player->finished <= 0) return false;
        return player->finished >= 2 || player->level >= row.firstLevel;
    }
    if (level < row.firstLevel || row.weight == 0) return false;
    const int index = level - 1 <= 0 ? 0 : level - 1 >= 49 ? 49 : level - 1;
    return g_allowed[static_cast<int>(type)].inLevel[index] != 0;
}
REPLACE(0x410BE0, 0, Zombie_AllowedInLevel, eax, edx)

void Zombie_HideWater538b50(Zombie* zombie) {
    if (!zombie->app->effects) return;
    if (Animation* a = zombie->app->effects->animations->Find(zombie->animation))
        for (int i = 0; i < a->data->trackCount; ++i) a->tracks[i].drawnAsWater = false;
}
REPLACE_VOID(0x538B50, 0, Zombie_HideWater538b50, eax)

bool Zombie_IsBouncing(Zombie* zombie) { return zombie->state >= ZombieState::PogoBounces && zombie->state <= ZombieState::PogoLeapsFar; }
REPLACE(0x539C60, 0, Zombie_IsBouncing, eax)
bool Zombie_IsFlying(Zombie* zombie) { return IsOneOf(zombie->state, ZombieState::BalloonFlies, ZombieState::BalloonPops); }
REPLACE(0x549210, 0, Zombie_IsFlying, eax)
bool Zombie_IsDying(Zombie* zombie) { return zombie->gone || IsOneOf(zombie->state, ZombieState::Dying, ZombieState::Burnt, ZombieState::Mown); }
REPLACE(0x549290, 0, Zombie_IsDying, eax)
bool Zombie_IsOnBoard(Zombie* zombie) { return !IsOneOf(zombie->wave, -2, -3); }
REPLACE(0x53F830, 0, Zombie_IsOnBoard, eax)
bool Zombie_IsHeld(Zombie* zombie) { return zombie->frozen > 0 || zombie->held > 0; }
REPLACE(0x543960, 0, Zombie_IsHeld, eax)

// Whether the dancer has room for another companion: above, below, or in its own row, unless they are all there.
bool Zombie_DancersMissing(Zombie* zombie) {
    const Board& board = *zombie->board;
    for (int i = 0; i < 4; ++i) {
        if (board.zombies.Find(zombie->followers[i])) continue;
        if (i >= 2) return true;
        const int row = i == 0 ? zombie->row - 1 : zombie->row + 1;
        if (!Board_RowInUse(zombie->board, row)) continue;
        if (board.app->mode == Mode::Bobsled && board.rowKinds[row] == RowKind::Bare && board.wavesStarted < 5) continue;
        if (board.rowKinds[row] != RowKind::Water) return true;  // not into the water
    }
    return false;
}
REPLACE(0x53D240, 0, Zombie_DancersMissing, edi)

// On a ladder it goes up by one each update to 30 and down again behind it.
void Zombie_UpdateClimb(Zombie* zombie) {
    constexpr float kTop = 30;
    if (zombie->type == ZombieKind::Pogo) return;
    if (zombie->heightKind == HeightKind::GoesUp) {
        zombie->height += 1;
        if (zombie->height >= kTop) { zombie->heightKind = HeightKind::Ground; zombie->height = kTop; }
    } else if (zombie->heightKind == HeightKind::GoesDown) {
        zombie->height -= 1;
        if (zombie->height <= 0) { zombie->height = 0; zombie->heightKind = HeightKind::Ground; zombie->raised = false; }
    }
}
REPLACE_VOID(0x53DF90, 0, Zombie_UpdateClimb, ecx)

// Those whose face changes from garlic; never with sunglasses on.
bool Zombie_HasGarlicFace(Zombie* zombie) {
    using Z = ZombieKind;
    return !zombie->board->sunglasses && IsOneOf(zombie->type, Z::Ordinary, Z::Flag, Z::Cone, Z::PoleVaulter, Z::Bucket, Z::Newspaper, Z::ScreenDoor, Z::Dancer, Z::BackupDancer, Z::DuckyTube, Z::OwnFace);
}
REPLACE(0x53FF40, 0, Zombie_HasGarlicFace, eax)

bool Zombie_WalksRight(Zombie* zombie) {
    if (zombie->turned) return true;
    if (zombie->heightKind == HeightKind::Swims && (zombie->angle < 1.5707963705062866 || zombie->angle > 4.71238899230957f)) return true;
    if (zombie->type == ZombieKind::Digger) {
        if (IsOneOf(zombie->state, ZombieState::DiggerComesUp, ZombieState::DiggerDizzy, ZombieState::DiggerWalksBack)) return true;
        return IsOneOf(zombie->state, ZombieState::Dying, ZombieState::Burnt, ZombieState::Mown) && zombie->facesRight;
    }
    return zombie->type == ZombieKind::Yeti && !zombie->facesRight;
}
REPLACE(0x5408D0, 0, Zombie_WalksRight, ecx)

int Zombie_HeadItemStage(Zombie* zombie) { return ThirdsLost(zombie->headItemHealth, zombie->headItemFull); }
REPLACE(0x542130, 0, Zombie_HeadItemStage, eax)
int Zombie_ShieldStage(Zombie* zombie) { return ThirdsLost(zombie->shieldHealth, zombie->shieldFull); }
REPLACE(0x5421E0, 0, Zombie_ShieldStage, eax)
int Zombie_BodyStage(Zombie* zombie) {
    if (zombie->type == ZombieKind::Boss) return zombie->health < zombie->fullHealth / 2 ? 2 : zombie->health < 4 * zombie->fullHealth / 5 ? 1 : 0;
    return ThirdsLost(zombie->health, zombie->fullHealth);
}
REPLACE(0x542170, 0, Zombie_BodyStage, eax)

// All dancers keep the same step, taken from the program's counter; faster while they come out of the ground.
int Zombie_DanceFrame(Zombie* zombie) {
    if (zombie->wave == -3 || Zombie_IsHeld(zombie)) return 0;
    const int steps = zombie->state == ZombieState::DancerComesIn ? 11 : 23, length = zombie->state == ZombieState::DancerComesIn ? 10 : 20;
    return zombie->app->counter % (steps * length) / length;
}
REPLACE(0x5429F0, 0, Zombie_DanceFrame, eax)

// Itself or, for dancers, anyone of its group.
bool Zombie_IsSlowed(Zombie* zombie) {
    if (zombie->slowed > 0) return true;
    const Pool<Zombie>& zombies = zombie->board->zombies;
    const Zombie* leader = zombie->type == ZombieKind::Dancer ? zombie : zombie->type == ZombieKind::BackupDancer ? zombies.Find(zombie->leader) : nullptr;
    if (!leader) return false;
    if (leader->slowed > 0) return true;
    for (std::uint32_t id : leader->followers) if (const Zombie* z = zombies.Find(id); z && z->slowed > 0) return true;
    return false;
}
REPLACE(0x543980, 0, Zombie_IsSlowed, eax)

bool Zombie_FitsWaterRow(ZombieKind type) {
    using Z = ZombieKind;
    return IsOneOf(type, Z::Ordinary, Z::Flag, Z::Cone, Z::Bucket, Z::Snorkel, Z::DolphinRider, Z::Balloon, Z::PeaHead, Z::NutHead, Z::JalapenoHead, Z::GatlingHead, Z::TallNutHead, Z::OwnFace);
}
REPLACE(0x546B30, 0, Zombie_FitsWaterRow, eax)

// Place in the sled: 0 the leader, then 1 to 3; -1 without a sled.
int Zombie_BobsledPosition(Zombie* zombie) {
    if (zombie->type != ZombieKind::BobsledTeam || (!zombie->leader && !zombie->followers[0])) return -1;
    if (!zombie->leader) return 0;
    const Zombie& leader = zombie->board->zombies.block[zombie->leader & 0xFFFF];
    int i = 0;
    while (i < 3 && leader.followers[i] != zombie->id) ++i;
    return i + 1;
}
REPLACE(0x549230, 0, Zombie_BobsledPosition, ecx)
}  // namespace pvzre
