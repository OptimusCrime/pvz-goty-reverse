// What single modes do with the waves and the weather: storm, seeds from the sky, repeated waves, the hammer (re/minigames.md, re/puzzles.md).
#include "game/modes/mode_shared.h"

namespace pvzre {
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
void Challenge_PlaceGraveInWave(Challenge* challenge);

namespace {
constexpr int kInPlay = 3, kIsLost = 4;  // App::state
bool IsOneTimeZombie(ZombieKind kind) { return IsOneOf(kind, ZombieKind::Flag, ZombieKind::OwnFace); }

// How many kinds of plants a player of this level can have.
int PlantsUpToLevel(const App& app) {
    const int level = app.player->level;
    if ((app.player && app.player->finished > 0) || level > 50) return 49;
    const int part = (level - 1) / 10, inPart = (level - 1) % 10 + 1;
    const int count = inPart + part * 8 - (inPart >= 10 ? 2 : inPart >= 5 ? 1 : 0);  // two levels of a part bring something else than a plant
    return count > 40 ? 40 : count;
}
}  // namespace

void Challenge_WaveStarted(Challenge* challenge) {
    App& app = *challenge->app;
    if (WavesGoOn(app) && challenge->board->wavesStarted == challenge->board->waves) {  // the last wave comes again, without its flag
        challenge->board->wavesStarted = challenge->board->waves - 1;
        for (int i = 0; i < 50; ++i) {
            ZombieKind& kind = challenge->board->plan[challenge->board->wavesStarted][i];
            if (kind == ZombieKind{-1}) break;
            if (IsOneTimeZombie(kind)) kind = ZombieKind::Ordinary;
        }
    }
    Board* board = challenge->board;
    const bool big = Board_IsBigWave(board, board->wavesStarted);
    if (app.mode == Mode::Graves && board->wavesStarted != board->waves - 1) {
        if (big) Board_SpawnHidden(board);
        else if (board->wavesStarted > 5) Challenge_PlaceGraveInWave(challenge);
    }
    const Mode mode = challenge->app->mode;
    if (IsSurvival(mode) && challenge->board->scene == Scene::Night && challenge->board->wavesStarted == challenge->board->waves - 1) {
        if (Board_CountGraves(challenge->board) < (mode <= Mode::SurvivalNormalLast ? 8 : 12)) Challenge_PlaceGraveInWave(challenge);
    }
    if (IsBungeeLevel(*challenge->app) && big) {
        NamedText text(names::bungeesCome);
        Message_Show(challenge->board->message, &text, kAdviceStyle);
        challenge->board->advice = -1;
    }
}
REPLACE_VOID(0x42A350, 0, Challenge_WaveStarted, ecx)

// Lightning: three ways it can flash, each with thunder at its moments.
void Challenge_UpdateStorm(Challenge* challenge) {
    enum Flash { kTwice = 5, kEarly = 6, kLate = 7 };
    constexpr int kEarlyAt = 300, kLateAt = 150, kSoundThunder = 0x11;
    if (challenge->board->paused) {
        if (challenge->stateTime == 1) return;
        if (challenge->stateTime == kLateAt && challenge->state == kTwice) { challenge->stateTime = 1; return; }
    }
    const int left = --challenge->stateTime, flash = challenge->state;
    if ((left == kEarlyAt && IsOneOf(flash, kTwice, kEarly)) || (left == kLateAt && IsOneOf(flash, kTwice, kLate))) PlaySound(challenge->app, kSoundThunder);
    if (left > 0) return;
    App& app = *challenge->app;
    if (app.state == kIsLost) {
        challenge->stateTime = RandomBelow(101) + 100;
        challenge->state = kLate;
        return;
    }
    if (app.state != kInPlay) { challenge->stateTime = challenge->state = 0; return; }
    for (Zombie& z : Each<Zombie>(app.board)) {
        if (z.type != ZombieKind::Yeti) continue;  // it is not to pass unseen
        challenge->stateTime = RandomBelow(101) + 350;
        challenge->state = RandomBelow(3) + kTwice;
        return;
    }
    challenge->stateTime = RandomBelow(RandomBelow(2) != 0 ? 101 : 451) + 450;
    challenge->state = RandomBelow(3) + kTwice;
}
REPLACE_VOID(0x4271D0, 0, Challenge_UpdateStorm, edi)

// A packet falls from the sky with any plant that is of use; lily pads oftener while there are few.
void Challenge_UpdateRainingSeeds(Challenge* challenge) {
    if (!IsPlaying(*challenge->board) || --challenge->stateTime != 0) return;
    challenge->stateTime = RandomBelow(500) + 500;
    constexpr int kPacket = 16, kFromSky = 1;
    Coin* packet = Board_AddCoin(challenge->board, RandomBelow(550) + 100, 60, kPacket, kFromSky);
    bool useful = false;
    while (!useful) {
        const PlantKind drawn{RandomBelow(PlantsUpToLevel(*challenge->app))};
        packet->plant = drawn;
        if (Board_PlantFitsScene(challenge->board, drawn) != 0) continue;
        App* app = challenge->app;
        if (!(drawn == PlantKind::GatlingPea ? app->player->bought[0] > 0 : App_HasSeed(app, drawn))) continue;
        useful = !IsUpgrade(drawn) && !IsOneOf(drawn, PlantKind::Sunflower, PlantKind::SunShroom, PlantKind::CoffeeBean, PlantKind::UmbrellaLeaf, PlantKind::Imitater);
    }
    int pads = 0;
    for (Plant& p : Each<Plant>(challenge->board)) if (p.type == PlantKind::LilyPad) ++pads;
    const int chance = Curve_WholeNumber(0, 18, pads, 30, 1, 1);
    if (RandomBelow(100) < chance) packet->plant = PlantKind::LilyPad;
}
REPLACE_VOID(0x426FE0, 0, Challenge_UpdateRainingSeeds, ebx)

// The kinds of zombies of a survival round, always the same for a level's seed: one or two more every round.
void Challenge_AllowRandomZombies(Challenge* challenge) {
    bool* allowed = challenge->board->allowed;
    allowed[static_cast<int>(ZombieKind::Ordinary)] = true;
    Generator generator;
    Random_ConstructSeeded(&generator, Board_LevelSeed(challenge->board));
    allowed[static_cast<int>(Random_NextBelowPublic(&generator, 5) == 0 ? ZombieKind::Newspaper : ZombieKind::Cone)] = true;
    int left = challenge->rounds + 1 >= 9 ? 9 : challenge->rounds + 1;
    while (left > 0) {
        const ZombieKind kind{Random_NextBelowPublic(&generator, 34)};
        Board* board = challenge->board;
        const Mode mode = challenge->app->mode;
        if (board->allowed[static_cast<int>(kind)]) continue;
        const bool roof = IsOneOf(board->scene, Scene::Roof, Scene::RoofNight);
        if (IsOneOf(kind, ZombieKind::Snorkel, ZombieKind::DolphinRider) && !IsOneOf(board->scene, Scene::Pool, Scene::Fog)) continue;
        if (roof && IsOneOf(kind, ZombieKind::Digger, ZombieKind::Dancer)) continue;
        if (Board_IsPlainNight(board) && kind == ZombieKind::IceMachine) continue;
        if (!roof && !IsEndlessSurvival(mode) && kind == ZombieKind::Bungee) continue;
        if (Board_FlagsDone(board) < 4 && IsOneOf(kind, ZombieKind::Giant, ZombieKind::IceMachine)) continue;
        if (Board_FlagsDone(board) < 10 && kind == ZombieKind::RedEyedGiant) continue;
        if (IsMode(mode, Mode{1}, Mode{3}) && kind > ZombieKind::Snorkel) continue;
        if (IsOneOf(kind, ZombieKind::BobsledTeam, ZombieKind::BackupDancer, ZombieKind::Imp, ZombieKind::DuckyTube, ZombieKind::PeaHead, ZombieKind::NutHead,
                    ZombieKind::TallNutHead, ZombieKind::JalapenoHead, ZombieKind::GatlingHead, ZombieKind::SquashHead, ZombieKind::Yeti)) continue;
        board->allowed[static_cast<int>(kind)] = true;
        --left;
    }
}
REPLACE_VOID(0x429210, 4, Challenge_AllowRandomZombies, s0)

// The hammer comes down: the frontmost zombie under it loses its bucket or cone, or its life.
void Hammer_HitZombie(Challenge* challenge, int x, int y) {
    constexpr int kSoundSwing = 0x2F, kSoundHit = 0x30, kSoundCone = 0x3A, kSoundBucket = 0x2E, kParticlesHit = 15, kDamage = 900;
    enum HeadItem { kNothing = 0, kCone = 1, kBucket = 2 };
    AnimationOf(challenge->app, challenge->board->hand->hammer).at = 0.2f;
    PlaySound(challenge->app, kSoundSwing);
    Zombie* hit = nullptr;
    for (Zombie& z : Each<Zombie>(challenge->board)) {
        if (z.gone || IsDying(z)) continue;
        Rect box;
        Zombie_HitBox(&box, &z);
        box.height -= 50;
        if (Rect_NearCircle(&box, x, y - 20, 45) && (!hit || z.drawOrder >= hit->drawOrder)) hit = &z;
    }
    if (!hit) return;
    if (hit->headItem != kNothing) {
        if (hit->headItem == kBucket) PlaySound(challenge->app, kSoundBucket);
        else if (hit->headItem == kCone) PlaySound(challenge->app, kSoundCone);
        Zombie_DamageHeadItem(hit, kDamage, 0);
        return;
    }
    PlaySound(challenge->app, kSoundHit);
    AddParticles(challenge->app, static_cast<float>(x - 3.0), static_cast<float>(y + 9.0), 800000, kParticlesHit);
    Zombie_Remove(hit);
    Zombie_DropLoot(hit);
    Board_ClearPointer(challenge->board);
}
REPLACE_VOID(0x425650, 12, Hammer_HitZombie, s0, s1, s2)

// A flash of rain: two drops on the ground and one ring in the water, each at another place, size and strength.
void Challenge_UpdateRain(Challenge* challenge) {
    constexpr int kAnimationRing = 0x71, kAnimationDrop = 0x72, kOrder = 200000, kChoosesSeeds = 2;
    if (--challenge->untilDrops >= 0) return;
    const Intro& intro = *challenge->board->intro;
    if (intro.app->state == kChoosesSeeds && !intro.loaded) return;
    static constexpr struct { int kind; float down; double top; int faintest; float more; } kDrops[] = {
        {kAnimationDrop, 150, 90, 100, 0.5000000596046448f}, {kAnimationRing, 120, 290, 50, 0.4000000357627869f}, {kAnimationDrop, 130, 450, 100, 0.5000000596046448f}};
    for (const auto& d : kDrops) {
        const float x = static_cast<float>(RandomFloatBelow(700) + 40.0), y = static_cast<float>(RandomFloatBelow(d.down) + d.top);
        Animation* drop = App_AddReanim(challenge->app, x, y, kOrder, d.kind);
        const int strength = RandomBelow(101) + d.faintest;
        const float size = static_cast<float>(RandomFloatBelow(d.more) + static_cast<double>(0.7f));
        drop->tint[0] = drop->tint[1] = drop->tint[2] = 255;
        drop->tint[3] = strength;
        drop->scaleX = drop->scaleY = size;
    }
    challenge->untilDrops = RandomBelow(11) + 10;
}
REPLACE_VOID(0x430090, 0, Challenge_UpdateRain, edi)
}  // namespace pvzre
