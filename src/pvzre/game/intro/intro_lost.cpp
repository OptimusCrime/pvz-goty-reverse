// A level is lost: the view goes to the house, the large letters come, then the window (re/intro.md).
#include <cstring>

#include "framework/tables/program_table.h"
#include "framework/library.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
Animation* App_AddReanim(App* app, float x, float y, int order, int kind);
int Board_FlagsDone(Board* board);
Text* Text_FormatCount(Text* result, int count, const char* one, const char* many);
void* GameOverDialog_Construct(void* place, const Text* words, bool namesMode);

namespace {
constexpr int kViewStarts = 1500, kHouse = 220, kLettersKind = 70, kGroupBite = 5, kGroupScream = 85, kDialog = 17;

AnimationTrack& Letters(Animation& animation, const char* track) { return animation.tracks[Reanim_TrackNumber(&animation, track)]; }

void* NewWindow(const Text* text, int hasButton) {
    void* const place = Library_New(sizeof(GameOverDialog));
    return place ? GameOverDialog_Construct(place, text, hasButton) : nullptr;
}
void ShowWindow(Intro* intro) {
    App* const app = intro->app;
    void* window;
    if (IsSurvival(app->mode)) {
        MadeText flags, words;
        Text_FormatCount(&flags, Board_FlagsDone(intro->board), g_textOneFlag, g_textFlags);
        {
            const OwnText pattern(g_textSurvivalLost);
            Text_ReplaceName(&words, &pattern, g_wordFlags, &flags);
        }
        window = NewWindow(&words, 1);
        CallVirtual(app, &ProgramTable::AddDialogWithId, kDialog, window);
        return;
    }
    void* const place = Library_New(sizeof(GameOverDialog));
    if (place) {
        const OwnText nothing(g_textNothing);
        window = GameOverDialog_Construct(place, &nothing, 0);
    } else window = nullptr;
    CallVirtual(app, &ProgramTable::AddDialogWithId, kDialog, window);
}
}  // namespace

void Intro_UpdateZombiesWon(Intro* intro) {
    App* const app = intro->app;
    const auto letters = [&]() -> Animation& { return app->effects->animations->block[intro->lostAnimation & 0xFFFF]; };
    if (intro->time > kViewStarts && intro->time <= g_lostViewDone)
        MoveTo(intro->board, Curve_WholeNumber(kViewStarts, g_introPause, intro->time, 0, kHouse, kSmoothCurve), 0);
    if (intro->time == g_lostPicture - 400 || intro->time == g_lostPicture - 900) PlayGroup(*app, kGroupBite);
    if (intro->time == g_lostPicture) {
        Reanim_EnsureLoaded(kLettersKind, 1);
        Animation* const picture = App_AddReanim(app, -220, 0, 900000, kLettersKind);
        picture->rate = 12;
        picture->loop = 3;
        std::memcpy(Letters(*picture, g_trackWholeScreen).colour, g_colourOfLost, sizeof g_colourOfLost);
        intro->lostAnimation = picture->id;
        Reanim_SetPart(picture, g_partLostComes);
        PlayGroup(*app, kGroupScream);
    }
    if (intro->time == g_lostShakes) Letters(letters(), g_partLostComes).shake = 1;
    if (intro->time == g_lostShakesDone) Letters(letters(), g_partLostComes).shake = 0;
    if (intro->time == g_lostPictureStays) Reanim_SetPart(&letters(), g_partLostStays);
    if (intro->time == g_lostAt) ShowWindow(intro);
}
REPLACE_VOID(0x440990, 4, Intro_UpdateZombiesWon, s0)
}  // namespace pvzre
