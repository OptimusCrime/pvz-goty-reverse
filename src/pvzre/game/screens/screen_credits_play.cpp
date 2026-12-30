// The credits keep up with their song (re/screens.md, re/screens_detail.md).
#include "game/app/app_originals.h"
#include "game/board/board_walk.h"
#include "game/object_calls.h"
#include "game/screens/credits_shared.h"

namespace pvzre {
void App_LeaveToMenu(App* app);
void App_CloseCredits(App* app);
int App_AskDialog(App* app, int number, const char* heading, const char* words, const char* yes, const char* no, int buttons);
void Sound_Release(SoundVoices* sounds, int kind);
void Music_Pause(Music* music, bool pause);
void Music_Play(Music* music, int tune, int place, int drumPlace);
void Music_Stop(Music* music);
void Tune_Start(Music* music, int copy, int order, std::uint32_t volumeLow, std::uint32_t volumeHigh);
void Effects_FreeAll(Effects* effects);
void Reanim_Free(Animation* animation);
void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
void Reanim_SetPart(Animation* animation, const char* track);
void Reanim_AttachTo(Animation* child, Animation* owner, const char* track);
Animation* Reanim_FindInside(Animation* animation, int kind);
Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
struct Stopwatch; double PerfTimer_GetDuration(Stopwatch* watch);
inline double CreditTimer_GetDuration(void* timer) { return Same<double>(static_cast<double (*)(Stopwatch*)>(pvzre::PerfTimer_GetDuration), timer); }
struct Stopwatch; void PerfTimer_Start(Stopwatch* watch);
inline void CreditTimer_Start(void* timer) { return Same<void>(static_cast<void (*)(Stopwatch*)>(pvzre::PerfTimer_Start), timer); }
void Credits_LoadStep(CreditScreen* screen);
void Credits_Update(CreditScreen* screen);

namespace {
enum Scene { kFirst = 0, kSecond = 1, kThird = 2, kNames = 3 };
constexpr int kStage = 120, kSinger = 7, kBlinkEvery = 700, kSongTune = 13, kSongSound = 0x55, kPauseDialog = 48, kNo = 1001;
constexpr int kSecondBegins = 57142, kThirdBegins = 112000, kNamesBegin = 159142;  // in the song, milliseconds
constexpr int kTooLate = 10000, kPerStep = 10;
inline const CreditEntry* const g_creditEntries = reinterpret_cast<const CreditEntry*>(0x7292A8);
constexpr int kEntries = 268;
constexpr float kSinceFirst[] = {2, 400, 785};  // the first frames of the scenes in the table

int SongTimeOf(int scene) { return scene == kSecond ? kSecondBegins : scene == kThird ? kThirdBegins : 0; }

// Where in the song's file a frame of a scene lies: from the last of these on, one frame is so many samples further.
constexpr double kPerFrame = 12142.0;
struct SongPart { double from, place; };
constexpr SongPart kFirstParts[] = {{368, 4634474}, {340, 4280738}, {304, 3825710}, {272, 3421764}, {144, 1805688}, {128, 1603662}, {0, 0}};
constexpr SongPart kSecondParts[] = {{320, 9069118}, {248, 8159850}, {188, 7401454}, {124, 6593548}, {0, 5026370}};
constexpr SongPart kThirdParts[] = {{240, 12897822}, {216, 12594510}, {124, 11434414}, {0, 9864866}};
constexpr int kNamesPlace = 0xD657A2, kSamplesEarly = 900;
template <int N> int PlaceIn(const SongPart (&parts)[N], float frame) {
    for (int i = 0; i < N - 1; ++i) if (parts[i].from <= frame) return Whole((frame - parts[i].from) * kPerFrame + parts[i].place);
    return Whole(frame * kPerFrame + parts[N - 1].place);
}
}  // namespace

// The clock is set as if it had run for so long.
void Credits_SetClock(void* timer, int milliseconds) {
    CallLibrary<int>(reinterpret_cast<void*>(0x6D5088), 0, timer);
    std::int64_t perSecond;
    CallLibrary<int>(reinterpret_cast<void*>(0x6D5084), 0, &perSecond);
    *static_cast<std::int64_t*>(timer) += milliseconds * perSecond / -1000;
}
REPLACE_VOID(0x43BDA0, 4, Credits_SetClock, esi, s0)

void Credits_Pause(CreditScreen* screen) {
    if (screen->halted) return;
    Sound_Release(screen->app->sounds, kSongSound);
    PlaySample(screen->app, g_soundPause);
    screen->halted = true;
    const int played = Whole(CreditTimer_GetDuration(screen->timer));
    Music_Pause(screen->app->music, true);
    if (App_AskDialog(screen->app, kPauseDialog, "[CREDITS_PAUSE_HEADER]", "[CREDITS_PAUSE_BODY]", "[CREDITS_RESUME_BUTTON]", "[MAIN_MENU_BUTTON]", 1) == kNo) {
        App_CloseCredits(screen->app);
        App_LeaveToMenu(screen->app);
    }
    screen->halted = false;
    Music* const music = screen->app->music;
    if (music->paused) {
        if (music->tune != -1) Music_Play(music, music->tune, music->pausedAt, music->pausedAtDrums);
        music->paused = false;
    }
    Credits_SetClock(screen->timer, played);
}
REPLACE_VOID(0x43C210, 4, Credits_Pause, s0)

// The entry the song is at, the next one, and how far it is between them. In scene 3 none.
void Credits_FindEntry(CreditScreen* screen, const CreditEntry** from, const CreditEntry** to, float* share) {
    const Animation* const stage = AnimationOf(screen);
    float frame = static_cast<float>(static_cast<double>(FramesOf(stage)) * stage->at - 1.0);
    if (screen->scene < kFirst || screen->scene > kThird) {
        *to = nullptr;
        *share = 0;
        *from = nullptr;
        return;
    }
    frame = static_cast<float>(static_cast<double>(frame) + kSinceFirst[screen->scene]);
    if (g_creditEntries[0].frame > frame) {
        *to = g_creditEntries;
        *from = nullptr;
        *share = static_cast<float>(static_cast<double>(frame) / g_creditEntries[0].frame);
        return;
    }
    for (const CreditEntry* next = g_creditEntries + 1; next < g_creditEntries + kEntries; ++next) {
        if (!(next->frame > frame)) continue;
        *from = next - 1;
        *to = next;
        *share = static_cast<float>((static_cast<double>(frame) - next[-1].frame) / (static_cast<double>(next->frame) - next[-1].frame));
        return;
    }
    *from = g_creditEntries + kEntries - 1;
    *to = nullptr;
    *share = 0;
}
REPLACE_VOID(0x438F00, 0, Credits_FindEntry, ecx, ebx, edi, esi)

// Scenes 1 to 3; the parts are drawn in groups, one after the other.
Animation* Credits_PlayScene(int scene, CreditScreen* screen) {
    if (screen->app->effects) if (Animation* const before = screen->app->effects->animations->Find(screen->animation)) Reanim_Free(before);
    Animation* stage = nullptr;
    const auto group = [&](const char* prefix, int number) { Reanim_SetGroupByPrefix(stage, prefix, number); };
    if (scene == 1) {
        Pool<Animation>* const pool = screen->app->effects->animations;
        stage = Effects_AddReanim(pool);
        stage->pool = pool;
        stage->drawOrder = 0;
        Reanim_EnsureLoaded(kStage, 0);
        stage->kind = kStage;
        Reanim_Initialise(stage, &g_animationData[kStage], 0, 0);
        group("Background", 1);
        group("attacher__Zombie", 2);
        group("Words", 3);
        group("SpotFront", 3);
    } else if (scene == 2) {
        stage = App_AddReanim(screen->app, 0, 0, 0, kStage + 1);
        group("Background", 1);
        group("attacher__Zombie", 2);
        group("Words", 3);
        group("SpotFront", 3);
        group("attacher__undead", 2);
    } else if (scene == 3) {
        stage = App_AddReanim(screen->app, 0, 0, 0, kStage + 2);
        group("Background", 1);
        group("attacher__Zombie", 2);
        group("attacher__DiscoLights", 2);
        group("Words", 3);
        group("attacher__cattail", 3);
        group("SpotFront", 3);
        group("attacher__undead", 2);
    }
    const std::uint32_t id = stage->id;
    stage->hanging = true;
    stage->loop = 3;
    screen->animation = id;
    return stage;
}
REPLACE(0x438FF0, 4, Credits_PlayScene, eax, s0)

void Credits_StartBlink(CreditScreen* screen) {
    if (--screen->blinkIn > 0) return;
    App* const app = screen->app;
    screen->blinkIn = kBlinkEvery;
    Animation* const stage = AnimationOf(screen);
    Animation* const singer = Reanim_FindInside(stage, kSinger);
    if (!singer) return;
    if (screen->scene == kThird) {
        const float step = static_cast<float>(1.0 / (FramesOf(stage) - 1));
        if (step * 200.0 < stage->at) return;
    }
    Animation* const blink = Reanim_AddToPool(app->effects->animations, kSinger, 0, 0, 0);
    Reanim_SetPart(blink, "anim_blink");
    blink->rate = 15;
    blink->loop = 4;
    Reanim_AttachTo(blink, singer, "anim_idle");
}
REPLACE_VOID(0x43A6E0, 0, Credits_StartBlink, edi)

// Song, scene and clock begin at a frame of a scene.
void Credits_UpdateMusicTime(CreditScreen* screen, int scene, float frame) {
    CallVirtual<void>(screen->toMenu, kWidgetShow, 0);
    CallVirtual<void>(screen->again, kWidgetShow, 0);
    screen->sceneTime = 0;
    Effects_FreeAll(screen->app->effects);
    Animation* const stage = Credits_PlayScene(scene == kNames ? 3 : scene + 1, screen);
    const float step = static_cast<float>(1.0 / (FramesOf(stage) - 1));
    int place = Whole(frame * kPerFrame), time = Whole(frame * 1000.0 / 7.0);
    if (scene == kFirst) place = PlaceIn(kFirstParts, frame);
    else if (scene == kSecond) { place = PlaceIn(kSecondParts, frame); time += kSecondBegins; }
    else if (scene == kThird) { place = PlaceIn(kThirdParts, frame); time += kThirdBegins; }
    else if (scene == kNames) { place = kNamesPlace; time += kNamesBegin; }
    constexpr std::uint32_t kFullLow = 0, kFullHigh = 0x3FF00000;  // 1.0
    Tune_Start(screen->app->music, 4, place - kSamplesEarly, kFullLow, kFullHigh);
    stage->at = scene == kNames ? 1 : static_cast<float>(static_cast<double>(step) * frame);
    screen->scene = scene;
    Credits_SetClock(screen->timer, time);
}
REPLACE_VOID(0x43BDF0, 4, Credits_UpdateMusicTime, eax, edi, s0)

void CreditScreen_Update(CreditScreen* screen) {
    Widget_Update(screen);
    if (!screen->halted && !FieldAt<bool>(screen->toMenu, 0x69) && !FieldAt<bool>(screen->again, 0x69)) App_SetCursor(screen->app, 0);
    if (!screen->loaded || screen->halted) return;
    ++screen->updates;
    if (screen->updates == 1) {
        Credits_LoadStep(screen);
        Credits_PlayScene(1, screen);
        Music* const music = screen->app->music;
        if (music->tune != kSongTune) {
            Music_Stop(music);
            Music_Play(music, kSongTune, -1, -1);
        }
        App_ForgetLateTime(screen->app, 0);
        CreditTimer_Start(screen->timer);
    } else if (screen->everyUpdate) Credits_Update(screen);
    else if (screen->scene == kNames) {
        Credits_Update(screen);
        screen->scroll = static_cast<float>(screen->scroll - 0.25);
        if (-(screen->length + 120.0) > screen->scroll) screen->scroll = static_cast<float>(FieldAt<int>(screen->toMenu, 0x44) - 50);
    } else if (screen->updates > 1) {
        const Animation* const stage = AnimationOf(screen);
        const int played = Whole(CreditTimer_GetDuration(screen->timer));
        const int shown = Whole(static_cast<double>(FramesOf(stage)) * stage->at / stage->rate * 1000.0) + SongTimeOf(screen->scene);
        const int behind = played - shown;
        int steps = (behind + kPerStep / 2) / kPerStep;
        if (behind > kTooLate) {
            Credits_UpdateMusicTime(screen, screen->scene + 1, 0);
            steps = 0;
        }
        for (; steps > 0; --steps) Credits_Update(screen);
    }
    screen->loadedBefore = screen->loaded;
    CallVirtual<void>(screen, kWidgetMark);  // to be drawn again
}
REPLACE_VOID(0x43A7C0, 0, CreditScreen_Update, ecx)
}  // namespace pvzre
