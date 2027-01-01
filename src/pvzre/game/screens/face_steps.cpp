// The screen for faces: its steps, buttons and pages (re/almanac.md).
#include "framework/tables/game_tables.h"
#include "framework/tables/program_table.h"
#include "game/screens/face_shared.h"
#include "game/screens/face_screen.h"

namespace pvzre {
struct ZombieFace;
struct MainMenu;
void Player_AddZombatar(Player* player, const ZombieFace* face);
void GameSelector_SlideRight(MainMenu* menu);

namespace {
constexpr int kSlideTime = 180;                                   // the finish button on its way
struct Point { int x, y; };
constexpr Point kFinishAt{420, 447}, kFinishSlidFrom{420, 445}, kFinishSlidTo{130, 320};
constexpr int kMostFaces = 100;
constexpr GameTextAt g_nothing{0x6EB2E8};

void Update(Button* button) { Button_UpdateMouse(button); }
void ToStep(Zombatar* screen, int step) {
    screen->step = step;
    Zombatar_SetStep(screen, step);
}
void PlaceFinish(Zombatar* screen, int x, int y) {
    const int height = Image_GetHeight(g_finishPicture);
    Place(screen->finish, x, y, Image_GetWidth(g_finishPicture), height);
}
void SlideFinish(Zombatar* screen, const Point& from, const Point& to) {
    const int now = --screen->stepTime;
    const auto between = [now](int a, int b) { return Curve_WholeNumber(kSlideTime, 0, now, a, b, kStraight); };
    const int x = between(from.x, to.x), y = between(from.y, to.y);
    PlaceFinish(screen, x, y);
}
void DisableMaking(Zombatar* screen, bool disabled) {
    Disable(screen->pageBefore, disabled);
    Disable(screen->pageAfter, disabled);
    for (Button* tab : screen->tabs) Disable(tab, disabled);
}
bool Hit(const Button* button) { return button->pointed && !button->disabled && !button->hidden; }
void Press(Zombatar* screen, int button) {
    CallVirtual(screen, &ZombatarTable::ButtonReleased, button);
}
BaseDialog* AskAboutFace(App* app, int number, const Text* heading, const Text* words, const Text* foot, int buttons) {
    return static_cast<BaseDialog*>(CallVirtual(app, &ProgramTable::ShowDialogText, number, false, heading, words, foot, buttons));
}
}  // namespace

void Zombatar_Update(Zombatar* screen) {
    screen->changedNow = screen->changed;
    screen->changed = false;
    switch (screen->step) {
        case kMakeFace:
            Update(screen->pageBefore);
            Update(screen->pageAfter);
            for (Button* tab : screen->tabs) Update(tab);
            Tell(screen->colours, &ContainerTable::Update);
            Update(screen->finish);
            Update(screen->look);
            screen->face[screen->choice] = screen->colours->chosen;
            break;
        case kToQuestion:
            SlideFinish(screen, kFinishSlidFrom, kFinishSlidTo);
            if (screen->stepTime > 0) break;
            screen->stepTime = 0;
            ToStep(screen, kQuestion);
            break;
        case kBackToFace:
            SlideFinish(screen, kFinishSlidTo, kFinishSlidFrom);
            if (screen->stepTime > 0) break;
            screen->stepTime = 0;
            screen->step = kMakeFace;
            break;
        case kQuestion:
            Update(screen->back);
            Update(screen->finish);
            break;
        case kShowFaces:
            Update(screen->faceAfter);
            Update(screen->faceBefore);
            Update(screen->newFace);
            break;
        default: break;
    }
    Update(screen->menu);
}
REPLACE_VOID(0x532530, 0, Zombatar_Update, ecx)

// Which buttons work.
void Zombatar_SetStep(Zombatar* screen, int step) {
    const Player* const player = screen->app->player;
    switch (step) {
        case kMakeFace:
            DisableMaking(screen, false);
            for (Button* button : {screen->back, screen->newFace, screen->faceAfter, screen->faceBefore}) Disable(button, true);
            Disable(screen->finish, false);
            Disable(screen->look, FacesMade(screen->app) <= 0);
            return Add(screen, screen->colours);
        case kToQuestion:
            screen->stepTime = kSlideTime;
            DisableMaking(screen, true);
            Disable(screen->back, false);
            return Remove(screen, screen->colours);
        case kBackToFace:
            screen->stepTime = kSlideTime;
            DisableMaking(screen, false);
            Disable(screen->back, true);
            return Add(screen, screen->colours);
        case kShowFaces:
            Disable(screen->back, true);
            Disable(screen->finish, true);
            Disable(screen->newFace, player && player->madeFaces >= kMostFaces);
            PlaceFinish(screen, kFinishAt.x, kFinishAt.y);
            Disable(screen->faceBefore, screen->shown <= 0 || (player && player->madeFaces <= 1));
            Disable(screen->faceAfter, player && (player->madeFaces <= 1 || (screen->shown > 0 && screen->shown == player->madeFaces - 1)));
            Disable(screen->look, true);
            return Remove(screen, screen->colours);
        default: return;
    }
}
REPLACE_VOID(0x534690, 0, Zombatar_SetStep, esi, eax)

void Zombatar_ShowFirstPage(void* faces) {
    Zombatar* const screen = static_cast<ZombatarDialog*>(faces)->screen;
    ToStep(screen, FacesMade(static_cast<ZombatarDialog*>(faces)->app) > 0 ? kShowFaces : kMakeFace);
}
REPLACE_VOID(0x535FF0, 0, Zombatar_ShowFirstPage, eax)

// Lays the pieces out, three rows of six a page. A piece without a picture, for nothing chosen, ends every page and the whole.
void Zombatar_OpenPage(Zombatar* screen, const int* count, const FacePart* parts) {
    constexpr int kInRow = 6, kRows = 3, kBeforeEmpty = 17;
    screen->items = *count;
    screen->pointed = screen->chosenItem = kNothing;
    screen->page = screen->pages = 1;
    Zombatar_SyncColours(screen);
    if (!parts || !*count) {
        screen->onPage = 0;
        return;
    }
    const int gap = screen->gap, inset = screen->inset;
    const int left = (screen->place.width - kInRow * (Image_GetWidth(g_itemFrame) + gap)) / 2 + 50, top = 2 * gap + 120;
    int x = left, y = top, column = 0, row = 0;
    bool firstPageFull = false, isEmpty = false;
    const FacePart* part = parts;
    for (int i = 0; i < screen->items; ++i) {
        ItemPlace& place = screen->places[i];
        place.x = x;
        place.y = y;
        if (isEmpty) {
            place.part = nullptr;
            isEmpty = false;
        } else {
            if (screen->choice != kBackdrop && (i == screen->items - 1 || (i + 1) % kBeforeEmpty == 0)) {
                isEmpty = true;
                ++screen->items;
            }
            place.part = part;
            Picture* const picture = *part->picture;
            const int width = Image_GetWidth(picture), height = Image_GetHeight(picture);
            const float roomWidth = static_cast<float>(Image_GetWidth(g_itemFrame) - 2 * inset), roomHeight = static_cast<float>(Image_GetHeight(g_itemFrame) - 2 * inset);
            const float pictureWidth = static_cast<float>(width), pictureHeight = static_cast<float>(height);
            const bool tooWide = roomWidth < pictureWidth, tooHigh = roomHeight < pictureHeight;
            if (tooWide && (!tooHigh || height <= width)) {
                const float scale = static_cast<float>(static_cast<double>(roomWidth) / pictureWidth);
                place.width = Image_GetWidth(g_itemFrame) - 2 * inset;
                place.left = inset;
                place.height = Truncated(static_cast<double>(scale) * pictureHeight);
                place.top = (Image_GetHeight(g_itemFrame) - place.height) / 2;
            } else if (tooHigh) {
                const float scale = static_cast<float>(static_cast<double>(roomHeight) / pictureWidth);  // not by the height: it becomes as wide as high
                place.height = Image_GetHeight(g_itemFrame) - 2 * inset;
                place.top = inset;
                place.width = Truncated(static_cast<double>(pictureWidth) * scale);
                place.left = (Image_GetWidth(g_itemFrame) - place.width) / 2;
            } else {
                place.width = width;
                place.left = (Image_GetWidth(g_itemFrame) - width) / 2;
                place.height = height;
                place.top = (Image_GetHeight(g_itemFrame) - height) / 2;
            }
            // Counted with the empty places: behind the first of them this is another piece's.
            const int placing = parts[i].placing;
            if (placing & kAtTop) place.top = inset;
            else if (placing & kAtBottom) place.top = Image_GetHeight(g_itemFrame) - inset - place.height;
            if (placing & kAtLeft) place.left = inset;
            else if (placing & kAtRight) place.left = Image_GetWidth(g_itemFrame) - inset - place.width;
            ++part;
        }
        if (++column < kInRow) {
            x += Image_GetWidth(g_itemFrame) + gap;
            continue;
        }
        x = left;
        y += Image_GetHeight(g_itemFrame) + gap + 3;
        column = 0;
        if (++row < kRows || i >= screen->items - 1) continue;
        ++screen->pages;
        y = top;
        row = 0;
        if (firstPageFull) continue;
        screen->onPage = i + 1;
        firstPageFull = true;
    }
    if (!firstPageFull) screen->onPage = screen->items;
    Disable(screen->pageBefore, true);
    Disable(screen->pageAfter, screen->pages < 2);
}
REPLACE_VOID(0x533790, 4, Zombatar_OpenPage, esi, eax, s0)

namespace {
void TurnPage(Zombatar* screen, int by) {
    screen->pointed = screen->chosenItem = kNothing;
    screen->page += by;
    const bool atEnd = by > 0 ? screen->page >= screen->pages : screen->page <= 1;
    if (atEnd) screen->page = by > 0 ? screen->pages : 1;
    Disable(screen->pageAfter, atEnd && by > 0);
    Disable(screen->pageBefore, atEnd && by < 0);
}
void OpenTab(Zombatar* screen, int tab) {
    struct Tab { FaceChoice choice; std::uintptr_t parts; int count; };
    static constexpr Tab kTabs[] = {{kHair, 0x723F00, 16}, {kBeard, 0x724180, 24}, {kTrinkets, 0x724540, 14}, {kGlasses, 0x724770, 16}, {kClothes, 0x7249F0, 12}, {kExtras, 0x724BD0, 15}, {kHat, 0x724E28, 14}, {kBackdrop, 0x725058, 5}};
    const Tab& open = kTabs[tab];
    screen->choice = open.choice;
    Zombatar_OpenPage(screen, &open.count, &GameVariable<const FacePart>(open.parts));
}
void OpenSkin(Zombatar* screen) {
    screen->pointed = screen->chosenItem = kNothing;
    screen->page = screen->pages = 1;
    screen->choice = kSkin;
    screen->items = 0;
    Zombatar_SyncColours(screen);
    screen->onPage = 0;
}
}  // namespace

void Zombatar_ButtonReleased(Zombatar* screen, int button) {
    if (button > kFirstTab && button <= kLastTab) return OpenTab(screen, button - kFirstTab - 1);
    switch (button) {
        case kPageAfter: return TurnPage(screen, 1);
        case kPageBefore: return TurnPage(screen, -1);
        case kFirstTab: return OpenSkin(screen);
        case kBack: return ToStep(screen, kBackToFace);
        case kFinish:
            if (screen->step == kMakeFace) return ToStep(screen, kToQuestion);
            if (screen->step != kQuestion) return;
            screen->savesPicture = true;
            Player_AddZombatar(screen->app->player, reinterpret_cast<const ZombieFace*>(screen->face));
            return ToStep(screen, kShowFaces);
        case kNewFace:
            Zombatar_NewFace(screen);
            return ToStep(screen, kMakeFace);
        case kFaceAfter: {
            ++screen->shown;
            const int last = screen->app->player->madeFaces - 1;
            if (screen->shown >= last) {
                screen->shown = last;
                Disable(screen->faceAfter, true);
            }
            return Disable(screen->faceBefore, false);
        }
        case kFaceBefore:
            if (--screen->shown <= 0) {
                screen->shown = 0;
                Disable(screen->faceBefore, true);
            }
            return Disable(screen->faceAfter, false);
        case kToMenu:
            Zombatar_NewFace(screen);
            return GameSelector_SlideRight(static_cast<MainMenu*>(screen->app->mainMenu));
        case kLook:
            Zombatar_NewFace(screen);
            return ToStep(screen, kShowFaces);
        default: return;
    }
}
REPLACE_VOID(0x532F30, 4, Zombatar_ButtonReleased, ecx, s0)

namespace {
struct Pressed { Button* button; int says; };
bool PressFirstHit(Zombatar* screen, std::initializer_list<Pressed> buttons) {
    for (const Pressed& one : buttons) {
        if (!Hit(one.button)) continue;
        Press(screen, one.says);
        return true;
    }
    return false;
}
void AskToDelete(App* app) {
    constexpr int kDeleteFace = 54;
    BaseDialog* dialog;
    {
        OwnText foot(g_nothing);
        TranslatedText words(GameText(0x6FAB18)), heading(GameText(0x6FAB30));
        dialog = AskAboutFace(app, kDeleteFace, &heading, &words, &foot, 2);
    }
    Rename(dialog->left, GameText(0x6FAB4C));
}
}  // namespace

void Zombatar_MouseUp(Zombatar* screen, int x, int y, int) {
    Button* const* const tabs = screen->tabs;
    if (screen->step == kShowFaces) {
        if (!PressFirstHit(screen, {{screen->newFace, kNewFace}, {screen->faceAfter, kFaceAfter}, {screen->faceBefore, kFaceBefore}}) && screen->nameHeld) AskToDelete(screen->app);
    } else if (screen->step == kQuestion) {
        PressFirstHit(screen, {{screen->back, kBack}, {screen->finish, kFinish}});
    } else if (screen->step == kMakeFace) {
        const auto tab = [tabs](int number) { return Pressed{tabs[number], kFirstTab + number}; };
        PressFirstHit(screen, {{screen->pageBefore, kPageBefore}, {screen->pageAfter, kPageAfter}, tab(8), tab(5), tab(4), tab(2), tab(1), tab(7), tab(6), tab(0), tab(3), {screen->finish, kFinish}, {screen->look, kLook}});
        const int item = screen->chosenItem = Zombatar_ItemAt(screen, &x, &y);
        if (item != kNothing) {
            screen->face[kChoices + screen->choice] = screen->places[item].part ? item : kNothing;
            Zombatar_SyncColours(screen);
            screen->changed = true;
        }
    }
    if (Hit(screen->menu)) Press(screen, kToMenu);
}
REPLACE_VOID(0x533300, 12, Zombatar_MouseUp, ecx, s0, s1, s2)

// The first time a picture of the face was saved.
void Zombatar_AskSaved(Zombatar* screen) {
    constexpr int kPictureSaved = 55;
    const Player* const player = screen->app->player;
    if (!player || player->facesNoticeRead) return;
    BaseDialog* dialog;
    {
        OwnText foot(g_nothing), heading(g_nothing);
        TranslatedText words(GameText(0x6FABAC));
        dialog = AskAboutFace(screen->app, kPictureSaved, &heading, &words, &foot, 4);
    }
    Rename(dialog->left, GameText(0x6FABC4));
}
REPLACE_VOID(0x5357D0, 4, Zombatar_AskSaved, s0)
}  // namespace pvzre
