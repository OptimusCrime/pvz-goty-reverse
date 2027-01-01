// A level is set up: its scene, graves and packets (re/levels.md).
#include <initializer_list>

#include "framework/tables/widget_tables.h"
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
bool Board_IsPlainNight(Board* board);
bool Board_PlantsAreChosen(Board* board);
int Board_FogColumns(Board* board);
int Board_SeedSlots(Board* board);
int Board_SeedSlotX(Board* board, int slot);
void Board_AddGraves(Board* board, int column, int amount, Random* random);
void Board_PickGrave(Board* board);
void Board_PrepareWaves(Board* board);
void Board_ScatterGraves(Challenge* challenge, int count);
void SeedBank_Refresh(Bank* bank);
void SeedPacket_Set(Packet* packet, PlantKind type, PlantKind copied);

namespace {
constexpr int kColumns = 9, kRows = 6;

// The scenes of the garden, the aquarium and the tree are the plain numbers of the program.
Scene SceneOfMode(Mode mode) {
    constexpr Scene D = Scene::Day, N = Scene::Night, P = Scene::Pool, F = Scene::Fog, R = Scene::Roof;
    constexpr Scene scenes[] = {D, D, N, P, F, R, D, N, P, F, R, D, N, P, F, R, D, D, D, F, N, F, D, Scene::Aquarium, N, P, N, R, P, P, N, P, P, D, R, Scene::RoofNight,
                                D, D, D, D, D, F, D, Scene::Greenhouse, R, N, D, F, R, D, Scene::Tree};
    const int index = static_cast<int>(mode);
    if (index <= static_cast<int>(Mode::Tree)) return scenes[index];
    return mode <= Mode::ZombiePuzzleLast ? N : P;
}
Scene SceneOfLevel(const App& app, int level) {
    if (level <= 10) return Scene::Day;
    if (level <= 20) return Scene::Night;
    if (level <= 30) return Scene::Pool;
    if (IsVaseLevel(app)) return Scene::Night;
    if (level <= 40) return Scene::Fog;
    if (level <= 49) return Scene::Roof;
    return level == 50 ? Scene::RoofNight : Scene::Day;
}

// 0 no grass, 1 land, 2 water. The first levels have fewer rows.
void SetRows(Board& board) {
    const App& app = *board.app;
    RowKind(&rows)[kRows] = board.rowKinds;
    const int scene = static_cast<int>(board.scene);
    if (scene < 0 || scene == 6 || scene > 9) return;
    const bool water = IsOneOf(board.scene, Scene::Pool, Scene::Fog, Scene::Aquarium);
    for (int row = 0; row < kRows; ++row) rows[row] = water ? (row == 2 || row == 3 ? RowKind::Water : RowKind::Lawn) : row < 5 ? RowKind::Lawn : RowKind::Bare;
    if (!IsOneOf(board.scene, Scene::Day, Scene::Greenhouse, Scene::Tree)) return;
    const bool first = IsFirstAdventure(app);
    if (first && board.level == 1) rows[1] = rows[3] = RowKind::Bare;
    if (first ? board.level >= 1 && board.level <= 3 : app.mode == Mode::Bobsled) rows[0] = rows[4] = RowKind::Bare;
}

void SetSquares(Board& board) {
    for (int column = 0; column < kColumns; ++column) {
        for (int row = 0; row < kRows; ++row) {
            const RowKind kind = board.rowKinds[row];
            if (kind == RowKind::Bare) board.squares[column][row] = SquareKind::Bare;
            else if (kind == RowKind::Water) board.squares[column][row] = SquareKind::Water;
            else if (kind == RowKind::High && column >= 4) board.squares[column][row] = SquareKind::High;
        }
    }
}

struct Graves { int column, amount; };
void AddGraves(Board& board, Random* random, std::initializer_list<Graves> all) {
    for (const Graves& g : all) Board_AddGraves(&board, g.column, g.amount, random);
}

// The same level has the same graves again for the same player.
void PlaceGraves(Board& board) {
    const App& app = *board.app;
    const int level = app.mode == Mode::Adventure ? app.player->finished * 101 + board.level : board.challenge->rounds * 101 + static_cast<int>(app.mode);
    alignas(8) char room[0x9C8];
    Random* random = Random_ConstructSeeded(reinterpret_cast<Random*>(room), board.seed + app.player->number + level);
    if (!Board_IsPlainNight(&board)) return;
    if (app.mode == Mode::Graves) {
        Board_AddGraves(&board, 6, RandomBelow(2) + 1, random);
        Board_AddGraves(&board, 7, RandomBelow(3) + 1, random);
        Board_AddGraves(&board, 8, RandomBelow(2) + 2, random);
        return;
    }
    if (IsHammerLevel(app)) return Board_ScatterGraves(board.challenge, 9);
    if (board.scene != Scene::Night) return;
    if (IsMode(app.mode, Mode::SurvivalFirst, Mode::SurvivalNormalLast)) return AddGraves(board, random, {{5, 1}, {6, 1}, {7, 1}, {8, 2}});
    if (app.mode != Mode::Adventure) return AddGraves(board, random, {{4, 1}, {5, 1}, {6, 2}, {7, 2}, {8, 3}});
    if (IsOneOf(board.level, 11, 12, 13)) AddGraves(board, random, {{6, 1}, {7, 1}, {8, 2}});
    else if (IsOneOf(board.level, 14, 16, 18)) AddGraves(board, random, {{5, 1}, {6, 1}, {7, 2}, {8, 3}});
    else if (IsOneOf(board.level, 17, 19)) AddGraves(board, random, {{4, 1}, {5, 2}, {6, 2}, {7, 3}, {8, 3}});
    else if (board.level >= 20) AddGraves(board, random, {{3, 1}, {4, 2}, {5, 2}, {6, 2}, {7, 3}, {8, 3}});
}
}  // namespace

void Board_SetScene(Board* board) {
    const App& app = *board->app;
    if (app.mode == Mode::Adventure) board->scene = SceneOfLevel(app, board->level);
    else if (static_cast<unsigned>(app.mode) <= static_cast<unsigned>(Mode::Credits)) board->scene = SceneOfMode(app.mode);
    Board_LoadScenePictures(board);
    SetRows(*board);
    SetSquares(*board);
    PlaceGraves(*board);
    Board_PickGrave(board);
}
REPLACE_VOID(0x40D9A0, 0, Board_SetScene, eax)

namespace {
void SetPackets(Board& board, std::initializer_list<int> types) {
    Packet* packet = board.bank->packets;
    for (int type : types) SeedPacket_Set(packet++, static_cast<PlantKind>(type), PlantKind::None);
}

// The plants, or in the zombie puzzles the enemies (from 60 on), that a level gives.
void GivePackets(Board& board) {
    const App& app = *board.app;
    if (app.board && app.mode == Mode::SlotMachine) return SetPackets(board, {1, 0, 5});
    switch (static_cast<int>(app.mode)) {
    case static_cast<int>(Mode::Unfinished): return SetPackets(board, {0, 2, 3, 7, 5, 6});
    case static_cast<int>(Mode::Aquarium): return SetPackets(board, {58, 59});
    case 61: return SetPackets(board, {60, 63, 67});
    case 62: return SetPackets(board, {60, 69, 63});
    case 63: return SetPackets(board, {60, 63, 65});
    case 64: return SetPackets(board, {60, 63, 64});
    case 65: return SetPackets(board, {60, 63, 66, 68});
    case 66: return SetPackets(board, {60, 62, 63, 73});
    case 67: return SetPackets(board, {60, 62, 63, 72});
    case 68: return SetPackets(board, {74, 61, 63, 66, 65, 64});
    case 69: return SetPackets(board, {74, 61, 62, 63, 66, 65, 64, 67});
    case 70: return SetPackets(board, {74, 61, 62, 63, 66, 65, 64, 67, 72});
    default: break;
    }
    if (IsVaseLevel(app)) return SetPackets(board, {2});
    if (IsHammerLevel(app)) return app.mode == Mode::Adventure ? SetPackets(board, {4, 11, 2}) : SetPackets(board, {4, 11, 14});
    if (Board_PlantsAreChosen(&board) || Board_HasBelt(&board)) return;
    board.bank->count = Board_SeedSlots(&board);  // too few plants for a choice: all of them
    for (int i = 0; i < board.bank->count; ++i) SeedPacket_Set(&board.bank->packets[i], static_cast<PlantKind>(i), PlantKind::None);
}

int SunAtStart(const Board& board) {
    const App& app = *board.app;
    if (IsMatchThree(app.mode) || IsVaseLevel(app) || IsHammerLevel(app)) return 0;
    if (app.mode == Mode::LastStand) return 5000;
    return IsZombiePuzzle(app) || (IsFirstAdventure(app) && board.level == 1) ? 150 : 50;
}
}  // namespace

void Board_StartLevel(Board* board) {
    App& app = *board->app;
    board->counter = 0;
    board->gravesRise = false;
    board->unused556c = 0;
    board->levelBefore = app.levelEnded;
    if (!IsOneOf(app.mode, Mode::Tree, Mode::Garden)) Music_Stop(app.music);
    board->level = app.mode == Mode::Adventure ? app.player->level : 0;
    Board_SetScene(board);
    board->wavesStarted = 0;
    Board_PrepareWaves(board);
    board->sun = SunAtStart(*board);
    for (int row = 0; row < kRows; ++row) {
        board->rowPicks[row] = {row, 0, 0, 0};
        board->rowLast[row] = -100;
        board->iceFrom[row] = 800;
        board->iceTime[row] = 0;
        board->iceParticles[row] = 0;
    }
    board->sunsFallen = 0;
    if (!IsOneOf(board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium)) board->sunIn = RandomBelow(276) + 425;
    for (int i = 0; i < 66; ++i) board->adviceShown[i] = false;

    board->bank->count = Board_SeedSlots(board);
    SeedBank_Refresh(board->bank);
    for (int i = 0; i < 10; ++i) {
        Packet& packet = board->bank->packets[i];
        packet.slot = i;
        packet.place.x = Board_SeedSlotX(board, i);
        packet.place.y = 8;
        packet.type = PlantKind::None;
    }
    GivePackets(*board);
    CallVirtual(board->manager, &ContainerTable::MarkAllDirty);
    board->paused = false;
    board->sunBlinks = 0;
    if (!IsStormLevel(app) && app.mode != Mode::StormyNight && board->scene == Scene::Fog) {
        board->fogBlownFor = 200;
        board->fogShift = static_cast<float>(1065.0_r - Board_FogColumns(board) * 80.0_r);
    }
    Challenge_Start(board->challenge);
}
REPLACE_VOID(0x40E3F0, 4, Board_StartLevel, s0)
}  // namespace pvzre
