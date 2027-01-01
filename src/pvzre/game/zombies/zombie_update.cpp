// Zombies: what each update does with one (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr float kSlowedPart = 0.4f;
float OwnSpeed(Zombie* zombie) { return Zombie_IsSlowed(zombie) ? static_cast<float>(static_cast<Real>(zombie->speed) * kSlowedPart) : zombie->speed; }
// Dust behind its feet at two moments of a round.
void Dust(Zombie* zombie, Animation* a, float first, float second) {
    const auto puff = [&](float at, int x, int y) {
        if (Reanim_PassedTime(a, at)) App_AddParticles(zombie->app, static_cast<float>(zombie->place.x + x), static_cast<float>(zombie->place.y + y), zombie->drawOrder - 1, 98);
    };
    puff(first, 81, 106);
    puff(second, 87, 110);
}
}

void Zombie_Walk(Zombie* zombie) {
    if (Zombie_SpeedNow(zombie)) return;
    const ZombieState state = zombie->state; const Z type = zombie->type;
    Animation* a = BodyOf(zombie);
    if (!a) {  // by its own speed, or only with some of the old pictures
        const bool glides = IsOneOf(state, ZombieState::PoleLeaps, ZombieState::DiggerTunnels) || IsOneOf(type, Z::Dancer, Z::BackupDancer, Z::BobsledTeam, Z::Pogo, Z::DolphinRider, Z::Balloon) || (type == Z::Snorkel && zombie->inWater);
        const int frame = zombie->frame;
        if (!glides && !(frame >= 0 && frame <= 2) && !(frame >= 6 && frame <= 8)) return;
        const float speed = OwnSpeed(zombie);
        zombie->x = static_cast<float>(Zombie_WalksRight(zombie) ? static_cast<Real>(zombie->x) + speed : static_cast<Real>(zombie->x) - speed);
        return;
    }
    float speed;
    if (Zombie_IsBouncing(zombie) || IsOneOf(state, ZombieState::BalloonFlies, ZombieState::DolphinRides, ZombieState::SnorkelSwims) || type == Z::Catapult) speed = OwnSpeed(zombie);
    else if (type == Z::IceMachine || IsOneOf(state, ZombieState::DiggerTunnels, ZombieState::DolphinLeaps, ZombieState::PoleLeaps, ZombieState::SnorkelDives) || Zombie_BobsledPosition(zombie) != -1) speed = zombie->speed;
    else if (Reanim_HasTrack(a, "_ground")) speed = static_cast<float>(static_cast<Real>(Reanim_GroundSpeed(a)) * zombie->size);
    else speed = OwnSpeed(zombie);
    const bool right = Zombie_WalksRight(zombie) || state == ZombieState::DancerComesIn;
    zombie->x = static_cast<float>(right ? static_cast<Real>(zombie->x) + speed : static_cast<Real>(zombie->x) - speed);
    if (type == Z::Football && zombie->wave != -4) Dust(zombie, a, 0.03f, 0.61f);
    if (state == ZombieState::PoleRuns) Dust(zombie, a, 0.16f, 0.67f);
}
REPLACE_VOID(0x53F440, 0, Zombie_Walk, esi)

void Zombie_UpdateWalk(Zombie* zombie) {
    if (IsOneOf(zombie->type, Z::Bungee, Z::Boss) || zombie->state == ZombieState::RisesFromGrave || zombie->heightKind == HeightKind::Swims) return;
    Zombie_Walk(zombie);
    if (IsOneOf(zombie->type, Z::IceMachine, Z::Catapult) && !zombie->broken) Zombie_CrushPlantAhead(zombie);
    if (zombie->blownAway) {
        zombie->x = static_cast<float>(zombie->x + 10.0);
        if (zombie->place.x > 850) return Zombie_DieWithLoot(zombie);
    }
    if (zombie->heightKind != HeightKind::Ground) return;
    // up or down to its row by at most 1
    const float target = Zombie_PosYForRow(zombie, zombie->row);
    const Real way = static_cast<Real>(target) - zombie->y;
    if (way > 0) zombie->y = static_cast<float>(zombie->y + (way > 1 ? 1.0_r : Real(way)));
    else if (way < 0) zombie->y = static_cast<float>(zombie->y - (-way > 1 ? 1.0_r : Real(-way)));
}
REPLACE_VOID(0x53F730, 0, Zombie_UpdateWalk, eax)

void Zombie_Update(Zombie* zombie) {
    ++zombie->age;
    App* app = zombie->app;
    const bool shown = !Zombie_IsOnBoard(zombie);  // in the almanac or the main menu, where there may be no level
    const Intro* intro = zombie->board ? zombie->board->intro : nullptr;
    const auto inFilm = [&] { return !shown && IsOneOf(intro->app->mode, Mode::Advert, Mode::Credits) && !intro->done; };
    if (!(app->state == AppState::Intro && zombie->type == Z::Boss) && !inFilm() && app->state != AppState::Playing && !shown && zombie->wave != -4) return;
    if (zombie->state == ZombieState::Burnt) {
        if (--zombie->stateTime == 0) Zombie_DieWithLoot(zombie);
    } else if (zombie->state == ZombieState::Mown) Zombie_UpdateState3(zombie);
    else if (zombie->state == ZombieState::Dying) {
        Zombie_UpdateDying(zombie);
        Zombie_Walk(zombie);
    } else {
        if (zombie->stateTime > 0 && !Zombie_IsHeld(zombie)) --zombie->stateTime;
        if (app->state == AppState::Lost) {
            if (intro->time > 1500) { Zombie_IntroRoofOffset(zombie); Zombie_Walk(zombie); }
        } else if (Zombie_IsOnBoard(zombie)) Zombie_UpdateAlive(zombie);
        if (zombie->type == Z::Bungee) Zombie_UpdateType20(zombie);
        if (zombie->type == Z::Pogo) Zombie_UpdateType18(zombie);
        Zombie_UpdateFrame(zombie);
    }
    --zombie->flash;
    if (zombie->shieldFlash > 0) --zombie->shieldFlash;
    if (zombie->shieldShake > 0) --zombie->shieldShake;
    if (zombie->fade > 0 && --zombie->fade == 0) Zombie_Remove(zombie);
    zombie->place.x = static_cast<int>(zombie->x);
    zombie->place.y = static_cast<int>(zombie->y);
    Attachment_UpdateAtPlace(&zombie->attached, zombie->x, zombie->y);
    Zombie_UpdateAnimation(zombie);
}
REPLACE_VOID(0x53F850, 0, Zombie_Update, eax)

void Zombie_UpdateByType(Zombie* zombie) {
    if (zombie->heightKind == HeightKind::OnLadder) Zombie_ClimbLadder(zombie);
    if (zombie->heightKind == HeightKind::Swims) Zombie_UpdateAquarium(zombie);
    if (IsOneOf(zombie->heightKind, HeightKind::Sinks, HeightKind::LeavesWater) || zombie->inWater) Zombie_UpdateFalling(zombie);
    if (IsOneOf(zombie->heightKind, HeightKind::GoesUp, HeightKind::GoesDown)) Zombie_UpdateClimb(zombie);
    if (zombie->heightKind == HeightKind::Falls) Zombie_UpdateFallingBodies(zombie);
    if (zombie->heightKind == HeightKind::StreetRoof) Zombie_IntroRoofOffset(zombie);
    switch (zombie->type) {
        case Z::PoleVaulter: Zombie_UpdatePoleVaulter(zombie); break;
        case Z::Catapult: Zombie_UpdateCatapult(zombie); break;
        case Z::DolphinRider: Zombie_UpdateDolphinRider(zombie); break;
        case Z::Snorkel: Zombie_UpdateSnorkel(zombie); break;
        case Z::Balloon: Zombie_UpdateBalloon(zombie); break;
        case Z::Newspaper: Zombie_UpdateNewspaper(zombie); break;
        case Z::Digger: Zombie_UpdateDigger(zombie); break;
        case Z::JackInTheBox: Zombie_UpdateJackInTheBox(zombie); break;
        case Z::Giant: case Z::RedEyedGiant: Zombie_UpdateGargantuar(zombie); break;
        case Z::BobsledTeam: Zombie_UpdateBobsled(zombie); break;
        case Z::IceMachine: Zombie_UpdateZamboni(zombie); break;
        case Z::Ladder: Zombie_UpdateLadder(zombie); break;
        case Z::Yeti: Zombie_TurnBackType19(zombie); break;
        case Z::Dancer: Zombie_UpdateDancer(zombie); break;
        case Z::BackupDancer: Zombie_BackupDancerRises(zombie); break;
        case Z::Imp: Zombie_UpdateThrownImp(zombie); break;
        case Z::PeaHead: Zombie_UpdatePeaHead(zombie); break;
        case Z::JalapenoHead: Zombie_UpdateJalapenoHead(zombie); break;
        case Z::GatlingHead: Zombie_UpdateGatlingHead(zombie); break;
        case Z::SquashHead: Zombie_UpdateSquashHead(zombie); break;
        default: break;
    }
}
REPLACE_VOID(0x53FAF0, 0, Zombie_UpdateByType, eax)

// The yeti turns back when its time is up.
void Zombie_TurnBackType19(Zombie* zombie) {
    if (zombie->turned || !zombie->hasHead || zombie->gone || zombie->state != ZombieState::Walks || zombie->stateTime != 0) return;
    zombie->state = ZombieState::YetiLeaves;
    zombie->facesRight = false;
    Zombie_StartWalkAnimation(zombie);
}
REPLACE_VOID(0x53F2E0, 0, Zombie_TurnBackType19, eax)

// Through on the left, or off the lawn on the right.
void Zombie_CheckGotThrough(Zombie* zombie) {
    if (Zombie_WalksRight(zombie) && zombie->x > 850) return Zombie_Remove(zombie);
    const Z type = zombie->type;
    const int limit = IsOneOf(type, Z::Giant, Z::RedEyedGiant, Z::PoleVaulter) ? -150 : IsOneOf(type, Z::Catapult, Z::Football, Z::IceMachine) ? -175
        : IsOneOf(type, Z::BackupDancer, Z::Dancer, Z::Snorkel) ? -130 : -100;
    if (zombie->place.x <= limit && zombie->hasHead) {
        if (IsZombiePuzzle(*zombie->app)) Zombie_Remove(zombie);
        else Board_ZombieGotThrough(zombie->board, zombie);
    }
    if (zombie->place.x <= limit + 70 && !zombie->hasHead) Zombie_TakeDamage(zombie, 9, 1800);
}
REPLACE_VOID(0x53FC60, 0, Zombie_CheckGotThrough, esi)

namespace {
// One groan now and then, the rarer the more of them there are.
void Groan(Zombie* zombie) {
    constexpr int kGroupGiant = 70, kGroan = 11, kOtherGroan = 12, kWordGroan = 13;
    if (--zombie->soundTime != 0 || RandomBelow(static_cast<int>(zombie->board->zombies.live)) != 0 || !zombie->hasHead || zombie->type == Z::Boss || Board_IsEnding(zombie->board)) return;
    const float pitch = IsSmallZombieLevel(*zombie->app) ? Random_Between(40, 50) : 0.0f;
    if (zombie->type == Z::Giant) App_PlaySoundGroup(zombie->app, kGroupGiant);
    else App_PlaySound(zombie->app, zombie->otherFace ? kOtherGroan : zombie->app->otherGroans ? kWordGroan : kGroan, pitch);
    zombie->soundTime = RandomBelow(1000) + 500;
}
// Without its head, and as a vehicle nearly broken, it loses health by itself.
void Fade(Zombie* zombie) {
    if (Zombie_IsDying(zombie) || zombie->wave == -4) return;
    if (zombie->hasHead && !(IsOneOf(zombie->type, Z::IceMachine, Z::Catapult) && zombie->health < 200)) return;
    const int damage = zombie->fullHealth >= 500 ? 3 : zombie->type == Z::Yeti ? 10 : 1;
    if (RandomBelow(5) == 0) Zombie_TakeDamage(zombie, 9, damage);
}
}

void Zombie_UpdateAlive(Zombie* zombie) {
    constexpr int kIceBreaks = 58;
    Groan(zombie);
    if (zombie->frozen > 0 && --zombie->frozen == 0) { Zombie_EndFreeze(zombie); Zombie_AttachParticles(zombie, 75, 106, kIceBreaks); }
    if (zombie->slowed > 0 && --zombie->slowed == 0) Zombie_SetAnimationSpeed(zombie);
    if (zombie->held > 0 && --zombie->held == 0) Zombie_EndHold(zombie);
    if (zombie->state == ZombieState::RisesFromGrave) return Zombie_RiseStep(zombie);
    if (!Zombie_IsHeld(zombie)) {
        Zombie_UpdateByType(zombie);
        Zombie_UpdateWalk(zombie);
        Zombie_UpdateEating(zombie);
        Zombie_CheckEating(zombie);
        Zombie_UpdateHeightState(zombie);
        Zombie_CheckGotThrough(zombie);
    }
    if (zombie->type == Z::Boss) Zombie_UpdateType25(zombie);
    Fade(zombie);
}
REPLACE_VOID(0x53FD20, 0, Zombie_UpdateAlive, edi)

// Counts its frames; while it eats, two moments of each round are bites.
void Zombie_UpdateFrame(Zombie* zombie) {
    zombie->lastFrame = zombie->frame;
    if (IsOneOf(zombie->state, ZombieState::BoxOpens, ZombieState::PaperLost, ZombieState::DiggerComesUp, ZombieState::DiggerPauses, ZombieState::DiggerComesUpLate, ZombieState::DiggerDizzy) || Zombie_IsHeld(zombie)) return;
    ++zombie->frameTime;
    if (zombie->garlic) Zombie_UpdateGarlic(zombie);
    if (!zombie->eating || !zombie->hasHead) {
        if (zombie->frameTime >= zombie->frameCount * zombie->frameLength) zombie->frameTime = 0;
        zombie->frame = zombie->frameTime / zombie->frameLength;
        return;
    }
    const int length = zombie->slowed > 0 ? 12 : 6;
    if (zombie->frameTime >= zombie->frameCount * length) zombie->frameTime = length;
    zombie->frame = zombie->frameTime / length;
    if (Animation* a = BodyOf(zombie)) {
        float first = 0.14f, second = 0.68f;
        switch (zombie->type) {
            case Z::PoleVaulter: first = 0.38f; second = 0.8f; break;
            case Z::Newspaper: case Z::Ladder: first = second = 0.42f; break;
            case Z::JackInTheBox: first = second = 0.53f; break;
            case Z::BobsledTeam: first = 0.33f; second = 0.83f; break;
            case Z::Imp: first = 0.33f; second = 0.79f; break;
            default: break;
        }
        if (Reanim_PassedTime(a, first) || Reanim_PassedTime(a, second)) { Zombie_Bite(zombie); Zombie_ShowBite(zombie); }
        return;
    }
    if (zombie->frameTime == 4 * length) Zombie_Bite(zombie);
    if (zombie->frameTime == 7 * length && !zombie->turned) Zombie_ShowBite(zombie);
}
REPLACE_VOID(0x540680, 0, Zombie_UpdateFrame, eax)

// After a bite of garlic: disgust at 70, into a row beside it at 170, over at 270.
void Zombie_UpdateGarlic(Zombie* zombie) {
    constexpr int kSoundYuck = 72, kDisgust = 70, kNewRow = 170, kOver = 270;
    Board* board = zombie->board;
    // one in two when there are more than five
    const auto fewEnough = [&](int most) { return Board_CountZombies(board) <= most && zombie->hasHead; };
    int& time = zombie->garlicTime;
    ++time;
    if (time > 20 && time < kNewRow && !Zombie_HasGarlicFace(zombie)) {
        Zombie_StopEating(zombie);
        time = kNewRow;
        if (fewEnough(5) || (fewEnough(10) && RandomBelow(2) == 0)) App_PlaySoundGroup(zombie->app, kSoundYuck);
    }
    if (time > kOver) {
        Zombie_ShowGarlicFace(zombie, false);
        zombie->garlic = false;
        time = 0;
        return;
    }
    if (time == kDisgust) {
        Zombie_StopEating(zombie);
        Zombie_ShowGarlicFace(zombie, true);
        if (fewEnough(5)) PlayVaried(zombie->app, kSoundYuck);
        else if (fewEnough(10) && RandomBelow(2) == 0) App_PlaySoundGroup(zombie->app, kSoundYuck);
    }
    if (time != kNewRow) return;
    Zombie_ChooseWalkAnimation(zombie, 20);
    const bool water = board->rowKinds[zombie->row] == RowKind::Water;
    const auto canGo = [&](int row) { return Board_RowInUse(board, row) && (board->rowKinds[row] == RowKind::Water) == water; };
    const bool up = canGo(zombie->row - 1), down = canGo(zombie->row + 1);
    if (!up && !down) return;
    zombie->row += up && down ? (RandomBelow(2) == 0 ? 1 : -1) : up ? -1 : 1;
    zombie->drawOrder = RowOrder(zombie->row, kLayerZombies);
}
REPLACE_VOID(0x540090, 0, Zombie_UpdateGarlic, eax)
}  // namespace pvzre
