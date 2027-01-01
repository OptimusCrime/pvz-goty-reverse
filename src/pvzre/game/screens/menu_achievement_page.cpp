// The page of achievements to the side of the menu: it is scrolled, and led back from (re/screens_detail.md, "Achievements").
#include "layout.h"
#include "game_data.h"
#include "game/screens/menu_shared.h"

namespace pvzre {
void GameSelector_SlideRight(MainMenu* menu);

struct AchievementsPage {
    char unknown0[0x40];
    int x;                                    // 0x40
    int y;                                    // 0x44
    char unknown48[0x4];
    int height;                               // 0x4c
    char unknown50[0x58];
    App* app;                                 // 0xa8
    int direction;                            // 0xac: 1 back up, -1 down
    int speed;                                // 0xb0
    int slowing;                              // 0xb4
    int fastest;                              // 0xb8
    bool goesUp;                              // 0xbc: the button leads up again
    Rect button;                              // 0xc0
};
static_assert(In32Bits(sizeof(AchievementsPage) == 0xd0));

namespace {
enum { kKeyUp = 38, kKeyDown = 40, kButtonSpeed = 22 };
inline Rect& BackArea() { return GameVariable<Rect>(0x72C970); }  // moves with the page
bool Contains(const Rect& area, int x, int y) { return x >= area.x && x < area.x + area.width && y >= area.y && y < area.y + area.height; }
void Push(AchievementsPage* page, int direction) {
    page->speed = page->fastest;
    page->direction = direction;
}
}  // namespace

void AchievementsScreen_MouseDown(AchievementsPage* page, int x, int y, int clicks) {
    static_cast<void>(clicks);
    if (Contains(BackArea(), x, y)) PlaySample(page->app, g_soundGraveButton);
    if (Contains(page->button, x, y)) PlaySample(page->app, g_soundGraveButton);
}
REPLACE_VOID(0x401720, 12, AchievementsScreen_MouseDown, ecx, s0, s1, s2)

void AchievementsScreen_MouseUp(AchievementsPage* page, int x, int y, int clicks) {
    static_cast<void>(clicks);
    if (Contains(BackArea(), page->x + x, page->y + y)) GameSelector_SlideRight(static_cast<MainMenu*>(page->app->mainMenu));
    if (!Contains(page->button, page->x + x, page->y + y)) return;
    page->speed = kButtonSpeed;
    page->direction = page->goesUp ? 1 : -1;
    page->goesUp = !page->goesUp;
}
REPLACE_VOID(0x4017C0, 12, AchievementsScreen_MouseUp, ecx, s0, s1, s2)

void AchievementsScreen_MouseWheel(AchievementsPage* page, int turned) {
    page->speed = page->fastest;
    if (turned != 0) page->direction = turned > 0 ? 1 : -1;
}
REPLACE_VOID(0x4018D0, 4, AchievementsScreen_MouseWheel, ecx, s0)

void AchievementsScreen_KeyDown(AchievementsPage* page, int key) {
    if (key == kKeyUp) Push(page, 1);
    else if (key == kKeyDown) Push(page, -1);
}
REPLACE_VOID(0x401900, 4, AchievementsScreen_KeyDown, ecx, s0)

void AchievementsScreen_Update(AchievementsPage* page) {
    if (page->speed <= 0) return;
    if (page->speed > page->fastest) page->speed = page->fastest;
    page->speed -= page->slowing;
    const int top = FieldAt<int>(page->app, 0xC4), bottom = 2 * top + 50 - page->height, before = page->y;
    int y = before + page->direction * page->speed;
    if (y >= top) y = top;
    if (y <= bottom) y = bottom;
    page->y = y;
    page->button.y += y - before;
    BackArea().y += y - before;
    if (page->speed <= 0) page->speed = 0;
}
REPLACE_VOID(0x401940, 0, AchievementsScreen_Update, ecx)
}  // namespace pvzre
