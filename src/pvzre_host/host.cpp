// A program of our own that stands in for the game, to check that pvzre.dll joins a process rightly (tools/check_pvzre.py).
// It has memory where the game has its code. Every function that the DLL replaces is there a short one of ours that answers -1.
// Nothing of the game is in it. The check gives it the time stamp by which the DLL knows the game.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "game_build.h"
#include "replace.h"
#include "framework/misc/windows_calls.h"
#include "replay/clock.h"
#include "replay/draws.h"
#include "replay/play_start.h"
#include "replay/moves.h"
#include "replay/progress.h"
#include "replay/sounds.h"
#include "replay/world.h"

// The program itself lies at 0x300000, this behind it, over all of the game's place.
#pragma section(".game", read)  // the linker makes it writable and executable
__declspec(allocate(".game")) unsigned char g_space[0x600000] = {1};

static bool __fastcall NoPicture(void*) { return true; }
static void Jump(unsigned at, void* to) { auto* p = reinterpret_cast<unsigned char*>(at); p[0] = 0xE9; *reinterpret_cast<int*>(p + 1) = reinterpret_cast<int>(to) - static_cast<int>(at) - 5; }
static int CallWithEax(std::uint32_t address, int eax, int* ebxKept) {
    int result, kept;
    __asm { push ebx __asm mov ebx, 1234 __asm mov eax, eax __asm mov eax, [eax] __asm call address __asm mov result, eax __asm mov kept, ebx __asm pop ebx }
    *ebxKept = kept == 1234;
    return result;
}

// The world of playing back (replay/world.h): the cloud through the game's own slot, the data folder, a file written and erased.
struct Storage { virtual bool Write(const char*, const void*, int) = 0; virtual int Size(const char*) = 0; virtual int Read(const char*, void*, int) = 0; virtual bool Exists(const char*) = 0; virtual int Count() = 0; virtual const char* NameAndSize(int, int*) = 0; virtual bool Room(int*, int*) = 0; };
struct Text { int unknown0; const char* far_; int unknown8[3]; int length, room; };
static const char* g_folderSet = "";
static void __cdecl NoteFolder(const Text* t) { g_folderSet = _strdup(t->far_); }
static bool __fastcall Agree3(void*, void*, const Text*, const void*, unsigned) { return true; }
static bool __fastcall Agree1(void*, void*, const Text*) { return true; }
static void* __cdecl RealService() { return reinterpret_cast<void*>(1); }
static void PrepareWorld() {
    Jump(pvzre::kSetFolderAt, NoteFolder); Jump(pvzre::kWriteFileAt, Agree3); Jump(pvzre::kEraseFileAt, Agree1);
    *reinterpret_cast<void**>(pvzre::kStorageSlot) = *reinterpret_cast<void**>(pvzre::kStatsSlot) = reinterpret_cast<void*>(RealService);
}
// Pictures: the main loop asks for one after updates 1, 3, 4 and 5; which are drawn is up to the list.
static char g_pictures[64];
static bool __fastcall NotePicture(unsigned char* app) { char one[8]; sprintf_s(one, " %d", *reinterpret_cast<int*>(app + 0x4E4)); strcat_s(g_pictures, one); return true; }
static void TellPictures(unsigned char* app) {
    app[0x56B] = 1; *reinterpret_cast<int*>(app + 0x4E4) = 0;
    for (int i = 1; i <= 6; ++i) {
        reinterpret_cast<void(__thiscall*)(void*)>(0x4577A0)(app);
        if (i != 2 && i != 6) reinterpret_cast<bool(__thiscall*)(void*)>(pvzre::kDrawAt)(app);
    }
    FILETIME t; (*reinterpret_cast<void(WINAPI**)(FILETIME*)>(pvzre::kTimeSlot))(&t);
    printf("pictures%s\ntime %u %u\n", g_pictures, t.dwLowDateTime, *reinterpret_cast<unsigned*>(app + pvzre::kStartTimeOf));
}
// Sounds: the two places where the game asks, with a sound card whose sounds have all ended and which has no channel. In updates 1 and 2 each is asked twice.
static bool __fastcall NeverPlays(void*) { return false; }
static void* __fastcall NoChannel(void*, void*, unsigned) { return nullptr; }
static double __fastcall Quarter(void*) { return .25; }
static void PrepareSounds() {
    Jump(pvzre::kProgressAt, Quarter);
    *reinterpret_cast<void**>(pvzre::kTimeSlot) = reinterpret_cast<void*>(GetSystemTimeAsFileTime);
    Jump(pvzre::kSoundPlaysAt, NeverPlays); Jump(pvzre::kGetChannelAt, NoChannel);
    const unsigned char plays[] = {0xB8, 0x70, 0xB9, 0x62, 0, 0xFF, 0xD0, 0xC3}, channel[] = {0x6A, 5, 0xB8, 0xE0, 0xAC, 0x62, 0, 0xFF, 0xD0, 0xC3};  // mov eax, function; call eax; ret
    memcpy(reinterpret_cast<void*>(pvzre::kAskedForEnd - 7), plays, sizeof plays); memcpy(reinterpret_cast<void*>(pvzre::kAskedForChannel - 9), channel, sizeof channel);
}
static void TellSounds(unsigned char* app) {
    *reinterpret_cast<void**>(0x731CDC) = app; printf("sounds");
    for (int i = 1; i <= 2; ++i) {
        *reinterpret_cast<int*>(app + 0x4E4) = i;
        for (int k = 0; k < 2; ++k) printf(" %d%d", reinterpret_cast<bool(__thiscall*)(void*)>(pvzre::kAskedForEnd - 7)(app), reinterpret_cast<void*(__thiscall*)(void*)>(pvzre::kAskedForChannel - 9)(app) != nullptr);
    }
    auto progress = [app] { return reinterpret_cast<double(__thiscall*)(void*)>(pvzre::kProgressAt)(app); }; const double a = progress(), b = progress(), c = progress();
    printf(", loading %.2f %.2f %.2f, others %d\n", a, b, c, reinterpret_cast<bool(__thiscall*)(void*)>(pvzre::kSoundPlaysAt)(app));
}
// Mouse moves while recording: three messages, the second without a change of place.
static char g_moves[64];
static bool __fastcall NoteMove(void*, void*, int x, int y) { char one[16]; sprintf_s(one, " %d,%d", x, y); strcat_s(g_moves, one); return true; }
static void PrepareMoves() {
    const unsigned char handOn[] = {0xFF, 0x74, 0x24, 8, 0xFF, 0x74, 0x24, 8, 0xE8, 0, 0, 0, 0, 0xC2, 8, 0};  // push both; call WidgetManager_MouseMove; ret 8
    memcpy(reinterpret_cast<void*>(pvzre::kHandsMoveOn - 8), handOn, sizeof handOn);
    Jump(pvzre::kHandsMoveOn, reinterpret_cast<void*>(0x54FB90)); *reinterpret_cast<unsigned char*>(pvzre::kHandsMoveOn) = 0xE8; Jump(0x54FB90, NoteMove);
}
static void TellMoves(unsigned char* app) {
    *reinterpret_cast<void* volatile*>(pvzre::kAppAt) = app;
    for (const int x : {3, 3, 5}) { *reinterpret_cast<int*>(app + 0x5E8) = x; *reinterpret_cast<int*>(app + 0x5EC) = 4; reinterpret_cast<bool(__thiscall*)(void*, int, int)>(pvzre::kHandsMoveOn - 8)(app, x, 4); }
    printf("moves%s\n", g_moves);
}
static void TellWorld(void* app) {
    auto* s = (*reinterpret_cast<Storage*(__cdecl**)()>(pvzre::kStorageSlot))(); void* stats = (*reinterpret_cast<void*(__cdecl**)()>(pvzre::kStatsSlot))();
    if (reinterpret_cast<int>(s) == 1) { puts("STEAM'S OWN CLOUD"); return; }
    char got[8] = {}; int size = 0, all = 0, left = 0; const int before = s->Count(), old = s->Read("old.dat", got, 7); s->Write("new.dat", "12345", 5);
    Text t{0, "C:/elsewhere", {}, 12, 15 + 1}; reinterpret_cast<void(__cdecl*)(const Text*)>(pvzre::kSetFolderAt)(&t);
    char path[MAX_PATH]; auto there = [&] { return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES; }; auto write = [&] { Text n{0, path, {}, static_cast<int>(strlen(path)), MAX_PATH}; reinterpret_cast<bool(__thiscall*)(void*, const Text*, const void*, unsigned)>(pvzre::kWriteFileAt)(app, &n, "abc", 3); return there(); };
    sprintf_s(path, "%s../outside.dat", g_folderSet); const int outside = write(); sprintf_s(path, "%suserdata/user1.dat", g_folderSet); const int inside = write();
    Text n{0, path, {}, static_cast<int>(strlen(path)), MAX_PATH}; reinterpret_cast<bool(__thiscall*)(void*, const Text*)>(pvzre::kEraseFileAt)(app, &n);
    const char* first = s->NameAndSize(0, &size);
    *reinterpret_cast<void**>(pvzre::kWindowOwnerAt) = app; *reinterpret_cast<int*>(static_cast<unsigned char*>(app) + pvzre::kWindowOf) = 4321;
    const int window = (*reinterpret_cast<int(__stdcall**)()>(pvzre::kActiveWindowSlot))();
    printf("cloud %d %d %s, then %d %d %d %d, first %s %d, room %d, stats %d, folder %d, written %d %d, erased %d, window %d\n", before, old, got, s->Count(), s->Exists("new.dat"), s->Size("new.dat"), s->Exists("no.dat"), first, size, s->Room(&all, &left) && left > 0,
           stats != nullptr, strstr(g_folderSet, "pvzre.play\\") != nullptr, outside, inside, !there(), window);
}

// What playing back asks of Windows and of the C library through the game's own places.
static void PrepareCalls() {
    using namespace pvzre::windows;
    constexpr std::uint32_t kCompareStartNoCase = 0x6A1BC6;
    auto lead = [](std::uint32_t slot, auto* function) { *reinterpret_cast<void**>(slot) = reinterpret_cast<void*>(function); };
    lead(kPeek, PeekMessageA); lead(kPost, PostMessageA); lead(kCurrentThread, GetCurrentThread); lead(kSetThreadPriority, SetThreadPriority);
    Jump(kCompareStartNoCase, _strnicmp);
}

// Playing back: a start, a loader and a seed of our own at the game's places, then the head by which the launcher knows the game.
// The loader counts its calls in the app and notes 77 as the seed; the seed goes to 0x7E0000.
static int Play(int early) {
    static unsigned char app[0xA18]; auto* count = reinterpret_cast<int*>(app + 0x604); auto* seed = reinterpret_cast<int*>(app + 8);
    // as in the game: "-play" is noted by the first step only, then comes the place where it is held; gives the number of calls so far
    unsigned char start[pvzre::kHoldAt - pvzre::kInitAt + 14]; memset(start, 0x90, sizeof start);
    const unsigned char first[] = {0x55, 0x8B, 0xE9, 0xC6, 0x81, 0x81, 0x05, 0, 0, 1}, then[] = {0x38, 0x9D, 0x15, 0x09, 0, 0, 0x8B, 0x85, 0x04, 0x06, 0, 0, 0x5D, 0xC3};
    memcpy(start, first, sizeof first); memcpy(start + sizeof start - sizeof then, then, sizeof then);
    const unsigned char load[] = {0xFF, 0x81, 0x04, 0x06, 0, 0, 0xC7, 0x41, 0x08, 77, 0, 0, 0, 0xB0, 0x01, 0xC2, 0x04, 0x00};
    const unsigned char sow[] = {0x8B, 0x44, 0x24, 0x04, 0xA3, 0, 0, 0x7E, 0, 0xC3};
    memcpy(reinterpret_cast<void*>(pvzre::kInitAt), start, sizeof start); memcpy(reinterpret_cast<void*>(pvzre::kReadDemoAt), load, sizeof load); memcpy(reinterpret_cast<void*>(pvzre::kSeedAt), sow, sizeof sow);
    PrepareWorld(); Jump(pvzre::kDrawAt, NotePicture); PrepareSounds(); PrepareCalls();
    const unsigned char count1[] = {0xFF, 0x81, 0xE4, 0x04, 0, 0, 0xC3}; memcpy(reinterpret_cast<void*>(0x4577A0), count1, sizeof count1);  // one update
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(0x400000); auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(0x400100);
    nt->FileHeader.TimeDateStamp = kGameTimestamp; nt->OptionalHeader.AddressOfEntryPoint = kGameEntryRva; dos->e_lfanew = 0x100; dos->e_magic = IMAGE_DOS_SIGNATURE;
    Sleep(early); *reinterpret_cast<void* volatile*>(pvzre::kAppAt) = app;
    const int before = reinterpret_cast<int(__thiscall*)(void*)>(pvzre::kInitAt)(app);
    *seed = 5; char error[28]; const bool good = reinterpret_cast<bool(__thiscall*)(void*, void*)>(pvzre::kReadDemoAt)(app, error);
    printf("loaded %d before the start, %d in all, answer %d, seed %d %d\n", before, *count, good, *seed, *reinterpret_cast<int*>(0x7E0000));
    TellWorld(app); TellPictures(app); TellSounds(app);
    return 0;
}

int wmain(int argc, wchar_t** argv) {
    constexpr std::uintptr_t kFrom = 0x401000, kTo = 0x7F0000; constexpr std::uint32_t kMouseMove = 0x54FB90;  // the note of the moves stands there: check_pvzre.py leaves ours out
    constexpr std::uint32_t kUpdateFrame = 0x4577A0, kMoneyWorth = 0x436730;
    if (argc < 2 || reinterpret_cast<std::uintptr_t>(g_space) > kFrom || reinterpret_cast<std::uintptr_t>(g_space) + sizeof g_space < kTo) { puts("no memory at the game's place"); return 3; }
    if (argc > 2) return Play(_wtoi(argv[2]));
    HMODULE table = LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES);  // only to read the list; its start does not run
    auto** ends = reinterpret_cast<const pvzre::Replacement**>(GetProcAddress(table, "pvzre_table"));
    static std::uint32_t places[8192]; int count = 0;  // without those where the recording hooks itself in, which it does with the original too
    for (const pvzre::Replacement* r = ends[0] + 1; r < ends[1]; ++r) if (r->address && r->address != kMouseMove && r->address != kUpdateFrame && r->address != pvzre::kSoundPlaysAt && r->address != pvzre::kGetChannelAt && r->address != pvzre::kSoundReleasedAt && r->address != pvzre::kDrawAt && r->address != pvzre::kProgressAt) places[count++] = r->address;
    FreeLibrary(table);
    const unsigned char answer[] = {0xB8, 0xFF, 0xFF, 0xFF, 0xFF, 0xC3, 0x90, 0x90};
    for (int i = 0; i < count; ++i) memcpy(reinterpret_cast<void*>(places[i]), answer, sizeof answer);
    memcpy(reinterpret_cast<void*>(kUpdateFrame), answer, sizeof answer); Jump(pvzre::kDrawAt, NoPicture); PrepareSounds(); PrepareMoves();
    if (!LoadLibraryW(argv[1])) { puts("the DLL does not load"); return 4; }
    int replaced = 0;
    for (int tries = 0; tries < 100 && replaced < count; ++tries) { Sleep(50); replaced = 0; for (int i = 0; i < count; ++i) replaced += *reinterpret_cast<unsigned char*>(places[i]) == 0xE9; }
    Sleep(100);
    int three = 3, kept = 0, worth = CallWithEax(kMoneyWorth, reinterpret_cast<int>(&three), &kept);
    static unsigned char app[0xA18]; *reinterpret_cast<int*>(app + 0x918) = 7; *reinterpret_cast<int*>(app + pvzre::kStartTimeOf) = 4711;
    for (int i = 1; i <= 100; ++i) { *reinterpret_cast<int*>(app + 0x4E4) = i; reinterpret_cast<void(__thiscall*)(void*)>(kUpdateFrame)(app); if (i % 3) reinterpret_cast<bool(__thiscall*)(void*)>(pvzre::kDrawAt)(app); }
    TellSounds(app); TellMoves(app);
    printf("%d of %d replaced, worth %d, register kept %d\n", replaced, count, worth, kept);
    return 0;
}
