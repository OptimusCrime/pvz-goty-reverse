// Files and folders, and memory that is seen through a file.
#include <sys/stat.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "framework/misc/windows_calls.h"
#include "portable/functions.h"
#include "portable/handles.h"
#include "portable/paths.h"
#include "portable/windows_time.h"

namespace portable {
namespace fs = std::filesystem;
namespace {
using pvzre::windows::FoundFile;

WindowsTime WrittenAt(const fs::path& path) {
#ifdef _WIN32
    struct _stat64 facts;
    if (_wstat64(path.c_str(), &facts) != 0) return {};
#else
    struct stat facts;
    if (stat(path.c_str(), &facts) != 0) return {};
#endif
    return WindowsTime::FromUnix(facts.st_mtime);
}

// ---- one file, only read: the game opens its archive this way and asks when a sound was written
struct OpenFile : Kept {
    fs::path path;
    std::uint32_t size;
    OpenFile(fs::path path, std::uint32_t size) : path(std::move(path)), size(size) {}
};
void* Open(const char* name, int, int, void*, int, int, void*) {
    const fs::path path = SystemPath(name);
    std::error_code failed;
    const auto size = fs::file_size(path, failed);
    return failed ? kNoHandle : Keep(std::make_unique<OpenFile>(path, static_cast<std::uint32_t>(size)));
}
std::uint32_t SizeOf(void* handle, std::uint32_t* upperHalf) {
    if (upperHalf) *upperHalf = 0;
    const auto* const file = KeptAs<OpenFile>(handle);
    return file ? file->size : ~0u;
}
int TimesOf(void* handle, WindowsTime* made, WindowsTime* read, WindowsTime* written) {
    const auto* const file = KeptAs<OpenFile>(handle);
    if (!file) return 0;
    for (WindowsTime* const time : {made, read, written})
        if (time) *time = WrittenAt(file->path);
    return 1;
}
int Close(void* handle) { return LetGo(handle); }

// ---- memory that holds a file, or has a name by which other parts of the program find it
using Bytes = std::vector<std::uint8_t>;
struct Mapping : Kept {
    std::shared_ptr<Bytes> bytes;
    explicit Mapping(std::shared_ptr<Bytes> bytes) : bytes(std::move(bytes)) {}
};
std::mutex g_lock;
std::map<std::string, std::shared_ptr<Bytes>> g_named;
std::map<const void*, std::shared_ptr<Bytes>> g_seen;  // kept as long as somebody looks at it

std::shared_ptr<Bytes> Whole(const OpenFile& file) {
    auto bytes = std::make_shared<Bytes>(file.size);
    std::ifstream(file.path, std::ios::binary).read(reinterpret_cast<char*>(bytes->data()), file.size);
    return bytes;
}
void* MakeMapping(void* file, void*, int, int, std::uint32_t size, const char* name) {
    if (const auto* const opened = KeptAs<OpenFile>(file)) return Keep(std::make_unique<Mapping>(Whole(*opened)));
    const std::scoped_lock held(g_lock);
    std::shared_ptr<Bytes>& bytes = g_named[name ? name : ""];
    if (!bytes || !name) bytes = std::make_shared<Bytes>(std::max(size, std::uint32_t{sizeof(void*)}));  // the game asks for the four bytes of an address, and has eight now
    return Keep(std::make_unique<Mapping>(bytes));
}
void* NoMapping(int, int, const char*) { return nullptr; }  // those of other games of the maker
void* See(void* handle, int, int, int, std::uint32_t) {
    const auto* const mapping = KeptAs<Mapping>(handle);
    if (!mapping) return nullptr;
    const std::scoped_lock held(g_lock);
    g_seen[mapping->bytes->data()] = mapping->bytes;
    return mapping->bytes->data();
}
int SeeNoMore(const void* bytes) {
    const std::scoped_lock held(g_lock);
    return g_seen.erase(bytes) != 0;
}

// ---- looking for files by a pattern
char Large(char letter) { return static_cast<char>(std::toupper(static_cast<unsigned char>(letter))); }
bool Fits(std::string_view name, std::string_view pattern) {
    if (pattern.empty()) return name.empty();
    if (pattern.front() == '*') return Fits(name, pattern.substr(1)) || (!name.empty() && Fits(name.substr(1), pattern));
    return !name.empty() && (pattern.front() == '?' || Large(pattern.front()) == Large(name.front())) && Fits(name.substr(1), pattern.substr(1));
}
struct Search : Kept {
    std::vector<FoundFile> found;
    std::size_t next = 0;
    bool Take(FoundFile* to) {
        if (next == found.size()) return false;
        *to = found[next++];
        return true;
    }
};
FoundFile Describe(const fs::path& path, const std::string& name) {
    constexpr std::uint32_t kFolder = 0x10, kOrdinary = 0x80;
    FoundFile facts{};
    std::error_code ignored;
    facts.kind = fs::is_directory(path, ignored) ? kFolder : kOrdinary;
    const WindowsTime written = WrittenAt(path);
    for (std::uint32_t* const time : {facts.created, facts.read, facts.written}) {
        time[0] = written.low;
        time[1] = written.high;
    }
    if (!facts.IsFolder()) facts.size = static_cast<std::uint32_t>(fs::file_size(path, ignored));
    name.copy(facts.name, sizeof facts.name - 1);
    return facts;
}
void* FindFirst(const char* wanted, FoundFile* first) {
    std::string_view pattern = wanted;
    const std::size_t end = pattern.find_last_of("\\/");
    const std::string_view folderName = end == pattern.npos ? "." : pattern.substr(0, end + 1);
    if (end != pattern.npos) pattern.remove_prefix(end + 1);
    if (pattern == "*.*") pattern = "*";
    const fs::path folder = SystemPath(folderName);

    auto search = std::make_unique<Search>();
    std::error_code ignored;
    if (pattern.find_first_of("*?") == pattern.npos) {
        const fs::path path = SystemPath(wanted);
        if (fs::exists(path, ignored)) search->found.push_back(Describe(path, GamePath(path.filename())));
    } else {
        for (const char* const itself : {".", ".."})
            if (Fits(itself, pattern)) search->found.push_back(Describe(folder / itself, itself));
        const auto before = static_cast<std::ptrdiff_t>(search->found.size());
        for (const fs::directory_entry& entry : fs::directory_iterator(folder, ignored))
            if (const std::string name = GamePath(entry.path().filename()); Fits(name, pattern)) search->found.push_back(Describe(entry.path(), name));
        // Windows gives them by their names, without minding capitals
        std::ranges::sort(search->found.begin() + before, search->found.end(), [](std::string_view a, std::string_view b) { return std::ranges::lexicographical_compare(a, b, {}, Large, Large); }, &FoundFile::name);
    }
    return search->Take(first) ? Keep(std::move(search)) : kNoHandle;
}
int FindNext(void* handle, FoundFile* next) {
    auto* const search = KeptAs<Search>(handle);
    return search && search->Take(next);
}

int Delete(const char* name) {
    std::error_code failed;
    return fs::remove(SystemPath(name), failed) && !failed;
}

// ---- folders of the system
int FolderOf(void*, int which, void*, std::uint32_t, char* path) {
    constexpr int kDesktop = 0, kLongest = 260;
    const std::string folder = GamePath(which == kDesktop ? DesktopFolder() : DataFolder());
    const std::size_t length = folder.copy(path, kLongest - 1);
    path[length] = '\0';
    return 0;
}
}  // namespace

Functions FileFunctions() {
    static const Named kFunctions[] = {
        {"CreateFileA", Open}, {"GetFileSize", SizeOf}, {"GetFileTime", TimesOf}, {"CloseHandle", Close},
        {"CreateFileMappingA", MakeMapping}, {"OpenFileMappingA", NoMapping}, {"MapViewOfFile", See}, {"UnmapViewOfFile", SeeNoMore},
        {"FindFirstFileA", FindFirst}, {"FindNextFileA", FindNext}, {"FindClose", Close}, {"DeleteFileA", Delete},
    };
    return kFunctions;
}
Functions FolderLibrary() {
    static const Named kFunctions[] = {{"SHGetFolderPathA", FolderOf}};
    return kFunctions;
}
}  // namespace portable
