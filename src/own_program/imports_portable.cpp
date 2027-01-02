// See imports.h: our own functions in place of those of Windows (src/portable/).
#include "own_program/imports.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

#include "own_program/surroundings.h"
#include "portable/functions.h"
#include "portable/paths.h"
#include "pvzre/game_data.h"

namespace own_program {
namespace {
std::string g_programPath;

std::uintptr_t ModuleOf(const char* name) { return name ? 0 : pvzre::InPlayerCopy(pvzre::kFirstPlace); }  // the game itself, where its pictures are found (portable/pointers.cpp)
int PathOfModule(void*, char* room, int size) {
    if (size <= 0) return 0;
    const std::size_t letters = g_programPath.copy(room, static_cast<std::size_t>(size) - 1);
    room[letters] = '\0';
    return static_cast<int>(letters);
}
// The table has many functions that our code never asks for. Each gets an answer of its own, so that whoever does ask one of them is told which.
constexpr std::size_t kMostWithoutAnswer = 300;
std::string g_withoutAnswer[kMostWithoutAnswer];
template <std::size_t number> std::intptr_t NothingThere() {
    static const bool told = (Log("The game has asked Windows for %s, and there is no answer for it.", g_withoutAnswer[number].c_str()), true);
    return told ? 0 : 1;
}
void* WithoutAnswer(const std::string& name) {
    static const auto functions = []<std::size_t... numbers>(std::index_sequence<numbers...>) {
        return std::array{reinterpret_cast<void*>(NothingThere<numbers>)...};
    }(std::make_index_sequence<kMostWithoutAnswer>());
    static std::size_t used = 0;
    if (used == kMostWithoutAnswer) return nullptr;
    g_withoutAnswer[used] = name;
    return functions[used++];
}
}  // namespace

void* FindImport(const std::filesystem::path&, const char* library, const Import& wanted) {
    if (wanted.name) {
        if (std::string_view(library).starts_with("steam")) return SteamFunctionWithoutAnswers(wanted.name);
        if (std::strcmp(wanted.name, "GetModuleHandleA") == 0) return reinterpret_cast<void*>(ModuleOf);
        if (std::strcmp(wanted.name, "GetModuleFileNameA") == 0) return reinterpret_cast<void*>(PathOfModule);
        if (void* const found = portable::FunctionNamed(wanted.name)) return found;
    }
    return WithoutAnswer(wanted.name ? wanted.name : std::string(library) + " " + std::to_string(wanted.number));
}
void KeepProgramPath(const std::filesystem::path& program) { g_programPath = portable::GamePath(program); }
bool FindsPictures() {
    using Load = void* (*)(void* module, const char* name);
    constexpr std::uintptr_t kGamesPointer = 104;
    void* const game = reinterpret_cast<void*>(ModuleOf(nullptr));
    return reinterpret_cast<Load>(portable::FunctionNamed("LoadIconA"))(game, "IDI_MAIN_ICON") && reinterpret_cast<Load>(portable::FunctionNamed("LoadCursorA"))(game, reinterpret_cast<const char*>(kGamesPointer));
}
}  // namespace own_program
