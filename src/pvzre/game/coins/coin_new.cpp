// A new coin: its animation, its size and how it starts to move (re/pickups.md, re/objects_life.md).
#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/coins/coin_kinds.h"

namespace pvzre {
void Board_ShowAdviceOnce(int which, Board* board, int style, Text* text);
void Coin_PlayPickUpSound(Coin* coin);
void Coin_Collect(Coin* coin);
Coin* CoinPool_Allocate(Pool<Coin>* pool);
bool Coin_IsSun(Coin* coin);
bool Coin_UnlocksMode(Coin* coin);
bool Coin_GetsMarker(Coin* coin);
void Coin_PlayAppearSound(Coin* coin);
void Coin_Collect(Coin* coin);

namespace {
constexpr int kSunAnimation = 22, kSilverAnimation = 35, kGoldAnimation = 116, kDiamondAnimation = 109;
constexpr int kInFrontOfAll = 800000, kPacketOrder = 500002;

// The animation starts where the coin lies and hangs on it with this offset.
void Hang(Coin& coin, Animation* a, float x, float y) {
    a->loop = 0;
    a->moveX = coin.x + x;
    a->moveY = coin.y + y;
}
void Shift(Coin& coin, double left, double up) {
    coin.x = static_cast<float>(coin.x - left);
    coin.y = static_cast<float>(coin.y - up);
}

void AddAnimation(Coin& coin) {
    if (Coin_IsSun(&coin)) {
        const float x = static_cast<float>(coin.place.width * 0.5), y = static_cast<float>(coin.place.height * 0.5);
        Animation* sun = App_AddReanim(coin.app, 0, 0, 0, kSunAnimation);
        Hang(coin, sun, x, y);
        sun->rate = 6;
        Attachment_AddReanim(&coin.attachment, sun, x, y);
    } else if (IsOneOf(coin.type, CoinKind::Silver, CoinKind::Gold)) {
        Shift(coin, 10, 8);
        Animation* spin = App_AddReanim(coin.app, 0, 0, 0, coin.type == CoinKind::Silver ? kSilverAnimation : kGoldAnimation);
        Hang(coin, spin, 9, 9);
        spin->at = RandomFloatBelow(0.99f);
        const float pace = static_cast<float>(RandomFloatBelow(1.0f - 0.6f) + static_cast<double>(0.6f));
        spin->rate = static_cast<float>(static_cast<double>(pace) * spin->rate);
        Attachment_AddReanim(&coin.attachment, spin, 9, 9);
    } else if (coin.type == CoinKind::Diamond) {
        Shift(coin, 15, 15);
        Animation* shine = App_AddReanim(coin.app, 0, 0, 0, kDiamondAnimation);
        Hang(coin, shine, -3, 4);
        shine->at = RandomFloatBelow(0.99f);
        shine->rate = Random_Between(50, 80);
        Attachment_AddReanim(&coin.attachment, shine, -3, 4);
    }
}

void* PictureOf(Coin& coin) {
    switch (coin.type) {
    case CoinKind::PrizePacket: case CoinKind::LyingPacket: return g_picturePackets;
    case CoinKind::PrizeTrophy: return g_pictureTrophy;
    case CoinKind::PrizeSilverFlower: case CoinKind::PrizeGoldFlower: return g_pictureFlowerTrophy;
    case CoinKind::PrizeShovel: return g_pictureShovel;
    case CoinKind::PrizeKeys: return g_pictureCarKeys;
    case CoinKind::PrizeAlmanac: return g_pictureAlmanac;
    case CoinKind::PrizeVase: return g_pictureVase;
    case CoinKind::PrizeCan: return g_pictureWateringCan;
    case CoinKind::PrizeTaco: return g_pictureTaco;
    case CoinKind::PrizeNote: return g_pictureSmallNote;
    case CoinKind::Present: case CoinKind::PrizePresent: return g_picturePresent;
    case CoinKind::PrizeMoneyBag: case CoinKind::PrizeDiamond: return g_pictureMoneyBag;
    case CoinKind::Chocolate: case CoinKind::PrizeChocolate: return g_pictureChocolate;
    default: return Coin_UnlocksMode(&coin) ? g_picturePresent : nullptr;
    }
}

// The plant in a present comes from the plants of the scene; after the endless modes it is any.
PlantKind PlantInPresent(const Coin& coin) {
    const Mode mode = coin.app->mode;
    const int scene = static_cast<int>(coin.board && !IsEndlessSurvival(mode) && !IsOneOf(mode, Mode::ZombiePuzzleLast, Mode::VaseLast) ? coin.board->scene : Scene::MushroomGarden);
    const PlantKind day[] = {PlantKind::Peashooter, PlantKind::Sunflower, PlantKind::CherryBomb, PlantKind::WallNut, PlantKind::Repeater, PlantKind::PotatoMine, PlantKind::SnowPea, PlantKind::Chomper};
    const PlantKind roof[] = {PlantKind::CabbagePult, PlantKind::KernelPult, PlantKind::CoffeeBean, PlantKind::Garlic, PlantKind::UmbrellaLeaf, PlantKind::MelonPult};
    if (scene == 0) return day[RandomBelow(8)];
    if (scene >= 1 && scene <= 3) return static_cast<PlantKind>(scene * 8 + RandomBelow(8));  // eight each, in the order of the almanac
    if (scene == 4) return roof[RandomBelow(6)];
    return ZenGarden_RandomPlant();
}

void SetSize(Coin& coin) {
    void* picture = PictureOf(coin);
    if (!picture && !Coin_UnlocksMode(&coin) && (coin.type < CoinKind::PrizePacket || coin.type > CoinKind::PrizeChocolate)) return;
    coin.place.width = Image_CellWidth(picture);
    coin.place.height = Image_CellHeight(picture);
    if (IsOneOf(coin.type, CoinKind::Present, CoinKind::PrizePresent)) PottedPlant_New(&coin.potted, PlantInPresent(coin));
    else coin.drawOrder = coin.type == CoinKind::LyingPacket ? kPacketOrder : kInFrontOfAll;
}

// Jumps out of an enemy or a vase, and stays on the lawn.
void JumpOut(Coin& coin) {
    coin.speedY = static_cast<float>(-3.0 - RandomFloatBelow(2));
    coin.speedX = static_cast<float>(RandomFloatBelow(1) - 0.5);
    const int more = RandomBelow(20);
    coin.rest = Whole(coin.y + 45.0 + more);
    if (coin.rest > 521) coin.rest = 521;
    if (coin.rest < 80) coin.rest = 80;
    if (IsOneOf(coin.type, CoinKind::PrizeSilverFlower, CoinKind::PrizeGoldFlower)) {
        coin.y = static_cast<float>(coin.y - 100.0);
        coin.rest = Whole(coin.y + 45.0);
        if (coin.rest > 400) coin.rest = 400;
    }
    if (coin.type >= CoinKind::PrizePacket && coin.type <= CoinKind::LyingPacket) coin.rest -= 30;
}

void StartMoving(Coin& coin) {
    switch (coin.way) {
    case kFalls: case kFallsSlowly:
        coin.speedY = coin.way == kFalls ? 0.67f : 0.33f;
        coin.speedX = 0;
        coin.rest = RandomBelow(250) + 300;
        break;
    case kFromPlant:
        coin.speedY = static_cast<float>(-static_cast<double>(1.7f) - RandomFloatBelow(1.7f));
        coin.speedX = static_cast<float>(RandomFloatBelow(0.8f) - static_cast<double>(0.4f));
        coin.rest = RandomBelow(20);
        coin.rest = Whole(coin.y + 15.0 + coin.rest);
        coin.scale = 0.4f;
        break;
    case kJumpsOut: JumpOut(coin); break;
    case kFromTheRight:
        coin.speedY = -5;
        coin.speedX = -3;
        coin.x = 750;
        coin.y = coin.type == CoinKind::PrizeSilverFlower ? 130.0f : 245.0f;
        coin.rest = Whole(coin.y + 40.0);
        break;
    case kTakenAtOnce: case kFansOut:
        coin.speedX = coin.speedY = 0;
        coin.rest = 600;
        if (coin.way == kTakenAtOnce) Coin_Collect(&coin);
        else coin.drawOrder = kInFrontOfAll + 1;
        break;
    default: break;
    }
}
}  // namespace

void Coin_Initialise(Coin* coin, int x, int y, int way, CoinKind type) {
    coin->x = static_cast<float>(x);
    coin->y = static_cast<float>(y);
    coin->type = type;
    coin->way = way;
    coin->distance = 0;
    coin->scale = 1;
    coin->place.width = coin->place.height = 60;
    coin->gone = coin->collected = coin->getsMarker = coin->marked = coin->landed = false;
    coin->lying = coin->fading = coin->age = coin->timesDropped = 0;
    coin->attachment = 0;
    coin->drawOrder = 600001;
    coin->plant = PlantKind::None;
    PottedPlant_New(&coin->potted, PlantKind::None);
    AddAnimation(*coin);
    if (IsStormLevel(*coin->app)) coin->drawOrder = kInFrontOfAll;
    SetSize(*coin);
    StartMoving(*coin);
    coin->scale = (type == CoinKind::SmallSun ? 0.5f : type == CoinKind::LargeSun ? 2.0f : 1.0f) * coin->scale;
    if (Coin_GetsMarker(coin)) coin->getsMarker = true;
    if (coin->way != kFansOut) Coin_PlayAppearSound(coin);
}
REPLACE_VOID(0x433C90, 12, Coin_Initialise, s0, s1, s2, ecx, eax)

namespace {
// In the very first level the first sun is explained: that it is to be clicked, and what it is good for.
void ExplainSun(const App& app, Board& board, int which, const char* key) {
    if (!IsFirstAdventure(app) || board.level != 1) return;
    Text text;
    String_FromC(&text, key);
    if (!board.adviceShown[which]) Board_ShowAdviceOnce(which, &board, 2, &text);
    String_Free(&text);
}
}  // namespace

Coin* Board_AddCoin(Board* board, int x, int y, CoinKind type, int way) {
    Coin* coin = CoinPool_Allocate(&board->coins);
    Coin_Initialise(coin, x, y, way, type);
    ExplainSun(*board->app, *board, 0, g_textClickSun);
    return coin;
}
REPLACE(0x40FF90, 16, Board_AddCoin, ecx, s0, s1, s2, s3)

// The left button on a coin.
void Board_ClickCoins(Coin* coin, int button) {
    if (coin->board->paused || coin->app->state != AppState::Playing || coin->gone || button < 0 || coin->collected) return;
    Coin_PlayPickUpSound(coin);
    Coin_Collect(coin);
    ExplainSun(*coin->app, *coin->board, 1, g_textSunAdds);
}
REPLACE_VOID(0x436950, 4, Board_ClickCoins, ecx, s0)
}  // namespace pvzre
