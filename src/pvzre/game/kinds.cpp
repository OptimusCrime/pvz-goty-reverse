// What a kind of plant, coin or shot is (re/plants.md, re/pickups.md, re/projectiles.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
bool Coin_IsMoney(Coin* coin) { return IsOneOf(coin->type, CoinKind::Silver, CoinKind::Gold, CoinKind::Diamond); }
REPLACE(0x434690, 0, Coin_IsMoney, eax)
bool Coin_IsSun(Coin* coin) { return IsOneOf(coin->type, CoinKind::Sun, CoinKind::SmallSun, CoinKind::LargeSun); }
REPLACE(0x4346B0, 0, Coin_IsSun, eax)
bool Coin_UnlocksMode(Coin* coin) { return IsOneOf(coin->type, CoinKind::MoreGames, CoinKind::MorePuzzles, CoinKind::MoreSurvival); }
REPLACE(0x4346D0, 0, Coin_UnlocksMode, eax)
int Coin_SunWorth(Coin* coin) { return coin->type == CoinKind::Sun ? 25 : coin->type == CoinKind::SmallSun ? 15 : coin->type == CoinKind::LargeSun ? 50 : 0; }
REPLACE(0x436700, 0, Coin_SunWorth, eax)
int Coin_MoneyWorth(CoinKind type) { return type == CoinKind::Silver ? 1 : type == CoinKind::Gold ? 5 : type == CoinKind::Diamond ? 100 : 0; }  // in tens
REPLACE(0x436730, 0, Coin_MoneyWorth, eax)

bool Plant_IsProducer(Plant* plant) { return IsOneOf(plant->type, PlantKind::Sunflower, PlantKind::SunShroom, PlantKind::TwinSunflower); }
REPLACE(0x465D30, 0, Plant_IsProducer, eax)
bool Plant_StandsStill(Plant* plant) { return plant->asleepFlag && plant->app->mode != Mode::Garden && plant->app->mode != Mode::Tree; }
REPLACE(0x469D10, 0, Plant_StandsStill, eax)
// Nothing can touch it: a squash in its jump, flattened, carried off, or removed.
bool Plant_IsAbsent(Plant* plant) {
    const bool inTheAir = plant->type == PlantKind::Squash && IsOneOf(plant->state, PlantState::SquashFalls, PlantState::SquashLands, PlantState::SquashLies);
    return inTheAir || plant->flat || plant->carried == 2 || plant->gone;
}
REPLACE(0x46A310, 0, Plant_IsAbsent, eax)
bool Plant_SleepsByDay(PlantKind type) { return IsOneOf(type, PlantKind::PuffShroom, PlantKind::SunShroom, PlantKind::FumeShroom, PlantKind::HypnoShroom, PlantKind::ScaredyShroom, PlantKind::IceShroom, PlantKind::DoomShroom, PlantKind::SeaShroom, PlantKind::MagnetShroom, PlantKind::GloomShroom); }
REPLACE(0x46E3D0, 0, Plant_SleepsByDay, eax)
bool Plant_FloatsOnWater(PlantKind type) { return IsOneOf(type, PlantKind::LilyPad, PlantKind::TangleKelp, PlantKind::SeaShroom, PlantKind::Cattail); }
REPLACE(0x46E410, 0, Plant_FloatsOnWater, eax)
bool Plant_IsUpgrade(PlantKind type) { return type >= PlantKind::GatlingPea && type <= PlantKind::CobCannon; }
REPLACE(0x46E430, 0, Plant_IsUpgrade, eax)

// Shots that can go over the raised part of the roof only if they did not start up there already.
bool Projectile_PassesRaised(Projectile* shot) {
    return !IsOneOf(shot->way, 6, 9) && IsOneOf(shot->type, ShotKind::Pea, ShotKind::SnowPea, ShotKind::Puff, ShotKind::FirePea, ShotKind::Star) && !shot->startedHigh;
}
REPLACE(0x4750A0, 0, Projectile_PassesRaised, ecx)

// Shots that also hurt what stands around the one they hit. Fire does not spread from vehicles and shields.
bool Projectile_IsSplash(Projectile* shot, Zombie* target) {
    if (shot->type == ShotKind::FirePea && target && (IsOneOf(target->type, ZombieKind::Catapult, ZombieKind::IceMachine) || IsOneOf(target->shield, ShieldKind::Door, ShieldKind::Ladder))) return false;
    return IsOneOf(shot->type, ShotKind::Melon, ShotKind::WinterMelon, ShotKind::FirePea);
}
REPLACE(0x475200, 0, Projectile_IsSplash, eax, ecx)
}  // namespace pvzre
