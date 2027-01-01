// The main menu (re/screens_detail.md).
#include <cmath>
#include "framework/graphics/graphics_functions.h"
#include "game/effects/effects.h"
#include "framework/texts.h"
#include "game_data.h"
#include "game/drawing/draw_screens.h"
#include "game/object_calls.h"
#include "game/screens/menu_shared.h"

namespace pvzre {

void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Image_DrawCellPlain(void* picture, Graphics* g, float x, float y, int cell);
void Reanim_Draw(Animation* animation, Graphics* g, int group);
void Reanim_AttachMatrix(Animation* animation, float* matrix, int track);
inline float* Matrix3_Multiply(const float* left, float* result, const float* right) { return Same<float*>(static_cast<graphics::Matrix3* (*)(const graphics::Matrix3*, graphics::Matrix3*, const graphics::Matrix3*)>(pvzre::graphics::Matrix3_Multiply), left, result, right); }
struct ImageFont;
void Text_DrawWithTransform(const Text* text, Graphics* g, ImageFont* font, const float* matrix, const Colour* colour);
bool ZenGarden_AnyThirsty(Garden* garden);
bool App_AdventureDone(App* app);
int App_CountTrophies(App* app, int page);

namespace {
Animation* AnimationOf(MainMenu* menu, std::uint32_t id) { return &menu->app->effects->animations->block[id & 0xFFFF]; }
AnimationFrame PartNow(Animation* animation, const char* part) {
    constexpr float kNone = -10000;
    const int track = Reanim_TrackNumber(animation, part);
    AnimationFrame frame{kNone, kNone, kNone, kNone, kNone, kNone, kNone, kNone, nullptr, nullptr, GameText(0x6EB2E8)};
    Reanim_TrackState(animation, track, &frame);
    return frame;
}
void DrawFigure(Graphics* g, float x, float y, double addX, double addY, int figure) { Image_DrawCellPlain(PictureAt(0x72F84C), g, static_cast<float>(x + addX), static_cast<float>(y + addY), figure); }

// The next level on the stone of the adventure, as stage and number.
void DrawLevel(MainMenu* menu, Graphics* g) {
    constexpr int kStages = 6, kTrialEnd = 25, kNumberColour = 5;
    const int pressed = menu->adventure->down && menu->adventure->over ? 1 : 0;
    const AnimationFrame stone = PartNow(AnimationOf(menu, menu->animation), GameText(0x6EE934));
    float stageX = static_cast<float>(static_cast<double>(pressed) + stone.x), stageY = static_cast<float>(static_cast<double>(pressed) + stone.y);
    float numberX = stageX;
    const float numberY = stageY;
    int stage = (menu->level - 1) / 10 + 1;
    stage = stage <= 1 ? 1 : stage >= kStages ? kStages : stage;
    int number = menu->level - stage * 10 + 10;
    if (App_IsTrial(menu->app) && (menu->level >= kTrialEnd || App_AdventureDone(menu->app))) {
        stage = 3;
        number = 4;
    } else {
        if (stage == 1) stageY = static_cast<float>(stageY + 1.0);
        else if (stage == 4) stageX = static_cast<float>(stageX - 1.0);
        if (number == 3) numberX = static_cast<float>(numberX - 1.0);
    }
    Graphics_SetColorizeImages(g, true);
    Graphics_SetColor(g, FieldAt<const Colour*>(menu->adventure, 0x78) + kNumberColour);
    DrawFigure(g, stageX, stageY, 486, 47, stage);
    if (number < 10) DrawFigure(g, numberX, numberY, 509, 50, number);
    else if (number == 10) {
        DrawFigure(g, numberX, numberY, 509, 50, 1);
        DrawFigure(g, numberX, numberY, 518, 51, 0);
    }
    Graphics_SetColorizeImages(g, false);
}
void DrawThirst(MainMenu* menu, Graphics* g) {
    if (!menu->garden->visible || !ZenGarden_AnyThirsty(menu->app->garden)) return;
    const int x = menu->garden->x - 694, y = menu->garden->y + 36;
    Graphics_DrawImage(g, PictureAt(0x72F7F4), x, y);
    Graphics_DrawImage(g, PictureAt(0x72F5A0), x + 17, y + 9);
}
void DrawVersion(Graphics* g) {
    Graphics_SetFont(g, PictureAt(0x72EC00));
    const Colour grey{200, 200, 200, kFull};
    Graphics_SetColor(g, &grey);
    const OwnText version(GameText(GameVariable<const bool>(0x731C39) ? 0x6EEA18 : 0x6EEA48));
    Graphics_DrawString(g, &version, 27, 594);
}
bool HasEveryTrophy(App* app) {
    constexpr int kTrophies = 48;
    if (!app->player || FieldAt<int>(app->player, 0x58) <= 0) return false;
    const int survival = App_CountTrophies(app, 0), games = App_CountTrophies(app, 1);
    return kTrophies - survival - games - App_CountTrophies(app, 3) <= 0;
}
void DrawSunflower(MainMenu* menu, Graphics* g, const AnimationFrame& at) {
    const int cell = HasEveryTrophy(menu->app) ? 1 : 0;
    Image_DrawCellPlain(PictureAt(0x72EF4C), g, static_cast<float>(at.x + 12.0), static_cast<float>(at.y + 345.0), cell);
    Particles* const leaves = reinterpret_cast<Pool<Particles>*>(menu->app->effects->particles)->Find(menu->leaves);
    if (leaves) ParticleSystem_Draw(leaves, g);
}
}  // namespace

// What lies over the buttons.
void MainMenu_DrawOverlay(MainMenu* menu, Graphics* g) {
    Graphics_SetLinearBlend(g, true);
    if (!menu->app->player) return;
    if (!menu->neverPlayed) DrawLevel(menu, g);
    DrawThirst(menu, g);
    Effects* const effects = menu->app->effects;
    if (Animation* const hand = effects ? effects->animations->Find(menu->hand) : nullptr) {
        Graphics_SetClipRect(g, 0, 0, 800, 560);
        Reanim_DrawAll(hand, g);
        Graphics_ClearClipRect(g);
    }
    Graphics_Translate(g, -800 - menu->x, 0);
    Reanim_DrawAll(AnimationOf(menu, menu->grass), g);
    Graphics_Translate(g, menu->x + 800, 0);
    for (const std::uint32_t& flower : menu->flowers) Reanim_DrawAll(AnimationOf(menu, flower), g);
    if (FieldAt<bool>(menu->app, 0x11C)) DrawVersion(g);
    const AnimationFrame trophy = PartNow(AnimationOf(menu, menu->animation), GameText(0x6EEA68));
    if (menu->hasTrophy) DrawSunflower(menu, g, trophy);
    ToolTip_Draw(menu->toolTip, g);
}
REPLACE_VOID(0x44F070, 4, MainMenu_DrawOverlay, ecx, s0)

// The panel with the lists of further games.
void GameSelector_DrawMoreWaysPanel(Graphics* g) {
    Graphics_DrawImage(g, PictureAt(0x72F37C), 0, 0);
    Graphics_DrawImage(g, PictureAt(0x72F04C), 20, 40);
    Graphics_DrawImage(g, PictureAt(0x72F4B8), 350, 285);
    Graphics_DrawImage(g, PictureAt(0x72F47C), 130, 135);
}
REPLACE_VOID(0x451A00, 0, GameSelector_DrawMoreWaysPanel, esi)

namespace {
// While the menu opens these three hang on the stone, moved by the pixel's part it is off.
void DrawHanging(MainMenu* menu, Animation* animation, Graphics* g) {
    const AnimationFrame stone = PartNow(animation, GameText(0x6EE934));
    const float restX = static_cast<float>(std::fmod(static_cast<double>(stone.x), 1.0)), restY = static_cast<float>(std::fmod(static_cast<double>(stone.y), 1.0));
    for (MenuButton* const* place : {&menu->options, &menu->quit, &menu->help}) {
        MenuButton* const button = *place;
        const float y = static_cast<float>(static_cast<double>(FieldAt<int>(button, 0x160)) + button->y + restY);
        const float x = static_cast<float>(button->x + 800.0 + FieldAt<int>(button, 0x15C) + restX);
        Graphics_DrawImageF(g, button->picture, x, y);
    }
}
// The player's name on the wooden sign, which swings.
void DrawName(MainMenu* menu, Animation* animation, Graphics* g) {
    constexpr std::uintptr_t kFont = 0x72EC00;
    MadeText name;
    String_ConcatLetters(&name, GameText(0x6EEC78), reinterpret_cast<const Text*>(menu->app->player));
    const int track = Reanim_TrackNumber(animation, GameText(0x6EEC7C));
    float sign[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Reanim_AttachMatrix(animation, sign, track);
    const float width = static_cast<float>(CallVirtual<int>(PictureAt(kFont), kFontWidth, static_cast<const Text*>(&name)));
    const float y = static_cast<float>(menu->y + 102.5), x = static_cast<float>(170.5 - static_cast<int>(width * 0.5) + 800.0 + menu->x);
    const float move[9] = {1, 0, x, 0, 1, y, 0, 0, 1};
    const Colour colour{kFull, 245, 200, kFull};
    float both[9];
    Text_DrawWithTransform(&name, g, static_cast<ImageFont*>(PictureAt(kFont)), Matrix3_Multiply(sign, both, move), &colour);
}
}  // namespace

// Everything under the buttons that moves.
void GameSelector_DrawSign(MainMenu* menu, Graphics* g) {
    constexpr int kSky = 1, kRest = 0;
    Graphics_SetLinearBlend(g, true);
    Graphics_Translate(g, 800, 0);
    Animation* const animation = AnimationOf(menu, menu->animation);
    Reanim_Draw(animation, g, kSky);
    for (const std::uint32_t& cloud : menu->clouds) Reanim_DrawAll(AnimationOf(menu, cloud), g);
    Reanim_Draw(animation, g, kRest);
    Graphics_Translate(g, -800, 0);
    if (menu->sign == kSignOpens) DrawHanging(menu, animation, g);
    const Player* const player = menu->app->player;
    if (player && reinterpret_cast<const Text*>(player)->size && menu->sign != kSignOpens && menu->sign != kSignWaits) DrawName(menu, animation, g);
}
REPLACE_VOID(0x451640, 8, GameSelector_DrawSign, s0, s1)

void MainMenu_Draw(MainMenu* menu, Graphics* g) {
    constexpr int kStoreDialog = 4, kAlmanacDialog = 3;
    if (OpenDialog(menu->app, kStoreDialog) || OpenDialog(menu->app, kAlmanacDialog)) return;
    GameSelector_DrawSign(menu, g);
    GameSelector_DrawMoreWaysPanel(g);
}
REPLACE_VOID(0x44F020, 4, MainMenu_Draw, ecx, s0)
}  // namespace pvzre
