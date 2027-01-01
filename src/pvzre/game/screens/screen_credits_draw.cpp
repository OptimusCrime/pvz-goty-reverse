// Names, rays, fog and the dark of the credits (re/credits_and_board_details.md).
#include <cmath>

#include "game_data.h"
#include "game/board/board_drawing.h"
#include "game/drawing/draw_shared.h"
#include "game/object_calls.h"
#include "game/screens/credits_shared.h"

namespace pvzre {
Text* Text_Lookup(Text* result, const Text* text);
int Text_DrawLines(Graphics* g, const Text* text, const Rect* frame, void* font, int how, bool draws, bool all, int red, int green, int blue, int alpha);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
ORIGINAL(0x59E760, void, Graphics_Construct, (Graphics* g, void* target), STACK(1) REG(ecx, 0))
ORIGINAL(0x5E0E00, bool, Credits_Is3D, (App* app), REG(ecx, 0))
ORIGINAL(0x567E40, std::uint32_t, Credits_ColourNumber, (const Colour* colour), REG(ecx, 0))

namespace {
inline void*& g_pictureRays = GameVariable<void*>(0x72F5A8);
constexpr float kTurn = 6.2831855f, kHalfTurn = 3.1415927f, kQuarterTurn = 1.5707964f;
constexpr int kMiddle = 380, kLeftEnds = 350, kRightWide = 400, kTall = 768, kLineGap = 8;
float SineOf(float angle) { return static_cast<float>(std::sin(static_cast<double>(angle))); }
float CosineOf(float angle) { return static_cast<float>(std::cos(static_cast<double>(angle))); }
int DrawColumn(Graphics* g, const Text* text, const Rect& frame, int how) {
    MadeWords words;
    Text_Lookup(&words, text);
    return Text_DrawLines(g, &words, &frame, g_fontMessageBig, how, true, false, g_white.red, g_white.green, g_white.blue, g_white.alpha);
}
}  // namespace

int Credits_DrawLeftText(const Text* text, Graphics* g, int y) { return DrawColumn(g, text, {0, y, kLeftEnds, kTall}, 1); }
REPLACE(0x43C4E0, 8, Credits_DrawLeftText, edx, s0, s1)
int Credits_DrawRightText(const Text* text, Graphics* g, int y) { return DrawColumn(g, text, {kMiddle, y, kRightWide, kTall}, 0); }
REPLACE(0x43C5A0, 8, Credits_DrawRightText, edx, s0, s1)

// Who did what, side by side, or a heading in the middle, which begins with ^. Returns where the next line may begin.
int Credits_DrawLinePair(const Text* what, int y, Graphics* g, const Text* who) {
    constexpr int kHeadingBase = 20, kHeadingHigh = 29;
    const char* const letters = LettersOf(*what);
    if (letters[0] == '^') {
        const Words name(letters + 1);
        const Colour colour = g_white;
        void* const font = g_fontMessageBig;
        MadeWords heading;
        Text_Lookup(&heading, &name);
        const int width = CallVirtual<int>(font, kFontWidth, static_cast<const Text*>(&heading));
        CallVirtual<void>(font, kFontDraw, g, kMiddle - width / 2, y + kHeadingBase, static_cast<const Text*>(&heading), &colour, &g->look[kClipAt]);
        return y + kHeadingHigh;
    }
    const int left = Credits_DrawLeftText(what, g, y), right = Credits_DrawRightText(who, g, y);
    return y + (left > right ? left : right);
}
REPLACE(0x43C660, 8, Credits_DrawLinePair, edx, ebx, s0, s1)

int Credits_MeasureScroll(CreditScreen* screen) {
    Graphics nowhere;
    Graphics_Construct(&nowhere, nullptr);
    Graphics_SetClipRect(&nowhere, 0, 0, 0, 0);
    int y = 0;
    for (int i = 0; i < screen->names; ++i) y = Credits_DrawLinePair(&screen->whats[i], y, &nowhere, &screen->whos[i]) - kLineGap;
    Graphics_Destruct(&nowhere);
    return y;
}
REPLACE(0x43C430, 4, Credits_MeasureScroll, s0)

void Credits_DrawNames(CreditScreen* screen, Graphics* g) {
    Graphics_ClearClipRect(g);
    Graphics_SetClipRect(g, 0, 0, screen->width, *reinterpret_cast<const int*>(static_cast<const char*>(screen->again) + 0x44) - 10);  // not over the button
    int y = Whole(screen->scroll);
    for (int i = 0; i < screen->names; ++i) y = Credits_DrawLinePair(&screen->whats[i], y, g, &screen->whos[i]) - kLineGap;
}
REPLACE_VOID(0x4397D0, 4, Credits_DrawNames, edi, s0)

void CreditScreen_DrawFadeIn(CreditScreen* screen, Graphics* g) {
    if (screen->scene != 3) return;
    const int dark = Curve_WholeNumber(50, 100, screen->sceneTime, 255, 0, static_cast<CurveKind>(1));
    if (dark <= 0) return;
    const Colour black{0, 0, 0, dark};
    Graphics_SetColor(g, &black);
    Graphics_FillRect(g, 0, 0, screen->width, screen->height);
}
REPLACE_VOID(0x439760, 4, CreditScreen_DrawFadeIn, ecx, s0)

// One picture on a square that turns, wider than high; only with a graphics card.
void Credits_DrawRays(Graphics* g, float x, float y, float angle) {
    if (!Credits_Is3D(g_newRecordsApp)) return;
    struct Corner { float x, y, u, v; std::uint32_t colour; };
    const double turned[4] = {angle, angle + static_cast<double>(kQuarterTurn), angle + static_cast<double>(kHalfTurn), angle + static_cast<double>(kHalfTurn) + kQuarterTurn};
    float atX[4], atY[4];
    for (int i = 0; i < 4; ++i) {
        const float now = static_cast<float>(turned[i]);
        const float wide = static_cast<float>(CosineOf(now) * 600.0), high = static_cast<float>(SineOf(now) * 200.0);
        atX[i] = static_cast<float>(static_cast<double>(wide) + x);
        atY[i] = static_cast<float>(static_cast<double>(high) + y);
    }
    const Colour half{255, 255, 255, 128};
    void* const picture = g_pictureRays;
    const std::uint32_t colour = Credits_ColourNumber(&half);
    const auto corner = [&](int i, float u, float v) { return Corner{atX[i], atY[i], u, v, colour}; };
    const Corner corners[6] = {corner(0, 0, 0), corner(1, 1, 0), corner(3, 0, 1), corner(3, 0, 1), corner(1, 1, 0), corner(2, 1, 1)};
    const Rect page{0, 0, 800, 600};
    CallVirtual<void>(g->target, kTargetTriangles, picture, corners, 2, &page, &g_white, kAdded, 0.0f, 0.0f, static_cast<int>(IsSmoothed(*g)));
}
REPLACE_VOID(0x4391B0, 0, Credits_DrawRays, edi, s0, s1, s2)

void Credits_DrawFog(CreditScreen* screen, Graphics* g, float strength) {
    const Animation* const stage = AnimationOf(screen);
    void* const picture = Credits_Is3D(screen->app) ? g_pictureFog : g_pictureFogPlain;
    const int alpha = Whole(strength * 255.0);
    constexpr int kColumns = 14, kRows = 7;
    for (int column = 0; column < kColumns; ++column) {
        int number = 13 * column;
        const float left = static_cast<float>(column * 80 - 15.0), columnPhase = static_cast<float>(column * 3.0 * kTurn / 14.0);
        for (int row = 0; row < kRows; ++row, number += column + 17) {
            int cell = number % 8;
            float x = left, y = static_cast<float>(row * 85 + 200.0);
            const float time = static_cast<float>(static_cast<double>(FramesOf(stage)) * stage->at / stage->rate * 100.0);
            const double turned = static_cast<double>(time) * kTurn;
            const float rowPhase = static_cast<float>(row * 3.0 * kTurn / 7.0);
            const float first = static_cast<float>(static_cast<double>(static_cast<float>(turned / 900.0)) + rowPhase);
            const double slow = SineOf(first) * 4.0 + 13.0;
            const float second = static_cast<float>(static_cast<double>(static_cast<float>(turned / 500.0)) + columnPhase);
            const float sway = static_cast<float>(SineOf(second) * 8.0 + slow);
            const int own = number % 20;
            int grey = Whole(Whole(255.0 - own * 1.5) - sway * 1.5), blue = Whole(static_cast<double>(255 - own) - sway);
            if (!Credits_Is3D(screen->app)) {
                x = static_cast<float>(x + 10.0);
                y = static_cast<float>(y + 23.0);
                grey = blue = 255;
                cell = number % CellsOf(g_pictureFogPlain).columns;
            }
            Graphics_SetColorizeImages(g, true);
            const Colour colour{grey, grey, blue, alpha};
            Graphics_SetColor(g, &colour);
            const int atY = Whole(y);
            Graphics_DrawImageCelAt(g, picture, Whole(x), atY, cell, 0);
            Graphics_SetColorizeImages(g, false);
        }
    }
}
REPLACE_VOID(0x439470, 12, Credits_DrawFog, s0, s1, s2)
}  // namespace pvzre
