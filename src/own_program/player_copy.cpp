// See player_copy.h.
#include "own_program/player_copy.h"
#include "own_program/silent_music.h"

#include <windows.h>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
#include "game_build.h"
#include "pvzre/game_data.h"
#include "pvzre/replace.h"

#ifdef _M_IX86
using pvzre::Replacement;
__declspec(allocate(".repl$a")) extern const Replacement g_firstOfOurs{0, nullptr, nullptr};
__declspec(allocate(".repl$z")) extern const Replacement g_lastOfOurs{0, nullptr, nullptr};
extern "C" __declspec(dllexport) const Replacement* const pvzre_table[2] = {&g_firstOfOurs, &g_lastOfOurs};  // for tools/emutest.py
#endif

namespace own_program {
namespace {
constexpr std::size_t kGameInWrapper = 0x1A71A2;  // the game is a second program inside the file
constexpr std::uint8_t kStop = 0xCC, kJump = 0xE9, kReturn = 0xC3, kReturnAndPop = 0xC2;
std::string g_programPath;  // what the game takes for its own file

template <class T> T* At(std::uint32_t address) { return reinterpret_cast<T*>(pvzre::InPlayerCopy(address)); }

std::vector<std::uint8_t> ReadWhole(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw NoCopy("PlantsVsZombies.exe can not be read.");
    return {std::istreambuf_iterator<char>(file), {}};
}

// A part of the file that is really in it, or NoCopy.
std::span<const std::uint8_t> Part(std::span<const std::uint8_t> file, std::size_t from, std::size_t size) {
    if (from > file.size() || size > file.size() - from) throw NoCopy("PlantsVsZombies.exe is not complete.");
    return file.subspan(from, size);
}
template <class Record> const Record& RecordAt(std::span<const std::uint8_t> file, std::size_t from) { return *reinterpret_cast<const Record*>(Part(file, from, sizeof(Record)).data()); }

const IMAGE_NT_HEADERS32& HeadOf(std::span<const std::uint8_t> game) {
    const auto& start = RecordAt<IMAGE_DOS_HEADER>(game, 0);
    if (start.e_magic != IMAGE_DOS_SIGNATURE) throw NoCopy("This is another edition of the game. The Game of the Year edition from Steam is needed.");
    const auto& head = RecordAt<IMAGE_NT_HEADERS32>(game, start.e_lfanew);
    if (head.Signature != IMAGE_NT_SIGNATURE || head.FileHeader.TimeDateStamp != kGameTimestamp || head.OptionalHeader.ImageBase != kWhole.from)
        throw NoCopy("This is another build of the game than the one this program knows.");
    return head;
}

#ifndef PVZRE_OWN_PLACES
void WriteJump(std::uint32_t at, const void* to) {
    *At<std::uint8_t>(at) = kJump;
    const std::uint32_t distance = reinterpret_cast<std::uint32_t>(to) - (at + 1 + sizeof distance);
    std::memcpy(At<std::uint8_t>(at + 1), &distance, sizeof distance);
}

// Places of the original where nothing happens; they stand in many tables. `taken`: bytes they take off the stack.
enum class Answer { None, No, Yes };
struct EmptyPlace { std::uint32_t address; std::uint16_t taken; Answer answer = Answer::None; };
constexpr EmptyPlace kEmptyPlaces[] = {{0x491B40, 12}, {0x523660, 0}, {0x535F90, 4}, {0x5563E0, 0, Answer::Yes}, {0x57AE10, 36}, {0x5CE810, 0}, {0x62FCE0, 8, Answer::No}, {0x62FCF0, 12}, {0x62FD00, 4}, {0x62FD10, 20}, {0x62FD20, 16}};
constexpr std::uint32_t kPassedOn[][2] = {{0x532EF0, 0x54D270}};  // only jumps to another place

void WriteEmpty(const EmptyPlace& place) {
    constexpr std::uint8_t kSetAnswer = 0xB0;  // mov al, ...
    std::uint8_t* at = At<std::uint8_t>(place.address);
    if (place.answer != Answer::None) {
        *at++ = kSetAnswer;
        *at++ = place.answer == Answer::Yes;
    }
    if (place.taken == 0) {
        *at = kReturn;
    } else {
        *at = kReturnAndPop;
        std::memcpy(at + 1, &place.taken, sizeof place.taken);
    }
}

#endif

// The game asks Windows about "itself"; its own file and its pictures for the pointer are meant.
HMODULE WINAPI ModuleOf(const char* name) { return name ? GetModuleHandleA(name) : At<std::remove_pointer_t<HMODULE>>(kWhole.from); }
DWORD WINAPI PathOfModule(HMODULE module, char* room, DWORD size) {
    if (module && module != ModuleOf(nullptr)) return GetModuleFileNameA(module, room, size);
    if (size == 0) return 0;
    const DWORD letters = (std::min)(static_cast<DWORD>(g_programPath.size()), size - 1);
    std::memcpy(room, g_programPath.data(), letters);
    room[letters] = 0;
    return letters;
}
struct StandIn { const char* name; void* ours; };
#ifndef _M_IX86
// In 64 bits kernel32 does not hand these out, the compiler writes them itself.
LONG WINAPI CountUp(volatile LONG* number) { return InterlockedIncrement(number); }
LONG WINAPI CountDown(volatile LONG* number) { return InterlockedDecrement(number); }
LONG WINAPI Exchange(volatile LONG* number, LONG value) { return InterlockedExchange(number, value); }
LONG WINAPI ExchangeIfSame(volatile LONG* number, LONG value, LONG expected) { return InterlockedCompareExchange(number, value, expected); }
#endif
const StandIn kStandIns[] = {
    {"GetModuleHandleA", reinterpret_cast<void*>(ModuleOf)},
    {"GetModuleFileNameA", reinterpret_cast<void*>(PathOfModule)},
#ifndef _M_IX86
    {"InterlockedIncrement", reinterpret_cast<void*>(CountUp)},
    {"InterlockedDecrement", reinterpret_cast<void*>(CountDown)},
    {"InterlockedExchange", reinterpret_cast<void*>(Exchange)},
    {"InterlockedCompareExchange", reinterpret_cast<void*>(ExchangeIfSame)},
    {"GetWindowLongA", reinterpret_cast<void*>(GetWindowLongPtrA)},  // the window keeps the address of the program
    {"SetWindowLongA", reinterpret_cast<void*>(SetWindowLongPtrA)},
    {"LoadLibraryA", reinterpret_cast<void*>(LoadLibraryOrSilentMusic)},
    {"FreeLibrary", reinterpret_cast<void*>(FreeLibraryOrSilentMusic)},
    {"GetProcAddress", reinterpret_cast<void*>(FunctionOrSilentMusic)},
#endif
};

#ifndef _M_IX86
// There is no steam_api.dll for 64 bits beside the game. Whether the game is owned the running Steam has said before (steam.cpp); its cloud and its achievements are not connected yet.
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
void* SteamFunction(const char* name) {
    if (std::strcmp(name, "SteamAPI_Init") == 0) return reinterpret_cast<void*>(SteamHasAgreed);
    return std::strcmp(name, "SteamClient") == 0 ? reinterpret_cast<void*>(SteamClientWithoutAnswers) : reinterpret_cast<void*>(NoSteamService);
}
#endif

void* FindFunction(HMODULE library, const IMAGE_THUNK_DATA32& wanted) {
    if (IMAGE_SNAP_BY_ORDINAL32(wanted.u1.Ordinal)) return reinterpret_cast<void*>(GetProcAddress(library, MAKEINTRESOURCEA(IMAGE_ORDINAL32(wanted.u1.Ordinal))));
    const char* const name = At<IMAGE_IMPORT_BY_NAME>(kWhole.from + wanted.u1.AddressOfData)->Name;
    for (const StandIn& standIn : kStandIns)
        if (std::strcmp(standIn.name, name) == 0) return standIn.ours;
    return reinterpret_cast<void*>(GetProcAddress(library, name));
}

#ifndef PVZRE_OWN_PLACES
void Protect(Room room, DWORD how) {
    DWORD before;
    if (!VirtualProtect(At<void>(room.from), room.to - room.from, how, &before)) throw NoCopy("Windows does not give the memory that the game needs.");
}
#endif

// Memory of `kWhole`'s size, to write into.
void MakeRoom() {
#ifdef PVZRE_OWN_PLACES
    static_assert(kWhole.from == pvzre::kFirstPlace && kWhole.to <= pvzre::kBehindPlaces);
#else
    Protect(kWhole, PAGE_READWRITE);
#endif
}

#ifndef PVZRE_OWN_PLACES
LONG CALLBACK TellMissingPlace(EXCEPTION_POINTERS* stop) {
    const auto at = reinterpret_cast<std::uint32_t>(stop->ExceptionRecord->ExceptionAddress);
    if (stop->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT || at < kCode.from || at >= kCode.to) return EXCEPTION_CONTINUE_SEARCH;
    char words[160];
    wsprintfA(words, "The game needs a part that this program does not have yet (0x%X, called from 0x%X).", at, *reinterpret_cast<const std::uint32_t*>(stop->ContextRecord->Esp));
    MessageBoxA(nullptr, words, "Plants vs. Zombies", MB_ICONERROR);
    TerminateProcess(GetCurrentProcess(), 1);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif
}  // namespace

void PlaceData(const std::filesystem::path& program) {
    const std::vector<std::uint8_t> file = ReadWhole(program);
    const std::span<const std::uint8_t> game = Part(file, kGameInWrapper, file.size() > kGameInWrapper ? file.size() - kGameInWrapper : 0);
    const IMAGE_NT_HEADERS32& head = HeadOf(game);
    g_programPath = program.string();

    MakeRoom();
    const auto header = Part(game, 0, head.OptionalHeader.SizeOfHeaders);  // Windows finds the pictures for the pointer through it
    std::copy(header.begin(), header.end(), At<std::uint8_t>(kWhole.from));
    const IMAGE_SECTION_HEADER* const sections = IMAGE_FIRST_SECTION(&head);
    for (int i = 0; i < head.FileHeader.NumberOfSections; ++i) {
        const IMAGE_SECTION_HEADER& section = sections[i];
        if (section.Characteristics & IMAGE_SCN_MEM_EXECUTE) continue;  // the code stays where it is
        const std::uint32_t to = kWhole.from + section.VirtualAddress;
        const auto bytes = Part(game, section.PointerToRawData, section.SizeOfRawData);
        if (to < kCode.to || to > kWhole.to || bytes.size() > kWhole.to - to) throw NoCopy("PlantsVsZombies.exe is not as expected.");
        std::copy(bytes.begin(), bytes.end(), At<std::uint8_t>(to));
    }
#ifndef PVZRE_OWN_PLACES
    std::memset(At<void>(kCode.from), kStop, kCode.to - kCode.from);
#endif
}

void ConnectImports(const std::filesystem::path& gameFolder) {
    const auto& head = *At<IMAGE_NT_HEADERS32>(kWhole.from + At<IMAGE_DOS_HEADER>(kWhole.from)->e_lfanew);
    const std::uint32_t list = head.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    for (const auto* from = At<IMAGE_IMPORT_DESCRIPTOR>(kWhole.from + list); from->Name; ++from) {
        const char* const name = At<char>(kWhole.from + from->Name);
        const auto* wanted = At<IMAGE_THUNK_DATA32>(kWhole.from + from->OriginalFirstThunk);
        auto* slot = static_cast<void**>(pvzre::WindowsFunction(kWhole.from + from->FirstThunk));
#ifndef _M_IX86
        if (_stricmp(name, "steam_api.dll") == 0) {
            for (; wanted->u1.AddressOfData; ++wanted, ++slot) {
                *slot = SteamFunction(At<IMAGE_IMPORT_BY_NAME>(kWhole.from + wanted->u1.AddressOfData)->Name);
            }
            continue;
        }
#endif
        const std::filesystem::path beside = gameFolder / name;
        std::error_code ignored;
        const HMODULE library = std::filesystem::exists(beside, ignored) ? LoadLibraryExW(beside.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) : LoadLibraryA(name);
        if (!library) throw NoCopy(std::string(name) + " is missing.");
        for (; wanted->u1.AddressOfData; ++wanted, ++slot) {
            *slot = FindFunction(library, *wanted);
            if (!*slot) throw NoCopy(std::string(name) + " does not have everything that the game needs.");
        }
    }
}

#ifdef PVZRE_OWN_PLACES  // nobody looks for a function at the original's addresses
void PlaceOurFunctions() {}
void CloseCode() {}
#else
void PlaceOurFunctions() {
    for (const EmptyPlace& place : kEmptyPlaces) WriteEmpty(place);
    for (const auto& [from, to] : kPassedOn) WriteJump(from, At<void>(to));
    for (const Replacement* row = &g_firstOfOurs + 1; row < &g_lastOfOurs; ++row)
        if (row->address) WriteJump(row->address, reinterpret_cast<const void*>(row->entry));  // the linker may leave empty room between
}

void CloseCode() {
    Protect(kCode, PAGE_EXECUTE_READ);
    FlushInstructionCache(GetCurrentProcess(), At<void>(kCode.from), kCode.to - kCode.from);
    AddVectoredExceptionHandler(1, TellMissingPlace);
}
#endif

bool WindowsFindsPictures() {
    constexpr int kGamesPointer = 104;
    const HINSTANCE game = ModuleOf(nullptr);
    return LoadIconA(game, "IDI_MAIN_ICON") && LoadCursorA(game, MAKEINTRESOURCEA(kGamesPointer));
}
}  // namespace own_program
