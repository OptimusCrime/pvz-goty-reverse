// The screen for faces: drawing (re/almanac.md).
#include "framework/misc/text_print.h"
#include "game/drawing/draw_picture_records.h"
#include "game/screens/face_shared.h"
#include "game/screens/face_screen.h"

namespace pvzre {
void Button_Draw(Button* button, Graphics* g);
void Text_DrawCentred(const Text* text, void* font, int x, Graphics* g, int y, int how, int red, int green, int blue, int alpha);
int Text_DrawLines(Graphics* g, const Text* text, const Rect* frame, void* font, int how, bool draws, bool all, int red, int green, int blue, int alpha);
void Zombatar_AskSaved(Zombatar* screen);
void Zombatar_DrawControls(Zombatar* screen, Graphics* g);

namespace {
VARIABLE(Picture*, g_facesGround, 0x72F4EC)
VARIABLE(Picture*, g_itemsGround, 0x72F660)
VARIABLE(Picture*, g_chosenFrame, 0x72F8F8)
VARIABLE(Picture*, g_nothingPicture, 0x72F560)
VARIABLE(void*, g_questionFont, 0x72F2EC)
VARIABLE(void*, g_explainFont, 0x72EDE4)
VARIABLE(void*, g_nameFont, 0x72F1C8)
VARIABLE(Colour, g_white, 0x7AACA8)
constexpr int kCentred = 2;
constexpr Colour kGold{254, 227, 0, 255};

void Draw(StoneButton* button, Graphics* g) { Button_Draw(reinterpret_cast<Button*>(button), g); }
void DrawIfUsable(StoneButton* button, Graphics* g) { if (!button->disabled) Draw(button, g); }
void Colouring(Graphics* g, const Colour& colour) {
    Graphics_SetColor(g, &colour);
    Graphics_SetColorizeImages(g, 1);
}
// The arrow to a page there is not is only a shade.
void DrawArrow(StoneButton* arrow, Graphics* g) {
    if (!arrow->disabled) return Draw(arrow, g);
    constexpr Colour kShade{108, 109, 140, 40};
    Graphics_SetColorizeImages(g, 1);
    Graphics_SetColor(g, &kShade);
    Draw(arrow, g);
    Graphics_SetColorizeImages(g, 0);
}
// Clothes are shown on a body in the colour of the skin.
void DrawBody(Zombatar* screen, Graphics* g, const ItemPlace& at, bool bright) {
    constexpr int kAround = 10;
    Graphics_PushState(g);
    const int inset = screen->inset, height = Image_GetHeight(g_itemFrame) - inset;
    Paper_SetClip(g, at.x + inset, at.y + inset, Image_GetWidth(g_itemFrame) - inset, height);
    Colour skin = FaceColour(screen->face[kSkin]);
    skin.alpha = bright ? 255 : 128;
    Colouring(g, skin);
    const auto draw = [&](Picture* picture) {
        const int high = Image_GetHeight(g_itemFrame);
        Graphics_DrawImageStretched(g, picture, at.x - kAround, at.y - kAround, Image_GetWidth(g_itemFrame), high);
    };
    draw(g_skinPicture);
    Graphics_SetColorizeImages(g, 0);
    draw(g_skinOutline);
    Graphics_PopState(g);
}
void DrawPiece(Graphics* g, const ItemPlace& at) {
    const FacePart& part = *at.part;
    if (part.coloured) {
        const float across = static_cast<float>(static_cast<double>(at.width) / Image_GetWidth(*part.picture));
        const float down = static_cast<float>(static_cast<double>(at.height) / Image_GetHeight(*part.picture));
        const int height = Truncated(static_cast<double>(Image_GetHeight(*part.coloured)) * down);
        const int width = Truncated(static_cast<double>(Image_GetWidth(*part.coloured)) * across);
        const int y = Truncated(static_cast<double>(part.colouredY) * down) + at.top + at.y;
        const int x = Truncated(static_cast<double>(across) * part.colouredX) + at.left + at.x;
        Graphics_DrawImageStretched(g, *part.coloured, x, y, width, height);
    }
    Graphics_DrawImageStretched(g, *part.picture, at.x + at.left, at.y + at.top, at.width, at.height);
}
void DrawPage(Zombatar* screen, Graphics* g) {
    const int first = (screen->page - 1) * screen->onPage;
    for (int i = first; i < first + screen->onPage && i < screen->items; ++i) {
        const ItemPlace& at = screen->places[i];
        const bool pointed = screen->pointed != kNothing && screen->pointed == i;
        const int have = screen->face[kChoices + screen->choice];
        const bool chosen = have != kNothing && have == i, bright = pointed || chosen;
        if (bright) Graphics_SetColorizeImages(g, 0);
        else Colouring(g, {128, 128, 128, 128});
        Graphics_DrawImage(g, chosen ? g_chosenFrame : g_itemFrame, at.x, at.y);
        if (!at.part) {
            Graphics_DrawImage(g, g_nothingPicture, at.x, at.y);
            continue;
        }
        if (screen->choice == kClothes) DrawBody(screen, g, at, bright);
        DrawPiece(g, at);
    }
    Graphics_SetColorizeImages(g, 0);
}
// Between the arrows.
int MiddleOfArrows(const Zombatar* screen) { return screen->pageBefore->place.x + (screen->pageAfter->place.x - screen->pageBefore->place.x) / 2; }
int HeightOfArrows(const Zombatar* screen) { return screen->pageBefore->place.y + screen->pageBefore->place.height / 2; }
void DrawPageNumber(Zombatar* screen, Graphics* g) {
    DrawArrow(screen->pageBefore, g);
    DrawArrow(screen->pageAfter, g);
    Graphics_SetFont(g, g_pictureButtonFont);
    MadeText words;
    {
        TranslatedText pattern(GameText(0x6FAB68));
        Text_Format(&words, Letters(&pattern), screen->page, screen->pages);
    }
    Graphics_DrawString(g, &words, MiddleOfArrows(screen) - 15, HeightOfArrows(screen) + 50);
}
void DrawSkinWords(Zombatar* screen, Graphics* g) {
    const Rect room{screen->place.width / 2 - 200, 160, 500, 100};
    OwnText name(GameText(0x6FAB78));
    void* const font = g_dialogLinesFont;
    FoundText words(&name);
    Text_DrawLines(g, &words, &room, font, kCentred, true, false, kGold.red, kGold.green, kGold.blue, 175);
}

// Darker and darker, or back, while the finish button is on its way.
constexpr int kInsideLeft = 33, kInsideTop = 100, kBesides = 63, kAroundGround = 269;
void DrawShaded(Zombatar* screen, Graphics* g, int from, int to) {
    constexpr int kSlideTime = 180;
    Zombatar_DrawControls(screen, g);
    const Colour shade{0, 0, 0, Curve_WholeNumber(kSlideTime, 0, screen->stepTime, from, to, kStraight)};
    Graphics_SetColor(g, &shade);
    Graphics_FillRect(g, kInsideLeft, kInsideTop, screen->place.width - kBesides, screen->place.height - kAroundGround);
}
void WriteCentred(Graphics* g, const char* name, void* const& font, int x, int y, const Colour& colour) {
    OwnText words(name);
    Text_DrawCentred(&words, font, x, g, y, kCentred, colour.red, colour.green, colour.blue, colour.alpha);
}
void DrawQuestion(Zombatar* screen, Graphics* g) {
    constexpr Colour kWhite{255, 255, 255, 255};
    WriteCentred(g, GameText(0x6FAA70), g_questionFont, screen->place.width / 2, 160, kGold);
    {
        const Rect room{screen->place.width / 2 - 245, 200, 500, 100};
        OwnText words(GameText(0x6FAA94));
        Text_DrawWrapped(&words, &room, &kWhite, g, g_explainFont, kCentred, false);
    }
    WriteCentred(g, GameText(0x6FAAB8), g_pictureButtonFont, screen->place.width / 2 - 110, 310, kWhite);
    WriteCentred(g, GameText(0x6FAAD8), g_pictureButtonFont, screen->place.width / 2 + 130, 310, kWhite);
    Draw(screen->back, g);
    Draw(screen->finish, g);
}
// The face shown in the middle, half of the one before and of the one after beside it.
void DrawFaces(Zombatar* screen, Graphics* g) {
    constexpr int kGap = 40, kUnder = 163;
    Paper_SetClip(g, kInsideLeft, kInsideTop, screen->place.width - kBesides, screen->place.height - kUnder);
    Graphics_FillRect(g, kInsideLeft, kInsideTop, screen->place.width - kBesides, screen->place.height - kAroundGround);
    screen->faceGap = kGap;
    if (FacesMade(screen->app) > 0) {
        const int y = 150;
        const int halfWidth = Image_GetWidth(g_faceSize) / 2;
        const int middle = (screen->place.width - 30) / 2 + screen->faceGap / 2 - halfWidth;
        const int left = middle - screen->faceGap - Image_GetWidth(g_faceSize);
        const int right = Image_GetWidth(g_faceSize) + screen->faceGap + middle;
        const auto draw = [&](int number, const int& x) {
            constexpr int kFirstFace = 0x484C, kFaceSize = 2 * kChoices * sizeof(int);
            Zombatar_DrawParts(g, &FieldAt<int>(screen->app->player, kFirstFace + number * kFaceSize), &x, &y);
        };
        draw(screen->shown, middle);
        if (screen->shown < screen->app->player->madeFaces - 1) draw(screen->shown + 1, right);
        if (screen->shown > 0) draw(screen->shown - 1, left);
    }
    Paper_ClearClip(g);
}
void DrawFaceNumber(Zombatar* screen, Graphics* g) {
    Graphics_SetFont(g, g_pictureButtonFont);
    Graphics_SetColor(g, &g_white);
    if (!screen->app->player) return;
    MadeText number;
    Text_Format(&number, GameText(0x6FAAF4), screen->shown + 1, screen->app->player->madeFaces);
    const int x = MiddleOfArrows(screen) - 115, y = HeightOfArrows(screen) - 230;
    Graphics_DrawString(g, &number, x, y);
    Graphics_SetFont(g, g_nameFont);
    constexpr Colour kPointed{22, 253, 5, 255};
    Graphics_SetColor(g, screen->nameHeld ? &kPointed : &g_white);
    TranslatedText words(GameText(0x6FAAFC));
    Graphics_DrawString(g, &words, x + 130, y);
}
}  // namespace

void Zombatar_DrawControls(Zombatar* screen, Graphics* g) {
    Graphics_DrawImage(g, g_itemsGround, 127, 100);
    for (StoneButton* tab : screen->tabs) Draw(tab, g);
    if (screen->items) {
        DrawPage(screen, g);
        if (screen->pages >= 2) DrawPageNumber(screen, g);
    } else {
        DrawSkinWords(screen, g);
    }
    Zombatar_DrawTabs(screen, g);
    CallVirtual<void>(screen->colours, slot::Draw, g);
}
REPLACE_VOID(0x533F80, 4, Zombatar_DrawControls, ebx, s0)

void Zombatar_Draw(Zombatar* screen, Graphics* g) {
    const int height = Image_GetHeight(g_finishPicture);
    Place(screen->look, 40, screen->app->height - 153, Image_GetWidth(g_finishPicture), height);
    if (screen->savesPicture) {
        Zombatar_AskSaved(screen);
        Zombatar_SavePicture(screen);
        screen->savesPicture = false;
    }
    Graphics_DrawImage(g, g_facesGround, 0, 0);
    switch (screen->step) {
        case kMakeFace:
            Zombatar_DrawControls(screen, g);
            Draw(screen->finish, g);
            DrawIfUsable(screen->look, g);
            break;
        case kToQuestion:
            DrawShaded(screen, g, 0, 255);
            Draw(screen->finish, g);
            break;
        case kBackToFace:
            DrawShaded(screen, g, 255, 0);
            Draw(screen->finish, g);
            break;
        case kQuestion: DrawQuestion(screen, g); break;
        case kShowFaces:
            DrawIfUsable(screen->finish, g);
            DrawFaces(screen, g);
            DrawIfUsable(screen->faceAfter, g);
            DrawIfUsable(screen->faceBefore, g);
            DrawIfUsable(screen->newFace, g);
            DrawFaceNumber(screen, g);
            break;
        default: break;
    }
    Draw(screen->menu, g);
}
REPLACE_VOID(0x5327D0, 4, Zombatar_Draw, ecx, s0)

namespace {
void DrawPart(Graphics* g, const FacePart& part, int colour, int x, int y) {
    const bool colourless = part.colourKind == kColourless;
    if (!colourless) {
        Graphics_SetColorizeImages(g, 1);
        Graphics_SetColor(g, &FaceColour(colour));
    }
    if (part.coloured) Graphics_DrawImage(g, *part.coloured, x + part.x + part.colouredX, y + part.y + part.colouredY);
    else Graphics_DrawImage(g, *part.picture, x + part.x, y + part.y);
    if (!colourless) Graphics_SetColorizeImages(g, 0);
}
}  // namespace

// A whole face: backdrop, skin, then the other pieces by their order.
void Zombatar_DrawParts(Graphics* g, const int* face, const int* x, const int* y) {
    constexpr int kHighestOrder = 12;
    int choice = kBackdrop;
    if (const FacePart* backdrop = Zombatar_ChosenPart(face, &choice)) {
        const bool colourless = backdrop->colourKind == kColourless;
        if (!colourless) {
            Graphics_SetColorizeImages(g, 1);
            Graphics_SetColor(g, &FaceColour(face[kBackdrop]));
        }
        Graphics_DrawImage(g, *backdrop->picture, *x + backdrop->x, *y + backdrop->y);
        if (!colourless) Graphics_SetColorizeImages(g, 0);
    }
    const auto drawHead = [&](Picture*& picture) {  // in the lower right corner
        const int top = *y - Image_GetHeight(picture), left = *x - Image_GetWidth(picture);
        const int bottom = Image_GetHeight(g_faceSize) + top;
        Graphics_DrawImage(g, picture, Image_GetWidth(g_faceSize) + left, bottom);
    };
    Colouring(g, FaceColour(face[kSkin]));
    drawHead(g_skinPicture);
    Graphics_SetColorizeImages(g, 0);
    drawHead(g_skinOutline);

    constexpr int kPieces = 7;
    const FacePart* left[kPieces];
    for (int i = 0; i < kPieces; ++i) {
        choice = kClothes + i;
        left[i] = Zombatar_ChosenPart(face, &choice);
    }
    for (;;) {
        int next = kNothing, order = kHighestOrder;
        bool any = false;
        for (int i = 0; i < kPieces; ++i) {
            if (!left[i]) continue;
            any = true;
            if (left[i]->order > order) continue;
            order = left[i]->order;
            next = i;  // the last one of the same order first
        }
        if (!any) return;
        if (next == kNothing) continue;
        const FacePart& part = *left[next];
        left[next] = nullptr;
        DrawPart(g, part, face[kClothes + next], *x, *y);
        if (part.coloured) Graphics_DrawImage(g, *part.picture, *x + part.x, *y + part.y);
    }
}
REPLACE_VOID(0x534AC0, 16, Zombatar_DrawParts, s0, s1, s2, s3)
}  // namespace pvzre
