// See surroundings.h.
#include "own_program/surroundings.h"

#include <cstdarg>
#include <cstdio>

#include "pvzre/system.h"

#ifdef PVZRE_PORTABLE
#include <SDL3/SDL.h>
#endif

namespace own_program {
namespace {
constexpr const char* kTitle = "Plants vs. Zombies";
}  // namespace

#ifdef PVZRE_PORTABLE
std::filesystem::path OwnFolder() {
    const char* const folder = SDL_GetBasePath();
    if (!folder) return std::filesystem::current_path();
    const std::string words = folder;
    return std::filesystem::path(std::u8string(words.begin(), words.end()));
}
void Tell(const std::string& words) {
    if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kTitle, words.c_str(), nullptr)) Log("%s", words.c_str());
}
#else
std::filesystem::path OwnFolder() {
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    return std::filesystem::path(self).parent_path();
}
void Tell(const std::string& words) { MessageBoxA(nullptr, words.c_str(), kTitle, MB_ICONERROR); }
#endif

void Log(const char* format, ...) {
    std::FILE* const file = pvzre::OpenFile(OwnFolder() / "pvz.log", "ab");
    if (!file) return;
    std::va_list values;
    va_start(values, format);
    std::vfprintf(file, format, values);
    va_end(values);
    std::fputc('\n', file);
    std::fclose(file);
}
}  // namespace own_program
