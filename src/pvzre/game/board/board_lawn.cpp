// The lawn: scenes, squares, rows, fog, waves of a flag (re/board.md, re/board_life.md, re/waves.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
namespace {
bool Between(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }
}

bool Board_IsNight(Board* board) {
    switch (board->scene) {
        case Scene::Night: case Scene::Fog: case Scene::RoofNight: case Scene::MushroomGarden: case Scene::Aquarium: return true;
        default: return false;
    }
}
REPLACE(0x41FBC0, 0, Board_IsNight, eax)

bool Board_HasPool(Board* board) { return board->scene == Scene::Pool || board->scene == Scene::Fog; }
REPLACE(0x41FC60, 0, Board_HasPool, eax)

bool Board_HasRoof(Board* board) { return board->scene == Scene::Roof || board->scene == Scene::RoofNight; }
REPLACE(0x41FC80, 0, Board_HasRoof, eax)

// The scene with fog, except in the storm at level 40 and in two modes.
bool Board_HasFog(Board* board) {
    const App& app = *board->app;
    if (app.board && (app.mode == Mode::NoFog || (app.mode == Mode::Adventure && app.player->level == 40))) return false;
    return app.mode != Mode::StormyNight && board->scene == Scene::Fog;
}
REPLACE(0x41FD20, 0, Board_HasFog, edx)

// The first column that lies in fog.
int Board_FogColumns(Board* board) {
    if (board->app->mode == Mode::FogFree) return 6;
    if (board->app->mode != Mode::Adventure) return 5;
    if (board->level == 31) return 6;
    return board->level >= 37 && board->level <= 40 ? 4 : board->level >= 32 && board->level <= 36 ? 5 : board->level;
}
REPLACE(0x41FD70, 0, Board_FogColumns, ecx)

bool Board_IsWater(Board* board, int column, int row) { return column >= 0 && row >= 0 && board->squares[column][row] == SquareKind::Water; }
REPLACE(0x410280, 0, Board_IsWater, edx, eax, ecx)

bool Board_RowInUse(Board* board, int row) {
    if (row < 0 || row > 5) return false;
    return (board->app->mode == Mode::Bobsled && row <= 4) || board->rowKinds[row] != RowKind::Bare;
}
REPLACE(0x4195A0, 0, Board_RowInUse, ecx, eax)

// Ice that lies on the lawn itself in any of the six rows.
bool Board_AnyIce(Board* board) {
    for (int row = 0; row < 6; ++row) if (board->iceTime[row] > 0 && board->iceFrom[row] < 700) return true;
    return false;
}
REPLACE(0x411260, 0, Board_AnyIce, eax)

int Board_WavesPerFlagRound(Board* board) {
    const Mode mode = board->app->mode;
    if (mode == Mode::LastStand || Between(mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) return 10;
    if (Between(mode, Mode::SurvivalHardFirst, Mode::SurvivalLast)) return 20;
    return static_cast<int>(mode) - static_cast<int>(Mode::SurvivalEndlessFirst);  // nobody asks in other modes
}
REPLACE(0x421600, 0, Board_WavesPerFlagRound, eax)

bool Board_LastStandGoesOn(Board* board) { return board->app->mode == Mode::LastStand && board->challenge->rounds != 4; }
REPLACE(0x416F00, 0, Board_LastStandGoesOn, eax)
}  // namespace pvzre
