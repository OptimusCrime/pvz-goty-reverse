// The magnets: the shroom pulls metal off zombies, the gold magnet the money that lies about (re/plants.md, types 31 and 45).
#include <cmath>
#include <cstdlib>

#include "game/plants/plant_parts.h"

namespace pvzre {
bool Plant_IsAbsent(Plant* plant);
bool Coin_IsMoney(Coin* coin);
int Coin_MoneyWorth(CoinKind type);
float Random_Between(float from, float to);
int Zombie_HeadItemStage(Zombie* zombie);
int Zombie_ShieldStage(Zombie* zombie);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);
HeldMetal* Plant_FreeMagnetPlace(Plant* plant);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_PlayIdle(Plant* plant, float rate);

namespace {
constexpr int kSilverHeld = 18;  // what it holds, in the order of the coins: silver, gold, diamond
double Length(double x, double y) { return static_cast<float>(std::sqrt(static_cast<double>(static_cast<float>(x * x + y * y)))); }
int HalfWidth(const void* picture) { return *reinterpret_cast<const int*>(static_cast<const char*>(picture) + 0x24) / 2; }
int HalfHeight(const void* picture) { return *reinterpret_cast<const int*>(static_cast<const char*>(picture) + 0x28) / 2; }
// The middle of the picture where its corner was, moved by a little.
void Centre(HeldMetal& held, const void* picture, double dx = 0, double dy = 0) {
    held.x = static_cast<float>(dx - HalfWidth(picture) + held.x);
    held.y = static_cast<float>(dy - HalfHeight(picture) + held.y);
}
// Where it hangs in the end; the two ways of the original to get a random number around zero.
void HangAt(HeldMetal& held, double x, double y) {
    held.toX = static_cast<float>(Random_Between(-10, 10) + x);
    held.toY = static_cast<float>(Random_Between(-10, 10) + y);
}
void HangAtWide(HeldMetal& held, double x, double y) {
    held.toX = static_cast<float>(static_cast<float>(RandomFloatBelow(20) - 10.0) + x);
    held.toY = static_cast<float>(static_cast<float>(RandomFloatBelow(20) - 10.0) + y);
}
void StartPull(Plant* plant) {
    plant->state = PlantState::MagnetPulls;
    plant->stateTime = 1500;
    Plant_PlayTrack(plant, "anim_shooting", kHold, 12, 20);
    App_PlaySoundGroup(plant->app, 42);
}
// Has this zombie something of metal, and is it one the magnet can reach at all?
bool HasMetal(const Zombie& z) {
    if (IsOneOf(z.state, ZombieState::DiggerTunnels, ZombieState::DiggerDizzy, ZombieState::DiggerWalksBack) || z.type == ZombieKind::Pogo) return z.facesRight;
    return IsOneOf(z.headItem, HeadItem::Bucket, HeadItem::Helmet) || IsOneOf(z.shield, ShieldKind::Door, ShieldKind::Ladder) || z.state == ZombieState::BoxWinds;
}
}  // namespace

// Takes the thing off: bucket, helmet, screen door, ladder, pogo stick, music box or pickaxe. Worn ones look worn on the magnet, too.
void Plant_MagnetPull(Plant* plant, Zombie* z) {
    StartPull(plant);
    HeldMetal& held = *Plant_FreeMagnetPlace(plant);
    if (z->headItem == HeadItem::Bucket) {
        const int stage = z->headItemHealth < z->headItemFull / 3 ? 2 : z->headItemHealth < 2 * z->headItemFull / 3 ? 1 : 0;
        z->headItem = HeadItem::None;
        z->headItemHealth = 0;
        Zombie_TrackPosition(z, "anim_bucket", &held.x, &held.y);
        Zombie_HideTrack(z, "anim_bucket", -1);
        Zombie_HideTrack(z, "anim_hair", 0);
        Centre(held, g_pictureBucket);
        HangAtWide(held, 25, 20);
        held.kind = 1 + stage;
    } else if (z->headItem == HeadItem::Helmet) {
        const int stage = Zombie_HeadItemStage(z);
        z->headItem = HeadItem::None;
        z->headItemHealth = 0;
        Zombie_TrackPosition(z, "zombie_football_helmet", &held.x, &held.y);
        Zombie_HideTrack(z, "zombie_football_helmet", -1);
        Zombie_HideTrack(z, "anim_hair", 0);
        held.x = static_cast<float>(z->x + 37.0);
        held.y = static_cast<float>(z->y - 60.0);
        HangAtWide(held, 20, 20);
        held.kind = 4 + stage;
    } else if (z->shield == ShieldKind::Door) {
        const int stage = Zombie_ShieldStage(z);
        Zombie_ClearShield(z);
        z->state = ZombieState::Walks;
        if (!z->eating) Zombie_ChooseWalkAnimation(z, 0);
        Zombie_TrackPosition(z, "anim_screendoor", &held.x, &held.y);
        Centre(held, g_pictureScreenDoor);
        HangAtWide(held, 30, 0);
        held.kind = 7 + stage;
    } else if (z->shield == ShieldKind::Ladder) {
        const int stage = Zombie_ShieldStage(z);
        Zombie_ClearShield(z);
        held.x = static_cast<float>(z->x + 31.0);
        held.y = static_cast<float>(z->y + 20.0);
        held.x = static_cast<float>(static_cast<double>(held.x) - Image_CellWidth(g_pictureLadder) / 2);
        held.y = static_cast<float>(static_cast<double>(held.y) - Image_CellHeight(g_pictureLadder) / 2);
        HangAt(held, 30, 0);
        held.kind = 14 + stage;
    } else if (z->type == ZombieKind::Pogo) {
        Zombie_LosePogo(z, 0x10);
        Zombie_TrackPosition(z, "Zombie_pogo_stick", &held.x, &held.y);
        Centre(held, g_picturePogoStick, 40, 84);
        HangAt(held, 44, 10);
        held.kind = z->hasArm ? 10 : 12;
    } else if (z->state == ZombieState::BoxWinds) {
        Zombie_Release(z);
        Zombie_StartWalkAnimation(z);
        z->state = ZombieState::Walks;
        Zombie_SetTrackPicture(z, "Zombie_jackbox_box");
        Zombie_SetTrackPicture(z, "Zombie_jackbox_handle");
        Zombie_TrackPosition(z, "Zombie_jackbox_box", &held.x, &held.y);
        Centre(held, g_pictureMusicBox);
        HangAt(held, 20, 15);
        held.kind = 13;
    } else if (z->type == ZombieKind::Digger) {
        Zombie_LosePickaxe(z);
        Zombie_TrackPosition(z, "Zombie_digger_pickaxe", &held.x, &held.y);
        Centre(held, g_picturePickaxe);
        HangAt(held, 45, 15);
        held.kind = 21;
    }
}
REPLACE_VOID(0x4679A0, 0, Plant_MagnetPull, ecx, eax)

// What it holds comes nearer; when it has rested it looks for the next thing: the nearest zombie with metal within reach, else a ladder.
void Plant_UpdateMagnet(Plant* plant) {
    const Rect& place = plant->place;
    Board* board = plant->board;
    for (HeldMetal& held : plant->metal) {
        if (!held.kind) continue;
        const float dx = static_cast<float>(static_cast<double>(place.x) + held.toX - held.x), dy = static_cast<float>(static_cast<double>(place.y) + held.toY - held.y);
        if (Length(dx, dy) < 20) continue;
        held.x = static_cast<float>(dx * static_cast<double>(0.05f) + held.x);
        held.y = static_cast<float>(static_cast<double>(0.05f) * dy + held.y);
    }
    const auto standStillInPuzzle = [plant] { if (App_IsZombiePuzzle(plant->app)) FindAnimation(plant->app, plant->animations[0])->rate = 0; };
    if (plant->state == PlantState::MagnetRests) {
        if (plant->stateTime) return;
        plant->state = PlantState::Ready;
        Plant_PlayTrack(plant, "anim_idle", kLoop, RandomRate(5, 10), 30);
        standStillInPuzzle();
        plant->metal[0].kind = 0;
        return;
    }
    if (plant->state == PlantState::MagnetPulls) {
        if (FindAnimation(plant->app, plant->animations[0])->loops <= 0) return;
        Plant_PlayTrack(plant, "anim_nonactive_idle2", kLoop, 2, 20);
        standStillInPuzzle();
        plant->state = PlantState::MagnetRests;
        return;
    }

    Zombie* nearest = nullptr;
    float least = 0;
    for (Zombie& z : Zombies{board}) {
        Rect body;
        Zombie_HitBox(&body, &z);
        const int rowsApart = z.row - plant->row;
        if (z.turned || !z.hasHead || z.heightKind != HeightKind::Ground || z.state == ZombieState::RisesFromGrave || z.gone || IsOneOf(z.state, ZombieState::Dying, ZombieState::Burnt, ZombieState::Mown) || body.x > 800 || rowsApart < -2 || rowsApart > 2 || !HasMetal(z)) continue;
        if (!Rect_NearCircle(&body, place.x, place.y + 20, z.eating ? 320 : 270)) continue;
        const double away = Length(static_cast<double>(Whole(body.x)) - Whole(place.x), static_cast<double>(Whole(body.y)) - Whole(place.y));
        const float worth = static_cast<float>((rowsApart < 0 ? -rowsApart : rowsApart) * 80.0 + away);
        if (!nearest || worth < least) { nearest = &z; least = worth; }
    }
    if (nearest) { Plant_MagnetPull(plant, nearest); return; }

    GridItem* ladder = nullptr;
    for (GridItem& item : GridItems{board}) {
        if (item.type != ItemKind::Ladder) continue;
        const int rows = std::abs(item.row - plant->row), columns = std::abs(item.column - plant->column), most = columns > rows ? columns : rows;
        if (most > 2) continue;
        const float worth = static_cast<float>(rows * static_cast<double>(0.05f) + most);
        if (!ladder || worth < least) { ladder = &item; least = worth; }
    }
    if (!ladder) return;
    StartPull(plant);
    GridItem_Remove(ladder);
    HeldMetal& held = *Plant_FreeMagnetPlace(plant);
    held.x = Whole(Board_ColumnToPixelX(board, ladder->column, ladder->row) + 40);
    held.y = Whole(Board_ColumnToPixelY(board, ladder->column, ladder->row));
    HangAtWide(held, 10, 0);
    held.kind = 17;
}
REPLACE_VOID(0x468150, 4, Plant_UpdateMagnet, s0)

// While another one is in the first half of its pull this one waits.
bool Plant_OtherCoinMagnetStarts(Plant* plant) {
    for (Plant& other : Plants{plant->board})
        if (!Plant_IsAbsent(&other) && other.type == PlantKind::GoldMagnet && other.state == PlantState::MagnetPulls && BodyOf(&other).at < 0.5) return true;
    return false;
}
REPLACE(0x468990, 0, Plant_OtherCoinMagnetStarts, edi)

// The nearest coin that has been there for a while and is not on its way already.
Coin* Plant_FindCoinToPull(Plant* plant) {
    Coin* best = nullptr;
    float bestAway = 0;
    for (Coin& coin : Coins{plant->board}) {
        if (!Coin_IsMoney(&coin) || coin.way == 5 || coin.collected || coin.age < 50) continue;
        const float x = static_cast<float>(plant->place.x + 40.0), y = static_cast<float>(plant->place.y + 40.0);
        const float coinX = static_cast<float>(static_cast<double>(coin.place.width / 2) + coin.x), coinY = static_cast<float>(static_cast<double>(coin.place.height / 2) + coin.y);
        const float away = static_cast<float>(Length(static_cast<double>(coinX) - x, static_cast<double>(coinY) - y));
        if (!best || away < bestAway) { best = &coin; bestAway = away; }
    }
    return best;
}
REPLACE(0x468750, 0, Plant_FindCoinToPull, edi)

// Fills its places with coins: they are no coins any more then, but things it holds.
void Plant_PullCoin(Plant* plant) {
    while (HeldMetal* place = Plant_FreeMagnetPlace(plant)) {
        Coin* coin = Plant_FindCoinToPull(plant);
        if (!coin) return;
        place->x = static_cast<float>(coin->x + 15.0);
        place->y = static_cast<float>(coin->y + 15.0);
        place->toX = Random_Between(20, 40);
        place->toY = static_cast<float>(Random_Between(-20, 0) + 20.0);
        if (coin->type >= CoinKind::Silver && coin->type <= CoinKind::Diamond) place->kind = kSilverHeld + static_cast<int>(coin->type) - 1;
        coin->gone = true;
        if (coin->attachment) {
            Attachment* attached = g_effects->attachments->Find(coin->attachment);
            coin->attachment = 0;
            if (attached) Attachment_Free(attached);
        }
    }
}
REPLACE_VOID(0x468870, 0, Plant_PullCoin, eax)

void Plant_UpdateGoldMagnet(Plant* plant) {
    Animation& body = BodyOf(plant);
    bool onTheWay = false;
    CoinKind coin = CoinKind::None;  // kind of the last coin that arrived; anything else would count as another one like it, but it never holds anything else
    for (HeldMetal& held : plant->metal) {
        if (!held.kind) continue;
        const float dx = static_cast<float>(static_cast<double>(plant->place.x) + held.toX - held.x), dy = static_cast<float>(static_cast<double>(plant->place.y) + held.toY - held.y);
        const double away = Length(dx, dy);
        if (away < 20) {
            if (held.kind >= kSilverHeld && held.kind < kSilverHeld + 3) coin = static_cast<CoinKind>(held.kind - kSilverHeld + 1);
            const int worth = Coin_MoneyWorth(coin);
            int& money = plant->app->player->money;
            constexpr int kMost = 99999;
            money += worth;
            money = money > kMost ? kMost : money < 0 ? 0 : money;
            plant->board->coinsCollected += worth;
            App_PlaySoundGroup(plant->app, 31);
            held.kind = 0;
            continue;
        }
        const float near = static_cast<float>(static_cast<double>(static_cast<float>(away - 300)) / -300.0f);  // 0 at 300 pixels, 1 at none
        const float part = near <= 0 ? 0.02f : near >= 1 ? 0.05f : static_cast<float>(near * static_cast<double>(0.030000001f) + 0.02f);
        held.x = static_cast<float>(static_cast<double>(part) * dx + held.x);
        held.y = static_cast<float>(static_cast<double>(part) * dy + held.y);
        onTheWay = true;
    }
    if (plant->state == PlantState::MagnetRests) {
        if (plant->stateTime == 0) plant->state = PlantState::Ready;
    } else if (plant->state == PlantState::MagnetPulls) {
        if (Reanim_PassedTime(&body, 0.4f)) {
            App_PlaySoundGroup(plant->app, 42);
            Plant_PullCoin(plant);
        }
        if (body.loops > 0 && !onTheWay) {
            Plant_PlayIdle(plant, 14);
            plant->state = PlantState::MagnetRests;
            plant->stateTime = RandomBelow(101) + 200;
        }
    } else if (!Plant_OtherCoinMagnetStarts(plant) && RandomBelow(50) == 0 && Plant_FindCoinToPull(plant)) {
        plant->board->moneyShown = 1000;
        plant->state = PlantState::MagnetPulls;
        Plant_PlayTrack(plant, "anim_attract", kHold, 12, 20);
    }
}
REPLACE_VOID(0x468A40, 0, Plant_UpdateGoldMagnet, eax)
}  // namespace pvzre
