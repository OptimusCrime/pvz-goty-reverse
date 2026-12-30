// The version of a program file, old recordings, what a screen saver says about its errors, and the end of the program's own memory (re/framework_app.md).
#include "framework/app/program_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* AppData_GetFolder(Text* result);
void File_MakeFolders(const Text* path);
void Random_CountForbidden(bool leaves);
namespace {
struct NumberNode { NumberNode *left, *above, *right; int value; bool black, isEnd; };
using NumberSet = Tree<NumberNode>;
ORIGINAL(0x5E96D0, void, Numbers_Construct, (NumberSet* set, const void* order, const void* memory), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5E52B0, void, Numbers_Add, (NumberSet* set, void* result, const int* number), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5BEE80, void, Numbers_Clear, (NumberSet* set), REG(ecx, 0))
ORIGINAL(0x40A7A0, void, Numbers_FreeOwner, (NumberSet* set), REG(eax, 0))
ORIGINAL(0x5CC3F0, void, Program_Destruct, (Program* program), REG(ecx, 0))
ORIGINAL(0x607010, Text*, Text_WithNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0B5D, int, Library_Scan, (const char* text, const char* pattern, int* number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x6A0FA1, void*, Disk_OpenFile, (const char* path, const char* mode), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, Disk_CloseFile, (void* file), STACK(0))
ORIGINAL(0x6A60A1, char*, Library_TimeOfDay, (char* room), STACK(0))
ORIGINAL(0x6A2696, int, Library_PrintLine, (void* file, const char* pattern, const char* words, const char* time, std::uint32_t moment), STACK(4) STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x68EAD7, void*, NewRoom, (std::size_t size), STACK(0))

struct LocalNumbers : NumberSet {
    LocalNumbers() { char order, memory; Numbers_Construct(this, &order, &memory); }
    LocalNumbers(const LocalNumbers&) = delete; LocalNumbers& operator=(const LocalNumbers&) = delete;
    ~LocalNumbers() { Numbers_Clear(this); Numbers_FreeOwner(this); }
    int Smallest() const { return end->left->value; }
    int Largest() const { return end->right->value; }
};

// The three functions of version.dll, looked up once.
struct VersionLibrary {
    std::uint32_t (__stdcall* sizeOf)(const char* path, void* unused);
    int (__stdcall* read)(const char* path, std::uint32_t unused, std::uint32_t size, void* room);
    int (__stdcall* find)(const void* room, const char* what, const char** value, std::uint32_t* length);
};
VersionLibrary& TheVersionLibrary() {
    VersionLibrary& library = *reinterpret_cast<VersionLibrary*>(0x7E3E88);
    if (!library.sizeOf) {
        void*& loaded = *reinterpret_cast<void**>(0x731CE8);
        library.sizeOf = Call<decltype(library.sizeOf)>(kFunctionOfLibrary, loaded, "GetFileVersionInfoSizeA");
        library.read = Call<decltype(library.read)>(kFunctionOfLibrary, loaded, "GetFileVersionInfoA");
        library.find = Call<decltype(library.find)>(kFunctionOfLibrary, loaded, "VerQueryValueA");
    }
    return library;
}
}  // namespace

Text* SexyAppBase_GetProductVersion(Program* program, Text* result, const Text* path) {
    static_cast<void>(program);
    constexpr const char* kPlaces[] = {"\\StringFileInfo\\040904B0\\ProductVersion", "\\StringFileInfo\\040904E4\\ProductVersion"};
    const VersionLibrary& library = TheVersionLibrary();
    LocalText version;
    std::uint32_t size = library.sizeOf(Letters(*path), nullptr);
    if (size > 0) {
        void* const room = NewRoom(size);
        library.read(Letters(*path), 0, size, room);
        for (const char* const place : kPlaces) {
            const char* value;
            if (!library.find(room, place, &value, &size)) continue;
            String_AssignC(&version, value);
            break;
        }
        FreeBlock(room);
    }
    return String_Copy(result, &version);
}
REPLACE(0x5CE930, 8, SexyAppBase_GetProductVersion, ecx, s0, s1)

// The highest number among the recordings; if as many as may be kept are there, the lowest goes.
int SexyAppBase_RemoveOldDemos(const Text* start, int kept, bool removes) {
    constexpr const char* kPattern = "%d.dmo";
    FoundFile found;
    Handle search;
    {
        LocalText all([start](Text* t) { String_Concat(t, start, "*.dmo"); });
        search = Call<Handle>(kFindFirst, Letters(all), &found);
    }
    if (search == kNoFile) return 0;
    LocalNumbers numbers;
    do {
        int number = 0;
        bool isOne;
        {
            LocalText pattern([start](Text* t) { String_Concat(t, start, kPattern); });
            isOne = Library_Scan(found.name, Letters(pattern), &number) == 1;
        }
        struct { void* owner; void* node; bool isNew; } added;
        if (isOne) Numbers_Add(&numbers, &added, &number);
    } while (Call<int>(kFindNext, search, &found) != 0);
    Call<int>(kFindClose, search);
    if (static_cast<int>(numbers.count) > kept - 1 && removes) {
        LocalText pattern([start](Text* t) { String_Concat(t, start, kPattern); });
        LocalText path([&](Text* t) { Text_WithNumber(t, Letters(pattern), numbers.Smallest()); });
        Call<int>(kDeleteFile, Letters(path));
    }
    return numbers.count == 0 ? 0 : numbers.Largest();
}
REPLACE(0x5DE610, 0, SexyAppBase_RemoveOldDemos, s0, s1, s2)

// A screen saver can not show a box: its errors go into a file, begun anew with each run.
void SexyAppBase_LogScreenSaverError(Program* program, const Text* error) {
    static_cast<void>(program);
    bool& isFirst = *reinterpret_cast<bool*>(0x72D823);
    const char* const mode = isFirst ? "w" : "a+";
    isFirst = false;
    LocalText path([](Text* t) {
        LocalText folder([](Text* f) { AppData_GetFolder(f); });
        String_Concat(t, &folder, "ScrError.txt");
    });
    {
        LocalText folder([](Text* f) { AppData_GetFolder(f); });
        File_MakeFolders(&folder);
    }
    void* const file = Disk_OpenFile(Letters(path), mode);
    if (!file) return;
    char time[0x200];
    const std::uint32_t moment = Call<std::uint32_t>(kTickCount);
    Library_PrintLine(file, "%s %s %u\n", Letters(*error), Library_TimeOfDay(time), moment);
    Disk_CloseFile(file);
}
REPLACE_VOID(0x5D5C30, 4, SexyAppBase_LogScreenSaverError, ecx, s0)

Program* SexyAppBase_Delete(Program* program, std::uint32_t how) {
    constexpr std::uint32_t kAlsoMemory = 1;
    Program_Destruct(program);
    if (how & kAlsoMemory) FreeBlock(program);
    return program;
}
REPLACE(0x5CC190, 4, SexyAppBase_Delete, ecx, s0)

struct HeldFile { void* file; };
HeldFile* DemoCriticalFile_Hold(HeldFile* held, void* file) {
    held->file = file;
    return held;
}
REPLACE(0x5CDC60, 4, DemoCriticalFile_Hold, ecx, s0)
void DemoCriticalFile_Close(HeldFile* held) { Disk_CloseFile(held->file); }
REPLACE_VOID(0x5CDC80, 0, DemoCriticalFile_Close, ecx)
void SexyAppBase_LeaveNoRandomPart(Program*) { Random_CountForbidden(true); }
REPLACE_VOID(0x5CAD40, 0, SexyAppBase_LeaveNoRandomPart, ecx)
}  // namespace pvzre
