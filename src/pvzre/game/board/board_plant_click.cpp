// A click with a plant in the hand (re/playing.md).
#include <initializer_list>

#include "game/board/board_advise.h"
#include "game/board/board_walk.h"

namespace pvzre {
bool Board_IsWater(Board* board, int column, int row);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
int Board_PlantingColumn(Board* board, PlantKind type, int x, int y);
int Board_RowUnderTool(Board* board, PlantKind type, int x, int y);
PlantKind Board_PointerSeed(Board* board);
void Board_DropPacketBack(Board* board);
void Board_ClearAdvice(int which, Board* board);
void Board_PlantsAt(PlantsOn* found, Board* board, int column, int row);
Plant* Board_AddPlantWithEffects(Board* board, int column, int row, PlantKind type, PlantKind copied);
bool Board_HasBelt(Board* board);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
bool Board_SpendSun(Board* board, int cost);
int Board_CountSunPlants(Board* board);
bool SeedPacket_CanBeTaken(Packet* packet);
void SeedPacket_WasPlanted(Packet* packet);
void Coin_Remove(Coin* coin);

namespace {
constexpr int kSoundNo = 9, kStyleHint = 7;
bool IsNut(PlantKind type) { return type == PlantKind::WallNut || type == PlantKind::TallNut; }
PlantsOn OnSquare(Board* board, int column, int row) {
    PlantsOn on;
    Board_PlantsAt(&on, board, column, row);
    return on;
}

// On a square of a picture made of plants only the right one can stand.
void AdvisePicture(Board* board, int column, int row) {
    Text name, pattern, text;
    Plant_Name(&name, Challenge_ArtPlant(board->challenge, row, column), PlantKind::None);
    String_FromC(&pattern, reinterpret_cast<const char*>(0x6EC420));
    Text_ReplaceName(&text, &pattern, reinterpret_cast<const char*>(0x6EC418), &name);
    String_Free(&pattern);
    if (!board->adviceShown[10]) Board_ShowAdviceOnce(10, board, kStyleHint, &text);
    String_Free(&text);
    String_Free(&name);
}

// Why it can not stand there; the reasons are those of Board_CanPlantAt.
void AdviseWhyNot(Board* board, int why, PlantKind type, int column, int row) {
    const auto hint = [&](int which, std::uint32_t key) { AdviseOnce(board, which, kStyleHint, key); };
    switch (why) {
    case 2: return hint(5, 0x6EC280);
    case 3:
        if (type == PlantKind::LilyPad) hint(6, 0x6EC2A0);
        else if (type == PlantKind::TangleKelp) hint(7, 0x6EC2BC);
        else if (type == PlantKind::SeaShroom) hint(8, 0x6EC2DC);
        return;
    case 4: return hint(9, 0x6EC2F8);
    case 5: return hint(11, IsFirstAdventure(*board->app) && board->level == 41 ? 0x6EC438 : 0x6EC454);
    case 6: return AdvisePicture(board, column, row);
    case 7: return hint(23, 0x6EC318);
    case 8:
        switch (type) {
        case PlantKind::GatlingPea: return hint(24, 0x6EC334);
        case PlantKind::WinterMelon: return hint(25, 0x6EC350);
        case PlantKind::TwinSunflower: return hint(26, 0x6EC36C);
        case PlantKind::Spikerock: return hint(27, 0x6EC388);
        case PlantKind::CobCannon: return hint(28, 0x6EC3A4);
        case PlantKind::GoldMagnet: return hint(29, 0x6EC3C0);
        case PlantKind::GloomShroom: return hint(30, 0x6EC3E0);
        case PlantKind::Cattail: return hint(31, 0x6EC3FC);
        default: return;
        }
    case 9: return hint(12, 0x6EC470);
    case 10: return Board_IsWater(board, column, row) ? hint(14, 0x6EC48C) : hint(13, 0x6EC4A8);
    case 11:
        if (board->app->mode == Mode::Garden && board->app->garden->shown == 3) return Say(board, 9, 0x6EC4C8);
        return type == PlantKind::PotatoMine ? hint(14, 0x6EC48C) : hint(15, 0x6EC4E4);
    case 12: return hint(16, 0x6EC500);
    case 13: return hint(61, 0x6EC520);
    default: return;
    }
}

struct Sleeper { bool awake; int wakeTime; };  // how the plant below the new one was: it hands that on
// The new plant takes the place of what it upgrades or repairs.
Sleeper MakeRoom(Board* board, int column, int row, PlantKind type) {
    Sleeper before = {false, 0};
    Plant* plant = OnSquare(board, column, row).plant;
    if (plant && Plant_IsUpgradeOver(plant, type)) {
        if (type == PlantKind::GloomShroom) {
            if (!plant->asleep) before.awake = true;
            else before.wakeTime = plant->wakeTime;
        }
        Plant_Remove(plant);
    }
    if (IsNut(type) && plant && plant->type == type) Plant_Remove(plant);
    if (type == PlantKind::Pumpkin) {
        Plant* around = OnSquare(board, column, row).around;
        if (around && around->type == PlantKind::Pumpkin) Plant_Remove(around);
    } else if (type == PlantKind::CobCannon) {
        if (Plant* second = OnSquare(board, column + 1, row).plant) Plant_Remove(second);
    } else if (type == PlantKind::Cattail) {
        const PlantsOn on = OnSquare(board, column, row);
        if (on.under) Plant_Remove(on.under);
        if (on.plant) Plant_Remove(on.plant);
    }
    return before;
}

void PutDown(Board* board, int column, int row, int x, int y, const Sleeper& before) {
    Hand& hand = *board->hand;
    if (hand.holds == Holds::GardenPlant) ZenGarden_MovePlant(board->app->garden, &board->plants.block[hand.gardenPlant & 0xFFFF], column, row);
    else if (hand.holds == Holds::BarrowPlant) ZenGarden_PlacePottedPlant(board->app->garden, x, y);
    else if (hand.holds == Holds::LyingPacket) {
        Board_AddPlantWithEffects(board, column, row, hand.type, hand.copied);
        Coin* coin = &board->coins.block[hand.coin & 0xFFFF];
        hand.coin = 0;
        Coin_Remove(coin);
    } else if (hand.holds == Holds::Packet) {
        Plant* plant = Board_AddPlantWithEffects(board, column, row, hand.type, hand.copied);
        if (before.awake) Plant_SetAsleep(plant, false);
        plant->wakeTime = before.wakeTime;
        SeedPacket_WasPlanted(&board->bank->packets[hand.slot]);
    }
}

// The mode where a whole column is planted at once.
void FillColumn(Board* board, int column, int rowDone, PlantKind type) {
    for (int row = 0; row < 6; ++row) {
        if (row == rowDone || Board_CanPlantAt(board, column, row, type) != 0) continue;
        if (IsNut(type)) {
            Plant* plant = OnSquare(board, column, row).plant;
            if (plant && plant->type == type) Plant_Remove(plant);
        }
        if (type == PlantKind::Pumpkin) {
            Plant* around = OnSquare(board, column, row).around;
            if (around && around->type == PlantKind::Pumpkin) Plant_Remove(around);
        }
        Board_AddPlantWithEffects(board, column, row, board->hand->type, board->hand->copied);
    }
}

void GoOnWithLesson(Board* board, PlantKind type) {
    Packet* sunflowers = &board->bank->packets[1];
    if (board->lesson == Lesson::PlantIt) Tutorial_SetState(board, board->plants.live >= 2 ? Lesson::SecondStands : Lesson::FirstStands);
    if (board->lesson == Lesson::FlowersTaken) {
        const int suns = Board_CountSunPlants(board);
        const bool second = type == PlantKind::Sunflower && suns == 2;
        if (second) Say(board, 3, 0x6EC540);
        if (!second && suns >= 3) Tutorial_SetState(board, Lesson::FlowersDone);
        else Tutorial_SetState(board, SeedPacket_CanBeTaken(sunflowers) ? Lesson::Flowers : Lesson::FlowersMore);
    }
    if (board->lesson != Lesson::MoreTaken) return;
    if (Board_CountSunPlants(board) >= 3) {
        Tutorial_SetState(board, Lesson::MoreDone);
        AdviseOnce(board, 60, 4, 0x6EC55C);
        board->lessonTime = -1;
    } else Tutorial_SetState(board, SeedPacket_CanBeTaken(sunflowers) ? Lesson::MoreFlowers : Lesson::MorePlanted);
}
}  // namespace

void Board_ClickWithPlant(Board* board, int x, int y, int button) {
    App* app = board->app;
    const auto dropBack = [&] {
        Board_DropPacketBack(board);
        PlayGroup(*app, kSoundNo);
    };
    if (button < 0) return dropBack();
    if (IsZombiePuzzle(*app)) return IZombie_ClickWithZombie(board->challenge, x, y, button);
    const PlantKind type = Board_PointerSeed(board);
    const int column = Board_PlantingColumn(board, type, x, y), row = Board_RowUnderTool(board, type, x, y);
    if (column < 0 || column > 8 || row < 0 || row > 5) return dropBack();
    if (const int why = Board_CanPlantAt(board, column, row, type)) {
        AdviseWhyNot(board, why, type, column, row);
        if (board->hand->holds == Holds::GardenPlant || IsHammerLevel(*app)) dropBack();
        return;
    }
    for (int which : {61, 14, 16, 15, 13, 12, 11, 10, 31, 29, 30, 28, 26, 27, 25, 24, 23, 5, 6, 7, 8, 9, 63}) Board_ClearAdvice(which, board);
    const Hand& hand = *board->hand;
    if (!app->freePlanting && hand.holds == Holds::Packet && !Board_HasBelt(board)) {
        if (!Board_SpendSun(board, Board_PlantCostNow(board, hand.type, hand.copied))) return;
    }
    const Sleeper before = MakeRoom(board, column, row, type);
    PutDown(board, column, row, x, y, before);
    if (app->mode == Mode::Columns) FillColumn(board, column, row, type);
    GoOnWithLesson(board, type);
    if (IsNutLevel(*app)) PlaySample(app, g_soundBowling);
    Board_ClearPointer(board);
}
REPLACE_VOID(0x413250, 12, Board_ClickWithPlant, s0, s1, s2, ecx)
}  // namespace pvzre
