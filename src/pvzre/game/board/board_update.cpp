// What the board does at every update, besides its waves (re/board.md, re/board_life.md, re/levels.md, re/level_end.md).
#include <cstdlib>

#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/widgets/widget_records.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
Zombie* Board_FindBoss(Board* board);
bool Board_MeterSections(Board* board);
bool Board_HoldsPacket(Board* board);
int Board_FogColumns(Board* board);
int Board_WaveHealth(Board* board, int wave);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
int Board_PlantingColumn(Board* board, PlantKind type, int x, int y);
int Board_RowUnderTool(Board* board, PlantKind type, int x, int y);
float Board_GroundHeight(Board* board, int row, float x);
PlantKind Board_PointerSeed(Board* board);
void LawnMower_Update(Mower* mower);
void Coin_Update(Coin* coin);
void SeedPacket_Update(Packet* packet);
bool Board_CanInteract(Board* board);
void Board_UpdateGridItems(Board* board);
void Board_UpdateFinish(Board* board);
void Board_UpdateFallingSun(Board* board);
void Board_UpdateWaves(Board* board);

namespace {
constexpr int kMeterFull = 150, kIceEdge = 27, kIceEnd = 800, kFlames = 12, kFlameAnimation = 34;
constexpr int kLongBlow = 2000;  // a fresh wind on the fog

// Shows a named part from its beginning.
void ShowPart(Animation& a, const char* part) {
    a.at = a.rate >= 0 ? 0 : 0.9999999f;
    a.lastTime = -1;
    Reanim_SetTrackRange(&a, part, &a.firstFrame, &a.frameCount);
}
int FogStep(const Board& board, int usual, int slow, int fast) { return board.fogBlownFor <= 0 ? usual : board.fogBlownFor < kLongBlow ? slow : fast; }
int Within(int value, int least, int most) { return value <= least ? least : value >= most ? most : value; }
}  // namespace

// The hand's picture follows the pointer.
void Pointer_Update(Hand* hand) {
    App& app = *hand->app;
    if ((app.state != AppState::Playing && !IsOneOf(hand->board->intro->board->lesson, Lesson::TakeShovel, Lesson::ShovelTaken, Lesson::DigOn)) || !app.windows->mouseInside) {
        hand->visible = false;
        return;
    }
    if (Animation* a = FindAnimation(app, hand->animation)) Reanim_Update(a);
    hand->visible = true;
    hand->x = hand->app->windows->mouseX - 25;
    hand->y = hand->app->windows->mouseY - 35;
}
REPLACE_VOID(0x43CA70, 0, Pointer_Update, esi)

// The square where the plant in the hand would stand.
void Board_UpdateHeldPacketGlow(Glow* glow) {
    App& app = *glow->app;
    glow->visible = false;
    if (app.state != AppState::Playing || !app.windows->mouseInside) return;
    Board* board = glow->board;
    const PlantKind type = Board_PointerSeed(board);
    const int x = app.windows->mouseX, y = app.windows->mouseY;
    glow->column = Board_PlantingColumn(board, type, x, y);
    glow->row = Board_RowUnderTool(board, type, x, y);
    if (glow->column < 0 || glow->column >= 9 || glow->row < 0 || glow->row >= 6) return;
    const auto fits = [&] { return Board_CanPlantAt(board, glow->column, glow->row, type) == 0; };
    const bool shown = (Board_HoldsPacket(board) && fits()) || (board->hand->holds == Holds::Wheelbarrow && ZenGarden_InWheelbarrow(app.garden) && fits());
    if (!shown) return;
    glow->place.x = Board_ColumnToPixelX(board, glow->column, glow->row);
    glow->place.y = Board_ColumnToPixelY(board, glow->column, glow->row);
    glow->visible = true;
}
REPLACE_VOID(0x43D060, 0, Board_UpdateHeldPacketGlow, edi)

void Board_UpdateObjects(Board* board) {
    for (Plant& p : Each<Plant>(board)) Plant_Update(&p);
    for (Zombie& z : Each<Zombie>(board)) Zombie_Update(&z);
    for (Projectile& shot : Each<Projectile>(board)) Projectile_Update(&shot);
    for (Coin& c : Each<Coin>(board)) Coin_Update(&c);
    for (Mower& m : Each<Mower>(board)) LawnMower_Update(&m);
    Board_UpdateHeldPacketGlow(board->glow);
    Pointer_Update(board->hand);
    for (int i = 0; i < board->bank->count; ++i) SeedPacket_Update(&board->bank->packets[i]);
}
REPLACE_VOID(0x4165E0, 0, Board_UpdateObjects, ebx)

// The ice of the machines melts; sparkling marks its edge until then.
void Board_UpdateIceTrails(Board* board) {
    for (int row = 0; row < 6; ++row) {
        if (board->iceTime[row] == 0) continue;
        --board->iceTime[row];
        ParticlePools* pools = board->app->effects->particles;
        Particles* edge = pools->systems.Find(board->iceParticles[row]);
        if (board->iceTime[row] == 0) {
            board->iceFrom[row] = kIceEnd;
            if (edge) ParticleSystem_End(edge);
            continue;
        }
        const float x = static_cast<float>(board->iceFrom[row]), y = static_cast<float>(Board_ColumnToPixelY(board, 8, row));
        if (edge) ParticleSystem_SetPosition(edge, x, y);
        else {
            edge = Effects_AddParticles(pools, x, y, row * 10000 + 200003, kIceEdge);
            board->iceParticles[row] = edge->id;
        }
        const Colour faded = {255, 255, 255, Within(board->iceTime[row] * 255 / 10, 0, 255)};
        ParticleSystem_SetColour(edge, nullptr, &faded);
    }
}
REPLACE_VOID(0x4175F0, 4, Board_UpdateIceTrails, s0)

// How far the level has come: the boss's health, or the wave with the time and the health it has left. It moves on one by one.
void Board_UpdateMeter(Board* board) {
    if (IsBossLevel(*board->app)) {
        const Zombie* boss = Board_FindBoss(board);
        board->meter = boss && !boss->gone && !IsDying(*boss) ? (boss->fullHealth - boss->health) * kMeterFull / boss->fullHealth : kMeterFull;
        return;
    }
    const int started = board->wavesStarted;
    if (started == 0) return;
    if (board->flagRises > 0) --board->flagRises;
    const int perFlag = !IsFirstAdventure(*board->app) || board->waves >= 10 ? 10 : board->waves;
    const auto flagsWidth = [&](int waves) { return Board_MeterSections(board) ? waves / perFlag * 12 : 0; };
    const int length = kMeterFull - flagsWidth(board->waves), steps = board->waves - 1, oneWave = length / steps;
    const int flags = flagsWidth(started), from = (started - 1) * length / steps + flags, to = started * length / steps + flags;

    float part = static_cast<float>(static_cast<Real>(board->waveWait - board->nextWaveIn) / board->waveWait);
    if (board->hurryBelow != -1) {
        const int left = Board_WaveHealth(board, started - 1), range = board->waveHealth - board->hurryBelow <= 1 ? 1 : board->waveHealth - board->hurryBelow;
        const float beaten = static_cast<float>(static_cast<Real>(board->hurryBelow - left + range) / range);
        if (part < beaten) part = beaten;
    }
    const float moved = static_cast<float>(static_cast<Real>(to - from) * part);
    const int goal = Within(Whole(moved > 0 ? moved + 0.5_r : moved - 0.5_r) + from, 1, kMeterFull), missing = goal - board->meter;
    if ((missing > oneWave && board->counter % 5 == 0) || (missing > 0 && board->counter % 20 == 0)) ++board->meter;
}
REPLACE_VOID(0x417760, 0, Board_UpdateMeter, eax)

// A lamp keeps a circle of this many squares free.
void Board_ClearFogAround(Board* board, Plant* plant, int radius) {
    const int step = FogStep(*board, 6, 2, 40), first = Board_FogColumns(board);
    for (int column = plant->column - radius; column <= plant->column + radius; ++column) {
        const int shifted = column - (Whole(board->fogShift) + 50) / 100;
        for (int row = plant->row - radius; row <= plant->row + radius; ++row) {
            if (shifted < first || shifted >= 9 || row < 0 || row > 6) continue;
            const int dx = std::abs(column - plant->column), dy = std::abs(row - plant->row);
            if (radius == 4 ? dx > 3 || dy > 2 || dx + dy == 5 : dx + dy > radius) continue;
            int& fog = board->fog[shifted][row];
            fog = fog - step <= 0 ? 0 : fog - step;
        }
    }
}
REPLACE_VOID(0x41DCF0, 8, Board_ClearFogAround, s0, s1, ebx)

// The fog closes again everywhere, thinner at its edge, and the lamps push it back.
void Board_UpdateFogAll(Board* board) {
    const App& app = *board->app;
    if (IsStormLevel(app) || app.mode == Mode::StormyNight || board->scene != Scene::Fog) return;
    const int step = FogStep(*board, 3, 1, 20), first = Board_FogColumns(board);
    for (int column = first; column < 9; ++column) {
        for (int& fog : board->fog[column]) fog = fog + step < (column == first ? 200 : 255) ? fog + step : column == first ? 200 : 255;
    }
    for (Plant& p : Each<Plant>(board)) {
        const bool jumps = p.type == PlantKind::Squash && p.state >= PlantState::SquashFalls && p.state <= PlantState::SquashLies;
        if (jumps || p.flat || p.carried == 2 || p.gone) continue;
        if (p.type == PlantKind::Plantern) Board_ClearFogAround(board, &p, 4);
        else if (p.type == PlantKind::Torchwood) Board_ClearFogAround(board, &p, 1);
    }
}
REPLACE_VOID(0x41DE90, 4, Board_UpdateFogAll, s0)

// Flames along a whole row.
void Board_BurnRow(Board* board, int row) {
    for (int i = 0; i < kFlames; ++i) {
        std::uint32_t& flame = board->flames[row][i];
        if (Animation* old = FindAnimation(*board->app, flame)) Reanim_Free(old);
        const float x = static_cast<float>(i * 750.0_r / 11.0_r + 10.0_r), y = static_cast<float>(Board_GroundHeight(board, row, static_cast<float>(x + 10.0_r)) - 10.0_r);
        Animation* a = App_AddReanim(board->app, x, y, row * 10000 + 307001, kFlameAnimation);
        ShowPart(*a, g_partFlame);
        a->loop = 1;
        const float faster = static_cast<float>(RandomFloatBelow(1.3f - 0.7f) + 0.699999988079071);
        a->rate *= faster;
        const float size = static_cast<float>(RandomFloatBelow(0.20000005f) + 0.8999999761581421);
        a->scaleX = RandomBelow(2) == 0 ? -size : size;
        a->scaleY = 1;
        flame = a->id;
    }
    board->flamesLeft = 100;
}
REPLACE_VOID(0x421000, 4, Board_BurnRow, ebx, s0)

// They go out one after the other, from the left.
void Board_UpdateFwoosh(Board* board) {
    if (board->flamesLeft == 0) return;
    --board->flamesLeft;
    const int out = kFlames - Curve_WholeNumber(50, 0, board->flamesLeft, kFlames, 0, 1);
    for (auto& row : board->flames) {
        for (int i = 0; i < out; ++i) {
            if (Animation* a = FindAnimation(*board->app, row[i])) {
                ShowPart(*a, g_partFlameEnds);
                a->rate = 15;
                a->loop = 4;
            }
            row[i] = 0;
        }
    }
}
REPLACE_VOID(0x4211F0, 0, Board_UpdateFwoosh, ebx)

namespace {
// The fog comes from the right at the start, and again after it was blown away.
void MoveFog(Board& board) {
    const App& app = *board.app;
    if (IsStormLevel(app) || app.mode == Mode::StormyNight || board.scene != Scene::Fog || board.fogBlownFor <= 0) return;
    const float away = static_cast<float>(1065.0_r - Board_FogColumns(&board) * 80.0_r);
    if (app.state == AppState::Intro) {
        const float part = static_cast<float>((board.fogBlownFor - 200) / -200.0);
        if (part <= 0) board.fogShift = away;
        else if (part >= 1) board.fogShift = 0;
        else {
            const float slower = static_cast<float>(part * 2.0_r - static_cast<Real>(part) * part);
            board.fogShift = static_cast<float>((0.0_r - away) * slower + away);
        }
    } else if (board.fogBlownFor < kLongBlow) board.fogShift = Curve_BetweenTimes(kLongBlow, 0, board.fogBlownFor, away, 0, 3);
    else if (board.fogShift < away) {
        const int now = Whole(board.fogShift * 1.100000023841858_r);
        board.fogShift = Curve_BetweenTimes(-5, Whole(away), now, 0, away, 1);
    }
}

// The first two levels teach how to play.
void StartLesson(Board& board) {
    if (!IsFirstAdventure(*board.app)) return;
    if (board.level == 1) return Tutorial_SetState(&board, Lesson::TakePacket);
    if (board.level != 2) return;
    Tutorial_SetState(&board, Lesson::Flowers);
    Text text;
    String_FromC(&text, g_textMoreFlowers);
    Message_Show(board.message, &text, 3);
    board.advice = -1;
    String_Free(&text);
    board.lessonTime = 500;
}
}  // namespace

// All that stops while the plants are chosen, but the objects.
void Board_UpdateLevel(Board* board) {
    Board_UpdateObjects(board);
    MoveFog(*board);
    if (board->app->state != AppState::Playing) {
        const Intro& intro = *board->intro;
        if (!IsOneOf(intro.app->mode, Mode::Advert, Mode::Credits) || intro.done) return;
    }
    ++board->counter;
    Board_UpdateFallingSun(board);
    Board_UpdateWaves(board);
    Board_UpdateIceTrails(board);
    if (board->poolFrozen > 0 && --board->poolFrozen == 0) {
        if (Particles* sparkle = board->app->effects->particles->systems.Find(board->poolSparkle)) sparkle->hidden = false;
    }
    if (board->fogBlownFor > 0) --board->fogBlownFor;
    if (board->counter == 1) StartLesson(*board);
    Board_UpdateMeter(board);
}
REPLACE_VOID(0x418D70, 0, Board_UpdateLevel, ecx)

namespace {
constexpr int kPoolSparkle = 34;

void UpdateButtons(Board& board) {
    const bool disabled = !Board_CanInteract(&board) || board.startButtonPressed;
    if (!board.menuButton->hidden) board.menuButton->disabled = disabled;
    Button_UpdateMouse(board.menuButton);
    if (!board.startButton) return;
    board.startButton->disabled = disabled;
    Button_UpdateMouse(board.startButton);
}

// A heavy step makes everything shake.
void Shake(Board& board) {
    if (board.shakeTime <= 0) return;
    if (--board.shakeTime == 0) {
        board.place.x = board.place.y = 0;
        return;
    }
    if (RandomBelow(2) == 0) board.shakeX = -board.shakeX;
    board.place.x = Curve_WholeNumber(12, 0, board.shakeTime, 0, board.shakeX, 9);
    board.place.y = Curve_WholeNumber(12, 0, board.shakeTime, 0, board.shakeY, 9);
}

void UpdatePool(Board& board) {
    App& app = *board.app;
    if (IsOneOf(board.scene, Scene::Pool, Scene::Fog) && board.poolFrozen == 0 && app.state != AppState::Lost && !Intro_IsNextRound(board.intro)) ++app.poolSurface->counter;
    if (board.scene == Scene::Pool && board.poolSparkle == 0 && board.drawCount > 0) board.poolSparkle = App_AddParticles(&app, 450, 295, 220000, kPoolSparkle)->id;
}
}  // namespace

// Against its name: puts the open dialogs before everything else, one after the other.
void Board_ApplyCheatLooks(Board* board) {
    if (board->manager) CallVirtual(board->manager, &ContainerTable::MarkAllDirty);
    for (const auto* node = board->app->dialogRing.end->next; node != board->app->dialogRing.end; node = node->next) {
        CallVirtual(board->manager, &ContainerTable::BringToFront, node->value);
        CallVirtual(node->value, &ContainerTable::MarkDirty);
    }
}
REPLACE_VOID(0x4194D0, 0, Board_ApplyCheatLooks, ebx)

// Once every hundredth of a second.
void Board_Update(Board* board) {
    App& app = *board->app;
    Widget_Update(board);
    CallVirtual(board, &ContainerTable::MarkDirty);
    Intro_Update(board->intro);
    Board_UpdateMouse(board);
    if (app.mode == Mode::Garden) ZenGarden_Update(app.garden);
    if (IsVaseLevel(app) && board->nextRoundIn > 0 && app.neighbour != 0) CrazyDave_Update(&app);
    if (board->paused) {
        Challenge_Update(board->challenge);
        board->glow->visible = false;
        board->hand->visible = false;
        return;
    }
    UpdateButtons(*board);
    Effects_Update(app.effects);
    Message_Update(board->message);
    Tutorial_Update(board);
    if (board->cannonAimTime > 0) --board->cannonAimTime;
    if (board->sunBlinks > 0) --board->sunBlinks;
    Shake(*board);
    if (board->moneyShown > 0 && CallVirtual(&app, &ProgramTable::GetDialog, 50) == nullptr) --board->moneyShown;
    Board_ApplyCheatLooks(board);
    if (board->frozenFor > 0) return;
    ++board->animationCounter;
    UpdatePool(*board);
    Board_UpdateGridItems(board);
    Board_UpdateFwoosh(board);
    Board_UpdateLevel(board);
    Board_UpdateFogAll(board);
    Challenge_Update(board->challenge);
    Board_UpdateFinish(board);
    board->pointerX = app.windows->mouseX;
    board->pointerY = app.windows->mouseY;
}
REPLACE_VOID(0x419190, 0, Board_Update, ecx)
}  // namespace pvzre
