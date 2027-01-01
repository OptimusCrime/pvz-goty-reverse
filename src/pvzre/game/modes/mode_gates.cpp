// The gates of mode 26: two pairs of grid items (re/minigames.md).
#include <cstdlib>

#include "game/modes/mode_shared.h"

namespace pvzre {
void Portal_MakeOne(GridItem* gate);

namespace {
constexpr int kFading = 2;  // look of a gate that is about to go
bool IsOpenGate(const GridItem& g) { return g.look != kFading && (g.type == ItemKind::RoundGate || g.type == ItemKind::SquareGate); }
void NewGate(Board* board, const ItemKind& type, int column, int row) {
    GridItem* gate = GridItemPool_Allocate(&board->gridItems);
    gate->type = type;
    gate->column = column;
    gate->row = row;
    gate->drawOrder = OrderInRow(row, 307000);
    Portal_MakeOne(gate);
}
}  // namespace

GridItem* Portal_Partner(Challenge* challenge, GridItem* gate) {
    for (GridItem& g : Each<GridItem>(challenge->board)) if (&g != gate && g.type == gate->type) return &g;
    return nullptr;
}
REPLACE(0x42AEC0, 0, Portal_Partner, ebx, edi)

GridItem* Portal_AtSquare(Challenge* challenge, int column, int row) {
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.column == column && g.row == row && IsOpenGate(g)) return &g;
    return nullptr;
}
REPLACE(0x42AF10, 4, Portal_AtSquare, s0, ebx, edi)

GridItem* Portal_NextToLeft(Challenge* challenge, int column, int row) {
    GridItem* next = nullptr;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (IsOpenGate(g) && g.column < column && g.row == row && (!next || next->column <= g.column)) next = &g;
    return next;
}
REPLACE(0x42B330, 8, Portal_NextToLeft, s0, ebx, s1)

GridItem* Portal_NextToRight(Challenge* challenge, int column, int row) {
    GridItem* next = nullptr;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (IsOpenGate(g) && g.column > column && g.row == row && (!next || next->column >= g.column)) next = &g;
    return next;
}
REPLACE(0x42B430, 8, Portal_NextToRight, s0, ebx, s1)

// How many columns a zombie walks from the right edge to the house in this row, through all gates; 40 or a little more if it goes round for ever.
int Portal_WayLength(Challenge* challenge, int row) {
    int column = 10, length = 0;
    while (length < 40) {
        const GridItem* gate = Portal_NextToLeft(challenge, column, row);
        if (!gate) return length + column;
        const GridItem* out = Portal_Partner(challenge, const_cast<GridItem*>(gate));
        length += column - gate->column;
        column = out->column;
        row = out->row;
    }
    return length;
}
REPLACE(0x42B3A0, 4, Portal_WayLength, s0, eax)

// How likely a zombie starts in this row.
float Portal_RowWeight(Challenge* challenge, int row) {
    if (Portal_WayLength(challenge, row) < 5) return 0.01f;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (IsOpenGate(g) && g.row == row) return 1.0f;
    return 0.2f;
}
REPLACE_VOID(0x42B2C0, 0, Portal_RowWeight, ebx, edi)

// Would a straight shot of this plant reach the zombie, through up to two gates?
bool Portal_TargetInReach(Challenge* challenge, Plant* plant, Zombie* zombie) {
    constexpr int kColumnWidth = 80, kRightEdge = 800, kStretches = 3;
    int column = plant->column, row = plant->row;
    for (int stretch = 0; stretch < kStretches; ++stretch) {
        GridItem* gate = Portal_NextToRight(challenge, column, row);
        const int end = gate ? gate->column * kColumnWidth : kRightEdge;
        if (row == zombie->row && zombie->place.x > column * kColumnWidth && zombie->place.x < end) return true;
        const GridItem* out = gate ? Portal_Partner(challenge, gate) : nullptr;
        if (!out) return false;
        column = out->column;
        row = out->row;
    }
    return false;
}
REPLACE(0x42B4A0, 8, Portal_TargetInReach, s0, eax, s1)

// Opens a gate where it stands now.
void Portal_MakeOne(GridItem* gate) {
    constexpr int kRound = 0x66, kSquare = 0x67, kSoundOpens = 0x52;
    float x = static_cast<float>(gate->column * 80.0_r - 6.0_r), y = static_cast<float>(Board_ColumnToPixelY(gate->board, 0, gate->row) - 65.0_r);
    Animation* animation = FindAnimation(*gate->app, gate->animation);
    if (animation) {
        animation->moveX = x;
        animation->moveY = y;
    } else {
        int kind = kRound;
        if (gate->type == ItemKind::SquareGate) {
            kind = kSquare;
            y = static_cast<float>(y + 25.0);
            x = static_cast<float>(x - 4.0);
        }
        animation = App_AddReanim(gate->app, x, y, 0, kind);
        animation->hanging = true;
        gate->animation = animation->id;
    }
    if (Particles* closing = gate->app->effects->particles->systems.Find(gate->particles)) {
        ParticleSystem_End(closing);
        gate->particles = 0;
    }
    Reanim_PlayAndStart(animation, names::partGateOpens, 3, 0, 12);
    PlaySound(gate->app, kSoundOpens);
}
REPLACE_VOID(0x452DA0, 0, Portal_MakeOne, eax)

void Portal_StartLevel(Challenge* challenge) {
    static constexpr struct { ItemKind type; int column, row; } kGates[] = {{ItemKind::SquareGate, 2, 0}, {ItemKind::SquareGate, 9, 1}, {ItemKind::RoundGate, 9, 3}, {ItemKind::RoundGate, 2, 4}};
    challenge->stateTime = 9000;
    for (const auto& g : kGates) NewGate(challenge->board, g.type, g.column, g.row);
    constexpr int kFirstWave = 200;
    challenge->board->nextWaveIn = challenge->board->waveWait = kFirstWave;
    challenge->beltTime = kFirstWave;
}
REPLACE_VOID(0x42AAC0, 0, Portal_StartLevel, edi)

// One of the gates goes and opens again in a row without its pair.
void Portal_Place(Challenge* challenge) {
    Weighted gates[64];
    int count = 0;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (IsOpenGate(g)) gates[count++] = {reinterpret_cast<std::uintptr_t>(&g), 1};
    GridItem* old = reinterpret_cast<GridItem*>(WeightedPick(gates, count)->value);
    const GridItem* partner = Portal_Partner(challenge, old);
    WeightedSquare squares[10 * 5];
    int free = 0;
    for (int column = 0; column < 10; ++column)
        for (int row = 0; row < 5; ++row)
            if (!Portal_AtSquare(challenge, column, row) && partner->row != row && old->row != row) squares[free++] = {column, row, 1};
    const WeightedSquare* square = WeightedPick_Grid(squares, free);
    NewGate(challenge->board, old->type, square->column, square->row);
    GridItem_ClosePortal(old);
}
REPLACE_VOID(0x42AF70, 4, Portal_Place, s0)

// Zombies, straight shots and running mowers near the gate come out of its pair. Each remembers the column, so that it does not go straight back.
void Portal_MoveThings(Challenge* challenge, GridItem* gate) {
    const auto isNear = [&](int middle, int fromLeft, int reach) { return std::abs(middle - gate->column * 80 - fromLeft) <= reach; };
    for (Zombie& z : Each<Zombie>(challenge->board)) {
        if (z.row != gate->row || z.lastPortal == gate->column) continue;
        Rect box;
        Zombie_HitBox(&box, &z);
        const int middle = box.width / 2 + box.x;
        if (!isNear(middle, 25, 45)) continue;
        const GridItem* to = Portal_Partner(challenge, gate);
        if (!to) continue;
        const int inside = middle - z.place.x - (Zombie_WalksRight(&z) ? 60 : 0);
        z.place.x = to->column * 80 - inside;
        z.x = static_cast<float>(z.place.x);
        z.row = to->row;
        z.drawOrder = OrderInRow(z.row, 303004);
        z.place.y = Whole(Zombie_PosYForRow(&z, to->row));
        z.y = static_cast<float>(z.place.y);
        z.lastPortal = to->column;
    }
    for (Projectile& shot : Each<Projectile>(challenge->board)) {
        if (shot.way != 0 || shot.row != gate->row || shot.lastPortal == gate->column) continue;
        Rect box;
        Projectile_HitBox(&box, &shot);
        const int middle = box.width / 2 + box.x;
        if (!isNear(middle, 45, 40)) continue;
        const GridItem* to = Portal_Partner(challenge, gate);
        if (!to) continue;
        const int down = (to->row - gate->row) * 100;
        shot.place.x += to->column * 80 - middle + 60;
        shot.x = static_cast<float>(shot.place.x);
        shot.row = to->row;
        shot.place.y += down;
        shot.y = static_cast<float>(shot.place.y);
        shot.shadowY = static_cast<float>(static_cast<Real>(down) + shot.shadowY);
        shot.lastPortal = to->column;
        shot.drawOrder = OrderInRow(shot.row, 305000);
    }
    constexpr int kRuns = 2;
    for (Mower& mower : Each<Mower>(challenge->board)) {
        if (mower.state != kRuns || mower.row != gate->row || mower.lastPortal == gate->column) continue;
        if (!isNear(Whole(mower.x + 45.0_r), 25, 20)) continue;
        const GridItem* to = Portal_Partner(challenge, gate);
        if (!to) continue;
        mower.x = static_cast<float>(to->column * 80 + 25);
        mower.y = static_cast<float>((to->row - gate->row) * 100);  // only the way between the rows; its next step puts it right
        mower.row = to->row;
        mower.lastPortal = to->column;
        mower.order = OrderInRow(mower.row, 306000);
        LawnMower_Update(&mower);
    }
}
REPLACE_VOID(0x42ABA0, 8, Portal_MoveThings, s0, s1)

void Portal_Update(Challenge* challenge) {
    constexpr int kAdviceGatesMove = 0x2B;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (IsOpenGate(g)) Portal_MoveThings(challenge, &g);
    Board* board = challenge->board;
    if (!IsPlaying(*board)) { EndAdvice(board, kAdviceGatesMove); return; }
    if (--challenge->stateTime == 500) {
        NamedText text(names::gatesMoveSoon);
        board->adviceShown[kAdviceGatesMove] = false;  // said every time
        ShowAdviceOnce(challenge->board, kAdviceGatesMove, &text);
    }
    if (challenge->stateTime > 0) return;
    EndAdvice(challenge->board, kAdviceGatesMove);
    challenge->stateTime = 6000;
    Portal_Place(challenge);
}
REPLACE_VOID(0x42B0A0, 0, Portal_Update, ecx)
}  // namespace pvzre
