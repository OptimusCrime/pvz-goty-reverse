// The snail and the tools on their way (re/garden.md, re/garden_life.md).
#include <cstring>

#include "framework/library.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
namespace {
constexpr int kSnail = 10;  // kind of thing on the lawn; the shop's number whose place holds the time
constexpr int kStaysAwake = 180, kAdviceWakeSnail = 0x3A;
enum State { kGoesOn = 0x13, kGoesTo = 0x14, kGoesBack = 0x15, kGoesSlow = 0x16, kSleeps = 0x17, kGoesIn = 0x18, kComesOut = 0x19 };
constexpr float kSlow = 6, kFast = 12;
int SinceFed(const Garden& garden) { return Library_Seconds(nullptr) - garden.app->player->snailFedAt; }
}  // namespace

GridItem* ZenGarden_FindSnail(Garden* garden) {
    for (GridItem& g : Each<GridItem>(garden->board)) if (g.type == ItemKind::Snail) return &g;
    return nullptr;
}
REPLACE(0x52F750, 0, ZenGarden_FindSnail, ebx)

bool ZenGarden_SnailHasChocolate(Garden* garden) { return SinceFed(*garden) < kHour; }
REPLACE(0x530B70, 4, ZenGarden_SnailHasChocolate, s0)

bool ZenGarden_SnailAwake(Garden* garden) { return SinceFed(*garden) < kHour || Library_Seconds(nullptr) - garden->app->player->bought[wares::kSnail] <= kStaysAwake; }
REPLACE(0x530BA0, 0, ZenGarden_SnailAwake, esi)

void ZenGarden_WakeSnail(Garden* garden) {
    const int now = Library_Seconds(nullptr);
    garden->app->player->bought[wares::kSnail] = now;
    PlaySample(garden->app, g_soundTap);
    EndAdvice(garden->board, kAdviceWakeSnail);
    g_app->player->snailKnown = 1;
}
REPLACE_VOID(0x530AC0, 0, ZenGarden_WakeSnail, eax)

void ZenGarden_SnailWakes(Garden* garden, GridItem* snail) {
    Animation& body = AnimationOf(garden->app, snail->animation);
    Reanim_PlayAndStart(&body, names::partSnailWakes, 3, 20, kSlow);
    snail->look = kComesOut;
    AnimationTrack& sleep = body.tracks[Reanim_TrackNumber(&body, names::partSnailSleep)];
    Reanim_Free(Attachment_FirstReanim(&sleep.attached));
    g_app->player->snailKnown = 1;
}
REPLACE_VOID(0x52EB90, 0, ZenGarden_SnailWakes, eax, esi)

void ZenGarden_SnailGoesIn(Garden* garden, GridItem* snail) {
    Reanim_PlayAndStart(&AnimationOf(garden->app, snail->animation), names::partSnailGoesIn, 3, 20, kSlow);
    snail->look = kGoesIn;
}
REPLACE_VOID(0x52EC40, 0, ZenGarden_SnailGoesIn, eax, edi)

void ZenGarden_SnailSpeedUp(Garden* garden, GridItem* snail) {
    Animation& body = AnimationOf(garden->app, snail->animation);
    const float rate = SinceFed(*garden) < kHour ? kFast : kSlow;
    if (IsOneOf(snail->look, kGoesOn, kGoesBack, kGoesSlow, kGoesTo)) body.rate = rate;
}
REPLACE_VOID(0x52EED0, 0, ZenGarden_SnailSpeedUp, edi, eax)

// With chocolate it leaves up to twelve pictures of itself behind.
void ZenGarden_SnailTrail(Garden* garden, GridItem* snail, bool chocolate) {
    constexpr int kLongest = 12;
    if (!chocolate || !IsOneOf(snail->look, kGoesBack, kGoesOn)) { snail->trailLength = 0; return; }
    if (snail->trailLength == kLongest) snail->trailLength = kLongest - 1;
    if (snail->trailLength > 0) std::memmove(snail->trail + 1, snail->trail, snail->trailLength * sizeof(TrailPoint));
    snail->trail[0] = {snail->x, snail->y, AnimationOf(garden->app, snail->animation).at};
    ++snail->trailLength;
}
REPLACE_VOID(0x52EE40, 4, ZenGarden_SnailTrail, eax, esi, s0)

// The can has poured, the spray has sprayed: only now the tool works.
void ZenGarden_ToolAnimationDone(Garden* garden, GridItem* tool) {
    const Animation* animation = FindAnimation(*garden->app, tool->animation);
    constexpr int kTwice = 0x11;
    if (!animation || animation->loops < (tool->look == kTwice ? 2 : 1)) return;
    const int y = Whole(tool->y), x = Whole(tool->x);
    ZenGarden_ToolLands(garden, x, y, tool->look);
    GridItem_Remove(tool);
}
REPLACE_VOID(0x52F520, 0, ZenGarden_ToolAnimationDone, edi, eax)

void ZenGarden_SnailSleep(Garden* garden, GridItem* snail, int mixing) {
    constexpr int kSleepingLetters = 0x44, kAttachedAnimation = 2;
    Animation& body = AnimationOf(garden->app, snail->animation);
    Reanim_PlayAndStart(&body, names::partSnailWakes, 3, mixing, 0);
    body.rate = 0;
    Animation* letters = App_AddReanim(garden->app, 0, 0, 0, kSleepingLetters);
    letters->rate = 3;
    letters->loop = 0;
    AnimationTrack& track = body.tracks[Reanim_TrackNumber(&body, names::partSnailSleep)];
    Attachment_Create(&track.attached, kAttachedAnimation, letters->id, 34, 39);
    letters->hanging = true;
    snail->look = kSleeps;
    constexpr int kUntilWoken = 6;
    if (g_app->player->snailKnown == 0) ShowAdviceOnce(garden->app->board, kAdviceWakeSnail, names::gardenWakeSnail, kUntilWoken);
}
REPLACE_VOID(0x52ECB0, 12, ZenGarden_SnailSleep, s0, s1, s2)

// The snail comes into the greenhouse where it was last; a new one is awake and anywhere.
void ZenGarden_AddSnail(Garden* garden) {
    constexpr int kAnimationSnail = 0x6F;
    const Player& player = *garden->app->player;
    if (player.bought[wares::kSnail] == 0 || garden->shown != kInGreenhouse) return;
    if (!player.snailGiven) {
        garden->app->player->snailGiven = true;
        const int now = Library_Seconds(nullptr);
        garden->app->player->bought[wares::kSnail] = now;
    }
    GridItem* snail = GridItemPool_Allocate(&garden->board->gridItems);
    snail->type = ItemKind::Snail;
    snail->x = static_cast<float>(garden->app->player->snailX);
    snail->y = static_cast<float>(garden->app->player->snailY);
    snail->goalX = snail->x;
    snail->goalY = snail->y;
    Animation* body = App_AddReanim(garden->app, snail->x, snail->y, 0, kAnimationSnail);
    body->scaleX = body->scaleY = 0.8f;
    snail->animation = body->id;
    if (garden->app->player->snailX == 0) {
        ZenGarden_SnailThink(garden, snail);
        snail->x = snail->goalX;
        snail->y = snail->goalY;
    }
    if (ZenGarden_SnailAwake(garden)) {
        Reanim_PlayAndStart(body, names::partSnailCrawls, 0, 0, kSlow);
        snail->look = kGoesOn;
    } else {
        snail->y = 461;  // it sleeps on the floor
        ZenGarden_SnailSleep(garden, snail, 0);
    }
    snail->drawOrder = Whole(snail->y - 30.0_r) + 302000;
    body->moveX = snail->x;
    body->moveY = snail->y;
}
REPLACE_VOID(0x52E5A0, 4, ZenGarden_AddSnail, s0)
}  // namespace pvzre
