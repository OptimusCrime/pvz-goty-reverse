// See imports.h: what the game gets for Steam's functions where there is no steam_api.dll for it.
#include <cstring>

#include "own_program/imports.h"

namespace own_program {
namespace {
bool SteamHasAgreed() { return true; }
void* NoSteamService() { return nullptr; }
// The game tells Steam's client where its warnings go, without asking whether there is one.
void* SteamClientWithoutAnswers() {
    constexpr int kFunctions = 32;
    static void* table[kFunctions];
    static void** object = table;
    for (void*& function : table) function = reinterpret_cast<void*>(NoSteamService);
    return &object;
}
}  // namespace

void* SteamFunctionWithoutAnswers(const char* name) {
    if (std::strcmp(name, "SteamAPI_Init") == 0) return reinterpret_cast<void*>(SteamHasAgreed);
    return std::strcmp(name, "SteamClient") == 0 ? reinterpret_cast<void*>(SteamClientWithoutAnswers) : reinterpret_cast<void*>(NoSteamService);
}
}  // namespace own_program
