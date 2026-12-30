// A vase on the lawn with what is in it, when it is lit up (re/objects_life.md), and the pictures of zombies cut off at the ground (re/zombie_life.md).
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"

namespace pvzre {
struct BodyPlace { int headX, headY, neckY; float bodyY, x, y, clip; };  // clip: below this it is cut off
int Zombie_DanceFrame(Zombie* zombie);
Animation* Reanim_SetDefaults(Animation* animation);
void Reanim_LoadAndInitialise(Animation* animation, int kind, float x, float y);
void Reanim_FreeWithSlot(Animation* animation);
void AlmanacCard_DrawZombieCached(void* pictures, Graphics* g, int kind, float x, float y);
ORIGINAL(0x59F6C0, void, Graphics_DrawImageMirrorStretched, (Graphics* g, void* picture, const Rect* to, const Rect* from, bool mirrored), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))

namespace {
inline void*& g_pictureVaseShadow = *reinterpret_cast<void**>(0x72EDB0);
inline void*& g_pictureVases = *reinterpret_cast<void**>(0x72F810);
inline const Colour& g_black = *reinterpret_cast<const Colour*>(0x7AACB8);
inline const Colour& g_turnedColour = *reinterpret_cast<const Colour*>(0x7AABD8);
inline float& ScaleX(Graphics& g) { return reinterpret_cast<float&>(g.clip[0]); }
inline float& ScaleY(Graphics& g) { return reinterpret_cast<float&>(g.clip[1]); }
float Sum(float a, double b) { return static_cast<float>(a + b); }

void DrawSunsInVase(GridItem* vase, Graphics* g, float x, float y) {
    constexpr int kSun = 22;
    constexpr float kPlaces[][2] = {{42, 62}, {45, 42}, {36, 52}, {48, 57}, {47, 47}};
    Animation sun;
    Reanim_SetDefaults(&sun);
    Reanim_LoadAndInitialise(&sun, kSun, 0, 0);
    sun.scaleX = sun.scaleY = 0.5f;
    for (int i = 0; i < vase->sunInside; ++i) {
        const float (&at)[2] = kPlaces[i < 5 ? i : 0];
        sun.moveX = Sum(x, at[0]);
        sun.moveY = Sum(y, at[1]);
        Reanim_DrawAll(&sun, g);
    }
    Reanim_FreeWithSlot(&sun);
}
}  // namespace

// Lit up, what is in it shows between its back and its front, which fades in again at the end.
void GridItem_DrawVase(GridItem* vase, Graphics* g) {
    enum { kPacket = 1, kZombie = 2, kSuns = 3 };
    constexpr int kFirstLook = 3, kInside = 0, kOutside = 1, kFadeTime = 50, kFaintest = 58, kLinear = 1, kPointedLight = 196;
    const int look = vase->look - kFirstLook;
    const int column = Board_ColumnToPixelX(vase->board, vase->column, vase->row) - 5, row = Board_ColumnToPixelY(vase->board, vase->column, vase->row) - 15;
    const float x = static_cast<float>(column), y = static_cast<float>(row);
    Image_DrawCellScaledCentre(g, g_pictureVaseShadow, Sum(x, -5), Sum(y, 72), 0, 1.3f, 1.3f);
    if (vase->light > 0) {
        Graphics_DrawImageCelAt(g, g_pictureVases, column, row, look, kInside);
        GraphicsCopy page(g);
        if (vase->inside == kPacket) {
            ScaleX(page) = ScaleY(page) = 0.7f;
            SeedPacket_Draw(&page, Sum(x, 23), Sum(y, 33), vase->plantInside, PlantKind::None, 0, kFull, false, false);
        } else if (vase->inside == kZombie) {
            ScaleX(page) = ScaleY(page) = 0.4f;
            float right = 6, down = 19;
            if (vase->zombieInside == ZombieKind::Football) {
                ScaleX(page) = ScaleY(page) = 0.4f;
                right = 1;
                down = 16;
            }
            if (vase->zombieInside == ZombieKind::Giant) {
                ScaleX(page) = ScaleY(page) = 0.3f;
                right = Sum(right, 9);
                down = Sum(down, 7);
            }
            AlmanacCard_DrawZombieCached(vase->app->smallPictures, &page, static_cast<int>(vase->zombieInside), Sum(right, x), Sum(down, y));
        } else if (vase->inside == kSuns) DrawSunsInVase(vase, g, x, y);
        const Colour front = White(Curve_WholeNumber(0, kFadeTime, vase->light, kFull, kFaintest, kLinear));
        DrawTinted(g, front);
    }
    Graphics_DrawImageCelAt(g, g_pictureVases, column, row, look, kOutside);
    if (vase->lit) {
        Graphics_SetDrawMode(g, kAdded);
        Graphics_SetColorizeImages(g, true);
        if (vase->light == 0) {
            const Colour light = White(kPointedLight);
            Graphics_SetColor(g, &light);
        }
        Graphics_DrawImageCelAt(g, g_pictureVases, column, row, look, kOutside);
        Graphics_SetDrawMode(g, kLaidOver);
    }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x4526D0, 8, GridItem_DrawVase, s0, s1)

// A cell of a picture, cut off at the ground. The picture itself was lost when the zombies became animations: it is none.
void Zombie_DrawClipped(Zombie* zombie, const BodyPlace* place, Graphics* g, int frame) {
    constexpr int kFarAway = 12, kLower = 32, kBurnt = 2, kDancing = 40, kDancingInGroup = 44, kFadeTime = 10, kFlashStrength = 10;
    constexpr double kNoClip = -100;
    void* const picture = nullptr;
    const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
    float x = place->x, y = Sum(place->y, place->bodyY);
    if (zombie->state == kFarAway) {
        x = Sum(x, -120);
        y = Sum(y, -120);
    }
    if (zombie->state == kLower) y = Sum(y, 50);
    if (zombie->type == ZombieKind::IceMachine) y = Sum(y, -19);
    const float whole = static_cast<float>(height);
    float seen = whole;
    if (place->clip > kNoClip) {
        seen = Sum(whole, -static_cast<double>(place->clip));
        if (seen <= 0) seen = 0;
        else if (whole <= seen) seen = whole;
    }
    int alpha = kFull;
    if (zombie->fade >= 0) {
        alpha = ToByte(zombie->fade * kFull / kFadeTime);
        DrawTinted(g, White(alpha));
    }
    bool mirrored = false;
    if (zombie->state == kDancing || zombie->state == kDancingInGroup) {
        const int dance = Zombie_DanceFrame(zombie);
        if (!zombie->eating && ((dance >= 12 && dance <= 14) || (dance >= 18 && dance <= 20))) {
            mirrored = true;
            x = -Sum(x, -30);
        }
    }
    const Rect from{width * frame, 0, width, Whole(seen)}, to{Whole(x), Whole(y), width, from.height};
    const auto draw = [&] { Graphics_DrawImageMirrorStretched(g, picture, &to, &from, mirrored); };
    const auto drawTwice = [&](const Colour& colour) {
        DrawTinted(g, colour);
        draw();
        Graphics_SetDrawMode(g, kAdded);
        draw();
        Graphics_SetDrawMode(g, kLaidOver);
    };
    if (zombie->turned) mirrored = true;
    if (zombie->state == kBurnt) {
        DrawTinted(g, g_black);
        draw();
    } else if (zombie->turned) {
        Colour colour = g_turnedColour;
        colour.alpha = alpha;
        drawTwice(colour);
    } else if (zombie->slowed > 0 || zombie->frozen > 0) drawTwice({75, 75, kFull, alpha});
    else draw();
    if (zombie->flash > 0) {
        const int light = kFlashStrength * zombie->flash;
        Graphics_SetDrawMode(g, kAdded);
        DrawTinted(g, {light, light, light, kFull});
        draw();
        Graphics_SetDrawMode(g, kLaidOver);
    }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x540950, 4, Zombie_DrawClipped, ebx, eax, esi, s0)

// Left over: for a zombie without an animation, and every kind has one. Some kinds are left out, and all when the place does not begin at a multiple of 256: the original asks for the wrong thing.
void Zombie_DrawFlag540860(Zombie* zombie, Graphics* g, const BodyPlace* place) {
    using K = ZombieKind;
    if (IsOneOf(zombie->type, K::Ordinary, K::Flag, K::Cone, K::Bucket, K::Newspaper, K::ScreenDoor, K::Football, K::DolphinRider, K::Ladder, K::OwnFace)) return;
    if (reinterpret_cast<std::uintptr_t>(place) & 0xFF) return;
    Zombie_DrawClipped(zombie, place, g, zombie->frame);
}
REPLACE_VOID(0x540860, 8, Zombie_DrawFlag540860, eax, s0, s1)
}  // namespace pvzre
