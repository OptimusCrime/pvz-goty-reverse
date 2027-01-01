// The mowers at the left edge: lawn mowers, pool cleaners, roof cleaners; and the rake (re/pickups.md, re/objects_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasRoof(Board* board);
bool Board_IsEnding(Board* board);
bool Board_CanHaveGraves(Board* board);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
float Board_GroundHeight(Board* board, int row, float x);
Mower* LawnMowerPool_Allocate(Pool<Mower>* pool);
GridItem* GridItemPool_Allocate(Pool<GridItem>* pool);
void LawnMower_ShowTricked(Mower* mower);

namespace {
enum MowerKind : int { kLawn = 0, kPool = 1, kRoof = 2 };
enum MowerState : int { kComing = 0, kWaiting = 1, kRolling = 2, kCrushed = 3 };
enum PoolState : int { kOnLand = 0, kGoingUnder = 1, kUnderWater = 2, kComingUp = 3 };
constexpr int kAnimations[] = {8, 88, 89}, kSplash = 32, kDrops = 22, kRakeAnimation = 112;
constexpr float kStartX = -160;

Animation& AnimationOf(const Mower& m) { return m.app->effects->animations->block[m.animation & 0xFFFF]; }

// Shows a named part from its beginning.
void ShowPart(Animation& a, const char* part) {
    a.at = a.rate >= 0 ? 0 : 0.9999999f;
    a.lastTime = -1;
    Reanim_SetTrackRange(&a, part, &a.firstFrame, &a.frameCount);
}

void Splash(Mower& m, Real dropsX, Real dropsY) {
    Animation* splash = App_AddReanim(m.app, m.x, static_cast<float>(m.y + 25.0), m.order + 1, kSplash);
    splash->scaleX = 1.2f;
    splash->scaleY = 0.8f;
    Effects_AddParticles(m.app->effects->particles, static_cast<float>(m.x + dropsX), static_cast<float>(m.y + dropsY), m.order + 1, kDrops);
}
}  // namespace

void LawnMower_ShowTricked(Mower* mower) { ShowPart(AnimationOf(*mower), g_partMowerTricked); }
REPLACE_VOID(0x45F170, 0, LawnMower_ShowTricked, eax)

void LawnMower_Initialise(Mower* mower, int row) {
    App* app = g_newRecordsApp;
    Board* board = app->board;
    mower->app = app;
    mower->board = board;
    mower->x = kStartX;
    mower->order = row * 10000 + 306000;
    mower->row = row;
    mower->y = static_cast<float>(Board_GroundHeight(board, row, -120) + 23.0);
    mower->state = kWaiting;
    mower->gone = false;
    mower->visible = true;
    mower->slowTime = mower->comingTime = mower->flatTime = 0;
    mower->lastPortal = -1;
    mower->kind = Board_HasRoof(board) ? kRoof : board->rowKinds[row] == RowKind::Water && app->player->waterMowers != 0 ? kPool : kLawn;

    Animation* a = App_AddReanim(app, 0, 18, mower->order, kAnimations[mower->kind]);
    a->rate = 0;
    a->loop = 0;
    a->scaleX = a->scaleY = 0.85f;
    a->hanging = true;
    mower->animation = a->id;
    if (mower->kind == kLawn) ShowPart(*a, g_partMowerNormal);
    else if (mower->kind == kPool) {
        a->scaleX = a->scaleY = 0.8f;
        Reanim_SetPart(a, g_partMowerLand);
        for (int i = 0; i < a->data->trackCount; ++i) a->tracks[i].vanishes = false;
    }
    if (board->trickedOut && mower->kind == kLawn) LawnMower_ShowTricked(mower);
}
REPLACE_VOID(0x45E220, 4, LawnMower_Initialise, s0, eax)

// At the start of a level: one for each row in use, outside the picture still. On the roof only when bought.
void Board_PlaceLawnMowers(Board* board) {
    const App& app = *board->app;
    const bool none = IsMatchThree(app.mode) || IsOneOf(app.mode, Mode::Garden, Mode::Tree, Mode::LastStand, Mode::Aquarium) || IsVaseLevel(app) || (app.board && app.mode == Mode::HiddenAnimals) ||
                      IsZombiePuzzle(app) || (Board_HasRoof(board) && app.player->roofMowers == 0);
    for (int row = 0; row < 6; ++row) {
        const bool always = (app.mode == Mode::Bobsled && row <= 4) || (app.mode == Mode::Adventure && board->level == 35);
        if (!always && (none || board->rowKinds[row] == RowKind::Bare)) continue;
        Mower* mower = LawnMowerPool_Allocate(&board->mowers);
        LawnMower_Initialise(mower, row);
        mower->visible = false;
    }
}
REPLACE_VOID(0x40F0C0, 4, Board_PlaceLawnMowers, s0)

// A giant or a machine drives over it.
void LawnMower_Crush(Mower* mower) {
    Animation& a = AnimationOf(*mower);
    a.scaleX = 0.85f;
    a.scaleY = 0.22f;
    a.moveX = -11;
    a.moveY = 65;
    mower->state = kCrushed;
    mower->flatTime = 500;
    PlayGroup(*mower->app, 21);
}
REPLACE_VOID(0x45F0C0, 0, LawnMower_Crush, ecx)

// Its place is taken by one in reserve, if there is any.
void LawnMower_Remove(Mower* mower) {
    mower->gone = true;
    if (Animation* a = FindAnimation(*mower->app, mower->animation)) Reanim_Free(a);
    Board* board = mower->board;
    if (board->spareMowers <= 0 || Board_IsEnding(board)) return;
    Mower* next = LawnMowerPool_Allocate(&board->mowers);
    LawnMower_Initialise(next, mower->row);
    next->state = kComing;
    --mower->board->spareMowers;
}
REPLACE_VOID(0x45EF20, 0, LawnMower_Remove, eax)

void LawnMower_Start(Mower* mower) {
    if (mower->state == kRolling) return;
    const bool pool = mower->kind == kPool;
    AnimationOf(*mower).rate = pool ? 35.0f : 70.0f;
    PlayGroup(*mower->app, pool ? 36 : 2);
    Board* board = mower->board;
    board->rowLast[mower->row] = board->wavesStarted;
    ++board->mowersUsed;
    mower->state = kRolling;
}
REPLACE_VOID(0x45EFB0, 0, LawnMower_Start, esi)

// The pool cleaner swallows them, the others leave parts.
void LawnMower_HitZombie(Mower* mower, Zombie* zombie) {
    if (mower->state == kWaiting) {
        LawnMower_Start(mower);
        mower->slowTime = 25;
    } else if (mower->state == kRolling) mower->slowTime = 50;
    if (mower->kind != kPool) {
        PlayGroup(*mower->app, 1);
        return Zombie_MowDown(zombie);
    }
    PlayGroup(*mower->app, 64);
    Animation& a = AnimationOf(*mower);
    Reanim_PlayTrack(&a, 10);
    a.rate = 35;
    a.loop = 3;
    a.loops = 0;
    ShowPart(a, mower->poolState == kUnderWater ? g_partMowerSucksWater : g_partMowerSucks);
    Zombie_Remove(zombie);
    Zombie_DropLoot(zombie);
}
REPLACE_VOID(0x45E750, 4, LawnMower_HitZombie, eax, s0)

// The pool cleaner dives where the water begins and comes up again at its end.
void LawnMower_UpdatePool(Mower* mower) {
    Animation& a = AnimationOf(*mower);
    const bool inWater = mower->x > 26 && mower->x < 660;
    if (inWater && mower->poolState == kOnLand) {
        Splash(*mower, 50, 42);
        PlayGroup(*mower->app, 19);
        mower->poolState = kGoingUnder;
    } else if (mower->poolState == kGoingUnder) {
        mower->height = static_cast<float>(mower->height - 2.0);
        if (mower->height <= -28) {
            mower->poolState = kUnderWater;
            mower->height = 0;
            a.loop = a.loops = 0;
            ShowPart(a, g_partMowerWater);
        }
    } else if (mower->poolState == kUnderWater) {
        if (!inWater) {
            mower->height = -28;
            mower->poolState = kComingUp;
            Splash(*mower, 50, 42);
            PlayGroup(*mower->app, 52);
            Reanim_PlayAndStart(&a, g_partMowerLand, 0, 0, 0);
        }
    } else if (mower->poolState == kComingUp) {
        mower->height = static_cast<float>(mower->height + 2.0);
        if (mower->height >= 0) {
            mower->height = 0;
            mower->poolState = kOnLand;
        }
    }
    if (mower->poolState == kUnderWater && a.loop == 3 && a.loops > 0) Reanim_PlayAndStart(&a, g_partMowerWater, 0, 10, 35);  // it has swallowed
}
REPLACE_VOID(0x45E400, 0, LawnMower_UpdatePool, edi)

namespace {
void ComeIn(Mower& m) {
    ++m.comingTime;
    const float part = static_cast<float>(m.comingTime / 100.0);
    if (part <= 0) m.x = kStartX;
    else if (part >= 1) m.x = -21;
    else m.x = static_cast<float>(Curve_SCurve(Curve_SCurve(part)) * 139.0_r - 160.0_r);
    if (m.comingTime == 100) m.state = kWaiting;
}

void LookForEnemies(Mower& m) {
    const int left = Whole(m.x), right = left + 50;
    for (Zombie& z : Each<Zombie>(m.board)) {
        if (z.type == ZombieKind::Boss || z.row != m.row || z.state == ZombieState::Mown || Zombie_IsPulledUnder(&z) || !Zombie_CanBeTarget(&z, 0x7F)) continue;
        Rect box;
        Zombie_HitBox(&box, &z);
        if (Overlap(left, right, box.x, box.x + box.width) <= (z.type == ZombieKind::Balloon ? 20 : 0)) continue;
        if (m.state == kWaiting && (z.type == ZombieKind::Bungee || !z.hasHead)) continue;  // these do not set it off
        LawnMower_HitZombie(&m, &z);
    }
}

void Roll(Mower& m) {
    float speed = m.kind == kPool ? 2.5f : 3.33f;
    if (m.slowTime > 0) {
        --m.slowTime;
        speed = Curve_BetweenTimes(50, 0, m.slowTime, speed, 1, 11);
    }
    m.x = speed + m.x;
    m.y = static_cast<float>(Board_GroundHeight(m.board, m.row, static_cast<float>(m.x + 40.0)) + 23.0);
    if (m.kind == kPool) LawnMower_UpdatePool(&m);
    if (m.kind == kLawn && m.board->rowKinds[m.row] == RowKind::Water && m.x > 50) {  // not made for water
        Splash(m, 50, 67);
        PlaySample(m.app, g_soundMowerSinks);
        Sound_Release(m.app->sounds, 2);
        LawnMower_Remove(&m);
    }
    if (m.x > 800) LawnMower_Remove(&m);
    Reanim_Update(&AnimationOf(m));
}
}  // namespace

void LawnMower_Update(Mower* mower) {
    if (mower->state == kCrushed) {
        if (--mower->flatTime <= 0) LawnMower_Remove(mower);
        return;
    }
    if (mower->state == kComing) return ComeIn(*mower);
    if (mower->app->state != AppState::Playing) {
        const Intro& intro = *mower->board->intro;
        if (!IsOneOf(intro.app->mode, Mode::Advert, Mode::Credits) || intro.done) return;
    }
    LookForEnemies(*mower);
    if (IsOneOf(mower->state, kRolling, kCrushed)) Roll(*mower);
}
REPLACE_VOID(0x45E8F0, 4, LawnMower_Update, s0)

// The rake from the shop: one use per level, on the lawn or in front of the vases.
void Board_PlaceRake(Board* board) {
    App& app = *board->app;
    int& rakes = app.player->bought[wares::kRake];
    if (rakes == 0) return;
    int column = 7;
    if (IsVaseLevel(app)) {
        for (GridItem& vase : Each<GridItem>(board)) if (vase.type == ItemKind::Vase && vase.column <= column && vase.column > 0) column = vase.column - 1;
    } else if (!Board_CanHaveGraves(board) || IsMatchThree(app.mode) || app.mode == Mode::IceAge) return;
    Weighted rows[5];
    int count = 0;
    for (int row = 0; row < 5; ++row) if (board->rowKinds[row] == RowKind::Lawn) rows[count++] = {static_cast<std::uintptr_t>(row), 1};
    if (count == 0) return;
    const int row = static_cast<int>(WeightedPick(rows, count)->value);
    --rakes;
    GridItem* rake = GridItemPool_Allocate(&board->gridItems);
    rake->type = ItemKind::Rake;
    rake->column = column;
    rake->row = row;
    rake->x = static_cast<float>(Board_ColumnToPixelX(board, column, row));
    rake->drawOrder = row * 10000 + 301009;
    rake->y = static_cast<float>(Board_ColumnToPixelY(board, column, row));
    Animation* a = App_AddReanim(board->app, static_cast<float>(rake->x + 20.0), rake->y, 0, kRakeAnimation);
    a->rate = 0;
    a->loop = 3;
    a->hanging = true;
    rake->animation = a->id;
    rake->look = 26;
}
REPLACE_VOID(0x40EE20, 0, Board_PlaceRake, eax)
}  // namespace pvzre
