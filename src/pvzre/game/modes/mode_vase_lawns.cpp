// What is in the vases of each level, and where they may stand (level 35 and modes 51 to 60, re/puzzles.md).
#include <type_traits>

#include "game/modes/mode_shared.h"

namespace pvzre {
void Challenge_MarkPlantVases(Challenge* challenge, int count);
void Challenge_PlaceVase(Challenge* challenge, int count, ZombieKind zombie, PlantKind plant, WeightedSquare* squares, int inside, int squareCount);

namespace {
using K = PlantKind;
using Z = ZombieKind;
constexpr int kColumns = 9, kRows = 5, kSquares = kColumns * kRows;
enum Inside { kPlant = 1, kZombie = 2, kSun = 3 };
struct Vases { K plant; Z zombie; int count; };
template <class What> constexpr Vases Of(What what, int count) {
    if constexpr (std::is_same_v<What, K>) return {what, Z{-1}, count};
    else return {K::None, what, count};
}
struct Layout {
    int freeColumns;   // so many on the left stay empty
    int marked;        // vases that show their plant
    Vases vases[12];   // up to the first without any
};
constexpr Layout kAdventure[] = {  // three rounds
    {6, 0, {Of(K::Peashooter, 5), Of(K::Squash, 5), Of(Z::Ordinary, 4), Of(Z::Bucket, 1)}},
    {5, 2, {Of(K::Peashooter, 4), Of(K::SnowPea, 5), Of(K::Squash, 4), Of(Z::Ordinary, 5), Of(Z::Bucket, 1), Of(Z::Football, 1)}},
    {4, 3, {Of(K::Peashooter, 5), Of(K::SnowPea, 5), Of(K::HypnoShroom, 5), Of(Z::Ordinary, 6), Of(Z::Bucket, 2), Of(Z::Dancer, 1), Of(Z::JackInTheBox, 1)}},
};
constexpr Layout kModes[] = {
    {4, 2, {Of(K::Peashooter, 5), Of(K::SnowPea, 5), Of(K::Squash, 5), Of(Z::Ordinary, 6), Of(Z::Bucket, 3), Of(Z::JackInTheBox, 1)}},
    {3, 2, {Of(K::LeftRepeater, 7), Of(K::SnowPea, 3), Of(K::WallNut, 3), Of(K::PotatoMine, 2), Of(Z::Ordinary, 6), Of(Z::Bucket, 3), Of(Z::JackInTheBox, 1)}},
    {3, 2, {Of(K::LeftRepeater, 6), Of(K::SnowPea, 4), Of(K::Squash, 2), Of(K::HypnoShroom, 3), Of(K::WallNut, 3), Of(Z::Ordinary, 8), Of(Z::Bucket, 2), Of(Z::Dancer, 1),
        Of(Z::JackInTheBox, 1)}},
    {2, 2, {Of(K::PuffShroom, 11), Of(K::HypnoShroom, 4), Of(K::LeftRepeater, 4), Of(Z::JackInTheBox, 8), Of(Z::Ordinary, 7), Of(Z::Football, 1)}},
    {2, 2, {Of(K::LeftRepeater, 6), Of(K::Pumpkin, 3), Of(K::Squash, 4), Of(K::HypnoShroom, 2), Of(K::SnowPea, 2), Of(K::MagnetShroom, 3), Of(Z::Ordinary, 6), Of(Z::Bucket, 5),
        Of(Z::JackInTheBox, 1), Of(Z::Football, 3)}},
    {2, 2, {Of(K::LeftRepeater, 7), Of(K::Squash, 2), Of(K::TallNut, 5), Of(K::Threepeater, 2), Of(K::Torchwood, 4), Of(Z::Ordinary, 7), Of(Z::PoleVaulter, 5), Of(Z::Football, 2),
        Of(Z::JackInTheBox, 1)}},
    {3, 2, {Of(K::Spikeweed, 13), Of(K::WallNut, 3), Of(K::Squash, 3), Of(Z::Ordinary, 10), Of(Z::Bucket, 1)}},
    {2, 2, {Of(K::PuffShroom, 7), Of(K::TallNut, 3), Of(K::Squash, 5), Of(K::LeftRepeater, 4), Of(Z::JackInTheBox, 8), Of(Z::Ordinary, 4), Of(Z::Pogo, 4)}},
    {2, 2, {Of(K::LeftRepeater, 6), Of(K::SnowPea, 2), Of(K::Peashooter, 2), Of(K::Threepeater, 2), Of(K::Squash, 5), Of(K::PotatoMine, 1), Of(K::WallNut, 1), Of(K::Plantern, 1),
        Of(Z::Ordinary, 8), Of(Z::Bucket, 5), Of(Z::JackInTheBox, 1), Of(Z::Giant, 1)}},
};

class Lawn {
public:
    explicit Lawn(Challenge* challenge) : challenge_(challenge) {
        for (int i = 0; i < kSquares; ++i) squares_[i] = {i / kRows, i % kRows, 1};
    }
    void KeepFree(int column) { for (WeightedSquare& s : squares_) if (s.column == column) s.weight = 0; }
    void Place(Inside inside, Z zombie, K plant, int count) { Challenge_PlaceVase(challenge_, count, zombie, plant, squares_, inside, kSquares); }
    void Place(const Layout& layout) {
        for (int i = 0; i < layout.freeColumns; ++i) KeepFree(i);
        for (const Vases& v : layout.vases) if (v.count > 0) Place(v.plant == K::None ? kZombie : kPlant, v.zombie, v.plant, v.count);
        if (layout.marked > 0) Challenge_MarkPlantVases(challenge_, layout.marked);
    }
private:
    Challenge* challenge_;
    WeightedSquare squares_[kSquares];
};

// The more rounds, the more giants instead of ordinary zombies.
void PlaceEndless(Challenge* challenge, Lawn& lawn) {
    const int tens = challenge->rounds / 10, giants = tens <= 0 ? 0 : tens >= 8 ? 8 : tens;
    constexpr Z kNobody{-1};
    const Vases before[] = {Of(K::LeftRepeater, 6), Of(K::SnowPea, 2), Of(K::Peashooter, 1), Of(K::Threepeater, 2), Of(K::Squash, 5), Of(K::PotatoMine, 1), Of(K::WallNut, 1), Of(K::Plantern, 1)};
    const Vases after[] = {Of(Z::Ordinary, 8 - giants), Of(Z::Bucket, 5), Of(Z::JackInTheBox, 1), Of(Z::Giant, giants + 1)};
    lawn.KeepFree(0);
    lawn.KeepFree(1);
    for (const Vases& v : before) lawn.Place(kPlant, kNobody, v.plant, v.count);
    lawn.Place(kSun, kNobody, K::None, 1);
    for (const Vases& v : after) lawn.Place(kZombie, v.zombie, K::None, v.count);
    Challenge_MarkPlantVases(challenge, 2);
    if (challenge->rounds != 15) return;
    const int which = 3;
    const bool show = true;
    Achievements_Unlock(&which, challenge->app, &show);
}
}  // namespace

void Challenge_PlaceVases(Challenge* challenge) {
    constexpr int kVase = 7, kRightmost = 8;
    const Mode mode = challenge->app->mode;
    const int number = static_cast<int>(mode) - static_cast<int>(Mode::VaseFirst);
    Lawn lawn(challenge);
    if (mode == Mode::Adventure && challenge->board->level == 35) {
        if (challenge->rounds >= 0 && challenge->rounds < 3) lawn.Place(kAdventure[challenge->rounds]);
    } else if (mode == Mode::VaseLast) {
        PlaceEndless(challenge, lawn);
    } else if (mode >= Mode::VaseFirst && mode < Mode::VaseLast) {
        if (number == 1) lawn.KeepFree(kRightmost);
        lawn.Place(kModes[number]);
    }
    int vases = 0;
    for (GridItem& g : Each<GridItem>(challenge->board)) if (g.type == kVase) ++vases;
    challenge->vases = vases;
}
REPLACE_VOID(0x42C130, 0, Challenge_PlaceVases, edi)
}  // namespace pvzre
