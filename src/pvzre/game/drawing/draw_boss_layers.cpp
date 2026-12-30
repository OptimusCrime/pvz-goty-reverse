// The boss stands behind and before the lawn at once: his parts enter the list of what is drawn one by one (re/board_life.md).
#include "game/board/board_walk.h"
#include "game/records.h"
#include "replace.h"

namespace pvzre {
struct DrawRow { int kind; int order; void* what; };

void DrawList_AddBoss(DrawRow* rows, Board* board, int* count, Zombie* boss) {
    constexpr int kBossPart = 22, kPerRow = 10000, kPartOrder = 307002;
    enum Part { kFarLeg, kNearLeg, kBody, kArm, kBall };
    constexpr int kLastRow = 4;
    int farLegRow = 1, nearLegRow = 3, armRow = kLastRow;
    const Pool<Animation>* const animations = board->app->effects ? board->app->effects->animations : nullptr;
    const auto find = [&](std::uint32_t id) { return animations ? animations->Find(id) : nullptr; };
    if (boss->gone || IsDying(*boss)) armRow = 1;
    else if (boss->state == ZombieState::BossStamps) {
        const Animation* const body = find(boss->animation);
        if (body->at > 0.25f && body->at < 0.75f) {  // the foot is in the row it stamps on
            if (boss->targetRow == 1) farLegRow = 2;
            else if (boss->targetRow == 3) nearLegRow = 4;
        }
    }
    const auto add = [&](Part part, int order) { rows[(*count)++] = {kBossPart, order, reinterpret_cast<void*>(static_cast<std::intptr_t>(part))}; };
    add(kFarLeg, kPartOrder + kPerRow * farLegRow);
    add(kNearLeg, kPartOrder + kPerRow * nearLegRow);
    add(kBody, kPartOrder + kPerRow * kLastRow);
    add(kArm, kPartOrder + 1 + kPerRow * armRow);
    if (const Animation* const ball = find(boss->ballAnimation)) add(kBall, ball->drawOrder);
}
REPLACE_VOID(0x419B80, 12, DrawList_AddBoss, eax, s0, s1, s2)
}  // namespace pvzre
