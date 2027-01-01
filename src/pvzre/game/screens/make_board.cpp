// The level itself: made and ended (re/board.md).
#include "framework/graphics/graphics_functions.h"
#include "framework/library.h"
#include "game/screens/make_shared.h"

namespace pvzre {
void Effects_FreeAll(Effects* effects);
Hand* Pointer_Construct(Hand* hand);
Hand* HeldPacket_Construct(Hand* glow);
Bank* SeedBank_Construct(Bank* bank);
Challenge* Challenge_Construct(Challenge* challenge);
void Intro_Construct(Intro* intro);
void Message_Clear(Message* message);
void ZombiePool_Clear(Pool<Zombie>* pool);
void PlantPool_Clear(Pool<Plant>* pool);
void ProjectilePool_Clear(Pool<Projectile>* pool);
void CoinPool_Clear(Pool<Coin>* pool);
void LawnMowerPool_Clear(Pool<Mower>* pool);
void Pool_422410(Pool<GridItem>* pool);
Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder);
int Random_GlobalNext();
namespace {
inline void* SystemFont_Make(void* room, const Text* name, int size, bool bold, bool slanted, bool underlined) { return Same<void*>(graphics::SysFont_Construct, room, name, size, bold, slanted, underlined); }
VARIABLE(Picture*, g_gardenShop, 0x72F80C)
VARIABLE(Picture*, g_gardenShopLit, 0x72F780)
VARIABLE(Picture*, g_storeKey, 0x72ECF8)
enum BoardButton { kMenu = 0, kSecond = 1 };
constexpr int kMostThings = 1024, kMostMowers = 32, kMostGridItems = 128;
constexpr std::size_t kMessageSize = 0x31C, kIntroSize = 0x4C, kChallengeSize = 0xBC, kBankSize = 0x350, kFontSize = 0x20;

void*& FontOf(Board* board) { return FieldAt<void*>(board, 0x170); }
template <class T> T* NewOf(std::size_t size) { return static_cast<T*>(Library_New(static_cast<int>(size))); }

void MakePools(Board* board) {
    StartPool(board->zombies, kMostThings, 0xDF6D, GameText(0x6EBC38));
    StartPool(board->plants, kMostThings, 0xDC61, GameText(0x6EBC40));
    StartPool(board->projectiles, kMostThings, 0xD26F, GameText(0x6EBC48));
    StartPool(board->coins, kMostThings, 0xDF69, GameText(0x6EBC54));
    StartPool(board->mowers, kMostMowers, 0xD177, GameText(0x6EBC5C));
    StartPool(board->gridItems, kMostGridItems, 0xD269, GameText(0x6EBC68));
}
void EndPools(Board* board) {
    EndPool(board->zombies, ZombiePool_Clear);
    EndPool(board->plants, PlantPool_Clear);
    EndPool(board->projectiles, ProjectilePool_Clear);
    EndPool(board->coins, CoinPool_Clear);
    EndPool(board->mowers, LawnMowerPool_Clear);
    EndPool(board->gridItems, Pool_422410);
}
// All squares are grass; what stands on them stands a little beside the middle.
void MakeSquares(Board* board) {
    constexpr int kGraveLooks = 20;
    const auto aside = [] { return RandomBelow(10) - 5; };
    for (int column = 0; column < 9; ++column) {
        for (int row = 0; row < 6; ++row) {
            board->squares[column][row] = SquareKind::Grass;
            board->graveLook[column][row] = RandomBelow(kGraveLooks);
            board->squareShift[column][row].x = aside();
            board->squareShift[column][row].y = aside();
        }
        for (int& fog : board->fog[column]) fog = 0;
    }
}
// The words typed before go on working.
void TakeOverTypedWords(Board* board, const App* app) {
    board->moustaches = app->moustaches;
    board->trickedOut = app->trickedOut;
    board->sunglasses = app->sunglasses;
    board->sweets = app->sweets;
    board->dance = app->dance;
    board->flowers = app->flowers;
    board->otherGroans = app->otherGroans;
}
void SetStart(Board* board) {
    FieldAt<int>(board, 0x5E0) = FieldAt<int>(board, 0x5E4) = -1;
    board->fogShift = 0;
    board->sunIn = board->shakeTime = board->shakeX = board->shakeY = 0;
    board->paused = board->won = board->finished = false;
    board->flagRises = board->poolFrozen = 0;
    board->fadeOut = -1;
    board->nextRoundIn = board->mowerPaysIn = board->meter = 0;
    board->poolSparkle = 0;
    board->fogBlownFor = board->flamesLeft = board->frozenFor = 0;
    board->cannonAimTime = board->cannonAimX = board->cannonAimY = 0;
    board->moneyDropped = board->gravesRise = board->yetiSeen = false;
    board->spareMowers = 0;
    board->advice = -1;
    board->animationCounter = board->drawCount = board->hiddenIn = board->lastWaveSign = 0;
    board->peasPlanted = board->lobbersPlanted = board->mushroomPlanted = false;
    board->coinsInARow = board->cobKills = 0;
    board->onlyMushrooms = true;
    for (auto& row : board->flames) for (std::uint32_t& flame : row) flame = 0;
    FieldAt<bool>(board, 0x5608) = board->shovelShown = false;
    board->pointerX = board->pointerY = -1;
}
// What the page of statistics and the test views count.
void SetCounts(Board* board) {
    for (int at = 0x5794; at <= 0x57AC; at += 4) FieldAt<int>(board, at) = 0;
    FieldAt<int>(board, 0x57B4) = 0;
    FieldAt<int>(board, 0x57B8) = Library_Seconds(nullptr);
    board->slowestRate = 1000;
    board->gravesCleared = board->plantsCrushed = board->plantsDug = board->coinsCollected = 0;
    board->diamondsEarned = board->gardenPlantsFound = board->chocolateFound = 0;
}
Message* NewMessage(App* app) {
    Message* const message = NewOf<Message>(kMessageSize);
    message->app = app;
    message->timeLeft = message->style = message->nextStyle = 0;
    message->words[0] = message->nextWords[0] = 0;
    message->letterTime = 100;
    for (std::uint32_t& letter : message->letters) letter = 0;
    return message;
}

StoneButton* NewSecondButton(Board* board) {
    StoneButton* const button = NewStoneButton(kSecond);
    board->startButton = reinterpret_cast<Button*>(button);
    return button;
}
void NameAsWayOut(StoneButton* menu) {
    SetLabel(menu, GameText(0x6EB7AC));
    Put(menu, 628, -10, 163, 46);
}
void MakeButtons(Board* board, Mode mode) {
    StoneButton* const menu = NewStoneButton(kMenu);
    board->menuButton = reinterpret_cast<Button*>(menu);
    menu->ofStone = true;
    board->startButton = nullptr;
    board->startButtonPressed = false;
    if (IsOneOf(mode, Mode::Garden, Mode::Tree)) {
        NameAsWayOut(menu);
        StoneButton* const shop = NewSecondButton(board);
        shop->picture = g_gardenShop;
        shop->pictureOver = shop->pictureDown = g_gardenShopLit;
        shop->parent = AsWidget(board);
        Put(shop, 678, 33, WidthOf(g_storeKey), 40);
    } else {
        SetLabel(menu, GameText(0x6EBC88));
        Put(menu, 681, -10, 117, 46);
    }
    if (mode == Mode::LastStand) {
        StoneButton* const start = NewSecondButton(board);
        start->ofStone = true;
        Hide(start);
    } else if (mode == Mode::Advert) {
        NameAsWayOut(menu);
        StoneButton* const buy = NewSecondButton(board);
        buy->ofStone = true;
        buy->hidden = true;
        SetLabel(buy, GameText(0x6EBC98));
    }
}
void FreeIntro(Intro* intro) {
    if (!intro) return;
    Delete(intro->upsell);
    intro->upsell = nullptr;
    intro->app->mute = false;
    Library_Delete(intro);
}
}  // namespace

Board* Board_Construct(void* place, App* app) {
    Board* const board = static_cast<Board*>(place);
    Widget_Construct(AsWidget(board));
    SetScreenTables(board, table::kBoard, table::kBoardButtons);
    MakeEmpty(board->zombies);
    MakeEmpty(board->plants);
    MakeEmpty(board->projectiles);
    MakeEmpty(board->coins);
    MakeEmpty(board->mowers);
    MakeEmpty(board->gridItems);
    board->app = app;
    app->board = board;
    MakePools(board);
    Effects_FreeAll(app->effects);
    board->seed = Between(app->mode, Mode::SurvivalFirst, Mode::SurvivalLast) ? Random_GlobalNext() : FieldAt<int>(app, 0x990);
    board->moneyShown = board->level = 0;
    board->hand = Pointer_Construct(NewOf<Hand>(sizeof(Hand)));
    board->glow = reinterpret_cast<Glow*>(HeldPacket_Construct(NewOf<Hand>(sizeof(Glow))));
    board->bank = SeedBank_Construct(NewOf<Bank>(kBankSize));
    board->intro = NewOf<Intro>(kIntroSize);
    Intro_Construct(board->intro);
    MakeSquares(board);
    SetStart(board);
    SetCounts(board);
    TakeOverTypedWords(board, app);
    board->toolTip = NewToolTip();
    {
        void* const font = Library_New(kFontSize);
        OwnText name(g_fallbackFont);
        FontOf(board) = SystemFont_Make(font, &name, 10, true, false, false);
    }
    board->message = NewMessage(app);
    board->scene = Scene::Day;
    board->counter = 0;
    board->lesson = Lesson::None;
    board->lessonTime = -1;
    board->lessonArrow = 0;
    board->challenge = Challenge_Construct(NewOf<Challenge>(kChallengeSize));
    AsWidget(board)->cutsToSize = false;
    board->testView = 0;
    MakeButtons(board, app->mode);
    return board;
}
REPLACE(0x40B060, 4, Board_Construct, s0, ecx)

void Board_Destruct(Board* board) {
    SetScreenTables(board, table::kBoard, table::kBoardButtons);
    if (board->message) {
        Message_Clear(board->message);
        Library_Delete(board->message);
    }
    Library_Delete(board->hand);
    Library_Delete(board->glow);
    Library_Delete(board->bank);
    Delete(board->menuButton);
    Delete(board->startButton);
    EndPools(board);
    DeleteToolTip(board->toolTip);
    Delete(FontOf(board));
    FreeIntro(board->intro);
    Library_Delete(board->challenge);
    WidgetContainer_RemoveAll(AsWidget(board), false, false);
    Widget_Destruct(AsWidget(board));
}
REPLACE_VOID(0x40BB00, 0, Board_Destruct, ecx)

Board* Board_Delete(Board* board, int how) { return EndAndFree(board, how, Board_Destruct); }
REPLACE(0x40BAD0, 4, Board_Delete, ecx, s0)

// The hand at the pointer. In the levels with the hammer that is an animation.
Hand* Pointer_Construct(Hand* hand) {
    constexpr int kHammer = 0x61, kPlayHolding = 3, kFromTop = 80;
    App* const app = g_newRecordsApp;
    hand->app = app;
    hand->board = app->board;
    hand->x = hand->y = 0;
    FieldAt<int>(hand, 0x10) = FieldAt<int>(hand, 0x14) = 0;
    hand->visible = true;
    FieldAt<int>(hand, 0x1C) = -1;
    FieldAt<int>(hand, 0x20) = 400000;
    hand->slot = -1;
    hand->type = hand->copied = PlantKind::None;
    hand->holds = Holds::Nothing;
    hand->coin = hand->gardenPlant = hand->unusedId = hand->cannon = hand->hammer = 0;
    if (app->board && ModeOrLevel(app, Mode::Hammer, 15)) {
        Reanim_EnsureLoaded(kHammer, 1);
        Animation* const hammer = Reanim_AddToPool(app->effects->animations, kHammer, -25, 16, 0);
        hammer->hanging = true;
        Reanim_PlayAndStart(hammer, g_partHammerHits, kPlayHolding, 0, 24);
        hammer->at = 1;
        hand->hammer = hammer->id;
    }
    FieldAt<int>(hand, 0x10) = FieldAt<int>(hand, 0x14) = kFromTop;
    return hand;
}
REPLACE(0x43C930, 0, Pointer_Construct, esi)
}  // namespace pvzre
