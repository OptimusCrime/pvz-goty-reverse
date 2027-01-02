// See paths.h.
#include "portable/paths.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "portable/alphabet.h"

namespace portable {
namespace fs = std::filesystem;
namespace {
fs::path FromUtf8Path(const std::string& words) { return fs::path(std::u8string(words.begin(), words.end())); }

#ifndef _WIN32
bool IsSameName(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b, [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y)); });
}
// The same path with the capitals that the disk has, as far as it is there.
fs::path WithRightCapitals(const fs::path& wanted) {
    std::error_code ignored;
    if (fs::exists(wanted, ignored)) return wanted;
    fs::path found;
    for (const fs::path& part : wanted) {
        const fs::path next = found / part;
        if (!fs::exists(next, ignored)) {
            const std::string name = part.string();
            for (const fs::directory_entry& entry : fs::directory_iterator(found.empty() ? fs::path(".") : found, ignored)) {
                if (!IsSameName(entry.path().filename().string(), name)) continue;
                found /= entry.path().filename();
                break;
            }
            if (!fs::exists(found, ignored) || !IsSameName(found.filename().string(), name)) found = next;
            continue;
        }
        found = next;
    }
    return found;
}
#endif
fs::path Variable(const char* name) {
#ifdef _WIN32
    char* value = nullptr;
    std::size_t size = 0;
    if (_dupenv_s(&value, &size, name) != 0 || !value) return {};
    const fs::path path = value;
    std::free(value);
    return path;
#else
    const char* const value = std::getenv(name);
    return value ? fs::path(value) : fs::path();
#endif
}
}  // namespace

fs::path SystemPath(std::string_view gamePath) {
    std::string words = ToUtf8(gamePath);
#ifdef _WIN32
    return FromUtf8Path(words);
#else
    std::ranges::replace(words, '\\', '/');
    return WithRightCapitals(FromUtf8Path(words));
#endif
}
std::string GamePath(const fs::path& path) {
    const std::u8string words = path.u8string();
    return FromUtf8(std::string(words.begin(), words.end()));
}

fs::path DataFolder() {
#if defined(_WIN32)
    return Variable("ProgramData");  // where the original has them, too
#elif defined(__APPLE__)
    return Variable("HOME") / "Library/Application Support";
#else
    const fs::path given = Variable("XDG_DATA_HOME");
    return given.empty() ? Variable("HOME") / ".local/share" : given;
#endif
}
fs::path DesktopFolder() {
#ifdef _WIN32
    return Variable("USERPROFILE") / "Desktop";
#else
    return Variable("HOME") / "Desktop";
#endif
}
}  // namespace portable
