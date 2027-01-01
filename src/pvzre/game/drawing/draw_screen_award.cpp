// What was won: the page of a new plant or present, the new achievements that come up, and the list of all of them (re/screens_detail.md).
#include "layout.h"
#include "framework/graphics/drawing.h"
#include "game_data.h"
#include "game/drawing/draw_screens.h"

namespace pvzre {
Text* Achievements_Name(Text* result, int row);
Text* Achievements_Description(Text* result, int row);
Text* Plant_ToolTipText(Text* result, PlantKind type);
void Image_DrawCellScaledCentre(Graphics* g, void* picture, float x, float y, int cell, float scaleX, float scaleY);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
bool App_AllTrophies(App* app);
bool App_AdventureDone(App* app);
bool App_IsSurvival(App* app);
bool App_IsVasePuzzle(App* app);
bool App_IsPuzzle(App* app);
int App_CountTrophies(App* app, int page);
struct RisingPart { int which, from, until, stops, starts, now; };

struct AchievementsScreen {
    char unknown0[0x20];
    Keys* manager;                            // 0x20
    char unknown24[0x28];
    int height;                               // 0x4c
    char unknown50[0x58];
    App* app;                                 // 0xa8
    char unknownAC[0x10];
    int atBottom;                             // 0xbc: the round button leads up again
    Rect button;                              // 0xc0
};
static_assert(In32Bits(sizeof(AchievementsScreen) == 0xd0));

namespace {
constexpr int kAchievements = 21, kInRow = 7, kPictureSize = 70;
Rect PartOf(int which) { return {which % kInRow * kPictureSize, which / kInRow * kPictureSize, kPictureSize, kPictureSize}; }
bool Holds(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height; }
bool IsPointed(const AchievementsScreen* screen, const Rect& r) { return Holds(r, screen->manager->pointerX, screen->manager->pointerY); }
void SetColour(Graphics* g, const Colour& colour) { Graphics_SetColor(g, &colour); }

// Two columns.
struct Place { int column, y; };
Place PlaceOf(int which) { return {which % 2, which / 2 * 57}; }

// Rock below rock, with things to be found on the way down.
void DrawRock(const AchievementsScreen* screen, Graphics* g) {
    constexpr int kPieces = 70, kPieceHeight = 225;
    constexpr struct { std::uintptr_t picture; int y; } kFinds[] = {{0x72F508, 1125}, {0x72F640, 2250}, {0x72F59C, 4500}, {0x72EDF8, 6750}, {0x72ED88, 9000}, {0x72EF9C, 11250}};
    Graphics_DrawImage(g, PictureAt(0x72F15C), 0, 0);
    int y = Image_GetHeight(PictureAt(0x72F15C));
    for (int piece = 0; piece < kPieces; ++piece, y += kPieceHeight) Graphics_DrawImage(g, PictureAt(0x72EE3C), 0, y);
    for (const auto& find : kFinds) Graphics_DrawImage(g, PictureAt(find.picture), 0, find.y);
    const int bottom = Image_GetHeight(PictureAt(0x72F33C));
    Graphics_DrawImage(g, PictureAt(0x72F33C), 0, screen->height - bottom - 50);
}
void DrawPictures(const AchievementsScreen* screen, Graphics* g) {
    constexpr Colour kNotReached{kFull, kFull, kFull, 32};
    Graphics_SetColorizeImages(g, true);
    for (int which = 0; which < kAchievements; ++which) {
        const Player* const player = screen->app->player;
        Graphics_SetColor(g, player && reinterpret_cast<const bool*>(player)[0x24 + which] ? &g_white : &kNotReached);
        const Place place = PlaceOf(which);
        const Rect part = PartOf(which), to{place.column ? 410 : 120, 178 + place.y, 56, 56};
        Graphics_DrawImagePartStretched(g, PictureAt(0x72F130), &to, &part);
    }
    Graphics_SetColorizeImages(g, false);
}
int WordsX(int column) { return column ? 480 : 190; }
}  // namespace

void AchievementsScreen_Draw(AchievementsScreen* screen, Graphics* g) {
    DrawRock(screen, g);
    if (IsPointed(screen, GameVariable<const Rect>(0x72C970)) && PictureAt(0x72F3A8)) Graphics_DrawImage(g, PictureAt(0x72F3A8), 128, 55);
    DrawPictures(screen, g);
    Graphics_SetFont(g, PictureAt(0x72ED08));
    SetColour(g, {21, 175, 0, kFull});
    for (int which = 0; which < kAchievements; ++which) {
        MadeText name;
        Graphics_DrawString(g, Achievements_Name(&name, which), WordsX(PlaceOf(which).column), 194 + PlaceOf(which).y);
    }
    Graphics_SetFont(g, PictureAt(0x72F1C8));
    SetColour(g, {kFull, kFull, kFull, kFull});
    for (int which = 0; which < kAchievements; ++which) {
        const Rect frame{WordsX(PlaceOf(which).column), 197 + PlaceOf(which).y, 212, 60};
        MadeText description;
        Graphics_WriteWordWrapped(g, &frame, Achievements_Description(&description, which), 12, -1, nullptr, -1, nullptr, nullptr);
    }
    Graphics_DrawImage(g, PictureAt(0x72F740), 700, 450);
    const bool pointed = IsPointed(screen, screen->button);
    Graphics_DrawImage(g, PictureAt(screen->atBottom ? (pointed ? 0x72F238 : 0x72EC40) : pointed ? 0x72F688 : 0x72EF0C), 700, 450);
}
REPLACE_VOID(0x401160, 4, AchievementsScreen_Draw, ecx, s0)

// Heading, name and words of a thing that was won.
void AwardScreen_DrawPage(Graphics* g, const Text* title, const Text* name, const Text* words) {
    constexpr int kMiddle = 5;
    Graphics_DrawImage(g, PictureAt(0x72EF20), 0, 0);
    DrawAbout(g, title, PictureAt(0x72F760), 400, 58, {213, 159, 43, kFull});
    DrawAbout(g, name, PictureAt(0x72F6FC), 400, 326, g_white);
    const Rect frame{285, 361, 230, 90};
    const Colour ink{40, 50, 90, kFull};
    Text_DrawWrapped(words, &frame, &ink, g, PictureAt(0x72EC00), kMiddle, false);
}
REPLACE_VOID(0x4085D0, 12, AwardScreen_DrawPage, ecx, s0, s1, s2)

void AwardScreen_DrawNewPlant(AwardScreen* screen, Graphics* g) {
    constexpr int kLastPlant = 40, kNotInTrial = 17;
    // Eight plants in ten levels: nothing new after the fifth and the tenth.
    const int level = screen->app->player->level - 2, place = level % 10 + 1;
    int number = place + level / 10 * 8 - (place >= 10 ? 2 : place >= 5 ? 1 : 0);
    if (number > kLastPlant) number = kLastPlant;
    const PlantKind plant = static_cast<PlantKind>(number);
    MadeText name;
    Plant_Name(&name, plant, PlantKind::None);
    OwnText words(g_noText);
    if (App_IsTrial(screen->app) && number >= kNotInTrial && plant != PlantKind::TangleKelp) String_AssignLetters(&words, GameText(0x6EB800), 27);
    else {
        MadeText about;
        String_AssignPart(&words, Plant_ToolTipText(&about, plant), 0, -1);
    }
    {
        const OwnText title(GameText(0x6EB81C));
        AwardScreen_DrawPage(g, &title, &name, &words);
    }
    Graphics_SetScale(g, 2, 2, 350, 129);
    SeedPacket_Draw(g, 350, 129, plant, PlantKind::None, 0, kFull, true, false);
    Graphics_SetScale(g, 1, 1, 0, 0);
}
REPLACE_VOID(0x408790, 4, AwardScreen_DrawNewPlant, ecx, s0)

void AwardScreen_DrawAchievements(AwardScreen* screen, Graphics* g) {
    constexpr int kMiddle = 5;
    Graphics_SetColorizeImages(g, true);
    SetColour(g, {0, 0, 0, 77});
    Graphics_FillRect(g, 0, 0, FieldAt<int>(screen, 0x48), FieldAt<int>(screen, 0x4C));
    Graphics_SetColorizeImages(g, false);
    Graphics_DrawImage(g, PictureAt(0x72F454), 0, 0);
    DrawAbout(g, GameText(0x6EB828), PictureAt(0x72F2EC), 400, 58, {220, 220, 220, kFull});
    for (int i = 0; i < screen->partsEnd - screen->parts; ++i) {
        const Rect part = PartOf(screen->parts[i].which), to{220, screen->parts[i].now + 10, kPictureSize, kPictureSize};
        Graphics_DrawImagePartStretched(g, PictureAt(0x72F130), &to, &part);
        MadeText line;
        {
            MadeText name;
            Achievements_Name(&name, screen->parts[i].which);
            MadeText pattern;
            Text_Translate(&pattern, GameText(0x6EB850));
            Text_ReplaceName(&line, &pattern, GameText(0x6EB840), &name);
        }
        DrawAbout(g, &line, PictureAt(0x72ED08), 450, screen->parts[i].now + 25, {224, 187, 98, kFull});
        const Rect frame{300, screen->parts[i].now + 20, 300, 60};
        MadeText description;
        Achievements_Description(&description, screen->parts[i].which);
        const Colour white{kFull, kFull, kFull, kFull};
        Text_DrawWrapped(&description, &frame, &white, g, PictureAt(0x72F1C8), kMiddle, false);
    }
}
REPLACE_VOID(0x4089C0, 8, AwardScreen_DrawAchievements, s0, s1)

namespace {
enum Kind { kGoodNote = 1, kHelp = 2 };
struct Words { std::uintptr_t words, name, title; };
struct Present { int level; Words words; std::uintptr_t picture; int y; };       // what the neighbour gives after a level
struct Note { int level; std::uintptr_t back, picture; int x, y; };              // what the zombies write
constexpr std::uintptr_t kTrophy = 0x6EB8CC, kGotTrophy = 0x6EB8D8;
constexpr Present kPresents[] = {{5, {0x6EB99C, 0x6EB9B4, 0x6EB9C0}, 0x72EDC0, 137}, {15, {0x6EB9E0, 0x6EBA00, 0x6EBA14}, 0x72F5E0, 160}, {25, {0x6EBA30, 0x6EBA44, 0x6EBA4C}, 0x72F5F0, 160},
    {35, {0x6EBA5C, 0x6EBA70, 0x6EBA78}, 0x72F0C0, 160}, {45, {0x6EBA88, 0x6EBAA4, 0x6EBAB4}, 0x72ECD8, 160}};
constexpr Note kNotes[] = {{10, 0x72F3FC, 0x72EE50, 131, 132}, {20, 0x72F874, 0x72EBB4, 133, 127}, {30, 0x72F3FC, 0x72F1FC, 120, 117}, {40, 0x72F874, 0x72ECC4, 102, 117}, {50, 0x72F3FC, 0x72ECAC, 114, 138}};

void DrawPageOf(Graphics* g, const Words& page) {
    const OwnText words(GameText(page.words)), name(GameText(page.name)), title(GameText(page.title));
    AwardScreen_DrawPage(g, &title, &name, &words);
}
void DrawInMiddle(Graphics* g, std::uintptr_t which, int y) {
    void* const picture = PictureAt(which);
    Graphics_DrawImage(g, picture, 400 - FieldAt<int>(picture, 0x24) / 2, y);
}
void DrawSunflower(Graphics* g, int cell, float size) { Image_DrawCellScaledCentre(g, PictureAt(0x72EF4C), 325, 65, cell, size, size); }
void DrawPaper(Graphics* g, std::uintptr_t back, std::uintptr_t picture, int x, int y) {
    Graphics_DrawImageStretched(g, PictureAt(back), -700, -300, 2800, 1200);
    Graphics_DrawImage(g, PictureAt(0x72F764), 80, 80);
    Graphics_DrawImage(g, PictureAt(picture), x, y);
}
void DrawGoodNote(Graphics* g) {
    SetColour(g, {125, 200, kFull, kFull});
    Graphics_SetColorizeImages(g, true);
    Graphics_DrawImageStretched(g, PictureAt(0x72F234), -900, -400, 2800, 1200);
    Graphics_SetColorizeImages(g, false);
    SetColour(g, {0, 0, 0, 100});
    Graphics_FillRect(g, 0, 525, 800, 600);
    Graphics_DrawImage(g, PictureAt(0x72F764), 75, 60);
    Graphics_DrawImageStretched(g, PictureAt(0x72F470), 149, 103, 475, 325);
}
// After a game outside the adventure: a trophy, and what one more or all of them bring.
std::uintptr_t TrophyWords(App* app) {
    constexpr int kSurvivalPage = 0, kGamesPage = 1, kFirstSurvivals = 7, kAllSurvivals = 10, kFirstGames = 17;
    if (App_IsSurvival(app)) {
        const int trophies = App_CountTrophies(app, kSurvivalPage);
        return trophies <= kFirstSurvivals ? 0x6EB8B0 : trophies == kAllSurvivals ? 0x6EB8E8 : 0x6EB908;
    }
    if (App_IsVasePuzzle(app)) return 0x6EB934;
    if (App_IsPuzzle(app)) return 0x6EB954;
    return App_CountTrophies(app, kGamesPage) <= kFirstGames ? 0x6EB970 : 0x6EB988;
}
void DrawTrophy(App* app, Graphics* g) {
    if (App_AllTrophies(app)) {
        DrawPageOf(g, {0x6EB868, 0x6EB880, 0x6EB898});
        DrawSunflower(g, 1, 0.6f);
        return;
    }
    DrawPageOf(g, {TrophyWords(app), kTrophy, kGotTrophy});
    DrawInMiddle(g, 0x72EB4C, 137);
}
void DrawAfterLevel(AwardScreen* screen, int level, Graphics* g) {
    for (const Present& present : kPresents) {
        if (level != present.level) continue;
        DrawPageOf(g, present.words);
        DrawInMiddle(g, present.picture, present.y);
        return;
    }
    for (const Note& note : kNotes) {
        if (level != note.level) continue;
        DrawPaper(g, note.back, note.picture, note.x, note.y);
        DrawAbout(g, GameText(0x6EB9D0), PictureAt(0x72F760), 400, 70, {kFull, 200, 0, kFull});
        return;
    }
    if (level == 1 && App_AdventureDone(screen->app)) {
        DrawPageOf(g, {0x6EBACC, 0x6EBADC, 0x6EBAF8});
        DrawSunflower(g, 0, 0.7f);
    } else AwardScreen_DrawNewPlant(screen, g);
}
bool IsNoteLevel(int level) { return level == 10 || level == 20 || level == 30 || level == 40 || level == 50; }
}  // namespace

void AwardScreen_Draw(AwardScreen* screen, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    App* const app = screen->app;
    const int level = app->player->level;
    if (screen->showsAchievements) AwardScreen_DrawAchievements(screen, g);
    else if (screen->kind == kGoodNote) DrawGoodNote(g);
    else if (screen->kind == kHelp) DrawPaper(g, 0x72F3FC, 0x72EE4C, 131, 132);
    else if (app->mode != Mode::Adventure) DrawTrophy(app, g);
    else DrawAfterLevel(screen, level, g);
    Button_Draw(screen->start, g);
    Button_Draw(screen->menu, g);
    Button_Draw(screen->next, g);
    // It comes out of white, a letter out of black.
    const int cover = Curve_WholeNumber(180, 0, screen->fade, kFull, 0, static_cast<CurveKind>(1));
    const bool letter = screen->kind == kGoodNote || screen->kind == kHelp || (screen->app->mode == Mode::Adventure && IsNoteLevel(screen->app->player->level));
    const int shade = letter ? 0 : kFull;
    SetColour(g, {shade, shade, shade, cover});
    Graphics_FillRect(g, 0, 0, 800, 600);
}
REPLACE_VOID(0x408FA0, 4, AwardScreen_Draw, ecx, s0)
}  // namespace pvzre
