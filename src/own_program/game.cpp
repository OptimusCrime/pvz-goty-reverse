// pvz_game.dll: all our functions and what they need to run without the original program (docs/own_program.md). Started by pvz.exe, which keeps the original's addresses free for it.
#include <windows.h>
#include <filesystem>
#include <string>
#include "own_program/game.h"
#include "own_program/player_copy.h"
#include "own_program/steam.h"
#include "pvzre/framework/app/start_globals.h"

namespace pvzre { int Game_Main(void*, void*, char*, int); }

namespace own_program {
namespace {
constexpr const wchar_t* kTitle = L"Plants vs. Zombies";
constexpr const wchar_t* kProgram = L"PlantsVsZombies.exe";

void Tell(const wchar_t* words) { MessageBoxW(nullptr, words, kTitle, MB_ICONERROR); }

// The folder of pvz.exe if the game's files are there, otherwise where Steam has installed them.
std::filesystem::path FindGame() {
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    const std::filesystem::path beside = std::filesystem::path(self).parent_path();
    std::error_code ignored;
    return std::filesystem::exists(beside / kProgram, ignored) ? beside : FindInstalledGame();
}

bool MayPlay(const std::filesystem::path& folder) {
    switch (AskSteam(folder)) {
    case Ownership::Owned: return true;
    case Ownership::NoSteam: Tell(L"Steam is not running. Start Steam, sign in and try again."); return false;
    case Ownership::NotOwned: Tell(L"Steam says that this account does not own Plants vs. Zombies: Game of the Year."); return false;
    }
    return false;
}

void Prepare(const std::filesystem::path& folder) {
    PlaceData(folder / kProgram);
    ConnectImports(folder);
    PlaceOurFunctions();
    CloseCode();
    pvzre::BuildGlobals();
}
}  // namespace
}  // namespace own_program

extern "C" __declspec(dllexport) void pvzre_build_globals() { pvzre::BuildGlobals(); }  // for tools/check_globals.py

int pvz_play() {
    using namespace own_program;
    const std::filesystem::path folder = FindGame();
    if (folder.empty()) {
        Tell(L"Your copy of the game was not found. Install Plants vs. Zombies: Game of the Year through Steam.");
        return 1;
    }
    if (!MayPlay(folder)) return 1;
    try {
        Prepare(folder);
    } catch (const NoCopy& why) {
        MessageBoxA(nullptr, why.what(), "Plants vs. Zombies", MB_ICONERROR);
        return 1;
    }
    std::filesystem::current_path(folder);  // the game names its files from there
    return pvzre::Game_Main(nullptr, nullptr, nullptr, 0);
}

// Everything up to the first step of the game, without playing: for tools/check_own_program.py.
int pvz_prepare(const wchar_t* folder) {
    try {
        own_program::Prepare(folder);
        return 0;
    } catch (const own_program::NoCopy& why) {
        OutputDebugStringA(why.what());
        return 1;
    }
}
