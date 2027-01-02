// What the system says of itself, blocks of memory, libraries, the clipboard, and what is only answered so that the game goes on.
#include <SDL3/SDL.h>

#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

#include "portable/alphabet.h"
#include "portable/functions.h"
#include "portable/paths.h"

#ifdef _WIN32
extern "C" __declspec(dllimport) char* __stdcall GetCommandLineA();
#endif

namespace portable {
namespace {
#ifndef _WIN32
std::string g_commandLine = "pvz";
#endif
// ---- the system
struct Version { std::uint32_t size, major, minor, build, platform; char words[128]; };
int TellVersion(Version* version) {
    constexpr std::uint32_t kNotWindows9x = 2;  // Windows 8, as today's Windows says to programs of that age
    version->major = 6;
    version->minor = 2;
    version->build = 9200;
    version->platform = kNotWindows9x;
    version->words[0] = '\0';
    return 1;
}
int ProcessNumber() { return 1; }  // only for names that nobody outside sees
#ifdef _WIN32
const char* CommandLine() { return ::GetCommandLineA(); }
#else
const char* CommandLine() { return g_commandLine.c_str(); }
#endif
int LastError() { return 0; }
int StartObjects(void*) { return 0; }
void TellDebugger(const char*) {}
int NoFolder(char* room, int) {
    if (room) *room = '\0';
    return 0;
}
int NoWideFolder(int, char16_t* room) {
    if (room) *room = u'\0';
    return 0;
}
int No() { return 0; }

// Pages and files are shown by whatever the player's system shows them with.
Word Show(void*, const char*, const char* page, const char*, const char*, int) {
    constexpr Word kWentWell = 33, kFailed = 2;
    std::string address = ToUtf8(page);
    if (address.find("://") == address.npos) {
        const std::u8string path = std::filesystem::absolute(SystemPath(page)).generic_u8string();
        address = "file://" + std::string(path.starts_with(u8'/') ? "" : "/") + std::string(path.begin(), path.end());
    }
    return SDL_OpenURL(address.c_str()) ? kWentWell : kFailed;
}

// ---- numbers and letters
int TimesAndDivided(int number, int times, int by) {
    if (by == 0) return -1;
    const std::int64_t product = std::int64_t{number} * times, half = std::abs(by) / 2;
    return static_cast<int>((product + ((product < 0) != (by < 0) ? -half : half) * (by < 0 ? -1 : 1)) / by);
}
int ToWide(int, int, const char* letters, int length, char16_t* wide, int room) {
    const int count = length < 0 ? static_cast<int>(std::strlen(letters)) + 1 : length;
    if (room == 0) return count;
    if (room < count) return 0;
    for (int i = 0; i < count; ++i) wide[i] = static_cast<char16_t>(LetterOf(static_cast<unsigned char>(letters[i])));
    return count;
}

// ---- blocks of memory; the clipboard gets its text in them
void* NewBlock(int, std::size_t size) { return std::calloc(1, size); }
void* LockBlock(void* block) { return block; }
int UnlockBlock(void*) { return 1; }
void* FreeBlock(void* block) {
    std::free(block);
    return nullptr;
}

std::set<void*> g_inClipboard;  // blocks that the game has given away; one may stand for several kinds
int OpenClipboard(void*) { return 1; }
int CloseClipboard() { return 1; }
int EmptyClipboard() {
    for (void* const block : g_inClipboard) std::free(block);
    g_inClipboard.clear();
    return 1;
}
constexpr int kPlainText = 1;
void* SetClipboard(int kind, void* block) {
    g_inClipboard.insert(block);
    if (kind == kPlainText) SDL_SetClipboardText(ToUtf8(static_cast<const char*>(block)).c_str());
    return block;
}
void* FromClipboard(int kind) {
    static std::string text;  // stays until the next time, as the system's own does
    if (kind != kPlainText || !SDL_HasClipboardText()) return nullptr;
    char* const words = SDL_GetClipboardText();
    text = FromUtf8(words);
    SDL_free(words);
    return text.data();
}

// ---- libraries
void* Load(const char* name) { return LibraryNamed(name); }
void* LoadWide(const char16_t*) { return nullptr; }  // only the one for JPEG 2000, which does not come with the game
int Unload(void*) { return 1; }
void* FunctionIn(void* library, const char* name) { return FunctionOf(library, name); }

// ---- the loudness of the whole computer: it stays the player's own affair, so it is always full and never changed
#pragma pack(push, 1)
struct Loudness { std::uint32_t size, control, channels; Word items; std::uint32_t itemSize; std::uint32_t* value; };  // as Windows has it
#pragma pack(pop)
int MixerAgrees() { return 0; }
int TellLoudness(void*, Loudness* loudness, int) {
    constexpr std::uint32_t kFull = 65535;
    *loudness->value = kFull;
    return 0;
}
}  // namespace

#ifndef _WIN32
void KeepCommandLine(int count, char** words) {
    g_commandLine = "pvz";
    for (int i = 1; i < count; ++i) g_commandLine += " " + FromUtf8(words[i]);
}
#endif

Functions SystemFunctions() {
    static const Named kFunctions[] = {
        {"GetVersionExA", TellVersion}, {"GetCurrentProcessId", ProcessNumber}, {"GetCommandLineA", CommandLine}, {"GetLastError", LastError}, {"CoInitialize", StartObjects},
        {"OutputDebugStringA", TellDebugger}, {"GetSystemDirectoryA", NoFolder}, {"GetCurrentDirectoryW", NoWideFolder}, {"FileTimeToSystemTime", No}, {"WinExec", No}, {"PlaySoundA", No},
        {"ShellExecuteA", Show}, {"MulDiv", TimesAndDivided}, {"MultiByteToWideChar", ToWide},
        {"GlobalAlloc", NewBlock}, {"GlobalLock", LockBlock}, {"GlobalUnlock", UnlockBlock}, {"GlobalFree", FreeBlock},
        {"OpenClipboard", OpenClipboard}, {"CloseClipboard", CloseClipboard}, {"EmptyClipboard", EmptyClipboard}, {"SetClipboardData", SetClipboard}, {"GetClipboardData", FromClipboard},
        {"LoadLibraryA", Load}, {"LoadLibraryW", LoadWide}, {"FreeLibrary", Unload}, {"GetProcAddress", FunctionIn},
        {"FindResourceA", No}, {"LoadResource", No}, {"SizeofResource", No}, {"LockResource", No},  // the player's copy has nothing in it that the game looks for
        {"mixerOpen", MixerAgrees}, {"mixerGetDevCapsA", MixerAgrees}, {"mixerGetLineInfoA", MixerAgrees}, {"mixerGetLineControlsA", MixerAgrees}, {"mixerGetControlDetailsA", TellLoudness},
        {"mixerSetControlDetails", MixerAgrees}, {"mixerClose", MixerAgrees},
        {"ChangeDisplaySettingsA", No}, {"EnumDisplaySettingsA", No}, {"DialogBoxIndirectParamA", No},
    };
    return kFunctions;
}
}  // namespace portable
