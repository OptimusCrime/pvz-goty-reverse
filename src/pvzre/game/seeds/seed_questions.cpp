// What kind of thing a packet holds (re/small_functions.md, re/seed_packets.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
// These cost more with each one there is, in the endless levels.
bool Seed_IsUpgradeInEndless(PlantKind type, Board* board) {
    const auto within = [](auto what, auto first, auto last) { return what >= first && what <= last; };
    return within(type, PlantKind::GatlingPea, PlantKind::CobCannon) && within(board->app->mode, Mode::SurvivalEndlessFirst, Mode::SurvivalLast);
}
REPLACE(0x421680, 4, Seed_IsUpgradeInEndless, eax, s0)

bool Seed_IsZombiePacket(PlantKind type) {
    constexpr int kFirst = 60, kLast = 74;
    return static_cast<int>(type) >= kFirst && static_cast<int>(type) <= kLast;
}
REPLACE(0x42F270, 0, Seed_IsZombiePacket, eax)
}  // namespace pvzre
