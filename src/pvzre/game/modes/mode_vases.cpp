// Vases (modes 51 to 60, level 35): placing, opening, the talk between the rounds (re/puzzle_rules.md, re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);
void Challenge_RoundPresent(Challenge* challenge, int column, int row);

namespace {
constexpr int kHammerFalls = 9, kHammer = 0x61;
enum Look { kPlain = 3, kWithLeaf = 4, kOther = 5 };
enum Inside { kPlant = 1, kZombie = 2, kSun = 3 };
enum Advice { kAdviceUseHammer = 0x2D, kAdviceShovel = 0x2E };
constexpr int kSoundBreaks = 0x23, kSoundSwing = 0x2F, kSoundPlanted = 7;
}  // namespace

// Level 35 has three rounds, the last of modes 51 to 60 no end, the others one.
bool VaseBreaker_LastRound(Board* board) {
    const App& app = *board->app;
    if (!IsVaseLevel(app)) return false;
    return app.mode == Mode::Adventure ? board->challenge->rounds == 2 : app.mode != Mode::VaseLast;
}
REPLACE(0x416DC0, 0, VaseBreaker_LastRound, edx)

bool VaseBreaker_AllDone(Challenge* challenge) {
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == ItemKind::Vase) return false;
    return !Board_EnemyWithHeadLeft(challenge->board);
}
REPLACE(0x42D2E0, 0, VaseBreaker_AllDone, edi)

void VaseBreaker_OpenVase(Challenge* challenge, GridItem* vase) {
    Board* board = challenge->board;
    int x = Board_ColumnToPixelX(board, vase->column, vase->row);
    const int y = Board_ColumnToPixelY(board, vase->column, vase->row);
    if (vase->inside == kPlant) {
        Coin* packet = Board_AddCoin(board, x + 20, y, CoinKind::LyingPacket, 2);
        packet->plant = vase->plantInside;
    } else if (vase->inside == kZombie) {
        Board_AddZombie(board, vase->zombieInside, vase->row, 0)->x = static_cast<float>(x);
    } else if (vase->inside == kSun) {
        for (int left = vase->sunInside; left > 0; --left, x += 15) Board_AddCoin(challenge->board, x, y, CoinKind::Sun, 2);
    }
    GridItem_Remove(vase);
    if (challenge->board->advice == kAdviceShovel) ShowAdviceOnce(challenge->board, kAdviceUseHammer, names::vasesUseHammer);
    if (VaseBreaker_AllDone(challenge)) {
        if (IsVaseLevel(*challenge->app) && !VaseBreaker_LastRound(challenge->board)) Challenge_RoundPresent(challenge, vase->column, vase->row);
        else Challenge_PuzzleDone(challenge, vase->column, vase->row);
    }
    PlaySample(challenge->app, g_soundBonk);
    PlaySound(challenge->app, kSoundBreaks);
    const int pieces = vase->look == kWithLeaf ? 0x5A : vase->look == kOther ? 0x5B : 0x59;
    AddParticles(challenge->app, static_cast<float>(x + 20), static_cast<float>(y), 200000, pieces);
}
REPLACE_VOID(0x42D6B0, 8, VaseBreaker_OpenVase, s0, s1)

// The hammer comes down first; the vase opens at the end of its animation.
void VaseBreaker_ClickVase(Challenge* challenge, GridItem* vase) {
    challenge->column = vase->column;
    challenge->row = vase->row;
    const int x = Board_ColumnToPixelX(challenge->board, vase->column, vase->row), y = Board_ColumnToPixelY(challenge->board, vase->column, vase->row);
    Animation* hammer = App_AddReanim(challenge->app, static_cast<float>(x), static_cast<float>(y), 400000, kHammer);
    Reanim_PlayAndStart(hammer, names::partOpenVase, 3, 0, 40);
    challenge->animation = hammer->id;
    challenge->state = kHammerFalls;
    PlaySound(challenge->app, kSoundSwing);
}
REPLACE_VOID(0x42D3A0, 4, VaseBreaker_ClickVase, s0, eax)

void VaseBreaker_UpdateHammer(Challenge* challenge) {
    if (challenge->state != kHammerFalls) return;
    Animation& hammer = AnimationOf(challenge->app, challenge->animation);
    if (hammer.loops <= 0) return;
    if (GridItem* vase = Board_GridItemAt(challenge->board, ItemKind::Vase, challenge->column, challenge->row)) VaseBreaker_OpenVase(challenge, vase);
    challenge->column = challenge->row = 0;
    Reanim_Free(&hammer);
    challenge->animation = 0;
    challenge->state = 0;
}
REPLACE_VOID(0x42D330, 0, VaseBreaker_UpdateHammer, esi)

// An explosion opens the vases within one square.
void VaseBreaker_OpenNearby(Challenge* challenge, int x, int y) {
    const int column = Board_PixelToColumn(challenge->board, x, y), row = Board_PixelToRow(challenge->board, x, y);
    for (GridItem& g : Each<GridItem>(challenge->board))
        if (g.type == ItemKind::Vase && g.column >= column - 1 && g.column <= column + 1 && g.row >= row - 1 && g.row <= row + 1) VaseBreaker_OpenVase(challenge, &g);
}
REPLACE_VOID(0x42D9A0, 4, VaseBreaker_OpenNearby, s0, ecx, eax)

// This many vases of a kind on squares drawn from the list; a square is used once.
void Challenge_PlaceVase(Challenge* challenge, int count, ZombieKind zombie, PlantKind plant, WeightedSquare* squares, int inside, int squareCount) {
    for (; count > 0; --count) {
        WeightedSquare* square = WeightedPick_Grid(squares, squareCount);
        square->weight = 0;
        GridItem* vase = GridItemPool_Allocate(&challenge->board->gridItems);
        vase->type = ItemKind::Vase;
        vase->look = kPlain;
        vase->column = square->column;
        vase->row = square->row;
        vase->drawOrder = OrderInRow(square->row, 302000);
        vase->plantInside = plant;
        vase->zombieInside = zombie;
        vase->inside = inside;
        if (inside == kSun) vase->sunInside = RandomBelow(3) + 1;
    }
}
REPLACE_VOID(0x42BFF0, 20, Challenge_PlaceVase, s0, eax, s2, s3, s4, s1, ecx)

// So many of the vases with plants show it by a leaf.
void Challenge_MarkPlantVases(Challenge* challenge, int count) {
    Weighted vases[54];
    int found = 0;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.look == kPlain && g.inside == kPlant) vases[found++] = {reinterpret_cast<std::uintptr_t>(&g), 1};
    if (count > found) count = found;
    for (; count > 0; --count) {
        Weighted* drawn = WeightedPick(vases, found);
        drawn->weight = 0;
        reinterpret_cast<GridItem*>(drawn->value)->look = kWithLeaf;
    }
}
REPLACE_VOID(0x42C090, 4, Challenge_MarkPlantVases, s0, eax)

// The neighbour's lines between the rounds; with two of them he puts down the next vases.
void VaseBreaker_TalkBetweenRounds(Challenge* challenge) {
    App* app = challenge->board->app;
    if (!IsVaseLevel(*app) || challenge->board->nextRoundIn <= 0 || !app->neighbour || challenge->app->neighbourLine == -1) return;
    if (!CrazyDave_NextLine(challenge->app)) { CrazyDave_Leave(challenge->app); return; }
    if (!IsOneOf(challenge->app->neighbourLine, 2702, 2801)) return;
    Challenge_PlaceVases(challenge);
    PlaySound(challenge->app, kSoundPlanted);
    Board_PlaceRake(challenge->board);
}
REPLACE_VOID(0x425950, 0, VaseBreaker_TalkBetweenRounds, eax)

void VaseBreaker_ShowShovelAdvice(Challenge* challenge) {
    if (challenge->app->mode == Mode::Adventure) ShowAdviceOnce(challenge->board, kAdviceShovel, names::vasesShovel, kLastingAdviceStyle);
}
REPLACE_VOID(0x42D150, 0, VaseBreaker_ShowShovelAdvice, ecx)
}  // namespace pvzre
