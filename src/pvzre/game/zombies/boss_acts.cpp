// The boss: what it does with its arms and legs (re/boss.md).
#include "game_data.h"
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr int kSoundMoves = 89, kSoundRope = 44, kSoundStamp = 40, kStampedFrom = 5;  // sounds; the first column its foot reaches
constexpr int kBungees = 3;
inline int& g_soundVan = GameVariable<int>(0x72ED6C);

void Wake(Zombie* z) {
    if (z->frozen > 0) Zombie_EndFreeze(z);
    if (z->slowed > 0) { z->slowed = 0; Zombie_SetAnimationSpeed(z); }
}
// Both rows it reaches.
bool InItsRows(const Plant& p, int row) { return p.row >= row && p.row <= row + 1; }
}

void Boss_StartWaiting(Zombie* boss) {
    boss->state = ZombieState::BossWaits;
    boss->stateTime = RandomBelow(101) + 100;
    Zombie_PlayTrack(boss, "anim_idle", 0, 0, 6);
}
REPLACE_VOID(0x5494B0, 0, Boss_StartWaiting, eax)

void Boss_StartVan(Zombie* boss) {
    Wake(boss);
    boss->state = ZombieState::BossThrowsVan;
    boss->targetRow = RandomBelow(4);
    boss->targetColumn = RandomBelow(3);
    Zombie_PlayTrack(boss, "anim_RV_1", 3, 20, 16);
    PlayVaried(boss->app, kSoundMoves);
}
REPLACE_VOID(0x549640, 0, Boss_StartVan, eax)

// Two rows, three columns. The more it is damaged, the sooner it does the rest.
void Boss_VanHits(Zombie* boss) {
    for (Plant& p : Each<Plant>(boss->board))
        if (InItsRows(p, boss->targetRow) && p.column >= boss->targetColumn && p.column <= boss->targetColumn + 2) Plant_Squish(&p);
    ShakeBoard(boss->board, 1, 2);
    PlaySample(boss->app, g_soundVan);
    boss->count = 500;
    boss->headDownIn = 5000;
    if (boss->stage >= 1) boss->stampIn = 4000;
    if (boss->stage >= 2) boss->bungeesIn = 6500;
}
REPLACE_VOID(0x549700, 0, Boss_VanHits, edi)

void Boss_StartSpawn(Zombie* boss) {
    static constexpr const char* kParts[] = {"anim_spawn_1", "anim_spawn_2", "anim_spawn_3", "anim_spawn_4", "anim_spawn_5"};
    static constexpr int kLeast[] = {450, 350, 150};
    Wake(boss);
    boss->state = ZombieState::BossSpawns;
    if (boss->stage >= 0 && boss->stage <= 2) boss->count = kLeast[boss->stage] + RandomBelow(101);
    boss->targetRow = Board_PickRow(boss->board, Z::Ordinary);
    Zombie_PlayTrack(boss, kParts[boss->targetRow], 3, 20, 12);
    PlayVaried(boss->app, kSoundMoves);
}
REPLACE_VOID(0x5497E0, 0, Boss_StartSpawn, eax)

// Harder kinds with time; the last of the list never comes in the first row.
void Boss_AddZombieOnRow(Zombie* boss) {
    static constexpr ZombieKind kLate[] = {Z::Cone, Z::Bucket, Z::Football, Z::PoleVaulter, Z::JackInTheBox, Z::Ladder, Z::IceMachine, Z::Catapult, Z::Pogo, Z::Newspaper, Z::ScreenDoor, Z::Giant};
    ZombieKind type;
    if (boss->age < 3500) type = Z::Ordinary;
    else if (boss->age < 8000) type = Z::Cone;
    else if (boss->age < 12500) type = Z::Bucket;
    else type = kLate[RandomBelow(boss->targetRow == 0 ? 11 : 12)];
    Board_AddZombie(boss->board, type, boss->targetRow, 0)->x = 600;
}
REPLACE_VOID(0x549930, 0, Boss_AddZombieOnRow, esi)

bool Boss_StompArea(Zombie* boss, int row) {
    for (Plant& p : Each<Plant>(boss->board))
        if (StandsThere(p) && InItsRows(p, row) && p.column >= kStampedFrom) return true;
    return false;
}
REPLACE(0x549AD0, 4, Boss_StompArea, s0, edi)

void Boss_Stomp(Zombie* boss) {
    static constexpr const char* kParts[] = {"anim_stomp_1", "anim_stomp_2", "anim_stomp_3", "anim_stomp_4"};
    Wake(boss);
    boss->state = ZombieState::BossStamps;
    boss->stampIn = RandomBelow(1001) + 5500;
    int rows[4], count = 0;
    for (int row = 0; row < 4; ++row) if (Boss_StompArea(boss, row)) rows[count++] = row;
    if (count == 0) return;
    boss->targetRow = rows[RandomBelow(count)];
    Zombie_PlayTrack(boss, kParts[boss->targetRow], 3, 20, 12);
    PlayVaried(boss->app, kSoundMoves);
}
REPLACE_VOID(0x5499A0, 0, Boss_Stomp, eax)

void Boss_StompHits(Zombie* boss) {
    for (Plant& p : Each<Plant>(boss->board))
        if (InItsRows(p, boss->targetRow) && p.column >= kStampedFrom) Plant_Squish(&p);
    ShakeBoard(boss->board, 1, 4);
    PlayVaried(boss->app, kSoundStamp);
}
REPLACE_VOID(0x549B60, 0, Boss_StompHits, eax)

void Boss_StartBungees(Zombie* boss) {
    Wake(boss);
    boss->state = ZombieState::BossSendsBungees;
    boss->bungeesIn = RandomBelow(1001) + 4000;
    boss->targetColumn = RandomBelow(3);
    Zombie_PlayTrack(boss, "anim_bungee_1_enter", 3, 20, 12);
    PlayVaried(boss->app, kSoundMoves);
    PlayVaried(boss->app, kSoundRope);
}
REPLACE_VOID(0x549C30, 0, Boss_StartBungees, eax)

// Three of them, on columns side by side. (Without room for one the original goes on with none and ends there.)
void Boss_AddBungee(Zombie* boss) {
    boss->state = ZombieState::BossBungeesWork;
    for (int i = 0; i < kBungees; ++i) {
        Zombie* z = NewZombieIn(boss->board, 0, Z::Bungee, 0);
        Zombie_BungeePickTarget(z, boss->targetColumn + i);
        z->height = static_cast<float>(z->y - 50.0);
        boss->followers[i] = z->id;
    }
}
REPLACE_VOID(0x549D60, 4, Boss_AddBungee, s0)

void Boss_BungeesLeave(Zombie* boss) {
    boss->state = ZombieState::BossBungeesLeave;
    for (int i = 0; i < kBungees; ++i) {
        Zombie* z = boss->board->zombies.Find(boss->followers[i]);
        if (!z || z->held <= 0) continue;
        Zombie_Remove(z);
        Zombie_DropLoot(z);
    }
    Zombie_PlayTrack(boss, "anim_bungee_1_leave", 3, 20, 18);
}
REPLACE_VOID(0x549E10, 0, Boss_BungeesLeave, eax)

// None is left, or one is on its way up.
bool Boss_BungeesGone(Zombie* boss) {
    bool none = true;
    for (int i = 0; i < kBungees; ++i)
        if (const Zombie* z = boss->board->zombies.Find(boss->followers[i])) {
            if (z->state == ZombieState::BungeeRises) return true;
            none = false;
        }
    return none;
}
REPLACE(0x549EA0, 0, Boss_BungeesGone, eax)

void Boss_HeadEnter(Zombie* boss) {
    boss->state = ZombieState::BossHeadComes;
    boss->headDownIn = RandomBelow(1001) + 4000;
    Zombie_PlayTrack(boss, "anim_head_enter", 3, 20, 12);
    PlayVaried(boss->app, kSoundMoves);
}
REPLACE_VOID(0x549F00, 0, Boss_HeadEnter, eax)
}  // namespace pvzre
