// The shop: what lies under the pointer, and buying it (re/shop.md, re/garden.md).
#include "framework/widgets/widget_records.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/intro/intro_shared.h"
#include "game/object_calls.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
void CrazyDave_Say(App* app, int line);
void CrazyDave_StopTalking(App* app);
void SeedBank_Refresh(Bank* bank);
void SeedChooser_SlotsChanged(SeedChooser* chooser);
bool Store_HiddenInTrial(StoreScreen* store, int item);
bool Store_ItemComingSoon(StoreScreen* store, int item);
bool Store_ItemNotOffered(StoreScreen* store, int item);
int Store_ItemOnPage(StoreScreen* store, int place);
int Store_ItemPrice(int item);
bool Store_ItemSoldOut(StoreScreen* store, int item);
void ZenGarden_PlacePot(Garden* garden, PottedPlant* plant);
bool Achievements_Unlock(const int* which, App* app, const bool* show);
void PottedPlant_New(PottedPlant* pot, PlantKind type);

namespace {
enum Item { kNothing = -1, kLastUpgrade = 8 };
enum Button_ { kOkOnly = 4, kYesNo = 1 };
constexpr int kYes = 1000, kNone = 1000, kMostMoney = 99999, kShakes = 120, kThingWidth = 50, kThingHeight = 87, kPlaces = 8, kDaveListens = 100, kAllUpgrades = 6;

// A window with a question, not yet shown.
void* Ask(App* app, int number, const char* heading, const Text* words, const char* foot, int buttons) {
    const OwnText last(foot), first(heading);
    return CallVirtual<void*>(app, kAppAsk, number, 1, static_cast<const Text*>(&first), words, static_cast<const Text*>(&last), buttons);
}
void* Ask(App* app, int number, const char* heading, const char* words, const char* foot, int buttons) {
    const OwnText last(foot), middle(words), first(heading);
    return CallVirtual<void*>(app, kAppAsk, number, 1, static_cast<const Text*>(&first), static_cast<const Text*>(&middle), static_cast<const Text*>(&last), buttons);
}
void NameButtons(void* dialog) {
    const auto name = [&](ButtonWidget* button, const char* words) {
        MadeText translated;
        String_AssignPart(&button->label, Text_Translate(&translated, words), 0, -1);
    };
    name(static_cast<BaseDialog*>(dialog)->left, g_textYes);
    name(static_cast<BaseDialog*>(dialog)->right, g_textNo);
}
// The shop stands still until it is answered.
int Answer(StoreScreen* store, void* dialog) {
    store->halted = true;
    const int answer = CallVirtual<int>(dialog, kDialogWait, 1);
    store->halted = false;
    return answer;
}
void Pay(Player* player, int price) {
    player->money -= price;
    if (player->money > kMostMoney) player->money = kMostMoney;
    else if (player->money < 0) player->money = 0;
}
void DaveComments(StoreScreen* store, int line, int time) {
    CrazyDave_Say(store->app, line);
    store->lineTime = time;
    store->lineWaits = false;
}

void BuySlot(StoreScreen* store) {
    App* const app = store->app;
    ++app->player->bought[wares::kSlot];
    MadeText words;
    {
        MadeText pattern;
        Text_Translate(&pattern, g_textSlotsNow);
        Text_Format(&words, Letters(&pattern), app->player->bought[wares::kSlot] + 6);
    }
    Answer(store, Ask(app, 26, g_headingSlotsNow, &words, g_askOk, kOkOnly));
    if (app->board) SeedBank_Refresh(app->board->bank);
}
void BuyTree(StoreScreen* store) {
    App* const app = store->app;
    app->player->bought[wares::kTree] = 1;
    app->player->best[static_cast<int>(Mode::Tree)] = 1;
    void* const dialog = Ask(app, 46, g_headingVisitTree, g_askVisitTree, g_textNothing, kYesNo);
    NameButtons(dialog);
    if (Answer(store, dialog) != kYes) return;
    store->toTree = true;
    store->result = kYes;
}
// The one shown goes into the garden, and another one is shown.
void BuyMarigold(StoreScreen* store, int item) {
    App* const app = store->app;
    ZenGarden_PlacePot(app->garden, &store->marigold);
    PottedPlant_New(&store->marigold, PlantKind::Marigold);
    store->marigold.colours = RandomBelow(11) + 2;
    app->player->bought[item] = Date_DaysSince2000();
}
void AddCounted(int& number, int more) {
    if (number < kNone) number = kNone;  // none, but known
    number += more;
}
bool HasAllUpgrades(App* app) {
    bool all = true;
    for (int plant = static_cast<int>(PlantKind::GatlingPea); plant <= static_cast<int>(PlantKind::Imitater); ++plant)
        if (!(plant == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(plant)))) all = false;
    return all;
}

int LineAbout(const StoreScreen* store, int item) {
    static constexpr int kLines[] = {2000, 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2010, 2010, 2019, 2020, 2022, 2021, 2023, 2032, 2024, 2025, 0, 2026, 2027, 2028, 2029, -1, 2030, 2031, 2033, 2034};
    if (item < 0 || item > 30) return -1;
    if (item != wares::kSlot) return kLines[item];
    const int have = store->app->player->bought[wares::kSlot];
    return have >= 0 && have <= 2 ? 2011 + have : 2014;
}
}  // namespace

void Store_BuyItem(StoreScreen* store, int item) {
    App* const app = store->app;
    Player* const player = app->player;
    App_SetCursor(app, 0);
    store->lineTime = 0;
    CrazyDave_StopTalking(app);
    if (player->money < Store_ItemPrice(item)) {
        Answer(store, Ask(app, 25, g_headingTooDear, g_askTooDear, g_askOk, kOkOnly));
        return;
    }
    void* const question = Ask(app, 46, g_headingBuy, g_askBuy, g_textNothing, kYesNo);
    NameButtons(question);
    if (Answer(store, question) != kYes) return;
    Pay(player, Store_ItemPrice(item));

    int* const bought = player->bought;
    switch (item) {
        case wares::kSlot: BuySlot(store); break;
        case wares::kLawnMower: ++bought[wares::kLawnMower]; break;
        case wares::kRake: bought[wares::kRake] = 3; break;  // for so many levels
        case wares::kSnail: bought[wares::kSnail] = Library_Seconds(nullptr); break;
        case wares::kTreeFood: AddCounted(bought[wares::kTreeFood], 1); break;
        case wares::kTree: BuyTree(store); break;
        case wares::kFertilizer:
        case wares::kBugSpray: AddCounted(bought[item], 5); break;
        default:
            if (item >= wares::kFirstMarigold && item <= wares::kLastMarigold) BuyMarigold(store, item);
            else bought[item] = 1;
            if (item == wares::kRepairKit) DaveComments(store, 3400, 800);
    }
    if (app->seedChooser) SeedChooser_SlotsChanged(app->seedChooser);
    if (item >= 0 && item <= kLastUpgrade && HasAllUpgrades(app)) {
        const int which = kAllUpgrades;
        const bool show = true;
        Achievements_Unlock(&which, app, &show);
        DaveComments(store, 4000, 150);
        store->goesOn = true;
    }
    if (app->player) Player_Save(app->player);
}
REPLACE_VOID(0x49B2C0, 8, Store_BuyItem, s0, s1)

// He talks about the thing under the pointer; a hand where a click does something.
void Store_PointerOver(StoreScreen* store) {
    store->pointed = kNothing;
    if (store->time < kShakes || store->lineWaits || store->goesOn || store->shaking > 0 || store->halted) return;
    App* const app = store->app;
    const int x = app->windows->mouseX - store->place.x, y = app->windows->mouseY - store->place.y;
    bool canBuy = false;
    for (int place = 0; place < kPlaces; ++place) {
        const int item = Store_ItemOnPage(store, place);
        if (item == kNothing || Store_ItemNotOffered(store, item)) continue;
        const bool upper = place < 4;
        const int left = 76 + 74 * place + (upper ? 346 : 0), top = upper ? 206 : 310;
        if (x < left || x >= left + kThingWidth || y < top || y >= top + kThingHeight) continue;
        store->pointed = item;
        const int line = LineAbout(store, item);
        if (app->neighbourLine != line) {
            CrazyDave_Say(app, line);
            store->lineWaits = false;
        }
        store->lineTime = kDaveListens;
        canBuy = Store_HiddenInTrial(store, item) || !(Store_ItemSoldOut(store, item) || Store_ItemNotOffered(store, item) || Store_ItemComingSoon(store, item));
        break;
    }
    const auto over = [](const Widget* button) { return button->mouseOver; };
    App_SetCursor(app, over(store->back) || over(store->pageBefore) || over(store->pageAfter) || canBuy);
}
REPLACE_VOID(0x49A650, 4, Store_PointerOver, s0)
}  // namespace pvzre
