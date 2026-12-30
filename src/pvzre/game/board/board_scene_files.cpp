// What the board asks for and keeps: the pictures of its scene, and the level saved on leaving (re/board_life.md).
#include "game/app/app_originals.h"
#include "game/board/board_walk.h"

namespace pvzre {
void Board_CollectAndCount(Board* board);
void Board_ApplyCheatLooks(Board* board);
void Survival_SaveRecord(Board* board);
Text* App_SavedLevelName(Text* result, int player, Mode mode);
void Music_Pause(Music* music, bool pause);
ORIGINAL(0x4906F0, bool, SavedLevel_Save, (Board* board, const Text* name), STACK(1) STACK(0))
ORIGINAL(0x4905D0, bool, SavedLevel_Load, (Board* board, const Text* name), STACK(1) STACK(0))
ORIGINAL(0x5215C0, void, Pictures_LoadGroup, (void* resources, const Text* name), REG(eax, 0) REG(edi, 1))
ORIGINAL(0x421E90, Text*, String_Concat, (Text* result, const Text* first, const char* second), STACK(1) REG(esi, 0) REG(edi, 2))
ORIGINAL(0x606B90, void, File_MakeFolders, (const Text* path), STACK(0))

namespace {
// The groups of pictures in the game's list of files, by the scene's number.
enum SceneNumber { kDay, kNight, kPool, kFog, kRoof, kRoofNight, kMushrooms, kGreenhouse, kAquarium, kTree };
inline const char* Group(unsigned at) { return reinterpret_cast<const char*>(at); }
const char* const kGroupDay = Group(0x6EB6B8), *const kGroupNight = Group(0x6EB704), *const kGroupPool = Group(0x6EBCE0), *const kGroupFog = Group(0x6EBCF8), *const kGroupRoof = Group(0x6EBD10),
    *const kGroupRoofNight = Group(0x6EB674), *const kGroupUnsodded = Group(0x6EBCC0), *const kGroupGreenhouse = Group(0x6EBD28), *const kGroupOverlay = Group(0x6EBD44), *const kGroupAquarium = Group(0x6EBD60),
    *const kGroupMushrooms = Group(0x6EBD78), *const kUserFolder = Group(0x6EBCB4);
constexpr int kTreeAnimation = 0x75;

void LoadGroup(const char* group) {
    const OwnText name(group);
    Pictures_LoadGroup(g_newRecordsApp->resources, &name);
}
// The first four levels of the first adventure begin without all of their grass.
bool BeginsUnsodded(const Board& board) {
    const App& app = *board.app;
    return (board.level <= 4 && app.mode == Mode::Adventure && (!app.player || app.player->finished <= 0)) || app.mode == Mode::Bobsled;
}
}  // namespace

void Board_LoadScenePictures(Board* board) {
    switch (static_cast<int>(board->scene)) {
        case kDay:
            LoadGroup(kGroupDay);
            if (BeginsUnsodded(*board)) LoadGroup(kGroupUnsodded);
            break;
        case kNight: LoadGroup(kGroupNight); break;
        case kPool: LoadGroup(kGroupPool); break;
        case kFog: LoadGroup(kGroupFog); break;
        case kRoof: LoadGroup(kGroupRoof); break;
        case kRoofNight: LoadGroup(kGroupRoofNight); break;
        case kMushrooms: LoadGroup(kGroupMushrooms); break;
        case kGreenhouse: LoadGroup(kGroupGreenhouse); LoadGroup(kGroupOverlay); break;
        case kAquarium: LoadGroup(kGroupAquarium); LoadGroup(kGroupOverlay); break;
        case kTree: Reanim_EnsureLoaded(kTreeAnimation, 1); break;
    }
}
REPLACE_VOID(0x40D5A0, 0, Board_LoadScenePictures, esi)

// On leaving a level. One that is already fading out is not kept: what lies around is collected instead.
void Board_TrySave(Board* board) {
    constexpr int kInPlay = 3;
    MadeText name;
    App_SavedLevelName(&name, board->app->player->number, board->app->mode);
    const App& app = *board->app;
    if (IsOneOf(app.mode, Mode::Unfinished, Mode::Advert, Mode::Credits, Mode::Garden, Mode::Tree) || app.state != kInPlay) return;
    if (board->fadeOut >= 0) {
        Board_CollectAndCount(board);
        return;
    }
    {
        MadeText folder, users;
        AppData_GetFolder(&folder);
        String_Concat(&users, &folder, kUserFolder);
        File_MakeFolders(&users);
    }
    Music_Pause(board->app->music, true);
    SavedLevel_Save(board, &name);
    App_ForgetLateTime(board->app, 0);
    Survival_SaveRecord(board);
}
REPLACE_VOID(0x40C110, 4, Board_TrySave, s0)

bool Board_TryLoad(Board* board, const Text* name) {
    if (!SavedLevel_Load(board, name)) return false;
    Board_LoadScenePictures(board);
    App_ForgetLateTime(board->app, 0);
    board->drawStarted = board->drawMeasured = CallLibrary<int>(reinterpret_cast<void*>(0x6D508C), 0);
    board->drawCount = board->drawnTillThen = 1;
    Board_ApplyCheatLooks(board);
    return true;
}
REPLACE(0x40C2C0, 0, Board_TryLoad, ecx, eax)
}  // namespace pvzre
