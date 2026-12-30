// The achievements' page beside the menu, and the title screen: made and ended (re/screens_detail.md).
#include "game/screens/make_shared.h"

namespace pvzre {
void Message_Clear(Message* message);
Hyperlink* HyperlinkWidget_Construct(Hyperlink* link, int id, void* listener);
THIS_AND(0x5DDE30, bool, App_GetBoolean, (App* app, const Text* name, bool otherwise), STACK(2) STACK(1))
namespace {
VARIABLE(Picture*, g_achievementsTop, 0x72F15C)
VARIABLE(Picture*, g_achievementsChina, 0x72F33C)
VARIABLE(Picture*, g_achievementsRock, 0x72F740)
constexpr int kGround = 15700;       // height of the earth between the first picture and the last

struct AchievementsPage : Widget {
    Message* message;                // never set: a leftover
    int unusedA4;
    App* app;
    int direction, speed, slowing, fastest;
    int goesUp;
    Rect button;                     // up again
};
static_assert(offsetof(AchievementsPage, goesUp) == 0xBC && sizeof(AchievementsPage) == 0xD0);

struct TitleScreen : Widget {
    void* buttonListener;
    Hyperlink* start;
    float barX, barY, barSpeed, barShown;
    bool loaded, goesOn;
    int time, lastKey;
    bool parts[4];
    float progress;
    int partner, partnerTime, partnerCount;
    bool showsPartner, drawnOnce;
    App* app;
};
static_assert(offsetof(TitleScreen, time) == 0xBC && offsetof(TitleScreen, parts) == 0xC4 && offsetof(TitleScreen, showsPartner) == 0xD8 && offsetof(TitleScreen, app) == 0xDC);
}  // namespace

void* AchievementsScreen_Construct(void* place, App* app) {
    AchievementsPage* const page = static_cast<AchievementsPage*>(place);
    Widget_Construct(page);
    SetTable(page, table::kAchievements);
    page->app = app;
    page->place.width = kScreenWidth;
    page->place.height = Picture_Height(g_achievementsChina) + Picture_Height(g_achievementsTop) + kGround;
    page->message = nullptr;
    page->unusedA4 = 0;
    page->direction = -1;
    page->speed = 0;
    page->fastest = 30;
    page->slowing = 1;
    page->goesUp = 0;
    page->button = {710, 470, Picture_Width(g_achievementsRock) - 25, Picture_Height(g_achievementsRock) - 50};
    return page;
}
REPLACE(0x401000, 4, AchievementsScreen_Construct, esi, s0)

void AchievementsScreen_Destruct(void* place) {
    AchievementsPage* const page = static_cast<AchievementsPage*>(place);
    SetTable(page, table::kAchievements);
    if (page->message) {
        Message_Clear(page->message);
        FreeBlock(page->message);
    }
    Widget_Destruct(page);
}
REPLACE_VOID(0x401100, 4, AchievementsScreen_Destruct, s0)

void* AchievementsScreen_Delete(void* page, int how) { return EndAndFree(page, how, AchievementsScreen_Destruct); }
REPLACE(0x4010E0, 4, AchievementsScreen_Delete, ecx, s0)

void* TitleScreen_Construct(void* place, App* app) {
    TitleScreen* const title = static_cast<TitleScreen*>(place);
    Widget_Construct(title);
    SetScreenTables(title, table::kTitle, table::kTitleButtons);
    title->barX = title->barShown = title->progress = 0;
    title->barY = 314;
    title->barSpeed = 0.2f;
    title->app = app;
    title->time = title->lastKey = 0;
    title->loaded = title->goesOn = false;
    for (bool& part : title->parts) part = false;
    title->parts[3] = true;
    {
        OwnText partner(Name(0x6F9968));
        title->showsPartner = App_GetBoolean(app, &partner, false);
    }
    title->partner = title->partnerTime = title->partnerCount = 0;
    title->drawnOnce = false;
    Hyperlink* const start = HyperlinkWidget_Construct(static_cast<Hyperlink*>(NewBlock(sizeof(Hyperlink))), 0, &title->buttonListener);
    title->start = start;
    start->colour = Rgb(218, 184, 33);
    start->colourOver = Rgb(250, 90, 15);
    start->lineHeight = 0;
    start->disabled = true;
    start->visible = false;
    return title;
}
REPLACE(0x49C1F0, 8, TitleScreen_Construct, s0, s1)

// The empty widget over a screen
void ScreenOverlay_Draw(ScreenOverlay* overlay, Graphics* g) { CallVirtual<void>(overlay->owner, slot::DrawOverlay, g); }
REPLACE_VOID(0x437880, 4, ScreenOverlay_Draw, ecx, s0)
}  // namespace pvzre
