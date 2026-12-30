// The animals hiding under the plants (mode 49): they move from plant to plant; without one beside them they are found (re/minigames.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
void Challenge_PuzzleDone(Challenge* challenge, int column, int row);
int Curve_WholeNumber(int start, int end, int now, int from, int to, int curve);

namespace {
constexpr int kAnimals = 7;  // kind of thing on the lawn; how many
enum Look { kSits = 6, kPeeps = 7, kFromBelow = 8, kFromAbove = 9, kFromRight = 10, kFromLeft = 11, kFound = 12, kZombieHides = 13 };
constexpr int kLayer = 301001, kParticlesLeaves = 0x23;

int NextRustle() { return RandomBelow(401) + 100; }

// The plant on a square that something can hide under: a cover, a plant, a pot; not a bean in the air.
Plant* HidingPlace(Board* board, int column, int row) {
    if (static_cast<unsigned>(column) > 8 || static_cast<unsigned>(row) > 5) return nullptr;
    if (IsNutLevel(*board->app) && !Board_ShovelLesson(board->intro)) return nullptr;
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on.around ? on.around : on.plant ? on.plant : on.under;
}
void ShowNow(Board* board, Text* text) {
    Message_Show(board->message, text, kAdviceStyle);
    board->advice = -1;
}
}  // namespace

int Squirrel_CountLeft(Challenge* challenge) {
    int count = 0;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == ItemKind::HiddenAnimal && !IsOneOf(g.look, kFound, kZombieHides)) ++count;
    return count;
}
REPLACE(0x42F870, 0, Squirrel_CountLeft, ebx)

// Seven animals anywhere, one zombie in the fifth column or further right.
void Squirrel_PlaceAll(Challenge* challenge) {
    constexpr int kSquares = 9 * 5;
    WeightedSquare squares[kSquares];
    for (int column = 0; column < 9; ++column) for (int row = 0; row < 5; ++row) squares[column * 5 + row] = {column, row, 1};
    const auto place = [&](int look) -> GridItem& {
        WeightedSquare* square = WeightedPick_Grid(squares, kSquares);
        square->weight = 0;
        GridItem& animal = *GridItemPool_Allocate(&challenge->board->gridItems);
        animal.type = ItemKind::HiddenAnimal;
        animal.column = square->column;
        animal.row = square->row;
        animal.look = look;
        animal.drawOrder = OrderInRow(animal.row, kLayer);
        return animal;
    };
    for (int i = 0; i < kAnimals; ++i) { GridItem& animal = place(kSits); animal.count = NextRustle(); }
    for (WeightedSquare& square : squares) if (square.column < 4) square.weight = 0;
    place(kZombieHides);
}
REPLACE_VOID(0x42F8C0, 4, Squirrel_PlaceAll, s0)

void Squirrel_RustlePlant(Challenge* challenge, GridItem* animal) {
    animal->count = NextRustle();
    Board* board = challenge->board;
    Plant* plant = HidingPlace(board, animal->column, animal->row);
    if (!plant) return;
    const int x = Board_ColumnToPixelX(board, animal->column, animal->row), y = Board_ColumnToPixelY(board, animal->column, animal->row);
    AddParticles(challenge->app, static_cast<float>(x + 40.0), static_cast<float>(y + 40.0), plant->drawOrder + 1, kParticlesLeaves);
    if (plant->flash <= 25) plant->flash = 25;
}
REPLACE_VOID(0x42FA00, 8, Squirrel_RustlePlant, s0, s1)

// Its plant is gone: a zombie comes out; an animal runs to a neighbouring plant or is found.
void Squirrel_Uncovered(Challenge* challenge, GridItem* animal) {
    Board* board = challenge->board;
    if (animal->look == kZombieHides) {
        Zombie* zombie = NewZombie(board, animal->row, ZombieKind::Ordinary);
        zombie->x = static_cast<float>(Board_ColumnToPixelX(challenge->board, animal->column, animal->row));
        GridItem_Remove(animal);
        NamedText text(names::animalWasZombie);
        ShowNow(challenge->board, &text);
        return;
    }
    static constexpr Shift kNeighbours[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    WeightedSquare free[4];
    int count = 0;
    for (const Shift& way : kNeighbours) {
        const int column = animal->column + way.x, row = animal->row + way.y;
        if (!Board_GridItemAt(board, ItemKind::HiddenAnimal, column, row) && HidingPlace(board, column, row)) free[count++] = {column, row, 1};
    }
    if (count > 0) {
        const WeightedSquare& to = *WeightedPick_Grid(free, count);
        if (to.column != animal->column) animal->look = to.column < animal->column ? kFromRight : kFromLeft;
        else animal->look = to.row >= animal->row ? kFromAbove : kFromBelow;
        animal->count = 50;
        animal->column = to.column;
        animal->row = to.row;
        animal->drawOrder = OrderInRow(to.row, kLayer);
        return;
    }
    animal->look = kFound;
    animal->count = 100;
    const int left = Squirrel_CountLeft(challenge);
    if (left == 0) {
        EndMessage(challenge->board);
        Challenge_PuzzleDone(challenge, animal->column, animal->row);
        return;
    }
    Text text;
    Text_FormatCount(&text, left, names::animalsLeftOne, names::animalsLeftSeveral);
    ShowNow(challenge->board, &text);
    String_Free(&text);
}
REPLACE_VOID(0x42FB60, 8, Squirrel_Uncovered, s0, s1)

void Squirrel_Update(Challenge* challenge, GridItem* animal) {
    if (animal->count > 0) --animal->count;
    if (IsOneOf(animal->look, kSits, kZombieHides)) {
        if (!HidingPlace(challenge->board, animal->column, animal->row)) Squirrel_Uncovered(challenge, animal);
        if (animal->count == 0) {
            if (RandomBelow(2) != 0 && animal->look != kZombieHides) {
                animal->count = 50;
                animal->look = kPeeps;
            } else Squirrel_RustlePlant(challenge, animal);
        }
    }
    if (animal->look >= kPeeps && animal->look <= kFromLeft && animal->count == 0) {
        animal->look = kSits;
        animal->count = NextRustle();
    }
    if (animal->look == kFound && animal->count == 0) GridItem_Remove(animal);
}
REPLACE_VOID(0x42FF00, 4, Squirrel_Update, s0, eax)

void Squirrel_UpdateAll(Challenge* challenge) {
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == ItemKind::HiddenAnimal) Squirrel_Update(challenge, &g);
    challenge->points = kAnimals - Squirrel_CountLeft(challenge);
    challenge->board->meter = Curve_WholeNumber(0, kAnimals, challenge->points, 0, 150, 1);
}
REPLACE_VOID(0x430010, 0, Squirrel_UpdateAll, eax)
}  // namespace pvzre
