// What the test of the card found is kept in Windows' registry, and read as long as card and wishes are the same; lists of cards that are not wanted (re/framework_textures.md).
#include "game_data.h"
#include <cstring>
#include <optional>

#include "framework/graphics/direct3d_tester.h"
#include "framework/library.h"

namespace pvzre {  // written elsewhere
Text* String_Trim(Text* result, const Text* text);
struct Program; void SexyAppBase_DemoSyncString(Program* program, Text* text);
struct Program; void SexyAppBase_DemoSyncBoolean(Program* program, bool* value);
int String_FindNoCase(const char* letters, const char* wanted);
}  // namespace pvzre

namespace pvzre::graphics {
void D3DTester_CleanUp(Tester* tester);
bool D3DTester_Init(Tester* tester, void* window, void* directDraw);
bool D3DTester_TestAll(Tester* tester);

namespace {
enum class Kind : std::uint32_t { Letters = 1, Bytes = 3, Number = 4 };  // of a value of the registry
constexpr std::uintptr_t kReadValue = 0x6D5018, kWriteValue = 0x6D5000;  // of Windows
constexpr int kVersion = 2, kMostLetters = 0x1000;

constexpr GameTextAt kVersionName{0x6FD4B8};
constexpr GameTextAt kLeastName{0x6FD4C0};
constexpr GameTextAt kWantedName{0x6FD4D0};
constexpr GameTextAt kCardName{0x6FD4E0};
constexpr GameTextAt kErrorName{0x6FD4EC};
constexpr GameTextAt kNoticeName{0x6FD4FC};

// The value's length, if it could be read.
std::optional<std::uint32_t> Read(const Tester* tester, const char* name, Kind kind, void* value, std::uint32_t room) {
    if (CallLibrary<int>(WindowsFunction(kReadValue), 0, tester->settings, name, nullptr, &kind, value, &room) != 0) return std::nullopt;
    return room;
}
bool HasNumber(const Tester* tester, const char* name, int expected) {
    int value = 0;
    return Read(tester, name, Kind::Number, &value, sizeof value) && value == expected;
}
bool ReadText(const Tester* tester, const char* name, Text* text) {
    char letters[kMostLetters];
    if (!Read(tester, name, Kind::Letters, letters, sizeof letters)) return false;
    String_AssignC(text, letters);
    return true;
}

void Write(const Tester* tester, const char* name, Kind kind, const void* value, std::uint32_t length) { CallLibrary<int>(WindowsFunction(kWriteValue), 0, tester->settings, name, 0, kind, value, length); }
void WriteNumber(const Tester* tester, const char* name, int value) { Write(tester, name, Kind::Number, &value, sizeof value); }
void WriteText(const Tester* tester, const char* name, const Text& text) { Write(tester, name, Kind::Letters, LettersOf(text), static_cast<std::uint32_t>(text.size) + 1); }

inline void SexyAppBase_DemoSyncString(void* app, Text* text) { return Same<void>(static_cast<void (*)(Program*, Text*)>(pvzre::SexyAppBase_DemoSyncString), app, text); }
inline void SexyAppBase_DemoSyncBoolean(void* app, bool* value) { return Same<void>(static_cast<void (*)(Program*, bool*)>(pvzre::SexyAppBase_DemoSyncBoolean), app, value); }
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
    while (!Library_FileAtEnd(file) && Library_ReadLine(letters, sizeof letters, file)) {
        OwnText line, trimmed;
        String_AssignC(&line, letters);
        String_Trim(&trimmed, &line);
        if (trimmed.size != 0 && String_FindNoCase(card, LettersOf(trimmed)) >= 0) return true;
    }
    return false;
}
REPLACE(0x56F680, 8, D3DTester_IsCardListed, ecx, s0, s1)

// Whether the card may be used: not in the list of bad ones, and in that of the good ones. Without such a list a new driver or a known maker is enough.
bool D3DTester_CheckCardLists(Tester* tester, const char* card) {
    const char* const kBadCards = GameText(0x6FD504);
    const char* const kGoodCards = GameText(0x6FD510);
    const char* const kToRead = GameText(0x6F9FC0);
    constexpr std::uintptr_t kMakers[] = {0x6FD518, 0x6FD520, 0x6FD528};
    constexpr int kNewDriver = 2002;  // the year
    enum class Listed { NoList, No, Yes };
    const auto look = [&](const char* name) {
        void* const file = Library_OpenFile(name, kToRead);
        if (!file) return Listed::NoList;
        const bool found = D3DTester_IsCardListed(tester, file, card);
        Library_CloseFile(file);
        return found ? Listed::Yes : Listed::No;
    };
    if (look(kBadCards) == Listed::Yes) return false;
    if (const Listed good = look(kGoodCards); good != Listed::NoList) return good == Listed::Yes;
    if (tester->driverYear >= kNewDriver) return true;
    for (const std::uintptr_t maker : kMakers)
        if (String_FindNoCase(card, GameText(maker)) >= 0) return true;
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
            tester->works = CallLibrary<int>(WindowsFunction(kReadValue), 0, tester->settings, kErrorName.Letters(), nullptr, nullptr, nullptr, nullptr) != 0;  // nothing kept yet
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
