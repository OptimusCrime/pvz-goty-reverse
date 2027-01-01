// The neighbour's shop: what is offered where, for how much, and how he talks (re/shop.md).
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_AdventureDone(App* app);
void CrazyDave_Enter(App* app);
void CrazyDave_Free(App* app);
bool CrazyDave_NextLine(App* app);
void CrazyDave_Say(App* app, int line);
void CrazyDave_StopTalking(App* app);
void Music_Play(Music* music, int tune, int place, int drumPlace);
void CrazyDave_Update(App* app);
void Music_Stop(Music* music);
bool Sound_IsPlaying(SoundVoices* sounds, int kind);

namespace {
// What is for sale, by the shop's numbers; 0 to 8 are the plants from the first upgrade on.
enum Item { kNothing = -1, kGatling = 0, kTwin = 1, kGloom = 2, kCattail = 3, kWinter = 4, kGold = 5, kSpikes = 6, kCob = 7, kImitater = 8 };
constexpr int kPages = 4, kPageTurn = 50, kLidMoves = 150, kPrevious = 101, kNext = 102, kBack = 100, kCounted = 1000;
bool Reached(const App* app, int level) { return HasFinished(app->player) || app->player->level >= level; }
bool SellsAll(const StoreScreen* store) { return store->everything || (!App_IsTrial(store->app) && Reached(store->app, 42)); }
void Enable(void* button, bool on) {
    Show(button, on);
    CallVirtual(button, &WidgetTable::SetDisabled, !on);
}
void EnableArrows(StoreScreen* store, bool on) {
    Enable(store->pageAfter, on);
    Enable(store->pageBefore, on);
}
void AddMoney(Player* player, int tens) {
    player->money += tens;
    if (player->money > 99999) player->money = 99999;
    else if (player->money < 0) player->money = 0;
}
void MoveLid(StoreScreen* store) {
    store->shaking = kLidMoves;
    store->open = true;
    PlaySample(store->app, g_soundLidOpens);
}
template <class Do> void EachCoin(StoreScreen* store, Do act) {
    for (Coin* coin = store->coins.block; coin < store->coins.block + store->coins.used; ++coin) if (coin->id >> 16 && !coin->gone) act(coin);
}
}  // namespace

// The place on a page to the thing sold there.
int Store_ItemOnPage(StoreScreen* store, int place) {
    static constexpr int kThings[kPages][8] = {
        {wares::kSlot, wares::kPoolCleaner, wares::kRake, wares::kRoofCleaner, kGatling, kTwin, kGloom, kCattail},
        {kSpikes, kGold, kWinter, kCob, kImitater, wares::kRepairKit, kNothing, kNothing},
        {wares::kFirstMarigold, 11, wares::kLastMarigold, 13, wares::kFertilizer, wares::kBugSpray, 16, 17},
        {wares::kMushroomGarden, wares::kAquarium, wares::kWheelbarrow, wares::kSnail, wares::kTree, wares::kTreeFood, kNothing, kNothing}};
    if (store->page < 0 || store->page >= kPages) return place;
    if (place < 0 || place > 7) return kNothing;
    if (store->page == 0 && place == 6 && App_IsTrial(store->app)) return 30;
    return kThings[store->page][place];
}
REPLACE(0x4992D0, 0, Store_ItemOnPage, edx, eax)

bool Store_HiddenInTrial(StoreScreen* store, int item) { return App_IsTrial(store->app) && (item == wares::kSlot ? store->app->player->bought[wares::kSlot] >= 2 : item == kTwin); }
REPLACE(0x499440, 0, Store_HiddenInTrial, edi, ebx)

// Shown, but only with the words that it will come.
bool Store_ItemComingSoon(StoreScreen* store, int item) {
    const Player* const player = store->app->player;
    if (Store_HiddenInTrial(store, item)) return true;
    if (item == wares::kWheelbarrow) return player->bought[wares::kMushroomGarden] == 0 && player->bought[wares::kAquarium] == 0;
    if (item >= wares::kFirstMarigold && item <= wares::kLastMarigold) return !HasFinished(player);
    return item == wares::kTreeFood && (player->bought[wares::kTree] == 0 || player->bought[wares::kTreeFood] < kCounted);
}
REPLACE(0x4994A0, 0, Store_ItemComingSoon, ecx, eax)

bool Store_ItemSoldOut(StoreScreen* store, int item) {
    const App* const app = store->app;
    const int* const bought = app->player->bought;
    switch (item) {
        case kNothing: return false;
        case wares::kSlot: return bought[wares::kSlot] >= 4;
        case wares::kFertilizer: case wares::kBugSpray: return bought[item] - kCounted > 15;
        case wares::kTreeFood: return bought[wares::kTreeFood] - kCounted >= 10;
        case wares::kLawnMower: return bought[wares::kLawnMower] >= 2;
        case wares::kFirstMarigold: case 11: case wares::kLastMarigold: {  // one a day
            const int today = Date_DaysSince2000();
            return ZenGarden_IsFull(app->garden, true) || bought[item] == today;
        }
        default: return bought[item] != 0;
    }
}
REPLACE(0x499530, 0, Store_ItemSoldOut, ebx, edi)

// Not on the shelf at all.
bool Store_ItemNotOffered(StoreScreen* store, int item) {
    if (store->everything) return false;
    App* const app = store->app;
    switch (item) {
        case wares::kRoofCleaner: return App_IsTrial(app) || !Reached(app, 42);
        case kGloom: case kCattail: return App_IsTrial(app) || !Reached(app, 35);
        case kSpikes: case kGold: return !Reached(app, 41);
        case kWinter: case kCob: case kImitater: case wares::kRepairKit: return !HasFinished(app->player);
        default: return false;
    }
}
REPLACE(0x499630, 0, Store_ItemNotOffered, ecx, eax)

// In tens. The original leaves what was in the register for the numbers without a price.
int Store_ItemPrice(int item) {
    static constexpr int kPrices[30] = {500, 500, 750, 1000, 1000, 300, 750, 2000, 3000, 0, 250, 250, 250, 1000, 75, 100, 1500, 100, 3000, 20, 300, 0, 100, 300, 20, 3000, 0, 1000, 250, 200};
    if (item == wares::kLawnMower) return g_newRecordsApp->player->bought[wares::kLawnMower] == 0 ? 200 : 500;
    if (item == wares::kSlot) return PriceOfNextSlot();
    if (item < 0 || item > 29 || item == 26) return static_cast<int>(reinterpret_cast<std::uintptr_t>(g_newRecordsApp));
    return kPrices[item];
}
REPLACE(0x49B1A0, 0, Store_ItemPrice, ecx)

bool Store_PageShown(StoreScreen* store, int page) {
    if (App_IsTrial(store->app)) return page == 0;
    if (HasFinished(store->app->player)) return true;
    const auto level = [&] { return store->app->player->level; };  // asked for two pages only
    return page == 1 ? level() >= 42 : page == 2 ? level() >= 45 : page != 3;
}
REPLACE(0x49AFD0, 0, Store_PageShown, edi, ebx)

void Store_DaveSays(StoreScreen* store, int line, int time, bool waits) {
    CrazyDave_Say(store->app, line);
    store->lineTime = time;
    store->lineWaits = waits;
}
REPLACE_VOID(0x49A620, 8, Store_DaveSays, edi, eax, s0, s1)

// The arrows only when there is more than one page.
void Store_EnableButtons(StoreScreen* store, bool on) {
    if (!on || SellsAll(store)) EnableArrows(store, on);
    Enable(store->back, on);
}
REPLACE_VOID(0x49C020, 0, Store_EnableButtons, esi, ebx)

void Store_DaveArrives(StoreScreen* store) {
    const auto load = [](int kind) { if (kind != -1) Reanim_EnsureLoaded(kind, 1); };
    const auto loadPlant = [&](PlantKind plant) { load(g_plantRows[static_cast<int>(plant)].animation); };
    load(0x5F);
    load(0x6A);
    CrazyDave_Enter(store->app);
    loadPlant(PlantKind::GatlingPea);
    loadPlant(PlantKind::TwinSunflower);
    if (!HasFinished(store->app->player)) return;
    loadPlant(PlantKind::TwinSunflower);
    loadPlant(PlantKind::GloomShroom);
    load(0x44);
    for (const PlantKind plant : {PlantKind::Cattail, PlantKind::WinterMelon, PlantKind::GoldMagnet, PlantKind::Spikerock, PlantKind::CobCannon, PlantKind::Imitater}) loadPlant(plant);
}
REPLACE_VOID(0x49A9A0, 0, Store_DaveArrives, esi)

// After a click, or by itself: the next line, with what some lines set off; after the last one the shop is open.
void Store_NextLine(StoreScreen* store) {
    if (!store->lineWaits && !store->goesOn) return;
    App* const app = store->app;
    if (app->neighbourLine == 3100) MoveLid(store);
    if (!CrazyDave_NextLine(app)) {
        CrazyDave_StopTalking(app);
        store->lineWaits = false;
        store->idleTime = 500;
        store->goesOn = false;
        if (store->shaking == 0) {
            if (SellsAll(store)) EnableArrows(store, true);
            Enable(store->back, true);
        }
    } else {
        CrazyDave_Say(app, app->neighbourLine);
        store->lineTime = 0;
        store->lineWaits = true;
    }
    if (IsOneOf(app->neighbourLine, 303, 606, 2601)) MoveLid(store);
    if (app->neighbourLine == 603) {  // a bag of coins as a present
        app->player->storeOpensOnce = 0;
        if (app->player) Player_Save(app->player);
        PlaySample(app, g_soundDiamond);
        Coin* const bag = CoinPool_Allocate(&store->coins);
        Coin_Initialise(bag, 80, 520, 5, CoinKind::Diamond);
        bag->speedX = 0;
        bag->speedY = -5;
    }
    if (app->neighbourLine == 902) AddMoney(app->player, 100);
    if (app->neighbourLine == 1002) AddMoney(app->player, 100);
}
REPLACE_VOID(0x49BBC0, 4, Store_NextLine, s0)

void StoreScreen_Update(StoreScreen* store) {
    App* const app = store->app;
    if (app->music->tune != 7) {
        Music_Stop(app->music);
        Music_Play(app->music, 7, -1, -1);
    }
    CrazyDave_Update(app);
    EachCoin(store, [](Coin* coin) { Coin_Update(coin); });
    if (store->halted) return;
    if (app->neighbour == 0) {
        if (store->loaded) Store_DaveArrives(store);
        return;
    }
    ++store->time;
    if (app->neighbour != 1) {
        const auto moveButtons = [&](int way) {
            for (PictureButton* const button : {store->back, store->pageBefore, store->pageAfter}) {
                button->place.x += way * store->shakeX;
                button->place.y += way * store->shakeY;
            }
        };
        if (store->shaking > 0) {  // the lid, and the car with it
            --store->shaking;
            moveButtons(-1);
            if (store->shaking > 35) {
                store->shakeX = 0;
                store->shakeY = RandomBelow(3) - 1;
            } else {
                if (store->shaking == 0 && !store->lineWaits) Store_EnableButtons(store, true);
                store->shakeX = store->shakeY = 0;
            }
            moveButtons(1);
        } else if (store->firstLine != -1) {
            Store_DaveSays(store, store->firstLine, 0, true);
            store->firstLine = -1;
        } else if (!store->lineWaits) {
            if (store->lineTime > 0) {
                if (--store->lineTime == 0) {
                    const auto speaks = [&](int kind) { return Sound_IsPlaying(app->sounds, kind); };
                    if (speaks(95) || speaks(96) || speaks(97)) store->lineTime = 1;
                    else if (store->goesOn) Store_NextLine(store);
                    else CrazyDave_StopTalking(app);
                }
            } else if (--store->idleTime <= 0) {  // something by himself, but not the same twice
                int weights[4], sum = 0;
                for (int i = 0; i < 4; ++i) sum += weights[i] = store->idleLine == 2015 + i ? 0 : i < 3 ? 100 : App_AdventureDone(app) ? 20 : 0;
                int drawn = RandomBelow(sum), i = 0;
                while (i < 3 && drawn >= weights[i]) drawn -= weights[i++];
                store->idleLine = 2015 + i;
                Store_DaveSays(store, store->idleLine, 800, false);
                store->idleTime = RandomBelow(501) + 500;
            }
        }
    }
    Store_PointerOver(store);
    if (store->time >= 120 && !store->lineWaits && !store->goesOn && store->shaking <= 0 && !store->halted && store->leavesAfter && !App_IsTrial(app)) {
        store->leaves = true;
        store->result = 1000;
        return;
    }
    Widget_Update(store);
    CallVirtual(store, &ContainerTable::MarkDirty);  // to be drawn
}
REPLACE_VOID(0x49AAD0, 0, StoreScreen_Update, ecx)

void StoreScreen_StartWithLine(StoreScreen* store, int line) {
    store->firstLine = line;
    store->open = false;
    {
        MadeText words;
        String_AssignPart(&store->back->label, Text_Translate(&words, g_nextLevelButton), 0, -1);
    }
    EnableArrows(store, false);
    Enable(store->back, false);
}
REPLACE_VOID(0x49C0E0, 4, StoreScreen_StartWithLine, edi, s0)

void StoreScreen_ButtonPress(StoreButtons* buttons, int button) {
    if (button != kPrevious && button != kNext) PlaySample(reinterpret_cast<StoreScreen*>(reinterpret_cast<char*>(buttons) - offsetof(StoreScreen, buttonListener))->app, g_soundTap3);
}
REPLACE_VOID(0x49AFA0, 4, StoreScreen_ButtonPress, ecx, s0)

// The arrows go round, past pages that are not shown yet.
void StoreScreen_ButtonReleased(StoreButtons* buttons, int button) {
    StoreScreen* const store = reinterpret_cast<StoreScreen*>(reinterpret_cast<char*>(buttons) - offsetof(StoreScreen, buttonListener));
    if (button == kBack) { store->result = 1000; return; }
    if (button != kPrevious && button != kNext) return;
    store->shaking = kPageTurn;
    PlaySample(store->app, g_soundLidCloses);
    store->lineTime = 0;
    CrazyDave_StopTalking(store->app);
    Store_EnableButtons(store, false);
    do {
        if (button == kPrevious) { if (--store->page < 0) store->page = kPages - 1; }
        else if (++store->page >= kPages) store->page = 0;
    } while (!Store_PageShown(store, store->page));
}
REPLACE_VOID(0x49B050, 4, StoreScreen_ButtonReleased, ecx, s0)

void StoreScreen_KeyChar(StoreScreen* store, int letter) {
    const char typed = static_cast<char>(letter);
    if (store->lineWaits && IsOneOf(typed, ' ', '\r')) Store_NextLine(store);
}
REPLACE_VOID(0x49B170, 4, StoreScreen_KeyChar, ecx, s0)

void StoreScreen_Added(StoreScreen* store, void* manager) {
    WidgetContainer_AddedToManager(AsWidget(store), AsManager(manager));
    for (Widget* const button : std::initializer_list<Widget*>{store->back, store->pageBefore, store->pageAfter, store->overlay}) CallVirtual(store, &ContainerTable::AddWidget, button);
}
REPLACE_VOID(0x49AEE0, 4, StoreScreen_Added, ecx, s0)

void StoreScreen_Removed(StoreScreen* store, void* manager) {
    WidgetContainer_RemovedFromManager(AsWidget(store), AsManager(manager));
    for (Widget* const button : std::initializer_list<Widget*>{store->back, store->pageBefore, store->pageAfter, store->overlay}) CallVirtual(store, &ContainerTable::RemoveWidget, button);
    CrazyDave_Free(store->app);
}
REPLACE_VOID(0x49AF40, 4, StoreScreen_Removed, ecx, s0)

void StoreScreen_DrawOverlay(StoreScreen* store, Graphics* g) { EachCoin(store, [&](Coin* coin) { Coin_Draw(coin, g); }); }
REPLACE_VOID(0x49A5A0, 4, StoreScreen_DrawOverlay, ecx, s0)
}  // namespace pvzre
