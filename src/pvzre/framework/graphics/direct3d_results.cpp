// What the test of the card found is kept in Windows' registry, and read as long as card and wishes are the same; lists of cards that are not wanted (re/framework_textures.md).
#include <cstring>
#include <optional>

#include "framework/graphics/direct3d_tester.h"

namespace pvzre::graphics {
void D3DTester_CleanUp(Tester* tester);
bool D3DTester_Init(Tester* tester, void* window, void* directDraw);
bool D3DTester_TestAll(Tester* tester);

namespace {
enum class Kind : std::uint32_t { Letters = 1, Bytes = 3, Number = 4 };  // of a value of the registry
constexpr std::uintptr_t kReadValue = 0x6D5018, kWriteValue = 0x6D5000;  // of Windows
constexpr int kVersion = 2, kMostLetters = 0x1000;

const char* Letters(std::uintptr_t address) { return reinterpret_cast<const char*>(address); }
const char* const kVersionName = Letters(0x6FD4B8);
const char* const kLeastName = Letters(0x6FD4C0);
const char* const kWantedName = Letters(0x6FD4D0);
const char* const kCardName = Letters(0x6FD4E0);
const char* const kErrorName = Letters(0x6FD4EC);
const char* const kNoticeName = Letters(0x6FD4FC);

// The value's length, if it could be read.
std::optional<std::uint32_t> Read(const Tester* tester, const char* name, Kind kind, void* value, std::uint32_t room) {
    if (CallLibrary<int>(reinterpret_cast<void*>(kReadValue), 0, tester->settings, name, nullptr, &kind, value, &room) != 0) return std::nullopt;
    return room;
}
bool HasNumber(const Tester* tester, const char* name, int expected) {
    int value = 0;
    return Read(tester, name, Kind::Number, &value, sizeof value) && value == expected;
}
bool ReadText(const Tester* tester, const char* name, Text* text) {
    char letters[kMostLetters];
    if (!Read(tester, name, Kind::Letters, letters, sizeof letters)) return false;
    String_AssignLetters(text, letters);
    return true;
}

void Write(const Tester* tester, const char* name, Kind kind, const void* value, std::uint32_t length) { CallLibrary<int>(reinterpret_cast<void*>(kWriteValue), 0, tester->settings, name, 0, kind, value, length); }
void WriteNumber(const Tester* tester, const char* name, int value) { Write(tester, name, Kind::Number, &value, sizeof value); }
void WriteText(const Tester* tester, const char* name, const Text& text) { Write(tester, name, Kind::Letters, LettersOf(text), static_cast<std::uint32_t>(text.size) + 1); }

ORIGINAL(0x6A0FA1, void*, File_Open, (const char* name, const char* how), STACK(1) STACK(0))
ORIGINAL(0x6A102F, int, File_Close, (void* file), STACK(0))
ORIGINAL(0x6A4B8F, int, File_IsAtEnd, (void* file), STACK(0))
ORIGINAL(0x6A5047, char*, File_ReadLine, (char* line, int room, void* file), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x605C80, Text*, String_Trim, (Text* result, const Text* text), STACK(1) STACK(0))
ORIGINAL(0x607D80, int, String_FindNoCase, (const char* letters, const char* wanted), STACK(1) STACK(0))
THIS_AND(0x5CE040, void, SexyAppBase_DemoSyncString, (void* app, Text* text), STACK(1))
THIS_AND(0x5CE0E0, void, SexyAppBase_DemoSyncBoolean, (void* app, bool* value), STACK(1))
}  // namespace

// Whether the results of an earlier test hold: the same version of it, the same limits, the same card.
bool D3DTester_ReadResults(Tester* tester) {
    tester->works = true;
    if (!tester->settings || !HasNumber(tester, kVersionName, kVersion) || !HasNumber(tester, kLeastName, tester->leastMemory) || !HasNumber(tester, kWantedName, tester->wantedMemory)) return false;
    char card[sizeof tester->card];
    if (Read(tester, kCardName, Kind::Bytes, card, sizeof card) != sizeof card || std::memcmp(card, tester->card, sizeof card) != 0) return false;
    if (!ReadText(tester, kErrorName, &tester->error) || !ReadText(tester, kNoticeName, &tester->notice)) return false;
    tester->works = false;
    return tester->error.size == 0;
}
REPLACE(0x56F200, 0, D3DTester_ReadResults, ecx)

void D3DTester_WriteResults(Tester* tester) {
    if (!tester->settings) return;
    WriteNumber(tester, kVersionName, kVersion);
    WriteNumber(tester, kLeastName, tester->leastMemory);
    WriteNumber(tester, kWantedName, tester->wantedMemory);
    Write(tester, kCardName, Kind::Bytes, tester->card, sizeof tester->card);
    WriteText(tester, kErrorName, tester->error);
    WriteText(tester, kNoticeName, tester->notice);
}
REPLACE_VOID(0x56F500, 0, D3DTester_WriteResults, ecx)

// Whether a line of the file is a part of the card's name.
bool D3DTester_IsCardListed(Tester* tester, void* file, const char* card) {
    static_cast<void>(tester);
    char letters[4000];
    while (!File_IsAtEnd(file) && File_ReadLine(letters, sizeof letters, file)) {
        OwnText line, trimmed;
        String_AssignLetters(&line, letters);
        String_Trim(&trimmed, &line);
        if (trimmed.size != 0 && String_FindNoCase(card, LettersOf(trimmed)) >= 0) return true;
    }
    return false;
}
REPLACE(0x56F680, 8, D3DTester_IsCardListed, ecx, s0, s1)

// Whether the card may be used: not in the list of bad ones, and in that of the good ones. Without such a list a new driver or a known maker is enough.
bool D3DTester_CheckCardLists(Tester* tester, const char* card) {
    const char* const kBadCards = Letters(0x6FD504);
    const char* const kGoodCards = Letters(0x6FD510);
    const char* const kToRead = Letters(0x6F9FC0);
    constexpr std::uintptr_t kMakers[] = {0x6FD518, 0x6FD520, 0x6FD528};
    constexpr int kNewDriver = 2002;  // the year
    enum class Listed { NoList, No, Yes };
    const auto look = [&](const char* name) {
        void* const file = File_Open(name, kToRead);
        if (!file) return Listed::NoList;
        const bool found = D3DTester_IsCardListed(tester, file, card);
        File_Close(file);
        return found ? Listed::Yes : Listed::No;
    };
    if (look(kBadCards) == Listed::Yes) return false;
    if (const Listed good = look(kGoodCards); good != Listed::NoList) return good == Listed::Yes;
    if (tester->driverYear >= kNewDriver) return true;
    for (const std::uintptr_t maker : kMakers)
        if (String_FindNoCase(card, Letters(maker)) >= 0) return true;
    return false;
}
REPLACE(0x56F7A0, 4, D3DTester_CheckCardLists, ecx, s0)

// Tests the card, or takes what an earlier test found. A recording has its own results, those of the computer it was made on.
void D3DTester_TestOrReadResults(Tester* tester, void* window, void* directDraw) {
    constexpr int kReplays = 0x581;  // of the program
    char* const app = reinterpret_cast<char*>(g_newRecordsApp);
    if (!reinterpret_cast<const bool*>(app)[kReplays]) {
        tester->hasNewResults = false;
        if (D3DTester_Init(tester, window, directDraw)) D3DTester_TestAll(tester);
        else if (tester->mayKeepResults && !tester->hasNewResults) {
            tester->works = CallLibrary<int>(reinterpret_cast<void*>(kReadValue), 0, tester->settings, kErrorName, nullptr, nullptr, nullptr, nullptr) != 0;  // nothing kept yet
            tester->hasNewResults = true;
        }
        if (tester->hasNewResults) D3DTester_WriteResults(tester);
        D3DTester_CleanUp(tester);
    }
    SexyAppBase_DemoSyncString(app, &tester->error);
    SexyAppBase_DemoSyncString(app, &tester->notice);
    SexyAppBase_DemoSyncBoolean(app, &tester->works);
}
REPLACE_VOID(0x571AD0, 8, D3DTester_TestOrReadResults, ecx, s0, s1)
}  // namespace pvzre::graphics
