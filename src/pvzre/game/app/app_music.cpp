// Music: which tune, starting, halting and stopping it (re/music.md).
#include "layout.h"
#include "game/app/app_originals.h"
#include "game/object_calls.h"

namespace pvzre {
bool App_IsNutLevel(App* app);
bool App_IsHammerLevel(App* app);
bool App_IsSmallZombieLevel(App* app);
bool App_IsBungeeLevel(App* app);
bool App_IsFinalBoss(App* app);
bool App_IsStorm(App* app);
bool App_IsVasePuzzle(App* app);
bool App_IsZombiePuzzle(App* app);
int Tune_Handle(Music* music, int copy);
bool Board_IsNight(Board* board);
bool Board_HasPool(Board* board);
bool Board_HasRoof(Board* board);

void Tune_BeginOrder(Music* music, int copy, int tune);

namespace {
enum Tunes { kNone = -1, kDay = 1, kNight = 2, kPool = 3, kFog = 4, kRoof = 5, kChoosing = 6, kMenu = 7, kGarden = 8, kPuzzle = 9, kFast = 10, kBelt = 11, kBoss = 12, kCredits = 13 };
constexpr int kMain = 0, kDrums = 1, kCymbals = 2;  // the three copies of the score
constexpr int kFromScore = static_cast<int>(0x80000000);  // a place in the score, not a time
constexpr int kTempo = 3, kSpeed = 4;                     // settings of the library for a score
int Setting(int handle, int which) { return CallLibrary<int>(g_scorePlayer, 0xA4, handle, which); }
void Set(int handle, int which, int value) { CallLibrary<int>(g_scorePlayer, 0xA8, handle, which, value); }
// The files that are loaded, a search tree by their number (the end mark has nil set).
struct ScoreFile { ScoreFile *left, *parent, *right; int unused; int number; int unused2; int score, stream; double volume, step, loudest; bool stopping; char before[7]; char colour; bool nil; };
static_assert(In32Bits(sizeof(ScoreFile) == 0x48));
struct MusicOutput { void* functions; void* tree; char unused[0x14]; ScoreFile* end; };
ScoreFile& FileOf(Music* music, int number) {
    ScoreFile* const end = static_cast<MusicOutput*>(music->app->musicOutput)->end;
    ScoreFile* found = end;
    for (ScoreFile* at = end->parent; !at->nil;) {
        if (at->number < number) at = at->right;
        else { found = at; at = at->left; }
    }
    return found == end || number < found->number ? *end : *found;
}
// Starts one copy of a tune at a place of the score with the channels that belong to it; a recording is started as it is.
void StartCopy(Music* music, int copy, int order, double volume) {
    ScoreFile& file = FileOf(music, copy);
    if (file.nil) return;
    if (file.stream) { CallVirtual<void>(music->app->musicOutput, kMusicPlay, copy, order, static_cast<int>(copy == 4)); return; }
    CallLibrary<int>(g_scorePlayer, 0x3C, file.score);  // stop
    Tune_BeginOrder(music, copy, music->tune);
    file.stopping = false;
    file.volume = file.loudest * volume;
    file.step = 0;
    const int percent = static_cast<int>(file.loudest * volume * 100.0);
    CallLibrary<int>(g_scorePlayer, 0x48, file.score, -1, percent, -101);  // pace and side as they are
    CallLibrary<int>(g_scorePlayer, 0x58, file.score, 0x8204);
    CallLibrary<int>(g_scorePlayer, 0x50, file.score, order | kFromScore, 0);
    CallLibrary<int>(g_scorePlayer, 0x40, file.score, 0);  // play
}
void Silence(Music* music, int copy) { CallVirtual<void>(music->output, kMusicStop, copy); }
}  // namespace

int Tune_Handle(Music* music, int copy) { return FileOf(music, copy).score; }
REPLACE(0x460E80, 4, Tune_Handle, s0, eax)

// The volume comes as the two halves of a double.
void Tune_Start(Music* music, int copy, int order, std::uint32_t volumeLow, std::uint32_t volumeHigh) {
    const std::uint64_t both = static_cast<std::uint64_t>(volumeHigh) << 32 | volumeLow;
    StartCopy(music, copy, order, *reinterpret_cast<const double*>(&both));
}
REPLACE_VOID(0x460EE0, 16, Tune_Start, s0, ebx, s1, s2, s3)

Music* Music_Construct(Music* music) {
    music->app = g_newRecordsApp;
    music->output = g_newRecordsApp->musicOutput;
    music->tune = kNone;
    for (int& copy : music->copies) copy = -1;
    music->wish = music->order = -1;
    music->tempo = 155;
    music->speed = 3;
    music->burst = music->drums = music->pausedAt = music->pausedAtDrums = 0;
    music->paused = music->off = false;
    music->fadeLeft = music->fadeLength = 0;
    return music;
}
REPLACE(0x460540, 0, Music_Construct, eax)

void Music_Stop(Music* music) {
    if (music->output)
        for (const int& copy : music->copies) if (copy != -1) Silence(music, copy);
    music->tune = kNone;
    for (int& copy : music->copies) copy = -1;
    music->order = -1;
    music->drums = music->burst = 0;
    music->pausedAt = music->pausedAtDrums = 0;
    music->paused = false;
    music->fadeLeft = 0;
}
REPLACE_VOID(0x460E10, 0, Music_Stop, esi)

// Tells the update that much is going on: the drums come for a while.
void Music_StartBurst(Music* music) { if (!music->burst) { music->burst = 1; music->burstTime = 400; } }
REPLACE_VOID(0x4613F0, 0, Music_StartBurst, eax)

// Starts a tune, from its beginning or where it was halted (place, and for the night the place of the drums).
void Music_Play(Music* music, int tune, int place, int drumPlace) {
    if (music->off) return;
    const bool goesOn = place != -1;
    music->tune = tune;
    for (int& copy : music->copies) copy = -1;
    const auto from = [&](int beginning) { return goesOn ? place : beginning; };
    // The day, pool, fog and roof have all three copies, the drums and cymbals silent at first.
    const auto three = [&](int beginning) {
        const int at = from(beginning);
        for (int i = 0; i < 3; ++i) music->copies[i] = i + 1;
        for (int i = 0; i < 3; ++i) StartCopy(music, music->copies[i], at, i == kMain ? 1.0 : 0.0);
    };
    const auto one = [&](int copy, int beginning) { music->copies[kMain] = copy; StartCopy(music, copy, from(beginning), 1.0); };
    switch (tune) {
        case kDay: three(0); break;
        case kNight:
            music->copies[kMain] = 1;
            music->copies[kDrums] = 2;
            StartCopy(music, 1, from(0x30 | kFromScore), 1.0);
            StartCopy(music, music->copies[kDrums], goesOn ? drumPlace : 0x5C | kFromScore, 1.0);
            break;
        case kPool: three(0x5E | kFromScore); break;
        case kFog: three(0x7D | kFromScore); break;
        case kRoof: three(0xB8 | kFromScore); break;
        case kChoosing: one(1, 0x7A | kFromScore); break;
        case kMenu: one(1, 0x98 | kFromScore); break;
        case kGarden: one(1, 0xDD); break;
        case kPuzzle: one(1, 0xB1); break;
        case kFast: one(1, 0xA6); break;
        case kBelt: one(1, 0xD4); break;
        case kBoss: one(1, 0x9E); break;
        case kCredits: one(4, 0); break;
        default: break;
    }
    if (goesOn) {  // the pace it had
        for (const int& copy : music->copies)
            if (copy != -1) { const int handle = Tune_Handle(music, copy); Set(handle, kTempo, music->tempo); Set(handle, kSpeed, music->speed); }
    } else {
        const int handle = Tune_Handle(music, music->copies[kMain]);
        music->tempo = Setting(handle, kTempo);
        music->speed = Setting(handle, kSpeed);
    }
}
REPLACE_VOID(0x461020, 4, Music_Play, esi, eax, ecx, s0)

void Music_PlayIfOther(Music* music, int tune) {
    if (music->tune == tune) return;
    Music_Stop(music);
    Music_Play(music, tune, -1, -1);
}
REPLACE_VOID(0x4618F0, 0, Music_PlayIfOther, eax, edi)

void Music_PlayForLevel(Music* music) {
    App* const app = music->app;
    const auto levelIs = [&](int a, int b, int c) { return app->mode == Mode::Adventure && IsOneOf(app->player->level, a, b, c); };
    int tune = kDay;
    if (IsOneOf(app->mode, Mode::Garden, Mode::Tree)) tune = kGarden;
    else if (App_IsFinalBoss(app)) tune = kBoss;
    else if (App_IsNutLevel(app) || App_IsHammerLevel(app) || App_IsSmallZombieLevel(app) || App_IsBungeeLevel(app) || app->mode == Mode::DoubleSpeed) tune = kFast;
    else if (levelIs(10, 20, 30) || app->mode == Mode::Columns) tune = kBelt;
    else if (App_IsStorm(app)) { Music_Stop(music); return; }
    else if (App_IsVasePuzzle(app) || App_IsZombiePuzzle(app)) tune = kPuzzle;
    else if (app->board->scene == Scene::Fog) tune = kFog;
    else if (Board_IsNight(app->board)) tune = kNight;
    else if (Board_HasPool(app->board)) tune = kPool;
    else if (Board_HasRoof(app->board)) tune = kRoof;
    Music_PlayIfOther(music, tune);
}
REPLACE_VOID(0x461910, 0, Music_PlayForLevel, eax)

// The channels of the score that a copy plays in a tune; the others are silent (table in re/music.md).
void Tune_BeginOrder(Music* music, int copy, int tune) {
    struct Channels { int count, first, last, extra; };
    Channels channels{1, -1, -1, -1};  // no tune of this copy: only the first, silent
    const auto pick = [&](Channels first, Channels second, Channels third) { if (copy >= 1 && copy <= 3) channels = copy == 1 ? first : copy == 2 ? second : third; };
    switch (tune) {
        case kDay: pick({30, 0, 23, -1}, {30, 24, 26, -1}, {30, 27, 27, -1}); break;
        case kPool: pick({30, 0, 17, -1}, {30, 18, 28, -1}, {30, 18, 24, 29}); break;
        case kFog: pick({30, 0, 15, -1}, {30, 16, 22, -1}, {30, 23, 23, -1}); break;
        case kRoof: pick({30, 0, 17, -1}, {30, 18, 20, -1}, {30, 21, 21, -1}); break;
        default: if (copy == 1 || copy == 2) channels = {30, 0, 29, -1};
    }
    const int handle = Tune_Handle(music, copy);
    for (int i = 0; i < channels.count; ++i) Set(handle, 0x100 + i, (i >= channels.first && i <= channels.last) || i == channels.extra ? 100 : 0);
}
REPLACE_VOID(0x4609A0, 4, Tune_BeginOrder, s0, eax, ecx)

// The copies drift apart: one that is ahead of the first gets a little slower, one behind a little faster. More than a bar's four apart: left alone.
void Tune_KeepInStep(Music* music, int leading, int copy) {
    const auto rowOf = [&](int which) { return static_cast<int>(MusicOutput_Order(music->app->musicOutput, which) >> 16); };
    const int first = rowOf(leading), ahead = rowOf(copy) - first;
    if (ahead > 128 || ahead < -128) return;
    const int handle = Tune_Handle(music, copy);
    int tempo = music->tempo;
    if (ahead > 2) tempo -= 2;
    else if (ahead > 0) --tempo;
    else if (ahead < -2) tempo += 2;
    else if (ahead < 0) ++tempo;
    Set(handle, kTempo, tempo);
}
REPLACE_VOID(0x461360, 4, Tune_KeepInStep, eax, edx, s0)

void Music_Pause(Music* music, bool pause) {
    // The place in the score as a tune is started with: position, and a quarter of the row above it.
    const auto place = [&](int copy) { const std::uint32_t order = MusicOutput_Order(music->app->musicOutput, copy); return static_cast<int>(order >> 18 << 16 | (order & 0xFFFF)); };
    if (pause) {
        if (music->paused || music->tune == kNone) return;
        const int recording = FileOf(music, music->copies[kMain]).stream;
        if (recording) music->pausedAt = CallLibrary<int>(g_scorePlayer, 0x54, recording);
        else music->pausedAt = place(music->copies[kMain]);
        Silence(music, music->copies[kMain]);
        if (!recording) {
            if (IsOneOf(music->tune, kDay, kPool, kFog, kRoof)) { Silence(music, music->copies[kDrums]); Silence(music, music->copies[kCymbals]); }
            else if (music->tune == kNight) { music->pausedAtDrums = place(music->copies[kDrums]); Silence(music, music->copies[kDrums]); }
        }
        music->paused = true;
    } else if (music->paused) {
        if (music->tune != kNone) Music_Play(music, music->tune, music->pausedAt, music->pausedAtDrums);
        music->paused = false;
    }
}
REPLACE_VOID(0x461AD0, 4, Music_Pause, ebx, s0)
}  // namespace pvzre
