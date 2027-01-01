// A plant of the garden is sold: the neighbour asks first (re/garden_life.md).
#include "layout.h"
#include <cstring>

#include "game/garden/garden_shared.h"

namespace pvzre {
int ZenGarden_PlantPrice(Garden* garden, Plant* plant);
void ZenGarden_RemovePlant(Garden* garden, Plant* plant);

namespace {
struct Question {
    char unknown0[0x40];
    int x;                                    // 0x40
    int y;                                    // 0x44
};
static_assert(In32Bits(sizeof(Question) == 0x48));
constexpr int kYes = 1000;

void Take(Text* text, Text* made) {
    constexpr int kAll = -1;
    String_AssignPart(text, made, 0, kAll);
    String_Free(made);
}
const char* LettersOf(const Text& text) { return text.capacity >= 16 ? *reinterpret_cast<const char* const*>(text.inside) : text.inside; }
// Puts a value where the text has a name in braces for it.
void Fill(Text* text, const char* place, Text* value) {
    Text filled;
    Text_ReplaceName(&filled, text, place, value);
    Take(text, &filled);
}
bool AskWhetherToSell(Garden* garden, Text* title, Text* question) {
    constexpr int kAsk = 0x120, kWaitForResult = 0x12C, kSellDialog = 0x2F, kYesAndNo = 1, kMoneyShownFor = 1000;
    Question* dialog;
    {
        NamedText nothing(names::emptyText);
        dialog = CallVirtual<Question*>(garden->app, kAsk, kSellDialog, 1, title, question, &nothing, kYesAndNo);
    }
    dialog->x += 120;
    dialog->y += 60;
    garden->board->moneyShown = kMoneyShownFor;
    const bool yes = CallVirtual<int>(dialog, kWaitForResult, 1) == kYes;
    CrazyDave_Leave(garden->app);
    return yes;
}
// The plant on the square is gone and paid for.
void Sell(Garden* garden, int column, int row, int price, const Plant& offered) {
    constexpr int kSoundSold = 8, kMostMoney = 99999;
    Plant* there = TopPlantOrNone(garden->board, column, row);
    if (!there) return;
    Player& player = *garden->app->player;
    const int money = player.money + price;
    player.money = money > kMostMoney ? kMostMoney : money < 0 ? 0 : money;
    garden->board->coinsCollected += price;
    PottedPlant* pot = &PotOf(garden, there);
    const int behind = garden->app->player->potCount - offered.pot - 1;
    if (behind > 0) {  // the others move up
        std::memmove(pot, pot + 1, behind * sizeof(PottedPlant));
        for (Plant& p : Each<Plant>(garden->board)) if (p.pot > there->pot) --p.pot;
    }
    --garden->app->player->potCount;
    PlaySound(garden->app, kSoundSold);
    ZenGarden_RemovePlant(garden, there);
}
// The neighbour says what is paid for the plant, and the player may take it.
void Offer(Garden* garden, const Plant& plant, int price, Text* title, Text* question) {
    constexpr int kLine = 1700, kStays = 3;
    App* app = garden->app;
    Text said;
    CrazyDave_StartLine(app, &said, kLine);
    {
        Text number;
        String_WithThousands(&number, price * 10);
        {
            NamedText letters(LettersOf(number));
            Fill(&said, names::placeOfPrice, &letters);
        }
        String_Free(&number);
    }
    NamedText name(names::emptyText);
    Text made;
    if (plant.type == PlantKind::Sprout && PotOf(garden, &plant).type == PlantKind::Marigold) Text_Translate(&made, names::marigoldSprout);
    else Plant_Name(&made, plant.type, plant.copied);
    Take(&name, &made);
    Fill(&said, names::placeOfPlant, &name);
    CrazyDave_UpdateTalk(app, &said);
    Reanim_PlayAndStart(&AnimationOf(app, app->neighbourAnimation), names::partDaveTalks, kStays, 20, 12);
    const int column = plant.column, row = plant.row;
    if (AskWhetherToSell(garden, title, question)) Sell(garden, column, row, price, plant);
    String_Free(&name);
    String_Free(&said);
}
}  // namespace

void ZenGarden_SellPlant(Garden* garden, Plant* plant) {
    Board_ClearPointer(garden->board);
    Text title, question;
    Text_Translate(&title, names::sellTitle);
    Text_Translate(&question, names::sellQuestion);
    const int price = ZenGarden_PlantPrice(garden, plant);
    if (garden->app->neighbour == 0) CrazyDave_Enter(garden->app);
    Offer(garden, *plant, price, &title, &question);
    String_Free(&question);
    String_Free(&title);
}
REPLACE_VOID(0x52C1D0, 8, ZenGarden_SellPlant, s0, s1)
}  // namespace pvzre
