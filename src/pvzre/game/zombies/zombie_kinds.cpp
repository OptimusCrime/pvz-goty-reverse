// Zombies: what the land types do in an update of their own (re/zombies.md, re/zombie_life.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
using P = PlantKind;
namespace {
enum { kGridLadder = 3, kGridVase = 7 };
enum { kSoundExplosion = 23, kSoundJackScreams = 34, kSoundGiantThud = 40, kSoundSwing = 47, kSoundImp = 88, kSoundPaperRarrgh = 66, kSoundDirt = 80, kSoundWakeUp = 83, kSoundPole1 = 74, kSoundPole2 = 78 };
enum { kSoundGroupPogo = 26, kSoundGroupBonk = 48, kSoundGroupGroan = 70 };
constexpr int kDust = 31, kBonk = 29;  // particles
inline int& g_soundBalloonPop = *reinterpret_cast<int*>(0x72F8B8);
inline int& g_soundLadder = *reinterpret_cast<int*>(0x72EC78);

void Walk(Zombie* z, ZombieState state, int mixing) { z->state = state; Zombie_ChooseWalkAnimation(z, mixing); }
// It has run into a tall nut.
void BumpInto(Zombie* z, const Plant* nut) {
    App_PlaySoundGroup(z->app, kSoundGroupBonk);
    App_AddParticles(z->app, static_cast<float>(nut->place.x + 60), static_cast<float>(nut->place.y - 20), z->drawOrder + 1, kBonk);
}
}

void Zombie_FlyingEnds(Zombie* zombie, int flags) {
    if (!(flags & kNothingFlies) && zombie->state == ZombieState::BalloonFlies) {
        PlaySample(zombie->app, g_soundBalloonPop);
        zombie->state = ZombieState::BalloonPops;
        Zombie_PlayTrack(zombie, "anim_pop", 3, 20, 24);
    }
    if (zombie->board->rowKinds[zombie->row] == RowKind::Water) {
        Zombie_Remove(zombie);
        Zombie_DropLoot(zombie);
        return;
    }
    zombie->heightKind = HeightKind::Falls;
}
REPLACE_VOID(0x53A360, 4, Zombie_FlyingEnds, eax, s0)

// Out of a grave or the pool, then as its type begins.
void Zombie_RiseStep(Zombie* zombie) {
    const bool wet = zombie->inWater;
    const int time = zombie->stateTime;
    zombie->height = wet ? static_cast<float>(double(Curve_WholeNumber(50, 0, time, -150, -40, 1)) * zombie->size) : static_cast<float>(Curve_WholeNumber(50, 0, time, -200, 0, 1));
    if (time != 0) return;
    switch (zombie->type) {
        case Z::PoleVaulter: zombie->state = ZombieState::PoleRuns; break;
        case Z::Newspaper: zombie->state = ZombieState::PaperReads; break;
        case Z::Dancer: zombie->state = ZombieState::DancerComesIn; break;
        case Z::Pogo: zombie->state = ZombieState::PogoBounces; break;
        case Z::Ladder: zombie->state = ZombieState::LadderCarries; break;
        default: zombie->state = ZombieState::Walks; break;
    }
    if (Zombie_OnRaisedGround(zombie)) zombie->height = 30;
    if (wet) for (const char* part : {"Zombie_duckytube", "Zombie_whitewater", "Zombie_outerarm_hand", "Zombie_innerarm3"}) Zombie_ShowWater(zombie, part, true);
}
REPLACE_VOID(0x53D6E0, 0, Zombie_RiseStep, esi)

void Zombie_UpdateNewspaper(Zombie* zombie) {
    if (zombie->state != ZombieState::PaperLost) return;
    Animation* a = SurelyBodyOf(zombie);
    if (a->loops <= 0) return;
    zombie->state = ZombieState::PaperAngry;
    if (Board_CountZombies(zombie->board) <= 10 && zombie->hasHead) PlayVaried(zombie->app, kSoundPaperRarrgh);
    Zombie_ChooseWalkAnimation(zombie, 20);
    TrackOf(a, "anim_head1").picture = PictureOf(Picture::PaperMadhead);
}
REPLACE_VOID(0x53A4E0, 4, Zombie_UpdateNewspaper, s0)

void Zombie_UpdateLadder(Zombie* zombie) {
    if (zombie->turned || !zombie->hasHead || zombie->gone || IsDying(*zombie)) return;
    if (zombie->state == ZombieState::LadderCarries && zombie->heightKind == HeightKind::Ground) {
        if (!Zombie_FindPlantInFront(zombie, kSetsLadder)) return;
        Zombie_StopEating(zombie);
        zombie->state = ZombieState::LadderPlaces;
        Zombie_PlayTrack(zombie, "anim_placeladder", 3, 10, 24);
    } else if (zombie->state == ZombieState::LadderPlaces && BodyOf(zombie)->loops > 0) {
        const Plant* plant = Zombie_FindPlantInFront(zombie, kSetsLadder);
        if (!plant) { Walk(zombie, ZombieState::LadderCarries, 0); return; }
        Board_AddLadder(zombie->board, plant->column, plant->row);
        PlaySample(zombie->app, g_soundLadder);
        zombie->heightKind = HeightKind::OnLadder;
        zombie->ladderColumn = plant->column;
        Zombie_ClearShield(zombie);
    }
}
REPLACE_VOID(0x53F330, 0, Zombie_UpdateLadder, ebx)

void Zombie_UpdateBalloon(Zombie* zombie) {
    if (static_cast<int>(zombie->app->mode) == 44 && zombie->x < 720) {  // the storm: it sinks
        zombie->height = static_cast<float>(zombie->height - double(0.1f));
        if (zombie->height < -35) Zombie_FlyingEnds(zombie, 0);
    }
    if (zombie->state == ZombieState::BalloonPops && SurelyBodyOf(zombie)->loops > 0) Walk(zombie, ZombieState::BalloonWalks, 0);
    if (IsZombiePuzzle(*zombie->app) && zombie->state == ZombieState::BalloonFlies && IZombie_ZombieAtBrain(zombie->board->challenge, zombie)) Zombie_FlyingEnds(zombie, 0);
}
REPLACE_VOID(0x53A3E0, 0, Zombie_UpdateBalloon, edi)

void Zombie_UpdateJackInTheBox(Zombie* zombie) {
    App* app = zombie->app;
    if (zombie->state == ZombieState::BoxWinds) {
        if (zombie->stateTime > 0 || !zombie->hasHead) return;
        zombie->stateTime = 110;
        zombie->state = ZombieState::BoxOpens;
        Zombie_Release(zombie);
        PlaySample(app, g_soundBoing);
        Zombie_PlayTrack(zombie, "anim_pop", 3, 20, 28);
    } else if (zombie->state == ZombieState::BoxOpens) {
        if (zombie->stateTime == 80) PlayVaried(app, kSoundJackScreams);
        if (zombie->stateTime > 0) return;
        PlayVaried(app, kSoundExplosion);
        Board* board = zombie->board;
        const int x = zombie->place.x + zombie->place.width / 2, y = zombie->place.y + zombie->place.height / 2;
        Board_KillInRadius(board, zombie->row, x, y, 115, 1, true, zombie->turned ? 127 : 255);
        if (!zombie->turned) Board_KillPlantsInRadius(board, x, y);
        App_AddParticles(app, static_cast<float>(x), static_cast<float>(y), 400000, 5);
        ShakeBoard(board, 4, -6);
        Zombie_Remove(zombie);
        if (IsVaseLevel(*app)) VaseBreaker_OpenNearby(board->challenge, x, y);
    }
}
REPLACE_VOID(0x53B2D0, 4, Zombie_UpdateJackInTheBox, s0)

// Thrown by a giant: its angle is the speed upwards here.
void Zombie_UpdateThrownImp(Zombie* zombie) {
    if (zombie->state == ZombieState::ImpFlies) {
        zombie->angle = static_cast<float>(zombie->angle - double(0.05f));
        zombie->height = zombie->angle + zombie->height;
        zombie->x = zombie->x - zombie->speed;
        const float down = Zombie_PosYForRow(zombie, zombie->row) - zombie->y;
        zombie->y = zombie->y + down;
        zombie->height = down + zombie->height;
        if (zombie->height > 0) return;
        zombie->height = 0;
        zombie->state = ZombieState::ImpLands;
        Zombie_PlayTrack(zombie, "anim_land", 3, 0, 24);
    } else if (zombie->state == ZombieState::ImpLands && SurelyBodyOf(zombie)->loops > 0) {
        Walk(zombie, ZombieState::Walks, 0);
    }
}
REPLACE_VOID(0x53BAD0, 0, Zombie_UpdateThrownImp, eax)

namespace {
GridItem* VaseUnder(const Zombie* z) {
    const int y = Whole(z->y), x = Whole(z->x);
    return Board_GridItemAt(z->board, kGridVase, Board_PixelToColumn(z->board, x, y), z->row);
}
void Smash(Zombie* z) {
    Board* board = z->board;
    if (Plant* plant = Zombie_FindPlantInFront(z, kEats)) {
        if (plant->type == P::Spikerock) {
            Zombie_TakeDamage(z, kPunctures, 20);
            Plant_SpikesWear(plant);
        }
        if (plant->type != P::Spikerock || plant->health <= 0) Zombie_SquishAt(z, plant->column, plant->row, kEats);
    }
    if (IsVaseLevel(*z->app)) if (GridItem* vase = VaseUnder(z)) VaseBreaker_OpenVase(board->challenge, vase);
    if (IsZombiePuzzle(*z->app)) if (GridItem* brain = IZombie_ZombieAtBrain(board->challenge, z)) IZombie_FlattenBrain(board->challenge, brain);
    PlayVaried(z->app, kSoundGiantThud);
    ShakeBoard(board, 0, 3);
}
// Throws the small one so far; false when there is no room for one more zombie.
bool ThrowImp(Zombie* z, float distance) {
    z->facesRight = false;  // carries it no more
    Zombie_HideTrack(z, "Zombie_imp", -1);
    Zombie_SetTrackPicture(z, "Zombie_gargantuar_whiterope");
    PlayVaried(z->app, kSoundSwing);
    Zombie* imp = NewZombie(z->board, Z::Imp, z->wave);
    if (!imp) return false;
    float least = 40;
    if (IsRoof(z->board)) { distance = static_cast<float>(distance - 180.0); least = -140; }
    if (distance < least) distance = least;
    else if (distance > 140) distance = static_cast<float>(distance - double(Random_Between(0, 100)));
    imp->x = static_cast<float>(z->x - 133.0);
    imp->y = Zombie_PosYForRow(z, z->row);
    imp->row = z->row;
    imp->otherFace = false;
    imp->height = 88;
    imp->drawOrder = z->drawOrder + 1;
    imp->state = ZombieState::ImpFlies;
    imp->speed = 3;
    imp->slowed = z->slowed;
    const float time = static_cast<float>(distance / 3.0);
    imp->angle = static_cast<float>(time * 0.5 * double(0.05f));
    Zombie_PlayTrack(imp, "anim_thrown", 3, 0, 18);
    Zombie_UpdateAnimation(imp);
    PlayVaried(z->app, kSoundImp);
    return true;
}
}

void Zombie_UpdateGargantuar(Zombie* zombie) {
    if (zombie->state == ZombieState::GiantSmashes) {
        Animation* a = SurelyBodyOf(zombie);
        if (Reanim_PassedTime(a, 0.64f)) Smash(zombie);
        if (a->loops > 0) Walk(zombie, ZombieState::Walks, 20);
        return;
    }
    const float distance = static_cast<float>(zombie->x - 360.0);
    if (zombie->state == ZombieState::GiantThrowsImp) {
        Animation* a = SurelyBodyOf(zombie);
        if (Reanim_PassedTime(a, 0.74f) && !ThrowImp(zombie, distance)) return;
        if (a->loops > 0) Walk(zombie, ZombieState::Walks, 20);
        return;
    }
    if (zombie->frozen > 0 || zombie->held > 0 || !zombie->hasHead) return;
    if (zombie->facesRight && zombie->health < zombie->fullHealth / 2 && distance > 40) {
        zombie->state = ZombieState::GiantThrowsImp;
        Zombie_PlayTrack(zombie, "anim_throw", 3, 20, 24);
        return;
    }
    if (!Zombie_FindPlantInFront(zombie, kEats)) {
        if (IsVaseLevel(*zombie->app)) { if (!VaseUnder(zombie)) return; }
        else if (!IsZombiePuzzle(*zombie->app) || !IZombie_ZombieAtBrain(zombie->board->challenge, zombie)) return;
    }
    zombie->state = ZombieState::GiantSmashes;
    App_PlaySoundGroup(zombie->app, kSoundGroupGroan);
    Zombie_PlayTrack(zombie, "anim_smash", 3, 20, 16);
}
REPLACE_VOID(0x53B500, 4, Zombie_UpdateGargantuar, s0)

namespace {
void BreakGround(Zombie* z) {
    constexpr int kEarth = 58;  // an animation
    ParticlesNear(z, 60, 118, kDust);
    App_AddReanim(z->app, static_cast<float>(z->x + 13.0), static_cast<float>(z->y + 97.0), z->drawOrder + 1, kEarth)->rate = 24;
}
float LeapHeight(int time) { return static_cast<float>(time > 40 ? Curve_WholeNumber(130, 40, time, -120, 20, 3) : Curve_WholeNumber(30, 0, time, 20, 0, 2)); }
}

void Zombie_UpdateDigger(Zombie* zombie) {
    switch (zombie->state) {
        case ZombieState::DiggerTunnels:
            if (zombie->x >= 10) return;
            zombie->height = -120;
            zombie->state = ZombieState::DiggerComesUp;
            zombie->stateTime = 130;
            Zombie_PlayTrack(zombie, "anim_drill", 0, 0, 20);
            PlayVaried(zombie->app, kSoundDirt);
            PlayVaried(zombie->app, kSoundWakeUp);
            Attachment_EndParticlesOfKind(&zombie->attached, 32);
            Zombie_Release(zombie);
            BreakGround(zombie);
            break;
        case ZombieState::DiggerComesUp:
            zombie->height = LeapHeight(zombie->stateTime);
            if (zombie->stateTime == 30) Zombie_PlayTrack(zombie, "anim_landing", 3, 0, 12);
            if (zombie->stateTime != 0) return;
            zombie->height = 0;
            zombie->state = ZombieState::DiggerDizzy;
            Zombie_PlayTrack(zombie, "anim_dizzy", 0, 10, 12);
            break;
        case ZombieState::DiggerPauses:
            if (zombie->stateTime == 150) Zombie_AttachReanim(zombie, 115, 23, 93);
            if (zombie->stateTime != 0) return;
            zombie->height = -120;
            zombie->state = ZombieState::DiggerComesUpLate;
            zombie->stateTime = 130;
            Zombie_PlayTrack(zombie, "anim_landing", 3, 0, 0);
            PlayVaried(zombie->app, kSoundDirt);
            BreakGround(zombie);
            break;
        case ZombieState::DiggerComesUpLate:
            zombie->height = LeapHeight(zombie->stateTime);
            if (zombie->stateTime == 30) Zombie_PlayTrack(zombie, "anim_landing", 3, 20, 12);
            if (zombie->stateTime != 0) return;
            zombie->height = 0;
            Walk(zombie, ZombieState::DiggerWithoutAxe, 20);
            break;
        case ZombieState::DiggerDizzy: if (SurelyBodyOf(zombie)->loops > 1) Walk(zombie, ZombieState::DiggerWalksBack, 20); break;
        default: break;
    }
}
REPLACE_VOID(0x53CB00, 0, Zombie_UpdateDigger, eax)

void Zombie_UpdatePoleVaulter(Zombie* zombie) {
    if (zombie->state == ZombieState::PoleRuns && zombie->hasHead && zombie->heightKind == HeightKind::Ground) {
        if (const Plant* plant = Zombie_FindPlantInFront(zombie, kLeaps)) {
            if (Board_GridItemAt(zombie->board, kGridLadder, plant->column, plant->row)) {  // takes the ladder that stands there
                const int middle = Board_ColumnToPixelX(zombie->board, plant->column, plant->row) + 40;
                if (middle > zombie->x && zombie->ladderColumn != plant->column) { zombie->heightKind = HeightKind::OnLadder; zombie->ladderColumn = plant->column; }
                return;
            }
            zombie->state = ZombieState::PoleLeaps;
            Zombie_PlayTrack(zombie, "anim_jump", 3, 20, 24);
            const Animation* a = SurelyBodyOf(zombie);
            const float time = static_cast<float>(double(a->frameCount) / a->rate * 100.0);
            const int distance = IsNutLevel(*zombie->app) ? 0 : zombie->place.x - plant->place.x - 80;
            zombie->facesRight = false;  // has the pole no more
            zombie->speed = static_cast<float>(double(distance) / time);
        }
        if (IsZombiePuzzle(*zombie->app) && IZombie_ZombieAtBrain(zombie->board->challenge, zombie)) Walk(zombie, ZombieState::PoleWalks, 0);
        return;
    }
    if (zombie->state != ZombieState::PoleLeaps) return;
    Animation* a = SurelyBodyOf(zombie);
    bool lands = false;
    if (a->at > 0.6f && a->at <= 0.7f) {
        const Plant* plant = Zombie_FindPlantInFront(zombie, kLeaps);
        if (plant && plant->type == P::TallNut) {
            BumpInto(zombie, plant);
            lands = true;
            zombie->heightKind = HeightKind::Falls;
            zombie->x = static_cast<float>(plant->place.x);
            zombie->y = static_cast<float>(zombie->y - 30.0);
        }
    }
    if (a->loops > 0) { lands = true; zombie->x = static_cast<float>(zombie->x - 150.0); }
    if (Reanim_PassedTime(a, 0.2f)) PlayVaried(zombie->app, kSoundPole1);
    if (Reanim_PassedTime(a, 0.4f)) PlayVaried(zombie->app, kSoundPole2);
    if (lands) {
        zombie->place.x = Whole(zombie->x);
        zombie->boxes[1] = {50, 0, 20, 115};
        Walk(zombie, ZombieState::PoleWalks, 0);
        return;
    }
    const float x = zombie->x;  // the height of the ground is that below the body
    zombie->x = static_cast<float>(x - a->at * 150.0);
    zombie->y = Zombie_PosYForRow(zombie, zombie->row);
    zombie->x = x;
}
REPLACE_VOID(0x53A5C0, 4, Zombie_UpdatePoleVaulter, s0)

// The one on the pogo stick: states 20 to 28 are its leaps.
void Zombie_UpdateType18(Zombie* zombie) {
    constexpr int kTime = 80;
    if (zombie->gone || IsDying(*zombie) || zombie->frozen > 0 || zombie->held > 0) return;
    if (zombie->state < ZombieState::PogoBounces || zombie->state > ZombieState::PogoLeapsFar || zombie->heightKind == HeightKind::StreetRoof) return;
    float top = 40;
    if (zombie->state >= ZombieState::PogoHighFirst && zombie->state <= ZombieState::PogoHighLast) top = static_cast<float>((static_cast<int>(zombie->state) - static_cast<int>(ZombieState::PogoHighFirst)) * 20.0 + 50.0);
    else if (zombie->state == ZombieState::PogoLeapsOver) top = 90;
    else if (zombie->state == ZombieState::PogoLeapsFar) top = 170;
    zombie->height = Curve_BetweenTimes(kTime, 0, zombie->stateTime, 9, static_cast<float>(top + 9.0), 11);
    const int frame = Whole(3.0 - zombie->height / 3.0);
    zombie->frame = frame <= 0 ? 0 : frame >= 3 ? 3 : frame;
    if (zombie->stateTime == 7) {
        Animation* a = SurelyBodyOf(zombie);
        a->at = 0;
        a->loop = 3;
    }
    if (!IsOnlyShown(*zombie) && zombie->stateTime == 5) App_PlaySoundGroup(zombie->app, kSoundGroupPogo);
    if (zombie->heightKind == HeightKind::GoesUp) zombie->heightKind = HeightKind::Ground, zombie->height = static_cast<float>(zombie->height + 30.0);
    else if (zombie->heightKind == HeightKind::GoesDown) zombie->raised = false, zombie->heightKind = HeightKind::Ground;
    else if (zombie->raised) zombie->height = static_cast<float>(zombie->height + 30.0);
    if (zombie->state == ZombieState::PogoLeapsOver && zombie->stateTime == 70) {
        const Plant* plant = Zombie_FindPlantInFront(zombie, kLeaps);
        if (plant && plant->type == P::TallNut) {
            BumpInto(zombie, plant);
            zombie->shield = ShieldKind::None;
            Zombie_LosePogo(zombie, 0);
            return;
        }
    }
    if (zombie->stateTime != 0) return;
    const Plant* plant = Zombie_IsOnBoard(zombie) ? Zombie_FindPlantInFront(zombie, kLeaps) : nullptr;
    if (!plant) {
        zombie->state = ZombieState::PogoBounces;
        Zombie_StartWalkAnimation(zombie);
    } else if (zombie->state == ZombieState::PogoHighFirst) {
        zombie->state = ZombieState::PogoLeapsOver;
        zombie->speed = static_cast<float>((zombie->place.x - plant->place.x + 60) / 80.0);
    } else {
        zombie->state = ZombieState::PogoHighFirst;
        zombie->speed = 0;
    }
    zombie->stateTime = kTime;
}
REPLACE_VOID(0x539C80, 0, Zombie_UpdateType18, eax)
}  // namespace pvzre
