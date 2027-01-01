// The choice of seed packets before a level (re/seed_choice.md).
#include "game/drawing/draw_screens.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
bool Intro_ChoosingSeeds(Intro* intro);
bool SeedChooser_ShowsUpgradeRow(SeedChooser* chooser);
void SeedChooser_PlaceInChoice(SeedChooser* chooser, PlantKind plant, int* x, int* y);
PlantKind SeedChooser_SeedInSlot(SeedChooser* chooser, int slot);
bool SeedChooser_IsChosen(SeedChooser* chooser, PlantKind plant);
bool SeedChooser_LockedInTrial(SeedChooser* chooser, PlantKind plant);

namespace {
constexpr int kKinds = 49, kDim = 55, kNotNow = 115;
constexpr std::uintptr_t kEmptyPlace = 0x72ED04;
bool Owns(SeedChooser* chooser, int kind) {
    App* const app = chooser->app;
    return kind == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(kind));
}
bool IsAt(const SeedPacket& packet, PacketPlace place) { return packet.state == static_cast<int>(place); }
bool Flies(const SeedPacket& packet) { return IsAt(packet, PacketPlace::FliesBack) || IsAt(packet, PacketPlace::FliesUp); }
void DrawPacket(Graphics* g, int x, int y, PlantKind type, PlantKind copied, int brightness) { SeedPacket_Draw(g, static_cast<float>(x), static_cast<float>(y), type, copied, 0, brightness, true, false); }

// Under the packets: a dark one where one was taken, soil where there is none yet.
void DrawPlaces(SeedChooser* chooser, Graphics* g) {
    const int places = SeedChooser_ShowsUpgradeRow(chooser) ? 48 : 40;
    for (int kind = 0; kind < places; ++kind) {
        int x, y;
        SeedChooser_PlaceInChoice(chooser, static_cast<PlantKind>(kind), &x, &y);
        if (!Owns(chooser, kind)) Graphics_DrawImage(g, PictureAt(kEmptyPlace), x, y);
        else if (!IsAt(chooser->packets[kind], PacketPlace::InChoice)) DrawPacket(g, x, y, static_cast<PlantKind>(kind), PlantKind::None, kDim);
    }
}
void DrawSlots(SeedChooser* chooser, Graphics* g) {
    const int slots = chooser->board->bank->count;
    for (int slot = 0; slot < slots; ++slot) {
        if (SeedChooser_SeedInSlot(chooser, slot) != PlantKind::None) continue;
        Board* const board = chooser->board;
        const int x = Board_SeedSlotX(board, slot) + board->bank->place.x - chooser->place.x;
        Graphics_DrawImage(g, PictureAt(kEmptyPlace), x, board->bank->place.y - chooser->place.y + 8);
    }
}
bool IsUselessHere(const SeedChooser* chooser, PlantKind type) {
    return chooser->app->mode == Mode::LastStand && IsOneOf(type, PlantKind::Sunflower, PlantKind::SunShroom, PlantKind::TwinSunflower, PlantKind::SeaShroom, PlantKind::PuffShroom);
}
bool IsNotNow(SeedChooser* chooser, const SeedPacket& packet) {
    constexpr int kSleepsByDay = 1;
    const PlantKind type = packet.type;
    int against = Board_PlantFitsScene(chooser->board, type);
    if ((against & kSleepsByDay) && SeedChooser_IsChosen(chooser, PlantKind::CoffeeBean)) against &= ~kSleepsByDay;
    if ((against || IsUselessHere(chooser, type)) && IsAt(packet, PacketPlace::InChoice)) return true;
    return SeedChooser_LockedInTrial(chooser, type);
}
void DrawLying(SeedChooser* chooser, Graphics* g) {
    for (int kind = 0; kind < kKinds; ++kind) {
        if (!Owns(chooser, kind)) continue;
        const SeedPacket& packet = chooser->packets[kind];
        if (Flies(packet) || IsAt(packet, PacketPlace::UnderButton)) continue;
        if (!IsAt(packet, PacketPlace::InChoice) && !chooser->board->intro->choosing) continue;
        const bool notNow = IsNotNow(chooser, packet), inBank = IsAt(packet, PacketPlace::InBank);
        DrawPacket(g, packet.x - (inBank ? chooser->place.x : 0), packet.y - (inBank ? chooser->place.y : 0), packet.type, packet.copied, notNow ? kNotNow : kFull);
    }
}
}  // namespace

void SeedChooser_Draw(SeedChooser* chooser, Graphics* g) {
    constexpr int kStoreDialog = 4, kAlmanacDialog = 3, kBank = 8;
    if (OpenDialog(chooser->app, kStoreDialog) || OpenDialog(chooser->app, kAlmanacDialog)) return;
    Graphics_SetLinearBlend(g, true);
    Board* const board = chooser->board;
    if (!Board_PlantsAreChosen(board) || (board->intro && Intro_ChoosingSeeds(board->intro))) return;
    Graphics_DrawImage(g, PictureAt(0x72EF38), 0, 87);
    if (!App_IsTrial(chooser->app) && chooser->app->player->bought[kBank] > 0) Graphics_DrawImage(g, PictureAt(0x72F038), 459, 503);
    DrawAbout(g, GameText(0x6F8F38), PictureAt(0x72F6FC), 229, 110, g_white);
    DrawPlaces(chooser, g);
    DrawSlots(chooser, g);
    DrawLying(chooser, g);
    Button_Draw(chooser->copying, g);
    for (int kind = 0; kind < kKinds; ++kind) {
        if (!Owns(chooser, kind)) continue;
        const SeedPacket& packet = chooser->packets[kind];
        if (Flies(packet)) DrawPacket(g, packet.x, packet.y, packet.type, packet.copied, kFull);
    }
    for (Button* const* button : {&chooser->start, &chooser->random, &chooser->showLawn, &chooser->almanac, &chooser->store}) Button_Draw(*button, g);
    GraphicsCopy screen(g);
    screen.x = static_cast<float>(static_cast<double>(screen.x) - chooser->place.x);
    screen.y = static_cast<float>(static_cast<double>(screen.y) - chooser->place.y);
    Button_Draw(chooser->menu, &screen);
    ToolTip_Draw(chooser->toolTip, g);
}
REPLACE_VOID(0x492D60, 4, SeedChooser_Draw, ecx, s0)
}  // namespace pvzre
