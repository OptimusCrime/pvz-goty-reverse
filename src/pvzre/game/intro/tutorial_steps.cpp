// The lessons of the first levels, step by step (re/tutorial.md). The numbers of the texts are the addresses of their names in the original.
#include "game/board/board_advise.h"
#include "game/board/board_walk.h"

namespace pvzre {
void Board_ClearAdvice(int which, Board* board);
int Board_CountPlants(Board* board, PlantKind type);
Rect* Board_HasShovel(Board* board, Rect* place);
void Board_StopTutorialArrow(Board* board);
bool SeedPacket_CanBeTaken(Packet* packet);
void Tutorial_ShowArrow(Board* board, int x, int y);

namespace {
enum Style { kShort = 1, kStays = 2, kReminder = 3, kReminderLater = 4, kStaysLater = 5, kStaysAbove = 8, kSlots = 16 };
constexpr int kAdviceSlots = 40, kAdviceFlowers = 60, kReminderAfter = 500, kFewFlowers = 3, kLineAfterDigging = 2410;

void PointAtPacket(Board* board, int slot) {
    const Bank& bank = *board->bank;
    Tutorial_ShowArrow(board, bank.packets[slot].place.x + bank.place.x, bank.packets[slot].place.y + bank.place.y);
}
void NextWaveIn(Board* board, int time) { board->nextWaveIn = board->waveWait = time; }
}  // namespace

void Tutorial_SetState(Board* board, Lesson state) {
    switch (state) {
        case Lesson::TakePacket:
            if (board->plants.live == 0) {
                PointAtPacket(board, 0);
                Say(board, kStays, 0x6EC6D0);
            } else {
                Say(board, kStays, 0x6EC6EC);
                board->lessonTime = 400;
            }
            break;
        case Lesson::PlantIt:
            board->lessonTime = -1;
            Board_StopTutorialArrow(board);
            if (board->plants.live == 0) Say(board, kStays, 0x6EC700);
            else Board_ClearAdvice(-1, board);
            break;
        case Lesson::FirstStands:
            Say(board, kShort, 0x6EC718);
            board->sunIn = 200;
            break;
        case Lesson::SecondStands:
            Say(board, kShort, 0x6EC734);
            NextWaveIn(board, 100);
            break;
        case Lesson::Flowers:
        case Lesson::MoreFlowers: PointAtPacket(board, 1); break;
        case Lesson::FlowersTaken:
        case Lesson::FlowersMore:
        case Lesson::MoreTaken:
        case Lesson::MorePlanted: Board_StopTutorialArrow(board); break;
        case Lesson::FlowersDone:
            if (board->wavesStarted == 0) NextWaveIn(board, 1000);
            break;
        case Lesson::SlotsStart: AdviseOnce(board, kAdviceSlots, kSlots, 0x6EC750); break;
        case Lesson::SlotsPulled: Board_ClearAdvice(kAdviceSlots, board); break;
        case Lesson::TakeShovel: {
            Say(board, kStaysAbove, 0x6EC76C);
            Rect shovel;
            Board_HasShovel(board, &shovel);
            Tutorial_ShowArrow(board, shovel.x + shovel.width / 2 - 25, shovel.y + shovel.height - 65);
            break;
        }
        case Lesson::ShovelTaken:
            Say(board, kStaysAbove, 0x6EC784);
            Board_StopTutorialArrow(board);
            break;
        case Lesson::DigOn: Say(board, kStaysAbove, 0x6EC79C); break;
        case Lesson::AllDug:  // the neighbour goes on
            Board_ClearAdvice(-1, board);
            board->intro->time = 1500;
            board->intro->talk = kLineAfterDigging;
            break;
        default: break;
    }
    board->lesson = state;
}
REPLACE_VOID(0x418160, 8, Tutorial_SetState, s0, s1)

void Tutorial_Update(Board* board) {
    if (board->lessonTime > 0) --board->lessonTime;
    if (board->lesson == Lesson::TakePacket && board->lessonTime == 0) {
        Say(board, kStays, 0x6EC660);
        PointAtPacket(board, 0);
        board->lessonTime = -1;
    }
    if (IsOneOf(board->lesson, Lesson::Flowers, Lesson::FlowersTaken, Lesson::FlowersMore)) {
        if (board->lessonTime == 0) {
            Say(board, kReminder, 0x6EC67C);
            board->lessonTime = -1;
        } else if (board->nextWaveIn == 750 && board->wavesStarted == 0) Say(board, kReminder, 0x6EC698);
    }
    if (IsOneOf(board->lesson, Lesson::MoreFlowers, Lesson::MoreTaken, Lesson::MorePlanted) && board->lessonTime == 0) {
        AdviseOnce(board, kAdviceFlowers, kReminderLater, 0x6EC55C);
        board->lessonTime = -1;
    }
    // Too few flowers a few levels later.
    if (!IsFirstAdventure(*board->app) || !IsOneOf(board->level, 3, 4, 6, 7) || board->lesson != Lesson::None || board->wavesStarted < 5 || g_moreFlowersAsked) return;
    if (!SeedPacket_CanBeTaken(&board->bank->packets[1]) || Board_CountPlants(board, PlantKind::Sunflower) >= kFewFlowers) return;
    Say(board, kStaysLater, 0x6EC6B4);
    g_moreFlowersAsked = true;
    Tutorial_SetState(board, Lesson::MoreFlowers);
    board->lessonTime = kReminderAfter;
}
REPLACE_VOID(0x4179D0, 4, Tutorial_Update, s0)
}  // namespace pvzre
