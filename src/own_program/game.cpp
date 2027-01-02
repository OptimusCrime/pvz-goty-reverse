// pvz_game.dll: all our functions and what they need to run without the original program (docs/own_program.md). Started by pvz.exe, which keeps the original's addresses free for it.
#include <filesystem>
#include <string>
#include "own_program/crash_log.h"
#include "own_program/game.h"
#include "own_program/imports.h"
#include "own_program/player_copy.h"
#include "own_program/steam.h"
#include "own_program/surroundings.h"
#include "pvzre/framework/app/start_globals.h"
#include "pvzre/game_data.h"
#include "pvzre/game/tables/fill_tables.h"
#include "pvzre/game/tables/first_values.h"
#include "pvzre/replay/seams.h"
#include "pvzre/replay/session.h"
#include "pvzre/system.h"

namespace pvzre { int Game_Main(void*, void*, char*, int); }

namespace own_program {
namespace {
constexpr const char* kProgram = "PlantsVsZombies.exe";

// The folder of pvz.exe if the game's files are there, otherwise where Steam has installed them.
std::filesystem::path FindGame() {
    const std::filesystem::path beside = OwnFolder();
    std::error_code ignored;
    return std::filesystem::exists(beside / kProgram, ignored) ? beside : FindInstalledGame();
}

bool MayPlay(const std::filesystem::path& folder) {
    switch (AskSteam(folder)) {
    case Ownership::Owned: return true;
    case Ownership::NoSteam: Tell("Steam is not running. Start Steam, sign in and try again."); return false;
    case Ownership::NotOwned: Tell("Steam says that this account does not own Plants vs. Zombies: Game of the Year."); return false;
    }
    return false;
}

void Prepare(const std::filesystem::path& folder) {
    PlaceData(folder / kProgram);
    ConnectImports(folder);
    PlaceOurFunctions();
    pvzre::FillTables();
#ifdef PVZRE_OWN_PLACES
    pvzre::ReadFirstValues();
#endif
    CloseCode();
    pvzre::BuildGlobals();
}

// pvz.txt beside the program asks for a recording or for playing one back. False: then the game must not run.
bool BeginSession() {
    const pvzre::Words words = pvzre::Session_ReadWords(OwnFolder() / "pvz.txt");
    if (words.empty()) return true;
    if (!pvzre::Session_Begin({OwnFolder(), Log}, words)) return false;
    if (pvzre::Session_NeedsStart()) pvzre::g_atStart = [] { pvzre::Session_AtStart(pvzre::ThreadNumber(), true); };
    return true;
}
}  // namespace
}  // namespace own_program

extern "C" PVZRE_OFFERED void pvzre_build_globals() { pvzre::BuildGlobals(); }  // for tools/check_globals.py
extern "C" PVZRE_OFFERED void pvzre_fill_tables() { pvzre::FillTables(); }  // for tools/own_dll.py and check_own_program.py

#ifdef PVZRE_OWN_PLACES
extern "C" PVZRE_OFFERED void* pvzre_first_values() {  // for tools/check_places.py: where the variables lie
    pvzre::ReadFirstValues();
    return pvzre::g_variables;
}
#endif

int pvz_play() {
    using namespace own_program;
    const std::filesystem::path folder = FindGame();
    if (folder.empty()) {
        Tell("Your copy of the game was not found. Install Plants vs. Zombies: Game of the Year through Steam.");
        return 1;
    }
    if (!MayPlay(folder)) return 1;
    LogCrashes(Log);
    try {
        Prepare(folder);
    } catch (const NoCopy& why) {
        Tell(why.what());
        return 1;
    }
    if (!BeginSession()) return 1;
    std::filesystem::current_path(folder);  // the game names its files from there
    return pvzre::Game_Main(nullptr, nullptr, nullptr, 0);
}

// Everything up to the first step of the game, without playing: for tools/check_own_program.py.
int pvz_prepare(const std::filesystem::path::value_type* folder) {
    own_program::LogCrashes(own_program::Log);
    try {
        own_program::Prepare(folder);
        constexpr int kNoPictures = 4;
        if (!own_program::FindsPictures()) return kNoPictures;
        return own_program::BeginSession() ? 0 : 1;
    } catch (const own_program::NoCopy& why) {
        own_program::Log("%s", why.what());
        return 1;
    }
}
