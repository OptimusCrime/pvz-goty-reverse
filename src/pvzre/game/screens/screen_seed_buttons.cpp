// The buttons of the choice of plants, and clicks in the shop (re/seed_choice.md, re/shop.md).
#include "game/app/app_originals.h"

namespace pvzre {
void App_RemoveBoard(App* app);
int App_SeedsKnown(App* app);
void Music_PlayIfOther(Music* music, int tune);
void SeedChooser_CheckWarnings(SeedChooser* chooser);
void SeedChooser_FillRandom(SeedChooser* chooser);
bool SeedChooser_IsChosen(SeedChooser* chooser, PlantKind plant);
void SeedChooser_UpdatePointer(SeedChooser* chooser);
bool SeedChooser_Warn(SeedChooser* chooser, const char* words);
bool Store_HiddenInTrial(StoreScreen* store, int item);
bool Store_ItemComingSoon(StoreScreen* store, int item);
bool Store_ItemNotOffered(StoreScreen* store, int item);
int Store_ItemOnPage(StoreScreen* store, int place);
bool Store_ItemSoldOut(StoreScreen* store, int item);
void Store_NextLine(StoreScreen* store);

// An upgrade was chosen without the plant it grows on. False if the player wants to choose again.
bool SeedChooser_UpgradeWarning(SeedChooser* chooser, PlantKind upgrade, PlantKind on) {
    if (Between(chooser->app->mode, Mode::SurvivalFirst, Mode::SurvivalLast)) return true;
    if (!SeedChooser_IsChosen(chooser, upgrade) || SeedChooser_IsChosen(chooser, on)) return true;
    MadeText words, nameOfUpgrade, nameBelow;
    Text_Translate(&words, g_askUpgradeNeeds);
    Plant_Name(&nameOfUpgrade, upgrade, PlantKind::None);
    Plant_Name(&nameBelow, on, PlantKind::None);
    const auto put = [&](const char* word, const Text* name) {
        MadeText whole;
        String_AssignPart(&words, Text_ReplaceName(&whole, &words, word, name), 0, -1);
    };
    put(g_wordUpgrade, &nameOfUpgrade);
    put(g_wordUpgradeOf, &nameBelow);
    return SeedChooser_Warn(chooser, Letters(&words));
}
REPLACE(0x493A90, 8, SeedChooser_UpgradeWarning, s0, s1, ecx)

void SeedChooser_ButtonReleased(SeedChooser* chooser, int button) {
    enum { kStart = 100, kRandom = 101, kShowLawn = 102, kAlmanac = 103, kMenu = 104, kStore = 105, kLooksAtLawn = 1, kTuneOfChoice = 6 };
    App* const app = chooser->app;
    if (chooser->inFlight > 0 || chooser->state == kLooksAtLawn || !chooser->takesMouse) return;
    if (button == kShowLawn) {
        chooser->state = kLooksAtLawn;
        chooser->menu->disabled = true;
        chooser->stateTime = 0;
    } else if (button == kAlmanac) {
        ShowDialog(GameApp_ShowAlmanacScreen(app, kNoZombie));
        Music_PlayIfOther(app->music, kTuneOfChoice);
    } else if (button == kStore) {
        StoreScreen* const store = GameApp_ShowStoreScreen(app);
        {
            const OwnText back(g_storeBackWord);
            Button_SetText(store->back, &back);
        }
        ShowDialog(store);
        if (store->toTree) {
            App_RemoveBoard(app);
            App_StartMode(app, Mode::Tree, false);
            return;
        }
        Music_PlayIfOther(app->music, kTuneOfChoice);
    } else if (button == kMenu) {
        chooser->menu->pointed = false;
        chooser->menu->pressed = false;
        SeedChooser_UpdatePointer(chooser);
        GameApp_ShowOptionsDialog(app, false);
    }
    if (App_SeedsKnown(app) < chooser->board->bank->count) return;
    if (button == kStart) SeedChooser_CheckWarnings(chooser);
    else if (button == kRandom) SeedChooser_FillRandom(chooser);
}
REPLACE_VOID(0x494220, 4, SeedChooser_ButtonReleased, ecx, s0)

// A click goes on with what he says, else it may be on something for sale.
void StoreScreen_MouseDown(StoreScreen* store, int x, int y, int clicks) {
    static_cast<void>(clicks);
    constexpr int kFullGame = 30, kWidth = 50, kHeight = 87;
    if (store->lineWaits) { Store_NextLine(store); return; }
    if (store->time < 120 || store->goesOn || store->shaking > 0 || store->halted) return;
    const auto ask = [&](const char* heading, const char* words, const char* yes, const char* no, int buttons) {
        store->halted = true;
        const int answer = App_AskDialog(store->app, 48, heading, words, yes, no, buttons);
        store->halted = false;
        return answer;
    };
    for (int place = 0; place < 8; ++place) {
        const int item = Store_ItemOnPage(store, place);
        if (item == -1) continue;
        const bool upper = place < 4;
        const int left = 76 + 74 * place + (upper ? 346 : 0), top = upper ? 206 : 310;
        if (x < left || x >= left + kWidth || y < top || y >= top + kHeight) continue;
        if (Store_HiddenInTrial(store, item)) { ask(g_askStoreHeading, g_askStoreHidden, g_askOk, g_noText, 4); return; }
        if (item == kFullGame) {
            if (ask(g_askFullHeading, g_askFullWords, g_askFullYes, g_askFullNo, 1) == 1000) App_ReportIngame(store->app);
            return;
        }
        if (Store_ItemSoldOut(store, item) || Store_ItemNotOffered(store, item) || Store_ItemComingSoon(store, item)) return;
        Store_BuyItem(store, item);
    }
}
REPLACE_VOID(0x49BE60, 12, StoreScreen_MouseDown, ecx, s0, s1, s2)
}  // namespace pvzre
