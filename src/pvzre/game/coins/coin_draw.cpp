// Drawing of coins, prizes and packets that lie about (re/objects_life.md).
#include "game/board/board_drawing.h"
#include "game/board/board_walk.h"
#include "game/coins/coin_kinds.h"

namespace pvzre {
Colour* Coin_Colour(Colour* colour, Coin* coin);
PlantKind Coin_AwardPlant(Coin* coin);
int Coin_LyingTime(Coin* coin);
bool Coin_IsShownInMiddle(Coin* coin);
bool Coin_UnlocksMode(Coin* coin);

namespace {
float Narrow(double value) { return static_cast<float>(value); }
bool IsCoin(const Coin& coin) { return IsOneOf(coin.type, CoinKind::Silver, CoinKind::Gold); }

void DrawGlow(const Coin& coin, Graphics* g, double left, double up) {
    Graphics_SetColorizeImages(g, true);
    Graphics_DrawImage(g, g_picturePrizeGlow, static_cast<int>(coin.x - left), static_cast<int>(coin.y - up));
    Graphics_SetColorizeImages(g, false);
}
void DrawBehind(Coin& coin, Graphics* g) {
    if (coin.type == CoinKind::Diamond) DrawGlow(coin, g, 56, 66);
    if (coin.type == CoinKind::Present || (coin.type == CoinKind::PrizePresent && coin.collected)) DrawGlow(coin, g, 50, 64);
    if (IsOneOf(coin.type, CoinKind::Chocolate, CoinKind::PrizeChocolate)) DrawGlow(coin, g, 56, 50);
    if (coin.attachment == 0) return;
    GraphicsCopy still(g);
    still.x = Narrow(static_cast<double>(still.x) - coin.place.x);
    still.y = Narrow(static_cast<double>(still.y) - coin.place.y);
    if (Attachment* hanging = g_effects->attachments->Find(coin.attachment)) Attachment_DrawAll(hanging, &still, false);
}

void DrawPrizePacket(Coin& coin, Graphics* g) {
    const PlantKind type = Coin_AwardPlant(&coin);
    Graphics_SetScale(g, coin.scale, coin.scale, 0, 0);
    const double width = coin.place.width, height = coin.place.height;
    const float right = Narrow((width - coin.scale * width) * 0.5), down = Narrow((height - coin.scale * height) * 0.5);
    SeedPacket_Draw(g, Narrow(static_cast<double>(right) + coin.x), Narrow(static_cast<double>(down) + coin.y), type, PlantKind::None, 0, kFull, true, false);
    Graphics_SetScale(g, 1, 1, 0, 0);
}
// It blinks before it goes, and is darker in the hand.
void DrawLyingPacket(Coin& coin, Graphics* g) {
    int brightness = kFull;
    if (coin.collected) brightness = 128;
    else if (coin.lying > Coin_LyingTime(&coin) - 300 && coin.lying % 60 < 30) brightness = 192;
    Graphics_SetColorizeImages(g, true);
    SeedPacket_Draw(g, static_cast<float>(static_cast<int>(coin.x)), static_cast<float>(static_cast<int>(coin.y)), coin.plant, PlantKind::None, 0, brightness, false, false);
    Graphics_SetColorizeImages(g, false);
}

struct Look { void* picture = nullptr; double right = 0, down = 0, scale = 1; int cell = 0; };
Look LookOf(Coin& coin) {
    const double middleX = -(coin.place.width / 2), middleY = -(coin.place.height / 2);
    if (Coin_UnlocksMode(&coin)) return coin.collected ? Look{g_picturePresentOpen, -10, -10} : Look{g_picturePresent, 0, -20};
    switch (coin.type) {
    case CoinKind::Silver: return {g_pictureSilverCoin, 8, 10};
    case CoinKind::Gold: return {g_pictureGoldCoin, 8, 10};
    case CoinKind::Present: case CoinKind::PrizePresent: return {g_picturePresent, 0, -20};
    case CoinKind::PrizeMoneyBag: case CoinKind::PrizeDiamond: return {g_pictureLargeMoneyBag, middleX, middleY, 0.5};
    case CoinKind::Chocolate: case CoinKind::PrizeChocolate: return {g_pictureChocolate};
    case CoinKind::PrizeTrophy: return {g_pictureLargeTrophy, middleX, middleY, 0.5};
    case CoinKind::PrizeSilverFlower: return {g_pictureFlowerTrophy, -5, 0, 0.6f, 0};
    case CoinKind::PrizeGoldFlower: return {g_pictureFlowerTrophy, -5, 0, 0.6f, 1};
    case CoinKind::PrizeShovel: return {g_pictureLargeShovel, -20, -20, 0.5};
    case CoinKind::PrizeKeys: return {g_pictureCarKeys};
    case CoinKind::PrizeAlmanac: return {g_pictureAlmanac};
    case CoinKind::PrizeTaco: return {g_pictureTaco};
    case CoinKind::PrizeVase: return {g_pictureVase};
    case CoinKind::PrizeCan: return {g_pictureWateringCan};
    case CoinKind::PrizeNote: return {g_pictureSmallNote};
    default: return {};
    }
}
}  // namespace

void Coin_Draw(Coin* coin, Graphics* g) {
    constexpr int kFlashTime = 75;
    Colour colour;
    Graphics_SetColor(g, Coin_Colour(&colour, coin));
    DrawBehind(*coin, g);
    if ((IsCoin(*coin) && coin->landed && !coin->collected) || coin->type == CoinKind::Diamond) return;  // these are animations that hang on it
    if (Coin_IsShownInMiddle(coin) && !coin->collected) Graphics_SetColor(g, Colour_Flash(&colour, kFlashTime, coin->age));
    if (IsCoin(*coin)) {
        Graphics_SetColorizeImages(g, true);
        Image_DrawScaledCentre(g_pictureCoinGlow, g, Narrow(coin->x - 14.0), Narrow(coin->y - 12.0), coin->scale, coin->scale);
        Graphics_SetColorizeImages(g, false);
    }
    if (IsOneOf(coin->type, CoinKind::Sun, CoinKind::SmallSun, CoinKind::LargeSun)) return;
    if (coin->type == CoinKind::PrizePacket) return DrawPrizePacket(*coin, g);
    if (coin->type == CoinKind::LyingPacket) return DrawLyingPacket(*coin, g);
    if (IsOneOf(coin->type, CoinKind::Present, CoinKind::PrizePresent) && coin->collected)
        return ZenGarden_DrawPotSmall(coin->app->garden, g, &coin->potted, Narrow(coin->x + 10.0), Narrow(coin->y - 20.0));
    const Look look = LookOf(*coin);
    const float scale = Narrow(coin->scale * look.scale);
    Graphics_SetColorizeImages(g, true);
    Image_DrawCellScaledCentre(g, look.picture, Narrow(coin->x + look.right), Narrow(coin->y + look.down), look.cell, scale, scale);
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x435560, 4, Coin_Draw, ebx, s0)
}  // namespace pvzre
