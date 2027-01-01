#pragma once
// What the pages of the almanac and the making of their cards share (re/almanac.md).
#include "layout.h"
#include "game/drawing/draw_screens.h"

namespace pvzre {
// The words of the card shown and where they stand: the second half of the screen's record.
struct AlmanacCardWords {
    Rect headingPlace, words, costPlace, rechargePlace;
    float scroll;
    int height;                    // of the whole description
    Text name, heading, describedAs, description, cost, recharge;
    int rechargeHow, how;
    bool placed;
};
constexpr int kCardWordsAt = 0x80C;
inline AlmanacCardWords& WordsOf(AlmanacScreen* almanac) { return FieldAt<AlmanacCardWords>(almanac, kCardWordsAt); }
static_assert(In32Bits(sizeof(Text) * 6 + sizeof(Rect) * 4 + 8 == 0x8FC - kCardWordsAt));
constexpr Colour kInk{40, 50, 90, kFull};

// The yeti stays a black shape until its level is reached a second time.
inline bool IsYetiSecret(const Player* player) {
    const int level = g_zombieRows[static_cast<int>(ZombieKind::Yeti)].firstLevel;
    if (player->finished <= 0) return player->level > level;
    return player->finished < 2 && player->level < level;
}
}  // namespace pvzre
