// Which plants stand on the lawn when a puzzle with zombies in the packets starts (modes 61 to 70, re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
void Challenge_PlacePlantAtRandom(Challenge* challenge, PlantKind type, int count, int row);
void IZombie_AddPlant(Challenge* challenge, PlantKind type, int column, int row);

namespace {
using K = PlantKind;
constexpr int kAnyRow = -1, kRows = 5;
struct Fixed { K type; int column, row; };       // stands on this square
struct Some { K type; int count, row; };         // so many on free squares of the row, or of the lawn
template <class T> struct List { const T* first; int count; const T* begin() const { return first; } const T* end() const { return first + count; } };
template <class T, int n> constexpr List<T> Of(const T (&list)[n]) { return {list, n}; }

constexpr Fixed kFixed1[] = {
    {K::Sunflower, 3, 2}, {K::Sunflower, 3, 3},
};
constexpr Some kSome1[] = {
    {K::Sunflower, 7, kAnyRow}, {K::Squash, 3, kAnyRow}, {K::Peashooter, 6, kAnyRow}, {K::SnowPea, 2, kAnyRow},
};
constexpr Fixed kFixed2[] = {
    {K::Spikeweed, 3, 0}, {K::Sunflower, 2, 0}, {K::Sunflower, 3, 3},
};
constexpr Some kSome2[] = {
    {K::Spikeweed, 1, 0}, {K::Peashooter, 1, 0}, {K::SnowPea, 2, 3}, {K::Sunflower, 1, 3},
    {K::Sunflower, 4, kAnyRow}, {K::Spikeweed, 2, kAnyRow}, {K::SnowPea, 2, kAnyRow}, {K::Peashooter, 4, kAnyRow},
};
constexpr Fixed kFixed3[] = {
    {K::PotatoMine, 3, 0}, {K::Sunflower, 2, 0}, {K::PotatoMine, 2, 2}, {K::Sunflower, 2, 4}, {K::Torchwood, 3, 3},
};
constexpr Some kSome3[] = {
    {K::Torchwood, 2, kAnyRow}, {K::Sunflower, 5, kAnyRow}, {K::Peashooter, 7, kAnyRow}, {K::SplitPea, 1, kAnyRow},
};
constexpr Fixed kFixed4[] = {
    {K::WallNut, 3, 0}, {K::Sunflower, 2, 0}, {K::WallNut, 3, 1}, {K::WallNut, 3, 2}, {K::Sunflower, 2, 2},
    {K::WallNut, 3, 3}, {K::WallNut, 3, 4}, {K::Sunflower, 2, 4},
};
constexpr Some kSome4[] = {
    {K::Peashooter, 1, 0}, {K::SnowPea, 1, 1}, {K::FumeShroom, 2, 2}, {K::SnowPea, 1, 3},
    {K::Peashooter, 1, 4}, {K::Peashooter, 2, kAnyRow}, {K::Sunflower, 4, kAnyRow},
};
constexpr Fixed kFixed5[] = {
    {K::Sunflower, 3, 2}, {K::Sunflower, 3, 3},
};
constexpr Some kSome5[] = {
    {K::Cactus, 1, 1}, {K::Cactus, 1, 4}, {K::MagnetShroom, 1, kAnyRow}, {K::Sunflower, 5, kAnyRow},
    {K::Peashooter, 8, kAnyRow}, {K::SnowPea, 2, kAnyRow},
};
constexpr Fixed kFixed6[] = {
    {K::Garlic, 4, 1}, {K::Garlic, 4, 3},
};
constexpr Some kSome6[] = {
    {K::Sunflower, 3, 1}, {K::Sunflower, 3, 3}, {K::Torchwood, 2, kAnyRow}, {K::Sunflower, 2, kAnyRow},
    {K::Spikeweed, 3, kAnyRow}, {K::SnowPea, 1, kAnyRow}, {K::Peashooter, 5, kAnyRow}, {K::Squash, 2, kAnyRow},
    {K::KernelPult, 2, kAnyRow},
};
constexpr Fixed kFixed7[] = {
    {K::Sunflower, 4, 2}, {K::Sunflower, 4, 4},
};
constexpr Some kSome7[] = {
    {K::Sunflower, 6, kAnyRow}, {K::PotatoMine, 9, kAnyRow}, {K::Chomper, 8, kAnyRow},
};
constexpr Some kSome8[] = {
    {K::WallNut, 3, kAnyRow}, {K::MagnetShroom, 2, kAnyRow}, {K::Peashooter, 8, kAnyRow}, {K::Squash, 2, kAnyRow},
    {K::PotatoMine, 2, kAnyRow}, {K::Sunflower, 8, kAnyRow},
};
constexpr Fixed kFixed9[] = {
    {K::TallNut, 5, 1}, {K::Torchwood, 5, 3},
};
constexpr Some kSome9[] = {
    {K::PotatoMine, 4, 0}, {K::Sunflower, 2, 0}, {K::Sunflower, 2, 1}, {K::Threepeater, 1, 1},
    {K::SnowPea, 1, 1}, {K::SplitPea, 1, 1}, {K::Chomper, 3, 2}, {K::Sunflower, 2, 2},
    {K::Squash, 1, 2}, {K::Peashooter, 3, 3}, {K::Sunflower, 2, 3}, {K::Sunflower, 1, 4},
    {K::FumeShroom, 1, 4}, {K::ScaredyShroom, 1, 4}, {K::Starfruit, 1, 4}, {K::SplitPea, 1, 4},
    {K::MagnetShroom, 1, 4},
};
// The endless one: now and then a round of a few kinds, else one of three mixtures.
constexpr Some kFewKinds1[] = {{K::SnowPea, 9, kAnyRow}, {K::SplitPea, 4, kAnyRow}, {K::Repeater, 4, kAnyRow}};
constexpr Some kFewKinds2[] = {{K::PotatoMine, 9, kAnyRow}, {K::Chomper, 8, kAnyRow}};
constexpr Some kFewKinds3[] = {{K::Spikeweed, 9, kAnyRow}, {K::Starfruit, 8, kAnyRow}};
constexpr Some kFewKinds4[] = {{K::FumeShroom, 9, kAnyRow}, {K::MagnetShroom, 8, kAnyRow}};
constexpr Some kFewKinds5[] = {{K::ScaredyShroom, 12, kAnyRow}, {K::Sunflower, 5, kAnyRow}};
constexpr Some kMixture1[] = {
    {K::WallNut, 1, kAnyRow}, {K::Torchwood, 1, kAnyRow}, {K::PotatoMine, 1, kAnyRow}, {K::Chomper, 2, kAnyRow},
    {K::Peashooter, 1, kAnyRow}, {K::SplitPea, 1, kAnyRow}, {K::KernelPult, 1, kAnyRow}, {K::Threepeater, 1, kAnyRow},
    {K::SnowPea, 1, kAnyRow}, {K::Squash, 1, kAnyRow}, {K::FumeShroom, 1, kAnyRow}, {K::UmbrellaLeaf, 1, kAnyRow},
    {K::Starfruit, 1, kAnyRow}, {K::MagnetShroom, 1, kAnyRow}, {K::Spikeweed, 2, kAnyRow},
};
constexpr Some kMixture2[] = {
    {K::Torchwood, 1, kAnyRow}, {K::SplitPea, 3, kAnyRow}, {K::Repeater, 1, kAnyRow}, {K::KernelPult, 3, kAnyRow},
    {K::Threepeater, 1, kAnyRow}, {K::SnowPea, 3, kAnyRow}, {K::UmbrellaLeaf, 1, kAnyRow}, {K::MagnetShroom, 1, kAnyRow},
    {K::Spikeweed, 3, kAnyRow},
};
constexpr Some kMixture3[] = {
    {K::PotatoMine, 4, kAnyRow}, {K::Chomper, 3, kAnyRow}, {K::Squash, 3, kAnyRow}, {K::FumeShroom, 4, kAnyRow},
    {K::Spikeweed, 3, kAnyRow},
};
constexpr List<Some> kFewKinds[] = {Of(kFewKinds1), Of(kFewKinds2), Of(kFewKinds3), Of(kFewKinds4), Of(kFewKinds5)};
struct Puzzle { List<Fixed> fixed; List<Some> some; };
constexpr Puzzle kPuzzles[] = {
    {Of(kFixed1), Of(kSome1)},
    {Of(kFixed2), Of(kSome2)},
    {Of(kFixed3), Of(kSome3)},
    {Of(kFixed4), Of(kSome4)},
    {Of(kFixed5), Of(kSome5)},
    {Of(kFixed6), Of(kSome6)},
    {Of(kFixed7), Of(kSome7)},
    {{nullptr, 0}, Of(kSome8)},
    {Of(kFixed9), Of(kSome9)},
};

void Place(Challenge* challenge, const List<Some>& list) { for (const Some& s : list) Challenge_PlacePlantAtRandom(challenge, s.type, s.count, s.row); }
int Between(int value, int least, int most) { return value <= least ? least : value >= most ? most : value; }
int DrawBetween(int least, int most) { return RandomBelow(most - least + 1) + least; }

// The first rounds are full of sunflowers; the later, the more puff-shrooms stand in their place.
int CountPuffShrooms(int rounds) {
    const int drawn = DrawBetween(Between(rounds / 3 + 2, 2, 4), Between(rounds / 2 + 3, 2, 6));
    if (rounds <= 1) return rounds == 0 ? 0 : rounds == 1 ? 1 : drawn;
    return rounds < 10 ? drawn : DrawBetween(Between(rounds / 3 + 2, 2, 5), Between(rounds / 2 + 3, 2, 7));
}
void PlaceEndless(Challenge* challenge) {
    if (challenge->rounds == 10) {
        const int which = 2;
        const bool show = true;
        Achievements_Unlock(&which, challenge->app, &show);
    }
    const bool fewKinds = RandomBelow(5) == 0;
    const int shrooms = CountPuffShrooms(challenge->rounds);
    Challenge_PlacePlantAtRandom(challenge, K::Sunflower, 8 - shrooms, kAnyRow);
    Challenge_PlacePlantAtRandom(challenge, K::PuffShroom, shrooms, kAnyRow);
    if (fewKinds && challenge->rounds >= 1) return Place(challenge, kFewKinds[RandomBelow(5)]);
    const int mixture = RandomBelow(6);
    Place(challenge, mixture <= 2 ? Of(kMixture1) : mixture <= 4 ? Of(kMixture2) : Of(kMixture3));
}
}  // namespace

void Challenge_PlacePuzzlePlants(Challenge* challenge) {
    constexpr int kBrain = 12, kBites = 70, kOrder = 302000;
    challenge->points = 0;
    for (int row = 0; row < kRows; ++row) {
        GridItem* brain = GridItemPool_Allocate(&challenge->board->gridItems);
        brain->type = kBrain;
        brain->column = 0;
        brain->row = row;
        brain->drawOrder = kOrder + 10000 * row;
        brain->count = kBites;
        brain->x = static_cast<float>(Board_ColumnToPixelX(challenge->board, 0, row) - 40.0);
        brain->y = static_cast<float>(Board_ColumnToPixelY(challenge->board, 0, row) + 40.0);
    }
    const int number = static_cast<int>(challenge->app->mode) - static_cast<int>(Mode::ZombiePuzzleFirst);
    if (challenge->app->mode == Mode::ZombiePuzzleLast) PlaceEndless(challenge);
    else if (number >= 0 && challenge->app->mode < Mode::ZombiePuzzleLast) {
        for (const Fixed& f : kPuzzles[number].fixed) IZombie_AddPlant(challenge, f.type, f.column, f.row);
        Place(challenge, kPuzzles[number].some);
    }
    challenge->board->spareMowers = 0;
}
REPLACE_VOID(0x42E490, 4, Challenge_PlacePuzzlePlants, s0)
}  // namespace pvzre
