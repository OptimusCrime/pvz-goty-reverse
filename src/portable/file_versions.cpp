// version.dll: which version a program's file says it is. The game asks only for that, and only of itself, so only that is looked for: the words behind the name, as they lie in the file.
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

#include "portable/functions.h"
#include "portable/paths.h"

namespace portable {
namespace {
constexpr std::string_view kWanted = "ProductVersion";

// The file has the name and the words in letters of two bytes; between them lie zeros up to the next place that can be divided by four.
std::string VersionIn(const char* path) {
    std::ifstream file(SystemPath(path), std::ios::binary);
    const std::string bytes{std::istreambuf_iterator<char>(file), {}};
    std::string name;
    for (const char letter : kWanted) name.append({letter, '\0'});
    std::size_t at = bytes.find(name);
    if (at == bytes.npos) return {};
    at += name.size();
    while (at < bytes.size() && bytes[at] == '\0') ++at;
    std::string version;
    for (; at + 1 < bytes.size() && bytes[at] != '\0'; at += 2) version += bytes[at];
    return version;
}

std::uint32_t SizeOf(const char* path, std::uint32_t* unused) {
    if (unused) *unused = 0;
    const std::string version = VersionIn(path);
    return version.empty() ? 0 : static_cast<std::uint32_t>(version.size() + 1);
}
int Read(const char* path, std::uint32_t, std::uint32_t size, char* room) {
    if (size == 0) return 0;
    const std::size_t length = VersionIn(path).copy(room, size - 1);
    room[length] = '\0';
    return 1;
}
int Find(const char* room, const char* what, const char** value, std::uint32_t* length) {
    if (!std::string_view(what).ends_with(kWanted)) return 0;
    *value = room;
    *length = static_cast<std::uint32_t>(std::strlen(room) + 1);
    return 1;
}
}  // namespace

Functions VersionLibrary() {
    static const Named kFunctions[] = {{"GetFileVersionInfoSizeA", SizeOf}, {"GetFileVersionInfoA", Read}, {"VerQueryValueA", Find}};
    return kFunctions;
}
}  // namespace portable
