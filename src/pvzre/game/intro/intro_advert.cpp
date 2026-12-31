// The advert of the trial and the opening of the last film: the neighbour's lines wait and last as they say themselves, and at some of them
// something is shown (re/minigames.md, re/drawing_details.md).
#include "framework/library.h"
#include "game/intro/intro_shared.h"
#include "game/object_calls.h"

namespace pvzre {
Particles* App_AddParticles(App* app, float x, float y, int order, int kind);
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
void App_StartMode(App* app, Mode mode, bool looksForSaved);
AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y);
void Board_ClearObjects(Intro* intro);
void CrazyDave_Say(App* app, int line);
void CrazyDave_StopTalking(App* app);
int Dave_LineDelay(Intro* intro);
int Dave_LineTime(Intro* intro);
void Music_PlayIfOther(Music* music, int tune);
void Reanim_AttachTo(Animation* child, Animation* owner, const char* track);
Animation* Reanim_FindInside(Animation* animation, int kind);
void Reanim_Free(Animation* animation);
void Reanim_SetPart(Animation* animation, const char* track);
void Upsell_ScenePool(Intro* intro);
void Upsell_ScenePool2(Intro* intro);
void Upsell_SceneFog(Intro* intro);
void Upsell_SceneRoof(Intro* intro);
void Matrix_FromScaleAngle(float* matrix, float x, float y, float angle, float scaleX, float scaleY);
void Upsell_ShowModeScreen(Intro* intro);

namespace {
enum AdvertLine { kSquashInHand = 3305, kThreeHeadsOnBody = 3306, kPotOnHead = 3307, kMusicStarts = 3311, kPutsAway = 3309, kPool = 3312, kFog = 3313, kGames = 3314, kFlash = 3315, kRoof = 3316, kLastLine = 3317 };
enum { kHeldPlant = 11, kThreepeater = 26, kPotted = 71, kFlashParticles = 105, kOpeningParticles = 81, kTuneAdvert = 10, kQuietAfter = 250, kFalls = 100 };
constexpr float kPlantRate = 15, kHeldSize = 1.2f;
inline const char* const g_partHead1 = reinterpret_cast<const char*>(0x6EE460);
inline const char* const g_trackHead1 = reinterpret_cast<const char*>(0x6EE470);
inline const char* const g_partHead2 = reinterpret_cast<const char*>(0x6EE47C);
inline const char* const g_trackHead2 = reinterpret_cast<const char*>(0x6EE48C);
inline const char* const g_partHead3 = reinterpret_cast<const char*>(0x6EE498);
inline const char* const g_trackHead3 = reinterpret_cast<const char*>(0x6EE4A8);
inline const char* const g_trackDaveBody = reinterpret_cast<const char*>(0x6EE4B4);
inline const char* const g_trackDavePot = reinterpret_cast<const char*>(0x6EE4C0);
inline int& g_openingSlides = *reinterpret_cast<int*>(0x72CAC8);
inline int& g_openingWave = *reinterpret_cast<int*>(0x732110);
inline int& g_openingSlidesDone = *reinterpret_cast<int*>(0x732114);
inline int& g_openingQuiet = *reinterpret_cast<int*>(0x732118);
inline int& g_openingEnds = *reinterpret_cast<int*>(0x732120);

Animation* NeighbourOf(const App* app) { return &app->effects->animations->block[app->neighbourAnimation & 0xFFFF]; }
Animation* Standing(App* app, int kind) {
    Animation* const plant = App_AddReanim(app, 0, 0, 0, kind);
    Reanim_PlayAndStart(plant, g_partDaveStands, 0, 0, kPlantRate);
    return plant;
}
AttachedPart* Attach(Animation* body, const char* track, Animation* thing, float x, float y) {
    return Attachment_AddReanim(&body->tracks[Reanim_TrackNumber(body, track)].attached, thing, x, y);
}
void AttachLarge(Animation* body, const char* track, Animation* thing, float x, float y) {
    AttachedPart* const part = Attach(body, track, thing, x, y);
    part->matrix[0] = part->matrix[4] = kHeldSize;
    Reanim_Update(body);
}
void WearThreepeater(App* app, Animation* body) {
    Animation* const plant = Standing(app, kThreepeater);
    const auto addHead = [&](const char* part, const char* track) {
        Animation* const head = App_AddReanim(app, 0, 0, 0, kThreepeater);
        head->loop = 0;
        head->rate = plant->rate;
        Reanim_SetPart(head, part);
        Reanim_AttachTo(head, plant, track);
    };
    addHead(g_partHead1, g_trackHead1);
    addHead(g_partHead2, g_trackHead2);
    addHead(g_partHead3, g_trackHead3);
    Matrix_FromScaleAngle(Attach(body, g_trackDaveBody, plant, 0, 0)->matrix, -70, 260, 0.5f, kHeldSize, kHeldSize);
    Reanim_Update(body);
    Reanim_Update(plant);
}
void WearPot(App* app, Animation* body) {
    Animation* const plant = Standing(app, kPotted);
    Matrix_FromScaleAngle(plant->matrix, 0, 0, 0.3f, 1, 1);
    AttachLarge(body, g_trackDavePot, plant, 25, 49);
}

// What this line shows.
void ShowForLine(Intro* intro) {
    App* const app = intro->app;
    const auto scene = [&](void (*build)(Intro*), int sound) {
        build(intro);
        PlaySample(app, sound);
        intro->done = false;
    };
    switch (intro->advertLine) {
        case kSquashInHand: AttachLarge(NeighbourOf(app), g_trackDaveHand, Standing(app, kHeldPlant), 92, 387); break;
        case kThreeHeadsOnBody: WearThreepeater(app, NeighbourOf(app)); break;
        case kPotOnHead: WearPot(app, NeighbourOf(app)); break;
        case kPutsAway:
            Reanim_Free(Reanim_FindInside(NeighbourOf(app), kThreepeater));
            Reanim_Free(Reanim_FindInside(NeighbourOf(app), kPotted));
            break;
        case kPool:
            Music_PlayIfOther(app->music, kTuneAdvert);
            scene(Upsell_ScenePool2, g_soundLastWave);
            break;
        case kFog: scene(Upsell_SceneFog, g_soundBigWave); break;
        case kGames: scene(Upsell_ShowModeScreen, g_soundLastWave); break;
        case kFlash:
            Board_ClearObjects(intro);
            PlaySample(app, g_soundLastWave);
            intro->done = true;
            App_AddParticles(app, 592, 240, 900000, kFlashParticles);
            break;
        case kRoof: scene(Upsell_SceneRoof, g_soundBigWave); break;
        case kLastLine:
            Board_ClearObjects(intro);
            intro->board->menuButton->hidden = true;
            intro->done = true;
            break;
    }
}
void SayLine(Intro* intro, int line) {
    CrazyDave_Say(intro->app, line);
    intro->advertLine = line;
    intro->number38 = Dave_LineTime(intro);
}
}  // namespace

void Upsell_ShowModeScreen(Intro* intro) {
    Board_ClearObjects(intro);
    void* const place = Library_New(0x1FC);
    intro->upsell = place ? ChallengeScreen_Construct(place, intro->app, 1) : nullptr;
}
REPLACE_VOID(0x4441E0, 0, Upsell_ShowModeScreen, ecx)

void Intro_UpdateUpsell(Intro* intro) {
    App* const app = intro->app;
    Board* const board = intro->board;
    if (!board->menuButton->pointed && !board->startButton->pointed) App_SetCursor(app, 0);
    if (app->neighbour == 0 || app->neighbour == 1) return;  // not there, or on his way
    if (intro->advertLine == -1) return SayLine(intro, intro->talk);
    if (intro->number38 > 0) --intro->number38;
    if (intro->advertLine == kLastLine) {  // now the two buttons
        if (intro->number38 != 0) return;
        CallVirtual<void>(board->startButton, kStonePlace, 510, 420, 210, 46);
        CallVirtual<void>(board->menuButton, kStonePlace, 510, 480, 210, 46);
        board->menuButton->hidden = false;
        board->startButton->hidden = false;
        return;
    }
    if (intro->advertLine == kMusicStarts && intro->number38 == 90) Music_PlayIfOther(app->music, kTuneAdvert);
    if (intro->number38 != 0) return;
    if (app->neighbourLine != -1) {
        intro->number38 = Dave_LineDelay(intro);
        CrazyDave_StopTalking(app);
        return;
    }
    SayLine(intro, intro->advertLine + 1);
    ShowForLine(intro);
}
REPLACE_VOID(0x445190, 4, Intro_UpdateUpsell, s0)

// The opening of the last film; then the first level.
void Upsell_UpdateOpening(Intro* intro) {
    App* const app = intro->app;
    MoveTo(intro->board, -Curve_WholeNumber(g_openingSlides, g_openingSlidesDone, intro->time, -kFalls, kFalls, static_cast<CurveKind>(1)), 0);
    if (intro->time == 10) Upsell_ScenePool(intro);
    if (intro->time == g_openingQuiet) FadeMusic(app, kQuietAfter);
    const auto aloud = [&](int sound) {  // the film is silent but for these
        app->mute = false;
        PlaySample(app, sound);
        app->mute = true;
    };
    if (intro->time == g_openingWave) {
        Effects_AddParticles(app->effects->particles, 400, 300, 400000, kOpeningParticles);
        aloud(g_soundBigWave);
    }
    if (intro->time == g_openingQuiet - 200) aloud(g_soundSiren);
    if (intro->time == g_openingEnds) App_StartMode(app, Mode::Adventure, false);
}
REPLACE_VOID(0x4458E0, 0, Upsell_UpdateOpening, eax)
}  // namespace pvzre
