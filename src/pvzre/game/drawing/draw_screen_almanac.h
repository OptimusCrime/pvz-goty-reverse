#pragma once
// What the pages of the almanac and the making of their cards share (re/almanac.md).
#include "layout.h"
#include "game/drawing/draw_screens.h"

namespace pvzre {
inline AlmanacCardWords& WordsOf(AlmanacScreen* almanac) { return almanac->card; }
constexpr Colour kInk{40, 50, 90, kFull};

// The yeti stays a black shape until its level is reached a second time.
inline bool IsYetiSecret(const Player* player) {
    const int level = g_zombieRows[static_cast<int>(ZombieKind::Yeti)].firstLevel;
    if (player->finished <= 0) return player->level > level;
    return player->finished < 2 && player->level < level;
}
}  // namespace pvzre
