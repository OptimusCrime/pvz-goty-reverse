#pragma once
// The page of achievements to the side of the menu (re/screens_detail.md, "Achievements").
#include "layout.h"
#include "framework/widgets/widget_records.h"

namespace pvzre {
struct AchievementsPage : Widget {
    Message* message;                         // 0xa0: never set, a leftover
    int unusedA4;                             // 0xa4
    App* app;                                 // 0xa8
    int direction;                            // 0xac: 1 back up, -1 down
    int speed;                                // 0xb0
    int slowing;                              // 0xb4
    int fastest;                              // 0xb8
    int goesUp;                               // 0xbc: 1: the round button leads up again
    Rect button;                              // 0xc0
};
static_assert(In32Bits(sizeof(AchievementsPage) == 0xd0));
}  // namespace pvzre
