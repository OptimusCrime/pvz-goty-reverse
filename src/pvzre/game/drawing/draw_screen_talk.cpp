// What the neighbour says, and what is drawn over the lawn before the credits and in the advert (re/drawing_details.md, re/minigames.md).
#include "game/board/board_walk.h"
#include "game/drawing/draw_screens.h"
#include "game/object_calls.h"

namespace pvzre {
ORIGINAL(0x6A20FD, int, Crt_rand, (), REG(eax, 0))

namespace {
inline const char* const g_wordNoClick = reinterpret_cast<const char*>(0x6F18BC);
inline const char* const g_textPresents = reinterpret_cast<const char*>(0x6EE4DC);
inline const char* const g_partGarden = reinterpret_cast<const char*>(0x6EE4CC);
// Moments of the opening of the credits.
inline int& g_logoFrom = *reinterpret_cast<int*>(0x72CAC4);
inline int& g_blackUntil = *reinterpret_cast<int*>(0x72CAC8);
inline int& g_logoSmall = *reinterpret_cast<int*>(0x732110);
inline int& g_logoUntil = *reinterpret_cast<int*>(0x732114);
inline int& g_fadeFrom = *reinterpret_cast<int*>(0x732118);
inline int& g_fadeUntil = *reinterpret_cast<int*>(0x73211C);

bool TakeOut(Text& line, const char* word, int length) {
    if (String_IndexOf(&line, word, length, 0) == -1) return false;
    const Words nothing(g_textNothing);
    MadeText rest;
    String_AssignPart(&line, Text_ReplaceName(&rest, &line, word, &nothing), 0, -1);
    return true;
}
void CoverWindow(Graphics* g, const Board* board, const Colour& colour) {
    Graphics_SetColor(g, &colour);
    Graphics_FillRect(g, -board->drawnX, -board->drawnY, kWindowWidth, kWindowHeight);
}
}  // namespace

// The bubble with his line, which may shake or say that a click goes on; then he himself.
void CrazyDave_DrawTalk(App* app, Graphics* g) {
    constexpr int kStoreDialog = 4, kLeftMiddle = 5;
    Animation* const dave = FindAnimation(*app, FieldAt<std::uint32_t>(app, 0x960));
    if (!dave) return;
    if (NeighbourWords(app).size != 0) {
        void* bubble = PictureAt(0x72F6F0);
        int x = 285, y = 20;
        if (OpenDialog(app, kStoreDialog)) {
            bubble = PictureAt(0x72ECC0);
            x = 105;
            y = -58;
        } else if (app->mode == Mode::Advert) {
            x = 415;
            y = 90;
        }
        Graphics_DrawImage(g, bubble, x, y);
        Words line;
        String_AssignPart(&line, &NeighbourWords(app), 0, -1);
        Rect frame{x + 25, y + 6, 233, 144};
        if (TakeOut(line, g_wordShake, 7)) {
            frame.x += Crt_rand() % 2;
            frame.y += Crt_rand() % 2;
        }
        const bool saysClick = app->mode != Mode::Advert && !TakeOut(line, g_wordNoClick, 10);
        Text_DrawWrapped(&line, &frame, &g_black, g, PictureAt(0x72EC00), kLeftMiddle, false);
        if (saysClick) {
            const Words click(g_textClickGoesOn);
            DrawAbout(g, &click, PictureAt(0x72EF74), x + 139, y + 140, g_black);
        }
    }
    Reanim_DrawAll(dave, g);
}
REPLACE_VOID(0x45ABB0, 4, CrazyDave_DrawTalk, ecx, s0)

// The advert's last but one line shows the way to the garden; over all lies the advert's own window.
void Intro_DrawGardenButton(Intro* intro, Graphics* g) {
    constexpr int kGardenLine = 3315, kPot = 0x31;
    if (intro->advertLine == kGardenLine) {
        OwnAnimation pot(kPot, 565, 360);
        Reanim_SetPart(&pot, g_partGarden);
        pot.scaleX = pot.scaleY = 1.3f;
        Reanim_DrawAll(&pot, g);
        Button_Draw(intro->board->menuButton, g);
    }
    if (intro->upsell) {
        CallVirtual<void>(intro->upsell, kWidgetDraw, g);
        Button_Draw(intro->board->menuButton, g);
    }
}
REPLACE_VOID(0x445780, 4, Intro_DrawGardenButton, ebx, s0)

// Black with a line of words, then the name of the game that comes down from five times its size, at last black again.
void Intro_DrawPresents(Intro* intro, Graphics* g) {
    constexpr int kWordsFrom = 1000, kWordsShown = 1300, kLinear = 1, kDarkened = 128;
    const Board* const board = intro->board;
    const int time = intro->time;
    if (time <= g_blackUntil) CoverWindow(g, board, g_black);
    const int wordsUntil = g_blackUntil - 1000;
    if (time > kWordsFrom && time <= wordsUntil) {
        const int alpha = time < wordsUntil - 600 ? Curve_WholeNumber(kWordsFrom, kWordsShown, time, 0, kFull, kLinear) : Curve_WholeNumber(wordsUntil - 600, wordsUntil - 300, time, kFull, 0, kLinear);
        DrawAbout(g, g_textPresents, PictureAt(0x72F834), 400 - board->drawnX, 310 - board->drawnY, {kFull, kFull, kFull, alpha});
    }
    if (time > g_logoFrom && time <= g_logoUntil) {
        const float part = static_cast<float>(static_cast<double>(time - g_logoFrom) / (g_logoSmall - g_logoFrom));
        float size = 5;
        if (part >= 1) size = 1;
        else if (part > 0) size = static_cast<float>(static_cast<float>(static_cast<double>(part) + part - static_cast<double>(part) * part) * -4.0 + 5.0);
        const Rect shade{Whole(400.0 - board->drawnX - 400.0 * size), Whole(300.0 - board->drawnY - 75.0 * size), Whole(800.0 * size), Whole(size * 150.0)};
        const Colour dark{0, 0, 0, kDarkened};
        Graphics_SetColor(g, &dark);
        Graphics_FillRectOf(g, &shade);
        void* const logo = PictureAt(0x72F2F8);
        const float y = static_cast<float>(300.0 - board->drawnY - CellsOf(logo).height * 0.5 * size), x = static_cast<float>(400.0 - board->drawnX - size * (CellsOf(logo).width * 0.5));
        Image_DrawScaled(logo, g, x, y, size, size);
    }
    if (time > g_fadeFrom && time <= g_fadeUntil) CoverWindow(g, board, {0, 0, 0, Curve_WholeNumber(g_fadeFrom, g_fadeUntil, time, 0, kFull, kLinear)});
    if (time > g_fadeUntil) CoverWindow(g, board, g_black);
}
REPLACE_VOID(0x4459F0, 4, Intro_DrawPresents, s0, ecx)
}  // namespace pvzre
