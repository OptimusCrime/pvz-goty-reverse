// See steam.h.
#include "own_program/steam.h"

#include <windows.h>
#include <fstream>
#include <regex>
#include <vector>

namespace own_program {
namespace {
constexpr unsigned kGame = 3590;
constexpr const wchar_t* kGameAsText = L"3590";

// Valve's interface "STEAMAPPS_INTERFACE_VERSION003", which this steam_api.dll hands out: only its order matters, and only what we ask has its real form.
class SteamApps {
public:
    virtual bool IsSubscribed() = 0;
    virtual bool IsLowViolence() = 0;
    virtual bool IsCybercafe() = 0;
    virtual bool IsVacBanned() = 0;
    virtual const char* Language() = 0;
    virtual const char* Languages() = 0;
    virtual bool IsSubscribedTo(unsigned app) = 0;
};

template <class Function> Function FunctionOf(HMODULE library, const char* name) { return reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(library, name))); }

std::filesystem::path SteamFolder() {
    wchar_t folder[MAX_PATH];
    DWORD size = sizeof folder;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, folder, &size) != ERROR_SUCCESS) return {};
    return folder;
}

// Steam may have several folders for games; it lists them in a file of lines such as  "path"  "D:\\Games".
std::vector<std::filesystem::path> SteamLibraries(const std::filesystem::path& steam) {
    std::vector<std::filesystem::path> libraries{steam};
    std::ifstream list(steam / "steamapps/libraryfolders.vdf");
    const std::regex pathLine(R"re(^\s*"path"\s+"(.*)"\s*$)re"), twoStrokes(R"(\\\\)");
    for (std::string line; std::getline(list, line);) {
        std::smatch found;
        if (!std::regex_match(line, found, pathLine)) continue;
        const std::string folder = std::regex_replace(found[1].str(), twoStrokes, "\\");
        libraries.emplace_back(std::u8string(folder.begin(), folder.end()));
    }
    return libraries;
}
}  // namespace

Ownership AskSteam(const std::filesystem::path& gameFolder) {
    const HMODULE library = LoadLibraryExW((gameFolder / "steam_api.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!library) return Ownership::NoSteam;
    const auto isRunning = FunctionOf<bool(__cdecl*)()>(library, "SteamAPI_IsSteamRunning"), start = FunctionOf<bool(__cdecl*)()>(library, "SteamAPI_Init");
    const auto apps = FunctionOf<SteamApps*(__cdecl*)()>(library, "SteamApps");
    if (!isRunning || !start || !apps || !isRunning()) return Ownership::NoSteam;
    SetEnvironmentVariableW(L"SteamAppId", kGameAsText);  // which game is asking; Steam sets it itself when it starts one
    if (!start()) return Ownership::NoSteam;
    SteamApps* const service = apps();
    return service && service->IsSubscribedTo(kGame) ? Ownership::Owned : Ownership::NotOwned;
}

std::filesystem::path FindInstalledGame() {
    const std::filesystem::path steam = SteamFolder();
    if (steam.empty()) return {};
    for (const std::filesystem::path& library : SteamLibraries(steam)) {
        const std::filesystem::path folder = library / "steamapps/common/Plants Vs Zombies";
        std::error_code ignored;
        if (std::filesystem::exists(folder / "PlantsVsZombies.exe", ignored)) return folder;
    }
    return {};
}
}  // namespace own_program
