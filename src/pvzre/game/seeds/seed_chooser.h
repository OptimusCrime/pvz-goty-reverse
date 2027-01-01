#pragma once
// The choice of plants before a level (re/seed_choice.md).
#include "framework/widgets/widget_records.h"
#include "game/records.h"
#include "layout.h"

namespace pvzre {
struct SeedPacket { int x, y, from, until, fromX, fromY, toX, toY; PlantKind type; int state, slot; bool recharging; int recharged; PlantKind copied; bool davesChoice; };
static_assert(sizeof(SeedPacket) == 0x3C);
enum class PacketPlace : int { FliesUp = 0, InBank = 1, FliesBack = 2, InChoice = 3, UnderButton = 4 };
struct SeedChooser : Widget {
    Button* start;                            // 0xa0
    Button* showLawn;                         // 0xa4
    Button* store;                            // 0xa8
    Button* almanac;                          // 0xac
    Button* random;                           // 0xb0
    Button* menu;                             // 0xb4
    Button* copying;                          // 0xb8
    SeedPacket packets[49];                   // 0xbc: by kind
    char unknownC38[0xf0];
    App* app;                                 // 0xd28
    Board* board;                             // 0xd2c
    char unknownD30[0x4];
    int clock;                                // 0xd34
    int inFlight;                             // 0xd38
    int chosen;                               // 0xd3c
    ToolTip* toolTip;                         // 0xd40
    PlantKind pointed;                        // 0xd44
    int pointerX;                             // 0xd48
    int pointerY;                             // 0xd4c
    int state;                                // 0xd50: 1: looks at the lawn
    int stateTime;                            // 0xd54
};
static_assert(In32Bits(sizeof(SeedChooser) == 0xd58));
}  // namespace pvzre
