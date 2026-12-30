// From places on the screen to squares and back (re/playing.md, re/board_life.md, re/garden_life.md).
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
namespace {
constexpr int kNowhere = -1, kLeft = 40, kTop = 80, kColumnWidth = 80, kLawnRow = 100, kPoolRow = 85;
bool IsGarden(const Board& board) { return board.app->mode == Mode::Garden && IsOneOf(board.scene, Scene::MushroomGarden, Scene::Aquarium, Scene::Greenhouse); }
bool HasSlope(const Board& board) { return IsOneOf(board.scene, Scene::Roof, Scene::RoofNight); }
// The roof's left half slopes: 20 lower for each column left of its top.
int Slope(int column, int top) { return column < 5 ? 20 * (top - column) : 0; }

struct Pots { const PotPlace* first; int count; };
Pots PotsOf(const Garden* garden) {
    switch (garden->board->scene) {
        case Scene::MushroomGarden: return {g_mushroomPots, 8};
        case Scene::Aquarium: return {g_aquariumPots, 8};
        default: return {g_greenhousePots, 32};
    }
}
const PotPlace* PotAtPixel(const Garden* garden, int x, int y) {
    const Pots pots = PotsOf(garden);
    for (int i = 0; i < pots.count; ++i) {
        const PotPlace& p = pots.first[i];
        if (x >= p.x && x <= p.x + 80 && y >= p.y && y <= p.y + 85) return &p;
    }
    return nullptr;
}
const PotPlace* PotAt(const Garden* garden, int column, int row) {
    const Pots pots = PotsOf(garden);
    for (int i = 0; i < pots.count; ++i) if (pots.first[i].column == column && pots.first[i].row == row) return &pots.first[i];
    return nullptr;
}
}  // namespace

int ZenGarden_PixelToColumn(Garden* garden, int x, int y) { const PotPlace* p = PotAtPixel(garden, x, y); return p ? p->column : kNowhere; }
REPLACE(0x52FDA0, 0, ZenGarden_PixelToColumn, eax, ebx, edi)
int ZenGarden_PixelToRow(Garden* garden, int x, int y) { const PotPlace* p = PotAtPixel(garden, x, y); return p ? p->row : kNowhere; }
REPLACE(0x52FE20, 0, ZenGarden_PixelToRow, eax, ebx, edi)
int ZenGarden_ColumnToPixel(Garden* garden, int column, int row) { const PotPlace* p = PotAt(garden, column, row); return p ? p->x : kNowhere; }
REPLACE(0x52FEA0, 0, ZenGarden_ColumnToPixel, eax, edi, esi)
int ZenGarden_RowToPixel(Garden* garden, int column, int row) { const PotPlace* p = PotAt(garden, column, row); return p ? p->y : kNowhere; }
REPLACE(0x52FF00, 0, ZenGarden_RowToPixel, eax, edi, esi)

int Board_PixelToColumn(Board* board, int x, int y) {
    if (IsGarden(*board)) return ZenGarden_PixelToColumn(board->app->garden, x, y);
    if (x < kLeft) return kNowhere;
    const int column = (x - kLeft) / kColumnWidth;
    return column < 0 ? 0 : column > 8 ? 8 : column;
}
REPLACE(0x420070, 0, Board_PixelToColumn, ecx, eax, edi)

// The same, but the first column for what lies left of the lawn.
int Board_PixelToColumnMin0(Board* board, int x, int y) { const int column = Board_PixelToColumn(board, x, y); return column < 0 ? 0 : column; }
REPLACE(0x4200E0, 0, Board_PixelToColumnMin0, ebx, esi, eax)

int Board_PixelToRow(Board* board, int x, int y) {
    if (IsGarden(*board)) return ZenGarden_PixelToRow(board->app->garden, x, y);
    const int column = Board_PixelToColumn(board, x, y);
    if (column == kNowhere || y < kTop) return kNowhere;
    const bool pool = IsOneOf(board->scene, Scene::Pool, Scene::Fog), roof = HasSlope(*board);
    const int row = roof ? (y - Slope(column, 4) - kTop) / kPoolRow : (y - kTop) / (pool ? kPoolRow : kLawnRow), last = pool ? 5 : 4;
    return row < 0 ? 0 : row > last ? last : row;
}
REPLACE(0x420100, 0, Board_PixelToRow, edx, eax, ecx)

int Board_PixelToRowOrFirst(Board* board, int x, int y) { const int row = Board_PixelToRow(board, x <= kLeft ? kLeft : x, y); return row < 0 ? 0 : row; }
REPLACE(0x420200, 0, Board_PixelToRowOrFirst, ebx, eax, edi)

int Board_ColumnToPixelX(Board* board, int column, int row) {
    return IsGarden(*board) ? ZenGarden_ColumnToPixel(board->app->garden, column, row) : kLeft + kColumnWidth * column;
}
REPLACE(0x420230, 0, Board_ColumnToPixelX, ecx, eax, esi)

int Board_ColumnToPixelY(Board* board, int column, int row) {
    if (IsGarden(*board)) return ZenGarden_RowToPixel(board->app->garden, column, row);
    int y = kTop;
    if (HasSlope(*board)) y += kPoolRow * row + Slope(column, 5) - 10;
    else y += row * (IsOneOf(board->scene, Scene::Pool, Scene::Fog) ? kPoolRow : kLawnRow);
    if (column != kNowhere && board->squares[column][row] == SquareKind::High) y -= 30;  // raised ground
    return y;
}
REPLACE(0x4202F0, 0, Board_ColumnToPixelY, ebx, ecx, eax)
}  // namespace pvzre
