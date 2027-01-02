// See functions.h.
#include "portable/functions.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace portable {
namespace {
void* Find(Functions functions, std::string_view name) {
    const auto found = std::ranges::find_if(functions, [name](const Named& one) { return name == one.name; });
    return found == functions.end() ? nullptr : found->function;
}

struct Library { std::string_view file; Functions (*functions)(); };
Library g_libraries[] = {{"ddraw.dll", DirectDrawLibrary}, {"dsound.dll", DirectSoundLibrary}, {"bass.dll", MusicLibrary}, {"shell32.dll", FolderLibrary}, {"version.dll", VersionLibrary}};
}  // namespace

void* FunctionNamed(std::string_view name) {
    constexpr std::array kAll{ClockFunctions, FileFunctions, LockFunctions, SettingFunctions, SystemFunctions, PointerFunctions, LetterFunctions, MessageBoxFunctions, WindowFunctions};
    for (const auto functions : kAll)
        if (void* const found = Find(functions(), name)) return found;
    return nullptr;
}

void* LibraryNamed(std::string_view file) {
    const std::size_t folder = file.find_last_of("\\/");
    if (folder != file.npos) file.remove_prefix(folder + 1);
    const auto isSame = [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; };
    const auto found = std::ranges::find_if(g_libraries, [&](const Library& library) { return std::ranges::equal(file, library.file, isSame); });
    return found == std::end(g_libraries) ? nullptr : found;
}
void* FunctionOf(void* library, std::string_view name) { return library ? Find(static_cast<const Library*>(library)->functions(), name) : nullptr; }
}  // namespace portable
