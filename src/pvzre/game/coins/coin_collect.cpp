// What happens when a coin is taken (re/pickups.md, re/objects_life.md).
#include <initializer_list>

#include "game/board/board_originals.h"
#include "game/board/board_walk.h"
#include "game/coins/coin_kinds.h"

namespace pvzre {
bool Board_HasBelt(Board* board);
bool Board_HasFog(Board* board);
int Board_SunOnTheWay(Board* board);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
void SeedPacket_FlashIfReady(Packet* packet);
bool Coin_IsMoney(Coin* coin);
bool Coin_IsSun(Coin* coin);
bool Coin_IsShownInMiddle(Coin* coin);
int Coin_SunWorth(Coin* coin);
void Coin_FanOut(Coin* coin, CoinKind type, int amount);

namespace {
constexpr int kGlow = 92, kPacketGlow = 28, kMoneyArrow = 69;  // the marks it had while it lay there
constexpr int kStars = 70, kPrizeBurst = 103, kPrizeRays = 47;
constexpr int kGardenRoom = 32, kNoChocolateYet = 1000;
constexpr int kAdviceFirstMoney = 2, kNoAdvice = -1;
constexpr int kAboveFog = 800002;

Particles* Burst(Coin& coin, int kind) {
    return App_AddParticles(coin.app, static_cast<float>(coin.x + 30.0), static_cast<float>(coin.y + 30.0), coin.drawOrder + 1, kind);
}

void Tell(Board& board, const char* key, int style, int advice, bool once = false) {
    Text text;
    String_FromC(&text, key);
    if (!once || !board.adviceShown[advice]) {
        if (once) board.adviceShown[advice] = true;
        Message_Show(board.message, &text, style);
        board.advice = advice;
    }
    String_Free(&text);
}

void UnlockMode(Coin& coin) {
    Burst(coin, kStars);
    coin.lying = 0;
    coin.fading = 0;
    Attachment_EndParticlesOfKind(&coin.attachment, kGlow);
    Player& player = *coin.app->player;
    (coin.type == CoinKind::MoreGames ? player.unlockedGames : coin.type == CoinKind::MorePuzzles ? player.unlockedPuzzles : player.unlockedSurvival) = 1;
}

void TakeGardenPlant(Coin& coin) {
    Garden* garden = coin.app->garden;
    const Player& player = *garden->app->player;
    int inGarden = 0;
    for (int i = 0; i < player.potCount; ++i) inGarden += player.pots[i].garden == 0;
    if (inGarden >= kGardenRoom) Tell(*coin.board, g_textFullGarden, 7, kNoAdvice);
    else {
        ++coin.board->gardenPlantsFound;
        Tell(*coin.board, g_textFoundPlant, 7, kNoAdvice);
        Effects_AddParticles(coin.app->effects->particles, static_cast<float>(coin.x + 30.0), static_cast<float>(coin.y + 30.0), coin.drawOrder + 1, kStars);
        ZenGarden_PlacePot(coin.app->garden, &coin.potted);
    }
    coin.lying = 0;
    coin.fading = 0;
}

void TakeChocolate(Coin& coin) {
    ++coin.board->chocolateFound;
    Burst(coin, kStars);
    if (coin.app->player->chocolate < kNoChocolateYet) {
        Tell(*coin.board, g_textFoundChocolate, 9, kNoAdvice);
        coin.app->player->chocolate = kNoChocolateYet + 1;
    } else ++coin.app->player->chocolate;
    coin.lying = 0;
    coin.fading = 15;
}

void SpillMoneyBag(Coin& coin, int amount) {
    App_PlaySoundGroup(coin.app, 31);
    Coin_FanOut(&coin, CoinKind::Gold, amount);
}
void SpillDiamond(Coin& coin) {
    PlaySample(coin.app, g_soundDiamond);
    Coin_FanOut(&coin, CoinKind::Diamond, 1);
}

// The sound of a prize, and the money that comes out of it.
void OpenPrize(Coin& coin, bool endless) {
    App& app = *coin.app;
    if (endless) {
        if (coin.type == CoinKind::PrizeDiamond) SpillDiamond(coin);
        else if (coin.type == CoinKind::PrizeMoneyBag) SpillMoneyBag(coin, 5);
        else return;
        coin.fading = 15;
    } else if (IsVaseLevel(app)) {
        if (coin.type == CoinKind::PrizeTrophy) SpillMoneyBag(coin, 5);
        else if (coin.type == CoinKind::PrizeMoneyBag) SpillMoneyBag(coin, 2);
    } else if (app.mode == Mode::Adventure && coin.board->level == 50) Coin_FanOut(&coin, CoinKind::Diamond, 3);
    else if (coin.type == CoinKind::PrizeGoldFlower) Coin_FanOut(&coin, CoinKind::Diamond, 5);
    else if (IsFirstAdventure(app) && coin.board->level == 4) PlaySample(&app, g_soundShovel);
    else if (IsFirstAdventure(app) && IsOneOf(coin.board->level, 24, 34, 44)) PlaySample(&app, g_soundTap2);
    else if (coin.type == CoinKind::PrizeTrophy) SpillDiamond(coin);
    else if (coin.type == CoinKind::PrizeMoneyBag) SpillMoneyBag(coin, 5);
    else {
        PlaySample(&app, g_soundPacketTaken);
        PlaySample(&app, g_soundTap2);
    }
}

// Taking a prize wins the level.
void TakePrize(Coin& coin, bool endless) {
    OpenPrize(coin, endless);
    Burst(coin, kPrizeBurst);
    Board_LevelWon(coin.board);
    for (int mark : {kPacketGlow, kGlow, kMoneyArrow}) Attachment_EndParticlesOfKind(&coin.attachment, mark);
    if (coin.type == CoinKind::PrizeNote) {
        Burst(coin, kStars);
        coin.fading = 15;
    } else if (!endless && App_Is3D(coin.app)) {
        const float x = static_cast<float>(coin.place.width / 2), y = static_cast<float>(coin.place.height / 2);
        Particles* rays = App_AddParticles(coin.app, x + coin.x, coin.y + y, coin.drawOrder - 1, kPrizeRays);
        Attachment_AddParticles(&coin.attachment, rays, x, y);
    }
    coin.lying = 0;
}

// A packet lying on the lawn goes into the hand.
void TakePacket(Coin& coin) {
    Hand& hand = *coin.board->hand;
    hand.type = coin.plant;
    hand.holds = Holds::LyingPacket;
    hand.coin = coin.id;
    coin.rest = Whole(coin.y);
    coin.fading = 0;
}

// The packets that can be paid for only with this sun light up.
void FlashNewlyPaid(Coin& coin) {
    Board& board = *coin.board;
    for (int i = 0; i < board.bank->count; ++i) {
        Packet& packet = board.bank->packets[i];
        const int cost = Board_PlantCostNow(&board, packet.type, packet.copied), left = Board_SunOnTheWay(&board) + (board.sun - cost);
        if (left >= 0 && left < Coin_SunWorth(&coin)) SeedPacket_FlashIfReady(&packet);
    }
    if (Board_HasFog(&board)) coin.drawOrder = kAboveFog;
}
}  // namespace

void Coin_Collect(Coin* coin) {
    if (coin->gone) return;
    coin->fromX = coin->x;
    coin->fromY = coin->y;
    coin->collected = true;
    // Prizes of the endless puzzles are shown for a moment only.
    const bool endless = IsOneOf(coin->app->mode, Mode::VaseLast, Mode::ZombiePuzzleLast) && Coin_IsShownInMiddle(coin);
    if (IsOneOf(coin->type, CoinKind::MoreGames, CoinKind::MorePuzzles, CoinKind::MoreSurvival)) return UnlockMode(*coin);
    const bool gardenPlant = IsOneOf(coin->type, CoinKind::Present, CoinKind::PrizePresent);
    if (gardenPlant || IsOneOf(coin->type, CoinKind::Chocolate, CoinKind::PrizeChocolate)) {
        gardenPlant ? TakeGardenPlant(*coin) : TakeChocolate(*coin);
        if (endless) {
            Attachment_EndParticlesOfKind(&coin->attachment, kGlow);
            Board_LevelWon(coin->board);
        }
        return;
    }
    if (Coin_IsShownInMiddle(coin)) return TakePrize(*coin, endless);
    if (coin->type == CoinKind::LyingPacket) return TakePacket(*coin);
    Board* board = coin->board;
    if (Coin_IsMoney(coin) && board) board->moneyShown = 1000;
    coin->fading = 0;
    if (Coin_IsSun(coin) && board && !Board_HasBelt(board)) FlashNewlyPaid(*coin);
    Attachment_EndParticlesOfKind(&coin->attachment, kMoneyArrow);
    if (!IsFirstAdventure(*coin->app) || !board || board->level != 11 || !IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold)) return;
    Tell(*board, g_textFirstMoney, 7, kAdviceFirstMoney, true);
}
REPLACE_VOID(0x435DC0, 0, Coin_Collect, ecx)
}  // namespace pvzre
