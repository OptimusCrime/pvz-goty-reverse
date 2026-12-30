// Drawing lots by weight: which kind, which square, and which row, where a row that has just had its turn has to wait (re/waves.md, re/board_life.md).
#include <algorithm>

#include "game/originals.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
namespace effects {
struct Weighted { std::uintptr_t value; int weight; };
struct WeightedSquare { int column, row, weight; };

namespace {
constexpr int kRowsDrawn = 6;

template <class T> T* PickByWeight(T* list, int count) {
    int all = 0;
    for (int i = 0; i < count; ++i) all += list[i].weight;
    const int drawn = RandomBelow(all);
    int upToHere = 0;
    for (int i = 0; i < count; ++i) {
        upToHere += list[i].weight;
        if (drawn < upToHere) return &list[i];
    }
    return nullptr;  // from an empty list
}
}  // namespace

Weighted* WeightedPick(Weighted* list, int count) { return PickByWeight(list, count); }
REPLACE(0x51F840, 0, WeightedPick, s0, edi)
WeightedSquare* WeightedPick_Grid(WeightedSquare* list, int count) { return PickByWeight(list, count); }
REPLACE(0x51F8B0, 0, WeightedPick_Grid, s0, edi)

// The weight of a row grows with the turns since it was drawn last and since the time before that: up to a hundredfold, down to a hundredth.
float WeightedRow_Smooth(float weight, float since, float sinceBefore) {
    constexpr float kNothing = 1e-6f, kLeast = 0.01f, kMost = 100;
    constexpr double kShareOfLast = 0.75, kShareOfTheOneBefore = 0.25;
    if (weight < kNothing) return 0;
    const float every = static_cast<float>(1.0 / weight), everySecond = static_cast<float>(every * 2.0);  // so many turns lie between on average
    const float lateBefore = static_cast<float>(sinceBefore + 1.0 - everySecond), late = static_cast<float>(since + 1.0 - every);
    const float before = static_cast<float>(static_cast<double>(lateBefore) / everySecond * 2.0 + 1.0), last = static_cast<float>(static_cast<double>(late) / every * 2.0 + 1.0);
    const float factor = static_cast<float>(last * kShareOfLast + before * kShareOfTheOneBefore);
    return static_cast<float>(static_cast<double>(weight) * (factor <= kLeast ? kLeast : factor >= kMost ? kMost : factor));
}
REPLACE_VOID(0x51F930, 0, WeightedRow_Smooth, s0, s1, s2)

// A row has had its turn: for all others that take part one more has gone by.
void WeightedRow_Taken(RowPick* rows, int row) {
    for (int i = 0; i < kRowsDrawn; ++i) {
        if (!(rows[i].weight > 0)) continue;
        rows[i].since = static_cast<float>(rows[i].since + 1.0);
        rows[i].sinceBefore = static_cast<float>(rows[i].sinceBefore + 1.0);
    }
    rows[row].sinceBefore = rows[row].since;
    rows[row].since = 0;
}
REPLACE_VOID(0x51FB50, 0, WeightedRow_Taken, ecx, edx)

int WeightedRow_Pick(RowPick* rows) {
    float all = 0;
    for (int i = 0; i < kRowsDrawn; ++i) all = static_cast<float>(static_cast<double>(all) + rows[i].weight);
    const float part = static_cast<float>(1.0 / all);
    const auto smoothed = [&](const RowPick& row) { return WeightedRow_Smooth(static_cast<float>(static_cast<double>(row.weight) * part), row.since, row.sinceBefore); };
    float sum = 0;
    for (int i = 0; i < kRowsDrawn; ++i) sum = static_cast<float>(static_cast<double>(smoothed(rows[i])) + sum);
    const float drawn = RandomFloatBelow(sum);
    float upToHere = 0;
    int row = 0;
    for (; row < kRowsDrawn - 1; ++row) {
        upToHere = static_cast<float>(static_cast<double>(smoothed(rows[row])) + upToHere);
        if (upToHere >= drawn) break;
    }
    WeightedRow_Taken(rows, row);
    return rows[row].row;
}
REPLACE(0x51FA20, 0, WeightedRow_Pick, edi)
}  // namespace effects
}  // namespace pvzre
