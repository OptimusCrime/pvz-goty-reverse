// Files and folders on the disk, the folder for the player's data, versions of Windows (re/framework_app.md).
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"

namespace pvzre {
using namespace misc;
using windows::FoundFile, windows::Handle;
bool Windows_IsVistaOrLater();
namespace {
constexpr int kLongestPath = 256;
ORIGINAL(0x6A677B, char*, Library_CurrentFolder, (char* room, int letters), STACK(1) STACK(0))
ORIGINAL(0x6A6543, int, Library_MakeFolder, (const char* path), STACK(0))
ORIGINAL(0x6C0512, int, Library_RemoveFolder, (const char* path), STACK(0))
ORIGINAL(0x68EAD7, void*, Library_NewBlock, (std::size_t size), STACK(0))
Text* const g_dataFolder = reinterpret_cast<Text*>(0x7E3988);  // where this player's files go; empty: beside the game

// The version of Windows, asked for once.
struct VersionInfo { std::uint32_t size, major, minor, build, platform; char rest[0x9C - 20]; };
constexpr std::uint32_t kPlatform9x = 1, kVista = 6, kOlderSize = 0x94;
struct VersionQuestion { bool open, yes; };
bool& g_asksFor9x = *reinterpret_cast<bool*>(0x72DA98);
bool& g_asksForVista = *reinterpret_cast<bool*>(0x72DA99);
bool& g_is9x = *reinterpret_cast<bool*>(0x7E3EC8);
bool& g_isVista = *reinterpret_cast<bool*>(0x7E3EC9);
template <class Test> bool AnswerOnce(bool& open, bool& answer, Test test) {
    if (!open) return answer;
    VersionInfo info{};
    info.size = sizeof info;
    if (!windows::Call<int>(windows::kVersion, &info)) {
        info.size = kOlderSize;
        if (!windows::Call<int>(windows::kVersion, &info)) return false;
    }
    open = false;
    return answer = test(info);
}
}  // namespace

bool Windows_IsWindows9x() { return AnswerOnce(g_asksFor9x, g_is9x, [](const VersionInfo& v) { return v.platform == kPlatform9x; }); }
REPLACE(0x605350, 0, Windows_IsWindows9x, eax)
bool Windows_IsVistaOrLater() { return AnswerOnce(g_asksForVista, g_isVista, [](const VersionInfo& v) { return v.major >= kVista; }); }
REPLACE(0x6053F0, 0, Windows_IsVistaOrLater, eax)

Text* AppData_GetFolder(Text* result) { return String_Copy(result, g_dataFolder); }
REPLACE(0x605490, 0, AppData_GetFolder, s0)
void AppData_SetFolder(const Text* folder) {
    if (!Windows_IsVistaOrLater()) return;
    LocalText path(folder);
    if (Length(path) != 0 && !IsSlash(Letters(path)[Length(path) - 1])) String_AddChar(&path, '\\');
    String_AssignString(g_dataFolder, &path);
}
REPLACE_VOID(0x6054C0, 0, AppData_SetFolder, s0)

Text* File_GetCurrentFolder(Text* result) {
    char room[kLongestPath];
    return String_FromC(result, Library_CurrentFolder(room, kLongestPath));
}
REPLACE(0x606580, 0, File_GetCurrentFolder, s0)

bool File_Exists(const Text* path, bool* maybeIsFolder) {
    FoundFile found;
    const Handle search = windows::Call<Handle>(windows::kFindFirst, Letters(*path), &found);
    if (search == windows::kNoFile) return false;
    if (maybeIsFolder) *maybeIsFolder = found.IsFolder();
    windows::Call<int>(windows::kFindClose, search);
    return true;
}
REPLACE(0x606B20, 0, File_Exists, s0, s1)

// Every folder on the way that is missing.
void File_MakeFolders(const Text* path) {
    LocalText whole(path);
    for (int from = 0;;) {
        int end = from;
        while (end < Length(whole) && !IsSlash(Letters(whole)[end])) ++end;
        if (end >= Length(whole)) break;
        from = end + 1;
        LocalText part([&](Text* t) { String_Part(t, &whole, 0, end); });
        Library_MakeFolder(Letters(part));
    }
    Library_MakeFolder(Letters(whole));
}
REPLACE_VOID(0x606B90, 0, File_MakeFolders, s0)

// A folder with all that is in it. Says whether everything could be deleted.
bool File_DeleteTree(const Text* folder) {
    bool good = true;
    LocalText start(folder);
    if (Length(start) < 2) return false;
    String_AppendC(&start, "\\");  // meant to be left out behind a slash; the original asks whether the last letter is both kinds of slash at once
    FoundFile found;
    Handle search;
    {
        LocalText pattern([&](Text* t) { String_Concat(t, &start, "*.*"); });
        search = windows::Call<Handle>(windows::kFindFirst, Letters(pattern), &found);
    }
    if (search == windows::kNoFile) return false;
    do {
        if (found.IsFolder()) {
            if (Same(found.name, ".") || Same(found.name, "..")) continue;
            LocalText inner([&](Text* t) { String_Concat(t, &start, found.name); });
            if (!File_DeleteTree(&inner)) good = false;
        } else {
            LocalText file([&](Text* t) { String_Concat(t, &start, found.name); });
            if (!windows::Call<int>(windows::kDeleteFile, Letters(file))) good = false;
        }
    } while (windows::Call<int>(windows::kFindNext, search, &found));
    windows::Call<int>(windows::kFindClose, search);
    if (Library_RemoveFolder(Letters(*folder)) == 0) good = false;  // slip: 0 means that it is gone
    return good;
}
REPLACE(0x606870, 0, File_DeleteTree, s0)

// Lets every user of the computer change this file or folder. Older versions of Windows do not have it: then nothing happens.
bool File_AllowAllAccess(const Text* path) {
    constexpr std::uint32_t kAllRights = 0x1FFFFF, kSetAccess = 2, kFilesAndFoldersInside = 3, kDescriptorVersion = 1, kDescriptorSize = 0x14, kAccessPart = 4;
    struct Entry { std::uint32_t rights, mode, inheritance; void* several; int operation, form, type; void* who; };
    struct Authority { std::uint8_t value[6]; };
    enum : int { SetSecurity, SetList, InitDescriptor, MakeUser, MakeList, FreeUser, kFunctions };
    constexpr const char* kNames[kFunctions] = {"SetFileSecurityA", "SetSecurityDescriptorDacl", "InitializeSecurityDescriptor", "AllocateAndInitializeSid", "SetEntriesInAclA", "FreeSid"};
    const Handle library = windows::Call<Handle>(windows::kLoadLibrary, "advapi32.dll");
    if (!library) return false;
    void* functions[kFunctions];
    bool all = true, good = false;
    for (int i = 0; i < kFunctions; ++i) all &= (functions[i] = windows::Call<void*>(windows::kFunctionOfLibrary, library, kNames[i])) != nullptr;
    if (all) {
        const auto call = [&](int which, auto... arguments) { return CallLibrary<int>(functions, 4 * which, arguments...); };
        void* everyone = nullptr;
        const Authority world{{0, 0, 0, 0, 0, 1}};
        if (call(MakeUser, &world, 1, 0, 0, 0, 0, 0, 0, 0, 0, &everyone)) {
            Entry entry{};
            entry.rights = kAllRights; entry.mode = kSetAccess; entry.inheritance = kFilesAndFoldersInside;
            entry.type = 5; entry.who = everyone;
            void* list = nullptr;
            if (call(MakeList, 1, &entry, 0, &list) == 0) {
                void* const descriptor = Library_NewBlock(kDescriptorSize);
                good = call(InitDescriptor, descriptor, kDescriptorVersion) && call(SetList, descriptor, 1, list, 0) && call(SetSecurity, Letters(*path), kAccessPart, descriptor);
            }
        }
    }
    windows::Call<int>(windows::kFreeLibrary, library);
    return good;
}
REPLACE(0x6066A0, 0, File_AllowAllAccess, s0)
}  // namespace pvzre
