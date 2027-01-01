// Drawing of the bank with its packets (re/drawing_details.md).
#include "framework/tables/font_tables.h"
#include "framework/misc/text_print.h"
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
bool Board_CanPay(Board* board, int cost);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
bool SeedPacket_HasPlantToUpgrade(Board* board, PlantKind type);
int SeedBank_ExtraWidth(Board* board);

namespace {
constexpr int kDark = 128;
float Narrow(double value) { return static_cast<float>(value); }
bool HasSlotMachine(const App& app) { return app.board && app.mode == Mode::SlotMachine; }
int* SizeOf(void* picture) { return static_cast<int*>(picture) + 9; }  // width and height

// The slot machine turns: the packet goes out below while the next one comes in above.
void DrawTurning(const Packet& packet, Graphics* g) {
    const float gone = Narrow(static_cast<double>(packet.turned) * -packet.place.height);
    const int down = static_cast<int>(gone > 0 ? gone + 0.5 : gone - 0.5);
    GraphicsCopy inside(g);
    Graphics_ClipRect(&inside, 0, 0, packet.place.width, packet.place.height);
    SeedPacket_Draw(&inside, 0, static_cast<float>(down), packet.type, PlantKind::None, 0, kDark, false, false);
    SeedPacket_Draw(&inside, 0, static_cast<float>(packet.place.height + down), packet.next, PlantKind::None, 0, kDark, false, false);
}
// In the lessons the packet that is meant grows dark and light.
bool IsPointedOut(const Packet& packet) {
    const Board& board = *packet.board;
    switch (board.lesson) {
    case Lesson::TakePacket: return board.lessonTime == -1 && packet.type == PlantKind::Peashooter;
    case Lesson::Flowers: case Lesson::MoreFlowers: return packet.type == PlantKind::Sunflower;
    case Lesson::MoreGraves: return true;
    default: return false;
    }
}
}  // namespace

void SeedPacket_DrawInBank(Packet* packet, Graphics* g) {
    constexpr int kVeryDark = 64, kFlashTime = 75;
    if (packet->turning > 0) return DrawTurning(*packet, g);
    float notReady = packet->ready ? 0.0f : packet->wait == 0 ? 1.0f : Narrow((packet->wait - packet->waited) / static_cast<double>(packet->wait));
    const App& app = *packet->app;
    Board* board = packet->board;
    const PlantKind plant = packet->type == PlantKind::Imitater && packet->copied != PlantKind::None ? packet->copied : packet->type;
    const bool showsCost = !Board_HasBelt(board) && !HasSlotMachine(app);
    const int cost = Board_PlantCostNow(board, packet->type, packet->copied);
    int brightness = kFull;
    if (IsMatchThree(app.mode) && !packet->ready) brightness = kVeryDark;
    else if (app.state != AppState::Playing) {
        brightness = board->bank->brightness;
        notReady = 0;
    } else if (IsPointedOut(*packet)) {
        Colour flash;
        brightness = Colour_Flash(&flash, kFlashTime, board->counter)->red;
    } else if (app.freePlanting) notReady = 0;
    else if ((!Board_CanPay(board, cost) && showsCost) || notReady > 0 || !SeedPacket_HasPlantToUpgrade(board, plant)) brightness = kDark;
    SeedPacket_Draw(g, static_cast<float>(packet->beltWay), 0, packet->type, packet->copied, notReady, brightness, showsCost, true);
}
REPLACE_VOID(0x4968B0, 8, SeedPacket_DrawInBank, s0, s1)

namespace {
void DrawBack(Bank& bank, Graphics* g) {
    if (HasSlotMachine(*bank.app)) return Graphics_DrawImage(g, g_pictureSunBank, 0, 0);
    if (Board_HasBelt(bank.board)) {
        Graphics_DrawImage(g, g_pictureBeltBack, 83, 0);
        Graphics_DrawImageCelAt(g, g_pictureBelt, 90, 63, 0, bank.beltTime / 4 % 6);
        return Graphics_SetClipRect(g, 90, 0, 501, 600);
    }
    // With more packets the right end is moved out and the gap filled from the picture itself.
    constexpr int kEnd = 12;
    const int extra = SeedBank_ExtraWidth(bank.board), width = SizeOf(g_pictureBank)[0];
    const Rect end{width - extra - kEnd, 0, extra + kEnd, SizeOf(g_pictureBank)[1]};
    Graphics_DrawImage(g, g_pictureBank, 0, 0);
    Graphics_DrawImagePart(g, g_pictureBank, width - kEnd, 0, &end);
}
// The sun there is; red and black in turn when it was not enough.
void DrawSun(const Board& board, Graphics* g) {
    Text number, shown;
    Text_Format(&number, GameText(0x6EDB50), board.sun > 0 ? board.sun : 0);
    const Colour colour{board.sunBlinks > 0 && board.sunBlinks % 20 < 10 ? kFull : 0, 0, 0, kFull};
    Text_Lookup(&shown, &number);
    const int width = CallVirtual(g_fontMoney, &FontTable::StringWidth, &shown);
    CallVirtual(g_fontMoney, &FontTable::DrawString, g, 38 - width / 2, 78, &shown, &colour, &g->look[0]);
    String_Free(&shown);
    String_Free(&number);
}
}  // namespace

void SeedBank_Draw(Bank* bank, Graphics* g) {
    Board* board = bank->board;
    const Intro* intro = board->intro;
    if (intro && intro->app->state == AppState::Intro && !intro->loaded) return;
    if (bank->app->state != AppState::Playing) MoveBy(g, -board->place.x, -board->place.y);
    DrawBack(*bank, g);
    for (int i = 0; i < bank->count; ++i) {
        Packet& packet = bank->packets[i];
        if (packet.type == PlantKind::None || !packet.visible) continue;
        MoveBy(g, packet.place.x, packet.place.y);
        SeedPacket_DrawInBank(&packet, g);
        MoveBy(g, -packet.place.x, -packet.place.y);
    }
    Graphics_ClearClipRect(g);
    if (HasSlotMachine(*bank->app) && bank->place.y > -Image_GetHeight(g_pictureBank)) Graphics_DrawImage(g, g_pictureSlotMachine, 189, -2);
    if (!Board_HasBelt(board)) DrawSun(*board, g);
    if (bank->app->state != AppState::Playing) MoveBy(g, board->place.x, board->place.y);
}
REPLACE_VOID(0x497CD0, 4, SeedBank_Draw, s0, esi)
}  // namespace pvzre
