// The boss: drawing, layer by layer, so that its arms and head come before some rows and behind others (re/boss.md, re/objects_life.md).
#include "game/zombies/zombie_drawing.h"

namespace pvzre {
// Its ball of ice or fire, with a glow. The page stays moved.
void Boss_DrawFrozen(Zombie* boss, Graphics* g) {
    constexpr int kGlowGroup = 7, kCoverGroup = 8, kAdd = 1;
    g->x = static_cast<float>(double(g->x) - boss->place.x);
    g->y = static_cast<float>(double(g->y) - boss->place.y);
    Animation* ball = FindAnimation(*boss->app, boss->ballAnimation);
    if (!ball) return;
    Reanim_Draw(ball, g, 0);
    Graphics_SetDrawMode(g, kAdd);
    Reanim_Draw(ball, g, kGlowGroup);
    Graphics_SetDrawMode(g, 0);
    Reanim_Draw(ball, g, kCoverGroup);
}
REPLACE_VOID(0x5494E0, 0, Boss_DrawFrozen, eax, esi)

// The van it throws, or its foot, over the square it is meant for.
void Boss_DrawVan(Zombie* boss, Graphics* g, const BodyPlace* place) {
    constexpr int kGroup = 6;
    float right = 0, down = 0;
    const double column = boss->targetColumn;
    if (boss->state == ZombieState::BossThrowsVan) {
        right = static_cast<float>(column * 80.0);
        down = static_cast<float>((boss->targetRow - 1) * 85.0 - column * 20.0);
    } else if (boss->state >= ZombieState::BossSendsBungees && boss->state <= ZombieState::BossBungeesLeave) {
        right = static_cast<float>(column * 80.0 - 23.0);
    }
    Animation* body = SurelyBodyOf(boss);
    body->moveX = body->moveX + right;
    body->moveY = body->moveY + down;
    Zombie_DrawAnimation(boss, g, place, kGroup);
    body->moveX = body->moveX - right;
    body->moveY = body->moveY - down;
}
REPLACE_VOID(0x549560, 8, Boss_DrawVan, ecx, s0, s1)

void Boss_DrawPart(Zombie* boss, Graphics* g, int part) {
    enum { kBackLeg, kFrontLeg, kBody, kArm, kBall };
    BodyPlace place;
    Zombie_PlaceEffects(&place, boss);
    switch (part) {
        case kBackLeg: Zombie_DrawAnimation(boss, g, &place, 4); break;
        case kFrontLeg: Zombie_DrawAnimation(boss, g, &place, 5); break;
        case kBody: Zombie_DrawAnimation(boss, g, &place, 0); break;
        case kArm: Boss_DrawVan(boss, g, &place); break;
        case kBall: Boss_DrawFrozen(boss, g); break;
        default: break;
    }
}
REPLACE_VOID(0x54B4A0, 4, Boss_DrawPart, edi, ebx, s0)
}  // namespace pvzre
