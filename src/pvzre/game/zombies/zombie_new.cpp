// A new zombie: what every type starts with (re/zombies.md, re/tables.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
enum HeadItem { kCone = 1, kBucket = 2, kHelmet = 3, kMinersHat = 4, kSled = 7, kNut = 8, kTallNut = 9 };
enum Shield { kDoor = 1, kPaper = 2, kLadder = 3 };
constexpr int kHidden = -1;

struct Beginning {  // what the types do differently, for the drawing order
    int layerInRow = 4, layer = 303000;
};
void Wear(Zombie* z, int item, int health) { z->headItem = item; z->headItemHealth = health; }
void Hold(Zombie* z, int shield, int health) { z->shield = shield; z->shieldHealth = health; }
void KeepAllParts(Animation* a) { for (int i = 0; i < a->data->trackCount; ++i) a->tracks[i].vanishes = false; }
Animation* AddLooping(Zombie* z, int kind, const char* part) {
    Animation* a = App_AddReanim(z->app, 0, 0, 0, kind);
    Reanim_PlayAndStart(a, part, 0, 0, 15);
    return a;
}
void GiveFlag(Zombie* z) {
    constexpr int kFlag = 140;
    z->facesRight = true;
    Zombie_SetUpReanim(z);
    Animation* body = SurelyBodyOf(z);
    Animation* flag = AddLooping(z, kFlag, "Zombie_flag");
    z->extraAnimation = flag->id;
    Attachment_AddReanim(&TrackOf(body, "Zombie_flaghand").attached, flag, 0, 0);
    body->childOrder = 0;
    z->x = 800;
}
struct HeadPlace { float x, y, scaleX, scaleY; };
void HangHead(Animation* body, AnimationTrack& track, Animation* head, const HeadPlace& at) {
    constexpr float kTilt = 0.2f;
    AttachedPart* part = Attachment_AddReanim(&track.attached, head, 0, 0);
    body->childOrder = 0;
    Matrix_FromScaleAngle(part->matrix, at.x, at.y, kTilt, at.scaleX, at.scaleY);
}
// The head of a plant instead of its own.
void GivePlantHead(Zombie* z, int kind, const char* part, const HeadPlace& at) {
    Zombie_SetUpReanim(z);
    Zombie_HideTrack(z, "anim_hair", kHidden);
    Zombie_HideTrack(z, "anim_head2", kHidden);
    Animation* body = SurelyBodyOf(z);
    if (Zombie_IsOnBoard(z)) Reanim_SetPart(body, "anim_walk2");
    AnimationTrack& track = TrackOf(body, "anim_head1");
    track.picture = PictureOf(Picture::Blank);
    Animation* head = AddLooping(z, kind, part);
    z->extraAnimation = head->id;
    HangHead(body, track, head, at);
}
// A whole plant on its shoulders.
void GivePlant(Zombie* z, int kind, const HeadPlace& at) {
    Zombie_SetUpReanim(z);
    for (const char* track : {"anim_hair", "anim_head", "Zombie_tie"}) Zombie_HideTrack(z, track, kHidden);
    Animation* body = SurelyBodyOf(z);
    AnimationTrack& track = TrackOf(body, "Zombie_body");
    Animation* plant = AddLooping(z, kind, "anim_idle");
    z->extraAnimation = plant->id;
    HangHead(body, track, plant, at);
}
void GiveOwnFace(Zombie* z) {
    constexpr int kHead = 143;
    GiveFlag(z);
    Zombie_HideTrack(z, "anim_hair", kHidden);
    Zombie_HideTrack(z, "anim_head2", kHidden);
    Animation* body = SurelyBodyOf(z);
    if (Zombie_IsOnBoard(z)) Reanim_SetPart(body, "anim_walk2");
    AnimationTrack& track = TrackOf(body, "anim_head1");
    track.picture = PictureOf(Picture::Blank);
    Animation* head = AddLooping(z, kHead, "anim_head_idle");
    Reanim_SetTrackGroup(head, "anim_hair", kHidden);
    z->secondAnimation = head->id;
    HangHead(body, track, head, {-20, -1, 1, 1});
    Zombie_HideFaceTracks(z, z->app);
    z->stateTime = 150;
    z->otherFace = false;
    if (z->madeByPlayer) Zombie_ApplyZombatar(z, z->app, z->app->player->madeFace[z->madeFace]);
}
void BeginBobsled(Zombie* z, Zombie* leader, int wave, Beginning* b) {
    b->layerInRow = 3;
    float height;
    if (!leader) {
        z->x = 880;
        height = -10;
        z->boxes[0] = {-50, 0, 275, 115};
        Wear(z, kSled, 300);
    } else {
        int place = 0;
        while (place < 3 && leader->followers[place]) ++place;
        leader->followers[place] = z->id;
        z->leader = leader->id;
        z->x = static_cast<float>((place + 1) * 50 + double(leader->x));
        height = place == 1 ? -7.0f : 9.0f;
        b->layerInRow = place == 0 ? 1 : place == 1 ? 2 : 0;
    }
    z->height = height;
    z->state = ZombieState::SledPushed;
    z->speed = 0.6f;
    z->stateTime = 500;
    z->otherFace = false;
    if (wave == -2) {
        Zombie_PlayTrack(z, "anim_jump", 3, 0, 20);
        SurelyBodyOf(z)->at = 1;
        z->height = 18;
    } else if (Zombie_IsOnBoard(z)) {
        Zombie_PlayTrack(z, "anim_push", 0, 0, 30);
    }
}
void BeginBalloon(Zombie* z) {
    Animation* body = SurelyBodyOf(z);
    KeepAllParts(body);
    if (Zombie_IsOnBoard(z)) {
        z->height = 25;
        z->state = ZombieState::BalloonFlies;
        Zombie_PlayTrack(z, "anim_idle", 0, 0, body->rate);
    } else {
        Zombie_SetReanimSpeed(z, Random_Between(8, 10));
    }
    Animation* propeller = App_AddReanim(z->app, 0, 0, 0, g_zombieRows[static_cast<int>(z->type)].animation);
    Reanim_SetPart(propeller, "Propeller");
    propeller->loop = 1;
    Reanim_AttachTo(propeller, body, "hat");
    z->boxes[0] = {36, 30, 42, 115};
    z->boxes[1] = {20, 30, 50, 115};
    z->balloonHealth = 20;
    z->otherFace = false;
}
void BeginGiant(Zombie* z) {
    constexpr const char* kPole = "Zombie_gargantuar_telephonepole";
    z->health = 3000;
    z->frameCount = 24;
    z->frameLength = 8;
    z->place.width = z->place.height = 180;
    z->x = static_cast<float>(RandomBelow(10) + 845);
    z->boxes[0] = {-17, -38, 125, 154};
    z->boxes[1] = {-30, -38, 89, 154};
    z->otherFace = false;
    z->facesRight = true;  // carries the small one
    const int chance = RandomBelow(100);
    Animation* body = SurelyBodyOf(z);
    if (Zombie_IsOnBoard(z) && z->board->level != 48) {  // now and then something else than the pole
        if (chance < 10) Reanim_SetPictureOfTrack(body, kPole, PictureOf(Picture::GargantuarZombie));
        else if (chance < 35) Reanim_SetPictureOfTrack(body, kPole, PictureOf(Picture::GargantuarDuckxing));
    }
    if (z->type != Z::RedEyedGiant) return;
    Reanim_SetPictureOfTrack(body, "anim_head1", PictureOf(Picture::GargantuarHeadRedeye));
    z->health = 6000;
}
void BeginDigger(Zombie* z, Beginning* b) {
    z->boxes[0] = {50, 0, 28, 115};
    Wear(z, kMinersHat, 100);
    z->otherFace = false;
    z->facesRight = true;
    KeepAllParts(SurelyBodyOf(z));
    if (!Zombie_IsOnBoard(z)) { z->state = ZombieState::NotThereYet; return; }
    z->state = ZombieState::DiggerTunnels;
    Zombie_AttachParticles(z, 60, 100, 32);
    b->layerInRow = 7;
    Zombie_PlayTrack(z, "anim_dig", 1, 0, 12);
    Zombie_StartWalkAnimation(z);
}
// False: there was no square for it, and it has gone.
bool BeginBungee(Zombie* z, Beginning* b) {
    constexpr int kInFront = 2;
    z->health = 450;
    z->frameCount = 4;
    z->height = static_cast<float>(RandomBelow(151) + 3000);
    z->speed = 0;
    if (Zombie_IsOnBoard(z)) {
        Zombie_BungeePickTarget(z, -1);
        if (z->gone) return false;
        z->state = ZombieState::BungeeTarget;
    } else {
        z->state = ZombieState::BungeeHangs;
        z->stateTime = RandomBelow(201);
    }
    Zombie_PlayTrack(z, "anim_drop", 0, 0, 24);
    Animation* body = SurelyBodyOf(z);
    for (const char* part : {"Zombie_bungi_rightarm_lower2", "Zombie_bungi_rightarm_hand2", "Zombie_bungi_leftarm_lower2", "Zombie_bungi_leftarm_hand2"}) Reanim_SetGroupByPrefix(body, part, kInFront);
    KeepAllParts(body);
    z->boxes[0] = {-20, 22, 110, 94};
    z->boxes[1] = {0, 0, 0, 0};
    *b = {7, 301000};
    z->otherFace = false;
    return true;
}
void BeginBoss(Zombie* z, Beginning* b) {
    z->x = z->y = 0;
    z->boxes[0] = {700, 80, 90, 430};
    z->boxes[1] = {0, 0, 0, 0};
    z->health = z->app->mode == Mode::Adventure ? 40000 : 60000;
    b->layer = 400000;
    if (Zombie_IsOnBoard(z)) {
        Zombie_PlayTrack(z, "anim_enter", 3, 0, 12);
        z->count = 500;
        z->headDownIn = 5000;
        z->state = ZombieState::BossEnters;
    } else {
        Zombie_PlayTrack(z, "anim_head_idle", 0, 0, 12);
    }
    Boss_Construct(z);
}
// What all have before the type counts.
void BeginAny(Zombie* z, Z type, bool otherFace) {
    z->speed = 0;
    z->angle = 0;
    z->place.width = z->place.height = 120;
    z->frame = z->lastFrame = 0;
    z->type = type;
    z->otherFace = otherFace;
    z->eating = z->turned = z->blownAway = z->facesRight = z->inWater = z->raised = z->garlic = false;
    z->flash = z->shieldFlash = z->shieldShake = 0;
    z->slowed = z->frozen = z->held = 0;
    z->hasHead = z->hasArm = true;
    z->headItem = z->shield = z->garlicTime = z->frameTime = 0;
    z->soundTime = RandomBelow(101) + 400;
    z->frameLength = z->frameCount = 12;
    z->boxes[0] = {36, 0, 42, 115};
    z->boxes[1] = {50, 0, 20, 115};
    z->age = z->stateTime = 0;
    z->state = ZombieState::Walks;
    z->heightKind = HeightKind::Ground;
    z->targetColumn = z->fade = z->ladderColumn = -1;
    z->bouncedOff = z->lootDropped = z->loopSound = z->broken = false;
    z->leader = 0;
    z->size = 1;
    z->height = z->rate = 0;
    z->shieldHealth = z->headItemHealth = z->balloonHealth = 0;
    z->attached = 0;
    z->count = z->stage = 0;
    z->stampIn = z->bungeesIn = z->headDownIn = z->targetRow = z->ballRow = z->lastPortal = -1;
    z->animation = z->targetPlant = z->ballAnimation = z->extraAnimation = z->secondAnimation = z->mownAnimation = 0;
    z->ballIsFire = false;
    for (std::uint32_t& follower : z->followers) follower = 0;
}
constexpr Rect kVehicle{0, -13, 153, 140}, kWheels{10, -13, 133, 140}, kUsualBite{20, 0, 50, 115};

// The rest by type. False: it has gone again.
bool BeginType(Zombie* z, Zombie* parent, int wave, Beginning* b) {
    const auto play = [&](const char* part, float rate, int loop = 0) { Zombie_PlayTrack(z, part, loop, 0, rate); };
    const auto walkWith = [&](const char* part) { play(part, 0); Zombie_StartWalkAnimation(z); };
    switch (z->type) {
        case Z::Ordinary: case Z::DuckyTube: Zombie_SetUpReanim(z); break;
        case Z::Flag: GiveFlag(z); break;
        case Z::OwnFace: GiveOwnFace(z); break;
        case Z::Cone:
            Zombie_SetUpReanim(z);
            if (Animation* a = BodyOf(z)) { Reanim_SetGroupByPrefix(a, "anim_cone", 0); Reanim_SetGroupByPrefix(a, "anim_hair", kHidden); }
            Wear(z, kCone, 370);
            break;
        case Z::Bucket:
            Zombie_SetUpReanim(z);
            Zombie_HideTrack(z, "anim_bucket", 0);
            Zombie_HideTrack(z, "anim_hair", kHidden);
            Wear(z, kBucket, 1100);
            break;
        case Z::ScreenDoor:
            Hold(z, kDoor, 1100);
            Zombie_SetUpReanim(z);
            Zombie_ShowShield(z);
            break;
        case Z::Yeti:
            z->health = 1350;
            z->stateTime = RandomBelow(501) + 1500;
            z->facesRight = true;
            z->boxes[1] = kUsualBite;
            break;
        case Z::Ladder:
            z->health = 500;
            Hold(z, kLadder, 500);
            z->boxes[1] = {10, 0, 50, 115};
            if (Zombie_IsOnBoard(z)) { z->state = ZombieState::LadderCarries; Zombie_ChooseWalkAnimation(z, 0); }
            Zombie_ShowShield(z);
            break;
        case Z::Bungee: return BeginBungee(z, b);
        case Z::Football:
            z->boxes[0] = {50, 0, 57, 115};
            Zombie_HideTrack(z, "anim_hair", kHidden);
            Wear(z, kHelmet, 1400);
            z->frameLength = 6;
            z->otherFace = false;
            break;
        case Z::Digger: BeginDigger(z, b); break;
        case Z::PoleVaulter:
            z->health = 500;
            z->frameLength = 6;
            z->state = ZombieState::PoleRuns;
            z->facesRight = true;
            z->otherFace = false;
            z->x = static_cast<float>(RandomBelow(10) + 870);
            if (Zombie_IsOnBoard(z)) walkWith("anim_run");
            z->boxes[1] = IsNutLevel(*z->app) ? Rect{-229, 0, 270, 115} : Rect{-29, 0, 70, 115};
            break;
        case Z::DolphinRider:
            z->health = 500;
            z->frameLength = 6;
            z->state = ZombieState::DolphinWalks;
            z->otherFace = false;
            if (Zombie_IsOnBoard(z)) walkWith("anim_walkdolphin");
            Zombie_SetTrackFlags(z, "Zombie_dolphinrider_whitewater");
            Zombie_SetTrackFlags(z, "Zombie_dolphinrider_dolphininwater");
            break;
        case Z::Giant: case Z::RedEyedGiant: b->layerInRow = 9; BeginGiant(z); break;
        case Z::IceMachine:
            z->health = 1350;
            z->frameCount = 2;
            z->frameLength = 8;
            z->x = static_cast<float>(RandomBelow(10) + 800);
            b->layerInRow = 9;
            play("anim_drive", 12);
            z->boxes[0] = kVehicle;
            z->boxes[1] = kWheels;
            z->otherFace = false;
            break;
        case Z::Catapult:
            z->health = 850;
            z->x = static_cast<float>(RandomBelow(10) + 825);
            z->count = 20;
            if (Zombie_IsOnBoard(z)) play("anim_walk", 5.5f); else play("anim_idle", 8);
            z->boxes[0] = kVehicle;
            z->boxes[1] = kWheels;
            z->otherFace = false;
            break;
        case Z::Snorkel:
            z->boxes[0] = {12, 0, 62, 115};
            z->boxes[1] = {-5, 0, 55, 115};
            Zombie_SetTrackFlags(z, "Zombie_snorkle_whitewater");
            Zombie_SetTrackFlags(z, "Zombie_snorkle_whitewater2");
            z->otherFace = false;
            z->state = ZombieState::SnorkelWalks;
            break;
        case Z::JackInTheBox: {
            z->health = 500;
            z->frameLength = 6;
            int way = RandomBelow(300) + 450;  // pixels until it opens the box; one in twenty is early
            if (RandomBelow(20) == 0) way /= 3;
            z->stateTime = Whole(way / double(z->speed)) * 2;
            z->boxes[1] = kUsualBite;
            if (IsVaseLevel(*z->app)) z->stateTime = 10;
            if (Zombie_IsOnBoard(z)) z->state = ZombieState::BoxWinds;
            break;
        }
        case Z::BobsledTeam: BeginBobsled(z, parent, wave, b); break;
        case Z::Pogo:
            z->otherFace = false;
            z->state = ZombieState::PogoBounces;
            z->stateTime = RandomBelow(80) + 1;
            z->boxes[1] = {10, 0, 30, 115};
            z->facesRight = true;
            z->health = 500;
            play("anim_pogo", 40, 3);
            SurelyBodyOf(z)->at = 1;
            break;
        case Z::Newspaper:
            z->boxes[1] = kUsualBite;
            z->state = ZombieState::PaperReads;
            Hold(z, kPaper, 150);
            z->otherFace = false;
            Zombie_ShowShield(z);
            break;
        case Z::Balloon: BeginBalloon(z); break;
        case Z::Dancer:
            z->size = 0.8f;
            if (Zombie_IsOnBoard(z)) {
                z->state = ZombieState::DancerComesIn;
                z->stateTime = RandomBelow(12) + 300;
                z->speed = 0.5f;
                play("anim_moonwalk", 24);
            } else play("anim_armraise", 12);
            z->health = 500;
            b->layerInRow = 8;
            z->otherFace = false;
            break;
        case Z::BackupDancer:
            z->size = 0.8f;
            if (!Zombie_IsOnBoard(z)) play("anim_armraise", 12);
            z->state = ZombieState::DancerWalks;
            z->otherFace = false;
            b->layerInRow = 8;
            break;
        case Z::Imp:
            if (!Zombie_IsOnBoard(z)) play("anim_walk", 12);
            if (IsZombiePuzzle(*z->app)) z->health = 70;
            break;
        case Z::Boss: BeginBoss(z, b); break;
        case Z::PeaHead: case Z::GatlingHead:
            GivePlantHead(z, z->type == Z::PeaHead ? 4 : 78, "anim_head_idle", {65, -5, -1, 1});
            z->stateTime = 150;
            z->otherFace = false;
            break;
        case Z::SquashHead:
            GivePlantHead(z, 11, "anim_idle", {55, -15, -0.75f, 0.75f});
            z->state = ZombieState::SquashSits;
            z->otherFace = false;
            break;
        case Z::NutHead:
            GivePlant(z, 5, {50, 0, -0.8f, 0.8f});
            Wear(z, kNut, 1100);
            z->otherFace = false;
            break;
        case Z::TallNutHead:
            GivePlant(z, 16, {37, 0, -0.8f, 0.8f});
            z->x = static_cast<float>(z->x + 30.0);
            Wear(z, kTallNut, 2200);
            z->otherFace = false;
            break;
        case Z::JalapenoHead:
            GivePlant(z, 33, {55, -5, -1, 1});
            z->otherFace = false;
            z->health = 500;
            z->stateTime = Whole((RandomBelow(175) + 275) / double(z->speed)) * 2;
            break;
        default: break;
    }
    return true;
}
}

void Zombie_Initialise(Zombie* zombie, int row, ZombieKind type, bool otherFace, Zombie* parent, int wave) {
    constexpr int kFishTank = 23;  // height kind; the mode of the fish tank
    App* app = zombie->app;
    Board* board = zombie->board;
    zombie->madeByPlayer = false;
    if (type == Z::Flag && app->player && app->player->madeFaces > 0) {  // with a face the player has made
        type = zombie->type = Z::OwnFace;
        zombie->madeByPlayer = true;
        const int face = RandomBelow(app->player->madeFaces);
        zombie->madeFace = face >= app->player->madeFaces ? face - 1 : face;
    }
    zombie->row = row;
    zombie->wave = wave;
    zombie->x = static_cast<float>(RandomBelow(40) + 780);
    zombie->y = Zombie_PosYForRow(zombie, row);
    BeginAny(zombie, type, otherFace);
    if (board && Board_IsBigWave(board, zombie->wave)) zombie->x = static_cast<float>(zombie->x + 40.0);
    Zombie_StartWalkAnimation(zombie);
    zombie->health = 270;
    const int animation = g_zombieRows[static_cast<int>(type)].animation;
    if (animation != -1) Zombie_LoadReanim(zombie, animation);
    Beginning b;
    if (!BeginType(zombie, parent, wave, &b)) return;
    if (!IsOnlyShown(*zombie) && static_cast<int>(app->mode) == kFishTank) {
        Zombie_PlayTrack(zombie, "anim_aquarium_swim", 0, 0, static_cast<float>(RandomFloatBelow(2) + 8.0));
        zombie->heightKind = HeightKind::Swims;
        zombie->state = ZombieState::TankTurns;
        zombie->stateTime = zombie->health = 200;
        zombie->count = RandomBelow(201) + 200;
    }
    if (IsSmallZombieLevel(*app) && (!IsOnlyShown(*zombie) || wave == -2)) {
        zombie->size = 0.5f;
        zombie->health /= 4;
        zombie->headItemHealth /= 4;
        zombie->shieldHealth /= 4;
        zombie->balloonHealth /= 4;
    }
    Zombie_SetAnimationSpeed(zombie);
    if (zombie->otherFace) if (Animation* a = BodyOf(zombie)) Reanim_SetGroupByPrefix(a, "anim_tongue", 0);
    zombie->headItemFull = zombie->headItemHealth;
    zombie->fullHealth = zombie->health;
    zombie->shieldFull = zombie->shieldHealth;
    zombie->balloonFull = zombie->balloonHealth;
    zombie->gone = false;
    zombie->place.x = Whole(zombie->x);
    zombie->place.y = Whole(zombie->y);
    zombie->drawOrder = RowOrder(zombie->row, b.layerInRow + b.layer);
    if (zombie->heightKind == HeightKind::Swims) zombie->fullHealth = 300;
    if (!IsOnlyShown(*zombie)) { Zombie_AppearSound(zombie); Zombie_StartLoop(zombie); }
    Zombie_UpdateAnimation(zombie);
}
REPLACE_VOID(0x536B00, 20, Zombie_Initialise, eax, s0, s1, s2, s3, s4)
}  // namespace pvzre
