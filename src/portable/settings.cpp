// The registry, kept as lines of a text file beside the players:
//   software\popcap\plantsvszombies\musicvolume=number 85
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <string>

#include "portable/functions.h"
#include "portable/handles.h"
#include "portable/paths.h"

namespace portable {
namespace {
enum Kind : std::uint32_t { kLetters = 1, kNumber = 4 };
enum Answer : int { kDone = 0, kNotThere = 2, kMoreThere = 234 };
constexpr std::uint32_t kCurrentUser = 0x80000001;
constexpr std::string_view kNumberMark = "number ", kLettersMark = "text ";

struct Value { std::uint32_t kind; std::string bytes; };
using Values = std::map<std::string, Value, std::less<>>;
std::mutex g_lock;

std::filesystem::path SettingsFile() { return DataFolder() / "PopCap Games" / "settings.txt"; }

// A line break or a backslash in a text would break the file's form.
std::string Escaped(std::string_view text) {
    std::string escaped;
    for (const char letter : text) {
        if (letter == '\n') escaped += "\\n";
        else if (letter == '\\') escaped += "\\\\";
        else escaped += letter;
    }
    return escaped;
}
std::string Unescaped(std::string_view text) {
    std::string plain;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\\' || i + 1 == text.size()) plain += text[i];
        else plain += text[++i] == 'n' ? '\n' : text[i];
    }
    return plain;
}

Values ReadValues() {
    Values values;
    std::ifstream file(SettingsFile(), std::ios::binary);
    for (std::string line; std::getline(file, line);) {
        const std::size_t middle = line.find('=');
        if (middle == line.npos) continue;
        std::string_view value = std::string_view(line).substr(middle + 1);
        if (value.starts_with(kNumberMark)) {
            value.remove_prefix(kNumberMark.size());
            std::uint32_t number = 0;
            std::from_chars(value.data(), value.data() + value.size(), number);
            values[line.substr(0, middle)] = {kNumber, std::string(reinterpret_cast<const char*>(&number), sizeof number)};
        } else if (value.starts_with(kLettersMark)) {
            values[line.substr(0, middle)] = {kLetters, Unescaped(value.substr(kLettersMark.size()))};
        }
    }
    return values;
}
Values& AllValues() {
    static Values values = ReadValues();
    return values;
}
// First beside it, so that the old file stays if the writing stops half way.
void WriteValues() {
    const std::filesystem::path path = SettingsFile(), fresh = path.string() + ".new";
    std::error_code ignored;
    std::filesystem::create_directories(path.parent_path(), ignored);
    {
        std::ofstream file(fresh, std::ios::binary);
        for (const auto& [name, value] : AllValues()) {
            file << name << '=';
            if (value.kind == kNumber) {
                std::uint32_t number = 0;
                std::memcpy(&number, value.bytes.data(), std::min(value.bytes.size(), sizeof number));
                file << kNumberMark << number << '\n';
            } else file << kLettersMark << Escaped(value.bytes) << '\n';
        }
        if (!file) return;
    }
    std::filesystem::rename(fresh, path, ignored);
}

std::string Small(std::string_view name) {
    std::string small(name);
    std::ranges::transform(small, small.begin(), [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
    return small;
}
struct Folder : Kept {
    std::string name;
    explicit Folder(std::string name) : name(std::move(name)) {}
};
bool IsThere(const std::string& folder) {
    const auto first = AllValues().lower_bound(folder + '\\');
    return first != AllValues().end() && first->first.starts_with(folder + '\\');
}

int Open(std::uint32_t root, const char* name, int, int, void** folder) {
    const std::scoped_lock held(g_lock);
    std::string wanted = Small(name);
    if (root != kCurrentUser || !IsThere(wanted)) return kNotThere;
    *folder = Keep(std::make_unique<Folder>(std::move(wanted)));
    return kDone;
}
int OpenSimply(std::uint32_t root, const char* name, void** folder) { return Open(root, name, 0, 0, folder); }
// There is no folder without a value: it begins to be there with its first.
int Make(std::uint32_t root, const char* name, int, const char*, int, int, void*, void** folder, std::uint32_t* isNew) {
    constexpr std::uint32_t kMade = 1;
    if (root != kCurrentUser) return kNotThere;
    *folder = Keep(std::make_unique<Folder>(Small(name)));
    if (isNew) *isNew = kMade;
    return kDone;
}
int Close(void* folder) { return LetGo(folder) ? kDone : kNotThere; }

int Write(void* handle, const char* name, int, std::uint32_t kind, const char* bytes, std::uint32_t length) {
    const auto* const folder = KeptAs<Folder>(handle);
    if (!folder) return kNotThere;
    const std::scoped_lock held(g_lock);
    AllValues()[folder->name + '\\' + Small(name)] = {kind, std::string(bytes, length)};
    WriteValues();
    return kDone;
}
int Read(void* handle, const char* name, void*, std::uint32_t* kind, char* room, std::uint32_t* length) {
    const auto* const folder = KeptAs<Folder>(handle);
    if (!folder) return kNotThere;
    const std::scoped_lock held(g_lock);
    const auto found = AllValues().find(folder->name + '\\' + Small(name));
    if (found == AllValues().end()) return kNotThere;
    const auto& [itsKind, bytes] = found->second;
    if (kind) *kind = itsKind;
    const std::uint32_t space = length ? *length : 0;
    if (length) *length = static_cast<std::uint32_t>(bytes.size());
    if (!room) return kDone;
    if (bytes.size() > space) return kMoreThere;
    std::ranges::copy(bytes, room);
    return kDone;
}
int Erase(void* handle, const char* name) {
    const auto* const folder = KeptAs<Folder>(handle);
    if (!folder) return kNotThere;
    const std::scoped_lock held(g_lock);
    if (AllValues().erase(folder->name + '\\' + Small(name)) == 0) return kNotThere;
    WriteValues();
    return kDone;
}
}  // namespace

Functions SettingFunctions() {
    static const Named kFunctions[] = {
        {"RegOpenKeyExA", Open}, {"RegOpenKeyA", OpenSimply}, {"RegCreateKeyExA", Make}, {"RegCloseKey", Close},
        {"RegSetValueExA", Write}, {"RegQueryValueExA", Read}, {"RegDeleteValueA", Erase},
    };
    return kFunctions;
}
}  // namespace portable
