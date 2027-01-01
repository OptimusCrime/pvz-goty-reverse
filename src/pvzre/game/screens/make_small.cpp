// The achievements' page beside the menu, and the title screen: made and ended (re/screens_detail.md).
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "framework/library.h"
#include "game/screens/title_shared.h"
#include "game/screens/achievements_page.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
void Message_Clear(Message* message);
Hyperlink* HyperlinkWidget_Construct(Hyperlink* link, int id, void* listener);
namespace {
VARIABLE(Picture*, g_achievementsTop, 0x72F15C)
VARIABLE(Picture*, g_achievementsChina, 0x72F33C)
VARIABLE(Picture*, g_achievementsRock, 0x72F740)
constexpr int kGround = 15700;       // height of the earth between the first picture and the last

}  // namespace

void* AchievementsScreen_Construct(void* place, App* app) {
    AchievementsPage* const page = static_cast<AchievementsPage*>(place);
    Widget_Construct(page);
    SetTable(page, kAchievementsTable);
    page->app = app;
    page->place.width = kScreenWidth;
    page->place.height = Image_GetHeight(g_achievementsChina) + Image_GetHeight(g_achievementsTop) + kGround;
    page->message = nullptr;
    page->unusedA4 = 0;
    page->direction = -1;
    page->speed = 0;
    page->fastest = 30;
    page->slowing = 1;
    page->goesUp = 0;
    page->button = {710, 470, Image_GetWidth(g_achievementsRock) - 25, Image_GetHeight(g_achievementsRock) - 50};
    return page;
}
REPLACE(0x401000, 4, AchievementsScreen_Construct, esi, s0)

void AchievementsScreen_Destruct(void* place) {
    AchievementsPage* const page = static_cast<AchievementsPage*>(place);
    SetTable(page, kAchievementsTable);
    if (page->message) {
        Message_Clear(page->message);
        Library_Delete(page->message);
    }
    Widget_Destruct(page);
}
REPLACE_VOID(0x401100, 4, AchievementsScreen_Destruct, s0)

void* AchievementsScreen_Delete(void* page, int how) { return EndAndFree(page, how, AchievementsScreen_Destruct); }
REPLACE(0x4010E0, 4, AchievementsScreen_Delete, ecx, s0)

void* TitleScreen_Construct(void* place, App* app) {
    TitleScreen* const title = static_cast<TitleScreen*>(place);
    Widget_Construct(title);
    SetScreenTables(title, kTitleTable, kTitleButtonsTable);
    title->barNow = title->barFrom = title->progress = 0;
    title->barFull = 314;
    title->barSpeed = 0.2f;
    title->app = app;
    title->updates = title->key = 0;
    title->chosen = title->ready = false;
    title->unusedC4 = title->unusedC5 = title->drawn = false;
    title->needsWords = true;
    {
        OwnText partner(GameText(0x6F9968));
        title->hasPartner = App_GetBoolean(app, &partner, false);
    }
    title->state = TitleState::Black;
    title->timeLeft = title->timeWhole = 0;
    title->picturesLoaded = false;
    Hyperlink* const start = HyperlinkWidget_Construct(static_cast<Hyperlink*>(Library_New(sizeof(Hyperlink))), 0, &title->buttonListener);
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
void ScreenOverlay_Draw(ScreenOverlay* overlay, Graphics* g) { CallVirtual(overlay->owner, &WidgetTable::DrawOverlay, g); }
REPLACE_VOID(0x437880, 4, ScreenOverlay_Draw, ecx, s0)
ScreenOverlay* ScreenOverlay_Delete(ScreenOverlay* overlay, int flags) {
    Widget_Destruct(overlay);
    if (flags & 1) Library_Delete(overlay);
    return overlay;
}
REPLACE(0x437890, 4, ScreenOverlay_Delete, ecx, s0)
}  // namespace pvzre
