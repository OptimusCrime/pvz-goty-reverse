// See player_copy.h.
#include "own_program/player_copy.h"
#include "own_program/imports.h"
#include "own_program/program_file.h"

#ifndef PVZRE_OWN_PLACES
#include <windows.h>
#endif
#include <algorithm>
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

const ProgramHead& HeadOf(std::span<const std::uint8_t> game) {
    const auto& start = RecordAt<ProgramStart>(game, 0);
    if (start.mark != ProgramStart::kMark) throw NoCopy("This is another edition of the game. The Game of the Year edition from Steam is needed.");
    const auto& head = RecordAt<ProgramHead>(game, start.head);
    if (head.mark != ProgramHead::kMark || head.madeAt != kGameTimestamp || head.base != kWhole.from)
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
    const ProgramHead& head = HeadOf(game);
    KeepProgramPath(program);

    MakeRoom();
    const auto header = Part(game, 0, head.headSize);  // Windows finds the pictures for the pointer through it
    std::copy(header.begin(), header.end(), At<std::uint8_t>(kWhole.from));
    for (const ProgramPart& part : head.Parts()) {
        if (part.kind & ProgramPart::kCode) continue;  // it stays where it is
        const std::uint32_t to = kWhole.from + part.place;
        const auto bytes = Part(game, part.inFile, part.sizeInFile);
        if (to < kCode.to || to > kWhole.to || bytes.size() > kWhole.to - to) throw NoCopy("PlantsVsZombies.exe is not as expected.");
        std::copy(bytes.begin(), bytes.end(), At<std::uint8_t>(to));
    }
#ifndef PVZRE_OWN_PLACES
    std::memset(At<void>(kCode.from), kStop, kCode.to - kCode.from);
#endif
}

void ConnectImports(const std::filesystem::path& gameFolder) {
    const auto& head = *At<ProgramHead>(kWhole.from + At<ProgramStart>(kWhole.from)->head);
    for (const auto* from = At<ImportedLibrary>(kWhole.from + head.imports.place); from->name; ++from) {
        const char* const library = At<char>(kWhole.from + from->name);
        const auto* wanted = At<std::uint32_t>(kWhole.from + from->wanted);
        auto* slot = static_cast<void**>(pvzre::WindowsFunction(kWhole.from + from->functions));
        for (; *wanted; ++wanted, ++slot) {
            constexpr std::uint32_t kByNumber = 0x80000000;
            constexpr int kBeforeName = 2;
            const bool isNumber = *wanted & kByNumber;
            *slot = FindImport(gameFolder, library, isNumber ? Import{static_cast<int>(*wanted & 0xFFFF), nullptr} : Import{0, At<char>(kWhole.from + *wanted + kBeforeName)});
            if (!*slot) throw NoCopy(std::string(library) + " does not have everything that the game needs.");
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
}  // namespace own_program
