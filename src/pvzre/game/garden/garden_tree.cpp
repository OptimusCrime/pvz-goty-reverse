// The tree that talks (mode 50): food, height, words (re/garden.md, re/garden_life.md).
#include "framework/misc/text_print.h"
#include "game/garden/garden_shared.h"

namespace pvzre {
void TreeOfWisdom_Grow(Challenge* challenge);
namespace {
constexpr int kTreeHit = 21;
enum State { kGrows = 11, kSpeaksOfHeight = 12, kIsSilent = 13, kSpeaks = 14 };
int HeightOf(const App& app) { return app.player->best[static_cast<int>(app.mode)]; }
}  // namespace

bool TreeOfWisdom_CanFeed(Challenge* challenge) {
    if (challenge->state == kGrows) return false;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == ItemKind::GardenTool) return false;
    return true;
}
REPLACE(0x431820, 0, TreeOfWisdom_CanFeed, edi)

void TreeOfWisdom_TakeFood(Challenge* challenge) {
    for (GridItem& g : Each<GridItem>(challenge->board)) {
        if (g.type != ItemKind::GardenTool) continue;
        TreeOfWisdom_Grow(challenge);
        GridItem_Remove(&g);
    }
}
REPLACE_VOID(0x431570, 0, TreeOfWisdom_TakeFood, ebx)

// A line for each of the first heights, own ones for 100, 500 and 1000.
void TreeOfWisdom_SayAfterGrowing(Challenge* challenge) {
    challenge->state = kSpeaksOfHeight;
    challenge->stateTime = 1000;
    const int height = HeightOf(*challenge->app);
    if (height == 100) challenge->line = 800;
    else if (height == 500) challenge->line = 900;
    else if (height == 1000) challenge->line = 1000;
    else if (height > 1000) challenge->line = 1100;
    else challenge->line = height - 1 <= 1 ? 1 : height - 1 >= 49 ? 49 : height - 1;
}
REPLACE_VOID(0x4312C0, 0, TreeOfWisdom_SayAfterGrowing, ecx)

// Small talk when the pointer is on the tree.
void TreeOfWisdom_PickMessage(Challenge* challenge) {
    challenge->state = kSpeaks;
    challenge->stateTime = 400;
    const int height = HeightOf(*challenge->app), drawn = RandomBelow(3);
    if (height <= 1) { challenge->line = 600; return; }
    if (drawn == 0 && height >= 5) { challenge->line = 500; return; }
    if (drawn == 1) { challenge->line = 101 + RandomBelow(10); return; }
    challenge->line = RandomBelow(5) + (height < 12 ? 201 : height < 50 ? 301 : 401);
}
REPLACE_VOID(0x431210, 0, TreeOfWisdom_PickMessage, esi)

// One of the lines it has already said, seldom one of the great heights.
void TreeOfWisdom_NextMessage(Challenge* challenge) {
    const int height = HeightOf(*challenge->app);
    static constexpr struct { int height, line; } kGreat[] = {{100, 800}, {500, 900}, {1000, 1000}};
    for (const auto& great : kGreat)
        if (height >= great.height && RandomBelow(47) == 0) {
            challenge->line = great.line;
            challenge->stateTime = 600;
            return;
        }
    const int last = height <= 3 ? 3 : height >= 49 ? 49 : height;
    challenge->line = RandomBelow(last - 2) + 2;
    challenge->stateTime = 600;
}
REPLACE_VOID(0x431340, 0, TreeOfWisdom_NextMessage, edi)

// Back to the garden; the food in the air still counts.
void TreeOfWisdom_Leave(Challenge* challenge) {
    TreeOfWisdom_TakeFood(challenge);
    App_RemoveBoard(challenge->app);
    App* app = challenge->app;
    app->mode = Mode::Garden;
    Text file;
    App_SavedLevelName(&file, app->player->number, Mode::Garden);
    App_EraseFile(app, &file);
    App_NewLevel(app);
    String_Free(&file);
}
REPLACE_VOID(0x4315C0, 0, TreeOfWisdom_Leave, ecx)

// The box around the tree widens with its height.
bool TreeOfWisdom_HitTest(Challenge* challenge, int x, int y, Hit* hit) {
    const int height = HeightOf(*challenge->app);
    const Rect box = height <= 1 ? Rect{310, 275, 175, 175} : height < 7 ? Rect{290, 255, 205, 195} : height < 12 ? Rect{290, 215, 205, 225} : Rect{280, 155, 225, 305};
    const bool inside = x >= box.x && x < box.x + box.width && y >= box.y && y < box.y + box.height;
    hit->kind = inside ? kTreeHit : 0;
    hit->what = nullptr;
    return inside;
}
REPLACE(0x431770, 4, TreeOfWisdom_HitTest, eax, edi, s0, ebx)

void TreeOfWisdom_Feed(Challenge* challenge) {
    constexpr int kAnimationFood = 0x77, kSoundFood = 0x51, kPoured = 15;
    constexpr float kX = 340, kY = 300;
    GridItem* food = GridItemPool_Allocate(&challenge->board->gridItems);
    food->x = kX;
    food->y = kY;
    food->type = ItemKind::GardenTool;
    food->column = food->row = 0;
    food->drawOrder = 800000;
    Animation* animation = App_AddReanim(challenge->app, kX, kY, 0, kAnimationFood);
    animation->loop = 3;
    food->animation = animation->id;
    food->look = kPoured;
    PlaySound(challenge->app, kSoundFood);
    --challenge->app->player->treeFood;
    challenge->state = 0;
    Board_ClearPointer(challenge->board);
}
REPLACE_VOID(0x4310F0, 0, TreeOfWisdom_Feed, ebx)

void TreeOfWisdom_Click(Challenge* challenge, int x, int y) {
    Hit hit;
    Board_HitTest(challenge->board, x, y, &hit);
    if (hit.kind == kTreeHit && challenge->board->hand->holds == Holds::TreeFood) TreeOfWisdom_Feed(challenge);
    Board_ClearPointer(challenge->board);
}
REPLACE_VOID(0x431730, 0, TreeOfWisdom_Click, eax, edx, ecx)

void TreeOfWisdom_Grow(Challenge* challenge) {
    constexpr int kSoundGrows = 0x3F, kAchievementTree = 18, kLooksUpTo = 51;
    const int height = ++challenge->app->player->best[static_cast<int>(challenge->app->mode)];
    Text part;
    Text_Format(&part, names::partTreeAtHeight, height <= 1 ? 1 : height >= kLooksUpTo ? kLooksUpTo : height);
    Reanim_PlayAndStart(&AnimationOf(challenge->app, challenge->animation), CharactersOf(part), 3, 0, 8);
    PlaySound(challenge->app, kSoundGrows);
    if (height > 1) {
        challenge->state = kGrows;
        challenge->stateTime = 120;
    } else challenge->state = 0;
    if (height == 100) {
        const int which = kAchievementTree;
        const bool show = true;
        Achievements_Unlock(&which, challenge->app, &show);
    }
    String_Free(&part);
}
REPLACE_VOID(0x430F60, 0, TreeOfWisdom_Grow, esi)

void TreeOfWisdom_Update(Challenge* challenge) {
    constexpr int kLineAsksForFood = 500;
    for (GridItem& g : Each<GridItem>(challenge->board)) {
        if (g.type != ItemKind::GardenTool) continue;
        const Animation* food = FindAnimation(*challenge->app, g.animation);
        if (!food || food->loops <= 0) continue;
        TreeOfWisdom_Grow(challenge);
        GridItem_Remove(&g);
    }
    if (challenge->app->state == AppState::Playing && challenge->stateTime > 0) --challenge->stateTime;
    if (challenge->stateTime == 0) {
        if (challenge->state == kGrows) TreeOfWisdom_SayAfterGrowing(challenge);
        else if (challenge->state == kIsSilent) TreeOfWisdom_PickMessage(challenge);
        else if (IsOneOf(challenge->state, kSpeaks, kSpeaksOfHeight)) {
            if (challenge->line == kLineAsksForFood) TreeOfWisdom_NextMessage(challenge);
            else {
                challenge->state = kIsSilent;
                challenge->stateTime = RandomBelow(301) + 700;
            }
        }
    }
    for (int i = 0; i < 6; ++i) {
        Animation& cloud = AnimationOf(challenge->app, challenge->clouds[i]);
        int& wait = challenge->cloudWait[i];
        if (wait > 0) {
            if (--wait == 0) {
                cloud.loops = 0;
                cloud.at = 0;
                cloud.rate = 0.2f;
            }
        } else if (cloud.loops > 0) wait = RandomBelow(2001) + 2000;
        Reanim_Update(&cloud);
    }
}
REPLACE_VOID(0x431400, 0, TreeOfWisdom_Update, eax)
}  // namespace pvzre
