// The shop: made and ended (re/shop.md).
#include "framework/tables/widget_tables.h"
#include "framework/library.h"
#include "game/screens/make_shared.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
void CoinPool_Clear(Pool<Coin>* pool);
void PottedPlant_New(PottedPlant* pot, PlantKind type);
namespace {
VARIABLE(Picture*, g_toMenu, 0x72F870)
VARIABLE(Picture*, g_toMenuLit, 0x72F450)
VARIABLE(Picture*, g_toMenuDown, 0x72F6E0)
VARIABLE(Picture*, g_before, 0x72F6A4)
VARIABLE(Picture*, g_beforeLit, 0x72F548)
VARIABLE(Picture*, g_beforeOff, 0x72EE34)
VARIABLE(Picture*, g_after, 0x72F1E0)
VARIABLE(Picture*, g_afterLit, 0x72F308)
VARIABLE(Picture*, g_afterOff, 0x72F44C)
constexpr int kNumber = 4, kToMenu = 100, kBefore = 101, kAfter = 102;
constexpr int kMostCoins = 1024, kFirstCoinId = 0xDF69, kUsualLines = 200, kLevelOfPages = 42, kColours = 11;
constexpr PlantKind kMarigold = PlantKind::Marigold;

Dialog* AsDialog(StoreScreen* store) { return reinterpret_cast<Dialog*>(store); }
Text& Line(StoreScreen* store) { return store->line; }  // what the neighbour says
PictureButton* NewButton(StoreScreen* store, int id) {
    PictureButton* const button = PictureButton_Construct(static_cast<PictureButton*>(Library_New(sizeof(PictureButton))), id, ListenerOf(AsDialog(store)));
    button->hand = true;
    return button;
}
PictureButton* NewArrow(StoreScreen* store, int id, const ButtonLook& look, int x) {
    PictureButton* const button = NewButton(store, id);
    String_AssignLetters(&button->label, g_textNothing, 0);
    Dress(button, look);
    SetTextColours(button, kYellow, kPale);
    Put(button, x, 402, WidthOf(look.picture), HeightOf(look.picture));
    return button;
}
void TurnOff(void* arrow, Picture* off) {
    PictureButton* const button = static_cast<PictureButton*>(arrow);
    button->pictureDisabled = off;
    CallVirtual(button, &WidgetTable::SetDisabled, true);
}
}  // namespace

StoreScreen* StoreScreen_Construct(void* place, App* app) {
    StoreScreen* const store = static_cast<StoreScreen*>(place);
    Dialog* const dialog = AsDialog(store);
    {
        OwnText foot(g_textNothing), words(g_textNothing), heading(GameText(0x6F958C));
        Dialog_Construct(dialog, nullptr, nullptr, kNumber, true, &heading, &words, &foot, 0);
    }
    SetTables(dialog, kStoreTable, kStoreButtonsTable);
    MakeEmpty(Line(store));
    MakeEmpty(store->coins);
    store->app = app;
    dialog->cutsToSize = false;
    store->time = store->lineTime = 0;
    store->lineWaits = false;
    store->idleTime = kUsualLines;
    store->idleLine = store->pointed = store->firstLine = -1;
    store->page = store->shaking = store->shakeX = store->shakeY = 0;
    store->open = true;
    store->everything = store->halted = store->goesOn = false;
    StartPool(store->coins, kMostCoins, kFirstCoinId, GameText(0x6EBC54));
    LoadPictures(GameText(0x6F300C));
    Dialog_Resize(dialog, 0, 0, kScreenWidth, kScreenHeight);
    PottedPlant_New(&store->marigold, kMarigold);
    store->marigold.colours = RandomBelow(kColours) + 2;

    PictureButton* const back = NewButton(store, kToMenu);
    store->back = back;
    Rename(back, GameText(0x6F9594));
    Dress(back, {g_toMenu, g_toMenuLit, g_toMenuDown});
    CallVirtual(back, &ButtonTable::SetFont, g_fontHouse20);
    SetTextColours(back, Rgb(98, 153, 235), Rgb(167, 192, 235));
    Put(back, 366, 512, WidthOf(g_toMenu), HeightOf(g_toMenu));
    back->textX = -7;
    back->textY = 1;
    back->textDownX = 2;
    back->textDownY = 1;
    store->pageBefore = NewArrow(store, kBefore, {g_before, g_beforeLit, g_beforeLit}, 252);
    store->pageAfter = NewArrow(store, kAfter, {g_after, g_afterLit, g_afterLit}, 596);
    ScreenOverlay* const overlay = NewOverlay(store);
    store->overlay = overlay;
    Put(overlay, 0, 0, kScreenWidth, kScreenHeight);

    // A single page until the adventure has come so far.
    if (App_IsTrial(app) || (!HasFinished(app->player) && app->player->level < kLevelOfPages)) {
        TurnOff(store->pageBefore, g_beforeOff);
        TurnOff(store->pageAfter, g_afterOff);
    }
    store->loaded = store->toTree = store->leaves = false;
    store->leavesAfter = App_IsTrial(app);
    return store;
}
REPLACE(0x498920, 8, StoreScreen_Construct, s0, s1)

void StoreScreen_Destruct(StoreScreen* store) {
    SetTables(AsDialog(store), kStoreTable, kStoreButtonsTable);
    EndPool(store->coins, CoinPool_Clear);
    Delete(store->back);
    Delete(store->pageBefore);
    Delete(store->pageAfter);
    Delete(store->overlay);
    EndPool(store->coins, CoinPool_Clear);
    EndText(Line(store));
    Dialog_Destruct(AsDialog(store));
}
REPLACE_VOID(0x4991A0, 0, StoreScreen_Destruct, ecx)

StoreScreen* StoreScreen_Delete(StoreScreen* store, int how) { return EndAndFree(store, how, StoreScreen_Destruct); }
REPLACE(0x499180, 4, StoreScreen_Delete, ecx, s0)
}  // namespace pvzre
