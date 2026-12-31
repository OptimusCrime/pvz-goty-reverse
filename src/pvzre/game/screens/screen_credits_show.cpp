// The credits' stage as it is drawn (re/credits_and_board_details.md).
#include "game/drawing/draw_screens.h"
#include "game/screens/credits_shared.h"
#include "game/screens/make_shared.h"

namespace pvzre {
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Reanim_Draw(Animation* animation, Graphics* g, int group);
void Credits_WarmUpAnimation(int kind, Graphics* g);
void Credits_DrawNames(CreditScreen* screen, Graphics* g);
void Credits_DrawRays(Graphics* g, float x, float y, float angle);
void Credits_DrawFog(CreditScreen* screen, Graphics* g, float strength);
void ParticleSystem_Draw(Particles* system, Graphics* g);
struct Graphics; struct PoolEffect; void PoolEffect_Draw(PoolEffect* effect, Graphics* g, bool night);
inline void PoolEffect_Draw(PoolSurface* pool, Graphics* g, bool night) { return Same<void>(static_cast<void (*)(PoolEffect*, Graphics*, bool)>(pvzre::PoolEffect_Draw), pool, g, night); }

namespace {
VARIABLE(void*, g_lawnByDay, 0x72F3FC)
VARIABLE(void*, g_lawnByNight, 0x72F874)
VARIABLE(void*, g_poolByDay, 0x72EB68)
VARIABLE(void*, g_poolByNight, 0x72F0B8)
VARIABLE(void*, g_roof, 0x72F2FC)
VARIABLE(void*, g_pool, 0x72EB54)
VARIABLE(void*, g_houseInside, 0x72F7D8)
VARIABLE(void*, g_houseMask, 0x72EF58)
VARIABLE(void*, g_roofMask, 0x72EF00)
VARIABLE(void*, g_fogMachine, 0x72EBB8)
VARIABLE(void*, g_brain, 0x72F4E4)
enum Scene { kFirst = 0, kSecond = 1, kThird = 2, kNames = 3 };
enum Group { kActors = 0, kScenery = 1, kExtras = 2, kFront = 3 };  // what Credits_PlayScene sorted the parts into
constexpr std::uintptr_t kPartScenery = 0x6EDF3C, kPartScenery2 = 0x6EDFA8, kPartScenery3 = 0x6EDFB4, kPartScenery4 = 0x6EDFC0;

float Narrow(double value) { return static_cast<float>(value); }

// A part of the scenery in its present state.
struct Scenery : AnimationFrame {
    Scenery(Animation* stage, std::uintptr_t part) : AnimationFrame{kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, nullptr, nullptr, g_textNothing} {
        Reanim_TrackState(stage, Reanim_TrackNumber(stage, GameText(part)), this);
    }
    bool IsShown() const { return shown != -1.0f; }
    int Width() const { return CellsOf(picture).width - 1; }
    int Height() const { return CellsOf(picture).height - 1; }
    static constexpr float kUnset = -10000;
};

// The scenery's own picture has an opening; a lawn of the game is drawn into it.
void DrawBehind(Graphics* page, const Scenery& scenery, void* lawn, double left, double top) {
    Graphics_ClipRect(page, static_cast<int>(scenery.x), static_cast<int>(scenery.y), scenery.Width(), scenery.Height());
    Graphics_DrawImageF(page, lawn, Narrow(scenery.x - left), Narrow(scenery.y - top));
}
void DrawBehindOnCopy(const Graphics* g, const Scenery& scenery, void* lawn, double left, double top) {
    if (!scenery.IsShown()) return;
    GraphicsCopy page(g);
    DrawBehind(&page, scenery, lawn, left, top);
}
void DrawSecondBeginning(Animation* stage, const Scenery& scenery2, Graphics* g, Graphics* paper) {
    const Scenery scenery3(stage, kPartScenery3), scenery4(stage, kPartScenery4);
    if (scenery2.IsShown()) {
        DrawBehind(paper, scenery2, g_lawnByDay, 400, 300);
        Graphics_ClearClipRect(paper);
    }
    DrawBehindOnCopy(g, scenery3, g_lawnByDay, 600, 300);
    DrawBehindOnCopy(g, scenery4, g_lawnByNight, 400, 300);
}
void DrawThirdBeginning(Animation* stage, Graphics* g) {
    const Scenery scenery(stage, kPartScenery), scenery3(stage, kPartScenery3), scenery4(stage, kPartScenery4);
    DrawBehindOnCopy(g, scenery, g_lawnByDay, 80, 360);
    if (scenery3.IsShown()) {
        GraphicsCopy page(g);
        page.x = Narrow(scenery3.x - 20.0 + page.x);
        page.y = Narrow(scenery3.y - 260.0 + page.y);
        Graphics_ClipRect(&page, 20, 260, scenery3.Width(), scenery3.Height());
        Graphics_DrawImageF(&page, g_poolByDay, -220, 0);
        Graphics_DrawImageF(&page, g_pool, 34, 278);
    }
    DrawBehindOnCopy(g, scenery4, g_lawnByNight, 400, 300);
}

// What the scenes show besides their animation, by the frame they are at.
struct ShownNow {
    bool water = false, night = false, lost = false, rays = false, fog = false, onRoof = false;
};
template <class Between> ShownNow EffectsNow(int scene, Between&& between, bool first, bool second) {
    constexpr double kEnd = 1e30;
    ShownNow now;
    if (scene == kFirst) {
        now.water = between(203, 268);
        if (between(305, 339)) now.water = now.lost = true;
    } else if (scene == kSecond) {
        if (between(187, 249)) {
            now.water = now.night = true;
            now.rays = first || second;
        }
        if (between(123, 189) && first) now.rays = true;
        if (between(189, 249) && second) now.rays = now.fog = true;
    } else if (scene == kThird) {
        now.onRoof = between(123, 218);
        now.rays = between(217, kEnd) && first;
    }
    return now;
}
void FillBlack(const CreditScreen* screen, Graphics* g) {
    Graphics_SetColor(g, &g_black);
    Graphics_FillRect(g, 0, 0, screen->width, screen->height);
}
// Everything is drawn once below the black, so that the pictures are ready for the graphics card.
void WarmUp(Graphics* g) {
    for (void* const lawn : {g_lawnByDay, g_lawnByNight, g_poolByDay, g_poolByNight, g_roof}) Graphics_DrawImage(g, lawn, 0, 0);
    for (const int kind : {0x82, 0x81, 0x7B, 0x7C, 0x07}) Credits_WarmUpAnimation(kind, g);
}
void DrawSystems(const App* app, Graphics* g) {
    const Pool<Particles>& pool = *reinterpret_cast<Pool<Particles>*>(app->effects->particles);
    for (Particles* system = pool.block; system < pool.block + pool.used; ++system) {
        if (system->id >> 16 && !system->hanging && !system->gone) ParticleSystem_Draw(system, g);
    }
}
void DrawRaysAt(const Animation* stage, Graphics* g) {
    for (const float x : {600.0f, 200.0f}) Credits_DrawRays(g, x, 450, Narrow(static_cast<double>(FramesOf(stage)) * stage->at / stage->rate));
}
}  // namespace

void CreditScreen_Draw(CreditScreen* screen, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    if (!FieldAt<bool>(screen, 0x108)) {
        FillBlack(screen, g);
        screen->loaded = 1;
        return;
    }
    if (++screen->loaded == 2) WarmUp(g);
    FillBlack(screen, g);

    Animation* const stage = AnimationOf(screen);
    const float frame = Narrow(1.0 / (FramesOf(stage) - 1));
    const auto after = [&](double number) { return frame * number < stage->at; };
    const auto before = [&](double number) { return frame * number > stage->at; };
    const Scenery scenery(stage, kPartScenery), scenery2(stage, kPartScenery2);
    GraphicsCopy paper(g);  // moves with the second scenery
    const bool begins = before(125);
    if (screen->scene == kNames) Credits_DrawNames(screen, g);
    if (screen->scene == kSecond && begins) DrawSecondBeginning(stage, scenery2, g, &paper);
    if (screen->scene == kThird && begins) DrawThirdBeginning(stage, g);
    Reanim_Draw(stage, g, kScenery);

    ShownNow now = EffectsNow(screen->scene, [&](double from, double to) { return after(from) && before(to); }, scenery.IsShown(), scenery2.IsShown());
    if (scenery2.IsShown()) {
        paper.x = Narrow(scenery2.x + 220.0 + paper.x);
        if (now.water) PoolEffect_Draw(screen->app->poolSurface, &paper, now.night);
        if (now.lost) Graphics_DrawImage(&paper, g_houseInside, -171, 241);
    } else now.lost = now.onRoof = false;
    Reanim_Draw(stage, g, kActors);
    if (now.lost) Graphics_ClipRect(g, 48, 0, kWindowWidth, kWindowHeight);
    if (now.rays) DrawRaysAt(stage, g);
    if (now.fog) Graphics_DrawImage(&paper, g_fogMachine, 600, 200);
    Reanim_Draw(stage, g, kExtras);
    if (now.lost) {
        Graphics_ClearClipRect(g);
        Graphics_DrawImage(&paper, g_houseMask, -172, 234);
    }
    if (now.onRoof) Graphics_DrawImage(&paper, g_roofMask, -220, 81);
    Reanim_Draw(stage, g, kFront);
    DrawSystems(screen->app, g);
    if (now.fog) {
        const float from = Narrow(189.0 * frame), done = Narrow(static_cast<double>(stage->at) - from), all = Narrow(Narrow(249.0 * frame) - static_cast<double>(from));
        const float share = Narrow(static_cast<double>(done) / all);
        Credits_DrawFog(screen, &paper, share <= 0 ? 0.0f : share >= 1 ? 1.0f : share);
    }
    Reanim_Draw(stage, g, kFront);
    if (FieldAt<bool>(screen, 0xCC)) Graphics_DrawImageF(g, g_brain, FieldAt<float>(screen, 0xD0), FieldAt<float>(screen, 0xD4));
}
REPLACE_VOID(0x439920, 4, CreditScreen_Draw, ecx, s0)
}  // namespace pvzre
