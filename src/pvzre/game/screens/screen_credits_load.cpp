// What the credits need is loaded in one step while their first picture is black (re/credits_and_board_details.md).
#include <cstring>

#include "game/drawing/draw_screens.h"
#include "game/screens/credits_shared.h"
#include "game/screens/make_shared.h"

namespace pvzre {
void Music_LoadCredits(Music* music);
void Animation_EnsureAtlas(int kind, AnimationData* data);
void Image_FillEdges(void* picture);
void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y);
namespace {
VARIABLE(void*, g_fontWords, 0x72F674)
constexpr std::uintptr_t kPartWords = 0x6EDF2C, kPartWords2 = 0x6EDF34;
constexpr int kFirstStage = 0x79, kSecondStage = 0x7A, kSpeechBubble = 0x8A;
constexpr unsigned kEdgesToFill = 0x1000;  // among a picture's flags
struct TrackData { const char* name; AnimationFrame* frames; int count; };
TrackData* TracksOf(int kind) { return static_cast<TrackData*>(g_animationData[kind].tracks); }
}  // namespace

void Credits_WarmUpAnimation(int kind, Graphics* g) {
    OwnAnimation animation;
    animation.at = 0.3f;
    Reanim_EnsureLoaded(kind, 0);
    Reanim_Initialise(&animation, &g_animationData[kind], 0, 0);
    Reanim_DrawAll(&animation, g);
}
REPLACE_VOID(0x439850, 0, Credits_WarmUpAnimation, ecx, s0)

namespace {
void LoadAnimation(int kind) {
    Reanim_EnsureLoaded(kind, 1);
    AnimationData& data = g_animationData[kind];
    Animation_EnsureAtlas(kind, &data);
    if (!data.atlas) return;
    constexpr int kPictureAt = 0x504;
    void* const picture = FieldAt<void*>(data.atlas, kPictureAt);
    unsigned& flags = CellsOf(picture).flags;
    if (!(flags & kEdgesToFill)) return;
    Image_FillEdges(picture);
    flags &= ~kEdgesToFill;
}
// The words that are sung are written in another font than the file says, up to where the stage becomes dark.
void SetFontOfWords(int kind) {
    constexpr int kDark = 124;
    for (int i = 0; i < g_animationData[kind].trackCount; ++i) {
        const TrackData& track = TracksOf(kind)[i];
        const bool words = std::strcmp(track.name, GameText(kPartWords)) == 0 || std::strcmp(track.name, GameText(kPartWords2)) == 0;
        for (int frame = 0; frame < track.count && frame < kDark; ++frame) if (words) track.frames[frame].font = g_fontWords;
    }
}
}  // namespace

void Credits_LoadStep(CreditScreen* screen) {
    FieldAt<bool>(screen, 0x108) = true;
    Music_LoadCredits(screen->app->music);
    for (const std::uintptr_t group : {0x6EB6B8, 0x6EB704, 0x6EBCE0, 0x6EBCF8, 0x6EBD10, 0x6EB674}) LoadPictures(GameText(group));
    for (const int kind : {0x78, 0x79, 0x7A, 0x7B, 0x7D, 0x7E, 0x7F, 0x7C, 0x80, 0x07, 0x16, 0x81, 0x15, 0x39, 0x1D, 0x84, 0x83, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x82, 0x10, 0x0D, 0x04, 0x0E, 0x4A, 0x05, 0x11, 0x12, 0x0F}) {
        LoadAnimation(kind);
    }
    SetFontOfWords(kFirstStage);
    SetFontOfWords(kSecondStage);
    for (int i = 0; i < g_animationData[kSpeechBubble].trackCount; ++i) {
        const TrackData& track = TracksOf(kSpeechBubble)[i];
        for (int frame = 0; frame < track.count; ++frame) if (track.frames[frame].font) track.frames[frame].font = g_fontWords;
    }
}
REPLACE_VOID(0x4380D0, 4, Credits_LoadStep, s0)
}  // namespace pvzre
