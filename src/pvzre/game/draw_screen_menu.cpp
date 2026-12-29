// The main menu (re/screens_detail.md).
#include "game/draw_screens.h"
#include "game/menu_shared.h"

namespace pvzre {
ORIGINAL(0x451640, void, GameSelector_DrawSign, (MainMenu* menu, Graphics* g), STACK(1) STACK(0))

// The panel with the lists of further games.
void GameSelector_DrawMoreWaysPanel(Graphics* g) {
    Graphics_DrawImage(g, PictureAt(0x72F37C), 0, 0);
    Graphics_DrawImage(g, PictureAt(0x72F04C), 20, 40);
    Graphics_DrawImage(g, PictureAt(0x72F4B8), 350, 285);
    Graphics_DrawImage(g, PictureAt(0x72F47C), 130, 135);
}
REPLACE_VOID(0x451A00, 0, GameSelector_DrawMoreWaysPanel, esi)

void MainMenu_Draw(MainMenu* menu, Graphics* g) {
    constexpr int kStoreDialog = 4, kAlmanacDialog = 3;
    if (OpenDialog(menu->app, kStoreDialog) || OpenDialog(menu->app, kAlmanacDialog)) return;
    GameSelector_DrawSign(menu, g);
    GameSelector_DrawMoreWaysPanel(g);
}
REPLACE_VOID(0x44F020, 4, MainMenu_Draw, ecx, s0)
}  // namespace pvzre
