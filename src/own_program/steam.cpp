// See steam.h.
#include "own_program/steam.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <cstdlib>
#include <fstream>
#include <regex>
#include <vector>

namespace own_program {
namespace {
constexpr unsigned kGame = 3590;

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

#ifdef _WIN32
using Library = HMODULE;
Library Load(const std::filesystem::path& file) { return LoadLibraryExW(file.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH); }
template <class Function> Function FunctionOf(Library library, const char* name) { return reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(library, name))); }

std::filesystem::path SteamFolder() {
    wchar_t folder[MAX_PATH];
    DWORD size = sizeof folder;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, folder, &size) != ERROR_SUCCESS) return {};
    return folder;
}
#else
using Library = void*;
Library Load(const std::filesystem::path& file) { return dlopen(file.c_str(), RTLD_NOW); }
template <class Function> Function FunctionOf(Library library, const char* name) { return reinterpret_cast<Function>(dlsym(library, name)); }

std::filesystem::path SteamFolder() {
    const char* const home = std::getenv("HOME");
    if (!home) return {};
#ifdef __APPLE__
    constexpr const char* kFolders[] = {"Library/Application Support/Steam"};
#else
    constexpr const char* kFolders[] = {".local/share/Steam", ".steam/steam", "snap/steam/common/.local/share/Steam", ".var/app/com.valvesoftware.Steam/.local/share/Steam"};
#endif
    std::error_code ignored;
    for (const char* const folder : kFolders)
        if (const auto steam = std::filesystem::path(home) / folder; std::filesystem::exists(steam / "steamapps", ignored)) return steam;
    return {};
}
#endif
// Steam's own library with 64 bits.
#if defined(_WIN32)
constexpr const char* kClientLibrary = "steamclient64.dll";
#elif defined(__APPLE__)
constexpr const char* kClientLibrary = "Steam.AppBundle/Steam/Contents/MacOS/steamclient.dylib";
#else
constexpr const char* kClientLibrary = "linux64/steamclient.so";
#endif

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

#ifndef _M_IX86
// The game's folder has steam_api.dll for 32 bits only. It does nothing else than ask the running Steam through Steam's own library, which is there for 64 bits too; so that is asked directly.
namespace {
// Valve's interface "SteamClient020"; as above only the order matters. The numbers stand for the connection and the user that is signed in.
class SteamClient {
public:
    virtual int OpenConnection() = 0;
    virtual bool CloseConnection(int connection) = 0;
    virtual int SignedInUser(int connection) = 0;
    virtual int OtherUser(int* connection, int kind) = 0;
    virtual void LetUserGo(int connection, int user) = 0;
    virtual void* UserService(int user, int connection, const char* version) = 0;
    virtual void* ServerService(int user, int connection, const char* version) = 0;
    virtual void SetAddress(const void* address, unsigned short port) = 0;
    virtual void* FriendsService(int user, int connection, const char* version) = 0;
    virtual void* UtilityService(int connection, const char* version) = 0;
    virtual void* MatchService(int user, int connection, const char* version) = 0;
    virtual void* MatchServersService(int user, int connection, const char* version) = 0;
    virtual void* AnyService(int user, int connection, const char* version) = 0;
};
}  // namespace

// No connection: Steam is not running, or nobody is signed in.
Ownership AskSteam(const std::filesystem::path&) {
    const Library library = Load(SteamFolder() / kClientLibrary);
    if (!library) return Ownership::NoSteam;
    const auto make = FunctionOf<void* (*)(const char*, int*)>(library, "CreateInterface");
    auto* const client = make ? static_cast<SteamClient*>(make("SteamClient020", nullptr)) : nullptr;
    const int connection = client ? client->OpenConnection() : 0;
    const int user = connection ? client->SignedInUser(connection) : 0;
    if (!user) return Ownership::NoSteam;
    auto* const service = static_cast<SteamApps*>(client->AnyService(user, connection, "STEAMAPPS_INTERFACE_VERSION008"));
    const bool isOwned = service && service->IsSubscribedTo(kGame);
    client->LetUserGo(connection, user);
    client->CloseConnection(connection);
    return isOwned ? Ownership::Owned : Ownership::NotOwned;
}
#else
Ownership AskSteam(const std::filesystem::path& gameFolder) {
    const Library library = Load(gameFolder / "steam_api.dll");
    if (!library) return Ownership::NoSteam;
    const auto isRunning = FunctionOf<bool (*)()>(library, "SteamAPI_IsSteamRunning"), start = FunctionOf<bool (*)()>(library, "SteamAPI_Init");
    const auto apps = FunctionOf<SteamApps* (*)()>(library, "SteamApps");
    if (!isRunning || !start || !apps || !isRunning()) return Ownership::NoSteam;
    SetEnvironmentVariableA("SteamAppId", std::to_string(kGame).c_str());  // which game is asking; Steam sets it itself when it starts one
    if (!start()) return Ownership::NoSteam;
    SteamApps* const service = apps();
    return service && service->IsSubscribedTo(kGame) ? Ownership::Owned : Ownership::NotOwned;
}
#endif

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
