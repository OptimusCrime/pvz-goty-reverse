// A click on a packet, and the bank's first state (re/playing.md, re/drawing_details.md).
#include <initializer_list>

#include "game/board/board_advise.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_CanPay(Board* board, int cost);
bool Board_HasBelt(Board* board);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
bool SeedPacket_HasPlantToUpgrade(Board* board, PlantKind type);
void Board_ClearAdvice(int which, Board* board);

namespace {
// What the first level says to who clicks too early or is too poor, once the sun was explained.
void AdviseBeginner(Packet* packet, int which, std::uint32_t key) {
    Board* board = packet->board;
    if (IsFirstAdventure(*packet->app) && board->level == 1 && board->adviceShown[0]) AdviseOnce(board, which, 1, key);
}
void AdviseUpgrade(Board* board, PlantKind type) {
    switch (type) {
    case PlantKind::GatlingPea: return AdviseOnce(board, 32, 6, 0x6F942C);
    case PlantKind::WinterMelon: return AdviseOnce(board, 33, 6, 0x6F944C);
    case PlantKind::TwinSunflower: return AdviseOnce(board, 34, 6, 0x6F946C);
    case PlantKind::Spikerock: return AdviseOnce(board, 35, 6, 0x6F948C);
    case PlantKind::CobCannon: return AdviseOnce(board, 36, 6, 0x6F94AC);
    case PlantKind::GoldMagnet: return AdviseOnce(board, 37, 6, 0x6F94CC);
    case PlantKind::GloomShroom: return AdviseOnce(board, 38, 6, 0x6F94F0);
    case PlantKind::Cattail: return AdviseOnce(board, 39, 6, 0x6F9510);
    default: return;
    }
}
// Says why not, if it can not be taken.
bool MayBeTaken(Packet* packet) {
    App* app = packet->app;
    Board* board = packet->board;
    if (app->freePlanting) return true;
    if (!packet->ready) {
        PlaySample(app, g_soundBuzzer);
        AdviseBeginner(packet, 3, 0x6F93F8);
        return false;
    }
    if (!Board_CanPay(board, Board_PlantCostNow(board, packet->type, packet->copied)) && !Board_HasBelt(board)) {
        PlaySample(app, g_soundBuzzer);
        board->sunBlinks = 70;
        AdviseBeginner(packet, 4, 0x6F9410);
        return false;
    }
    const PlantKind type = packet->type == PlantKind::Imitater && packet->copied != PlantKind::None ? packet->copied : packet->type;
    if (SeedPacket_HasPlantToUpgrade(board, type)) return true;
    PlaySample(app, g_soundBuzzer);
    AdviseUpgrade(board, type);
    return false;
}
void GoOnWithLesson(Board* board, PlantKind type) {
    const bool sunflower = type == PlantKind::Sunflower;
    switch (board->lesson) {
    case Lesson::TakePacket: return Tutorial_SetState(board, Lesson::PlantIt);
    case Lesson::Flowers: return Tutorial_SetState(board, sunflower ? Lesson::FlowersTaken : Lesson::FlowersMore);
    case Lesson::MoreFlowers: return Tutorial_SetState(board, sunflower ? Lesson::MoreTaken : Lesson::MorePlanted);
    case Lesson::PlantGraveBuster: case Lesson::MoreGraves: return Tutorial_SetState(board, Lesson::GravesDone);
    default: return;
    }
}
}  // namespace

void SeedPacket_Click(Packet* packet) {
    const App& app = *packet->app;
    Board* board = packet->board;
    if (app.state != AppState::Playing || packet->type == PlantKind::None) return;
    if (app.board && app.mode == Mode::SlotMachine) {  // these are only looked at: the lever is meant
        if (board->message->timeLeft == 0) Say(board, 9, 0x6EC750);
        int& pulls = board->challenge->pulls;
        if (pulls >= 2) pulls = 2;
        return;
    }
    if (!MayBeTaken(packet)) return;
    for (int which : {4, 32, 33, 34, 36, 35, 37, 38, 39}) Board_ClearAdvice(which, board);
    if (IsMatchThree(app.mode)) return Beghouled_ClickUpgrade(board->challenge, packet);
    if (app.mode == Mode::Aquarium) return Zombiquarium_ClickPacket(board->challenge, packet);
    Hand& hand = *board->hand;
    hand.type = packet->type;
    hand.copied = packet->copied;
    hand.holds = Holds::Packet;
    hand.slot = packet->slot;
    PlaySample(packet->app, g_soundPacketTaken);
    GoOnWithLesson(board, packet->type);
    packet->ready = packet->waiting = false;
    packet->waited = packet->wait = 0;
}
REPLACE_VOID(0x496C30, 4, SeedPacket_Click, s0)

namespace {
// What every thing on the board begins with; new ones take it from the application of the moment.
template <class T> void BeginRecord(T& record, int width, int height) {
    record.app = g_newRecordsApp;
    record.board = g_newRecordsApp->board;
    record.place = {0, 0, width, height};
    record.visible = true;
    record.row = -1;
    record.drawOrder = 400000;
}
}  // namespace

Bank* SeedBank_Construct(Bank* bank) {
    for (Packet& p : bank->packets) {
        BeginRecord(p, 50, 70);
        p.waited = p.wait = p.beltWay = p.turning = p.used = 0;
        p.slot = -1;
        p.type = p.copied = p.next = PlantKind::None;
        p.turned = 0;
        p.ready = true;
        p.waiting = false;
    }
    const int width = Image_GetWidth(g_pictureBank);
    BeginRecord(*bank, width, Image_GetHeight(g_pictureBank));
    bank->count = bank->beltTime = 0;
    bank->brightness = 255;
    return bank;
}
REPLACE(0x4976A0, 0, SeedBank_Construct, esi)
}  // namespace pvzre
