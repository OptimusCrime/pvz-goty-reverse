// See session.h.
#include "replay/session.h"
#include "framework/app/program_record.h"
#include "framework/app/recorded.h"
#include "framework/misc/windows_calls.h"
#include "game/tables.h"

#if defined(_WIN32) && !defined(PVZRE_PORTABLE)
#include <windows.h>
#endif
#include <cfloat>
#include <cstdio>
#include <cstring>
#include "replay/clock.h"
#include "replay/draws.h"
#include "replay/hook.h"
#include "replay/made_player.h"
#include "replay/moves.h"
#include "replay/pictures.h"
#include "replay/play_start.h"
#include "replay/progress.h"
#include "replay/seams.h"
#include "replay/sounds.h"
#include "system.h"
#include "replay/trace.h"
#include "replay/turns.h"
#include "replay/world.h"

namespace pvzre {
void App_UpdateFrame(App* app);
void Random_GlobalSeed(std::uint32_t seed);

namespace {
constexpr std::uint64_t kPatience = 60000;  // ms that one thread waits for the other

SessionPlace g_place;
std::filesystem::path Beside(const char* name) { return g_place.folder / name; }
FILE* Open(const char* name, const char* mode) { return OpenFile(Beside(name), mode); }

// ---- Checksums of every update
FILE* g_trace = nullptr;
FILE* g_look = nullptr;
bool g_fast = false, g_made = false;
bool g_follows = false;  // a recording is played back with its notes
using Update = Step<0x4577A0, App_UpdateFrame>;
Program* ProgramOf(App* app) { return reinterpret_cast<Program*>(app); }

// The original's own factor for the speed of playing back (its keys + and -), and no waiting for the screen. Only once loading is over.
void HurryUp(Program* program) {
    constexpr Real kFactor = 20;
    if (!g_fast || !program->loaded) return;
    program->speed = kFactor;
    program->waitsForScreen = false;
}

// The whole record of the level, raw, to see which field differs in two runs.
struct Range {
    unsigned from = 1, to = 0;
    bool Has(unsigned update) const { return update >= from && update <= to; }
};
const Range& WantedRange() {
    static const Range wanted = [] {
        Range range;
        if (FILE* const file = Open("pvzre.range", "r")) {
            if (std::fscanf(file, "%u %u", &range.from, &range.to) != 2) range.to = 0;
            fclose(file);
        }
        return range;
    }();
    return wanted;
}
void WriteBoard(const App* app, unsigned update) {
    constexpr unsigned kModeBytes = 0x100;
    if (!WantedRange().Has(update)) return;
    FILE* const file = Open("pvzre.board", "ab");
    if (!file) return;
    static const char none[kModeBytes] = {};
    fwrite(&update, sizeof update, 1, file);
    fwrite(app->board, sizeof *app->board, 1, file);
    fwrite(app->board->challenge ? static_cast<const void*>(app->board->challenge) : none, kModeBytes, 1, file);
    fclose(file);
}
// Update, the level, its mode's part, then zombies, plants, mowers: number, size of one, all of them. Now and then, and always in the range.
// All as it lies in the original, so that playbacks of 32 and 64 bits can be compared: the addresses at a record's beginning are left empty.
void WriteRecord(const void* record, std::size_t addresses, unsigned inOriginal, unsigned size) {
    static const char kEmpty[0x200] = {};
    fwrite(kEmpty, inOriginal, 1, g_look);
    fwrite(static_cast<const char*>(record) + addresses, size - inOriginal, 1, g_look);
}
template <unsigned size, class Records> void WritePool(const Records& records) {
    const std::uint32_t head[] = {records.used, size};
    fwrite(head, sizeof head, 1, g_look);
    for (std::uint32_t i = 0; i < records.used; ++i) WriteRecord(&records.block[i], 2 * sizeof(void*), 2 * sizeof(std::uint32_t), size);
}
void WriteLook(const App* app, unsigned update) {
    constexpr unsigned kEvery = 300;
    if (!app->board->challenge || (update % kEvery != 0 && !WantedRange().Has(update))) return;
    fwrite(&update, sizeof update, 1, g_look);
    WriteRecord(app->board, offsetof(Board, paused), 0x17C, 0x57D8);
    WriteRecord(app->board->challenge, offsetof(Challenge, dragging), 2 * sizeof(std::uint32_t), 0xBC);
    WritePool<0x168>(app->board->zombies);
    WritePool<0x14C>(app->board->plants);
    WritePool<0x48>(app->board->mowers);
    fflush(g_look);
}

// Direct3D leaves the main thread calculating with 24 binary digits, and so the recordings were made. On a desktop nobody sees there is no Direct3D: the numbers would end differently.
void CalculateAsWithDirect3D() {
#ifdef _M_IX86  // the other processors calculate every number by its own kind
    unsigned was;
    _controlfp_s(&was, _PC_24, _MCW_PC);
#endif
}

void TracedUpdateFrame(App* app) {
    constexpr unsigned kFewUpdates = 500, kLostAtMost = 100;  // a crash loses a second at most
    Clock_BeforeUpdate(app);
    Progress_BeforeUpdate(ProgramOf(app));
    Draws_BeforeUpdate(ProgramOf(app));
    HurryUp(ProgramOf(app));
    if (g_follows) CalculateAsWithDirect3D();
    if (g_made) MadePlayer_Update(app);
    Update::GoOn(app);
    const TraceRow row = TraceNow(app);
    fwrite(&row, sizeof row, 1, g_trace);
    if (g_everyFewUpdates && row.update % kFewUpdates == 0) g_everyFewUpdates();
    if (g_look && app->board) {
        WriteBoard(app, row.update);
        WriteLook(app, row.update);
    }
    if (row.update % kLostAtMost == 0) fflush(g_trace);
}

// ---- The recording is loaded once, before the game's start; when the game asks for it itself, only the start of the random numbers is set again.
using ReadDemo = Step<kReadDemoAt, SexyAppBase_ReadDemoBuffer>;
bool g_demoLoaded = false;
std::uint32_t g_demoSeed = 0;
bool ReadDemoOnce(Program* program, Text* error) {
    if (!g_demoLoaded) return ReadDemo::GoOn(program, error);
    program->seed = g_demoSeed;
    reinterpret_cast<void (*)(std::uint32_t)>(PLACE_OF(kSeedAt, Random_GlobalSeed))(g_demoSeed);
    return true;
}

// ---- Main thread and loading thread take turns with the recording (turns.h).
using Prepare = Step<kPrepareAt, SexyAppBase_PrepareDemoCommand>;
using PlayEntries = Step<kPlayerAt, SexyAppBase_ProcessDemo>;
std::uint32_t g_mainThread = 0;
volatile bool g_playing = false;
void PlayerInTurn(Program* app) { Turns_Player(app, PlayEntries::GoOn, Prepare::GoOn); }

// Looking at the messages without taking one keeps Windows from calling the game dead.
bool WaitForLoading() {
    static const std::uint64_t first = Milliseconds();
    static bool said = false;
    base::WindowsMessage message;
    constexpr int kOnlyLooks = 0;
    windows::Call<int>(windows::kPeek, &message, nullptr, 0, 0, kOnlyLooks);
    Pause();
    if (Milliseconds() - first < kPatience) return true;
    if (!said) g_place.log("play: the loading thread was not through within a minute");
    said = true;
    return false;
}
void OrdinaryPriority() {
    constexpr int kOrdinary = 0;
    windows::Call<int>(windows::kSetThreadPriority, windows::Call<void*>(windows::kCurrentThread), kOrdinary);
    g_place.log("play: loading completed");
}
// For finding where the game and its recording part: every entry that is taken by a question of the game, and who asked (tools/crash.py names the places).
bool g_logsEntries = false;
void LogEntry(const Program* program) {
#if defined(_WIN32) && !defined(PVZRE_PORTABLE)
    constexpr int kFrames = 12;
    void* callers[kFrames];
    const int count = RtlCaptureStackBackTrace(1, kFrames, callers, nullptr);
    const auto ours = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(L"pvz_game.dll"));
    char text[16 * kFrames] = {};
    for (int i = 0; i < count; ++i) std::snprintf(text + std::strlen(text), sizeof text - std::strlen(text), " %zX", reinterpret_cast<std::uintptr_t>(callers[i]) - ours);
    g_place.log("entry: update %d, kind %d, bit %d; stack%s", program->updates, program->command, program->recording.readAt, text);
#else
    g_place.log("entry: update %d, kind %d, bit %d", program->updates, program->command, program->recording.readAt);
#endif
}
bool PrepareInTurn(Program* app, bool required) {
    if (!required) return Turns_NextForPlayer(app, Prepare::GoOn, WaitForLoading, OrdinaryPriority);
    if (g_demoLoaded && g_playing && ThreadNumber() != g_mainThread) {
        const std::uint64_t from = Milliseconds();
        while (!Turns_LoadingMayTake(app) && Milliseconds() - from < kPatience) Pause();
        const bool given = Milliseconds() - from < kPatience;
        g_place.log("play: update %d, the loading thread reads its entry%s", app->updates, given ? "" : " without having been offered one");
    }
    if (ThreadNumber() == g_mainThread) Turns_GameAsks(app);
    const bool prepared = Prepare::GoOn(app, true);
    if (g_logsEntries) LogEntry(app);
    return prepared;
}

void FollowNotes() {
    const int pictures = Draws_Follow(Beside("pvzre.draws"));
    const bool clock = Clock_Follow(Beside("pvzre.clock"));
    Progress_Follow(Beside("pvzre.progress"));
    const int ends = Sounds_Follow(Beside("pvzre.sounds"));
    g_place.log(clock ? "play: the recorded time of day" : "play: no time of day recorded, so some fixed one");
    if (ends < 0) g_place.log("play: no list of sounds, so each ends after a fixed time");
    else g_place.log("play: %d ends of sounds as recorded", ends);
    if (pictures < 0) g_place.log("play: no list of pictures, so one after every update");
    else g_place.log("play: %d pictures as recorded", pictures);
}
// A cloud and a data folder of its own: nobody's saves are read or changed.
bool EnterOwnWorld() {
#ifdef PVZRE_PORTABLE
    const std::string data = portable::GamePath(Beside("pvzre.play")) + "\\";
#else
    const std::string data = Beside("pvzre.play").string() + "\\";
#endif
    const int files = World_Enter(Beside("pvzre.cloud"), data);
    if (files < 0) {
        g_place.log("play: Steam's cloud can not be kept out, so the game is ended");
        return false;
    }
    g_place.log("play: a cloud of its own with %d files, a data folder of its own", files);
    World_Attach();
    return true;
}
bool BeginMadePlayer() {
    if (!MadePlayer_Read(Beside("pvzre.made"))) {
        g_place.log("made: what shall be played?");
        return false;
    }
    if (!MadePlayer_Registry()) {
        g_place.log("made: the registry can not be kept out, so the game is ended");
        return false;
    }
    return true;
}
}  // namespace

Words Session_ReadWords(const std::filesystem::path& path) {
    Words words;
    FILE* const file = OpenFile(path, "rb");
    if (!file) return words;
    char word[128];
    while (std::fscanf(file, "%127s", word) == 1) words.insert(word);
    fclose(file);
    return words;
}

bool Session_Begin(const SessionPlace& place, const Words& words) {
    g_place = place;
    const bool play = words.count("play") != 0;
    g_made = !play && words.count("made") != 0;
    g_fast = (play || g_made) && words.count("fast") != 0;
    if (words.count("trace")) g_trace = Open("pvzre.trace", "wb");
    if (words.count("look")) g_look = Open("pvzre.look", "wb");
    if (g_trace) Update::In(TracedUpdateFrame);
    g_logsEntries = play && words.count("entries") != 0;
    if (play || g_trace) ClearNewMemory();
    if (g_made && !BeginMadePlayer()) return false;

    const bool follow = play && !words.count("again");
    g_follows = follow;
    if (follow) FollowNotes();
    else if (play) g_place.log("play: noted anew");
    if (follow && words.count("pictures")) Pictures_Keep(Beside("pvzre.pictures"));
    if (!follow && g_trace) Clock_Note(Beside("pvzre.began"));
    if (follow || (g_trace && Draws_Note(Beside("pvzre.drawn")))) Draws_Attach();
    if (!play && g_trace && !Moves_Attach()) g_place.log("mouse moves are handed on as always");
    if (follow || (g_trace && Progress_Note(Beside("pvzre.loading")))) Progress_Attach();
    if (follow || (g_trace && Sounds_Note(Beside("pvzre.heard")))) Sounds_Attach();
    const bool aside = words.count("aside") != 0;
    if (aside && !MadePlayer_Registry()) return false;
    if ((play || g_made || aside) && !EnterOwnWorld()) return false;
    if (play) {
        ReadDemo::In(ReadDemoOnce);
        Prepare::In(PrepareInTurn);
        PlayEntries::In(PlayerInTurn);
    }
    g_playing = play;
    return true;
}
bool Session_NeedsStart() { return g_playing || g_made; }

void Session_AtStart(std::uint32_t mainThread, bool inTime) {
    g_mainThread = mainThread;
    Program* const program = ProgramOf(g_app);
    if (g_made) {
        g_place.log(inTime ? "made: the game starts" : "made: too late, the game had started already");
    } else if (!inTime || !program) {
        g_place.log("play: too late, the game had started already");
    } else if (!program->replays) {
        g_place.log("play: the game was not started with -play");
    } else {
        static Text error{.inside = {}, .size = 0, .capacity = sizeof error.inside - 1};
        g_demoLoaded = ReadDemo::GoOn(program, &error);
        g_demoSeed = program->seed;
        g_place.log("play: recording %s", g_demoLoaded ? "loaded" : "not accepted by the game");
    }
}
}  // namespace pvzre
