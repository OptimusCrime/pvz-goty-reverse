// Zombies: loading their animation, placing it every update, and the ways they come: out of a grave, through the door (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr int kHidden = -1, kShown = 0;
bool HasPool(const Board* board) { return board->scene == Scene::Pool || board->scene == Scene::Fog; }

// The arm of the catapult: whole or damaged, with or without a ball.
void ShowCatapultArm(const Zombie* z, Animation* body) {
    const bool empty = z->count == 0;
    Picture picture;
    if (Zombie_BodyStage(const_cast<Zombie*>(z)) == 2 || z->state == ZombieState::Dying)
        picture = Zombie_CatapultPole(body) == PictureOf(Picture::CatapultPoleWithball) && !empty ? Picture::CatapultPoleDamageWithball : Picture::CatapultPoleDamage;
    else if (empty) picture = Picture::CatapultPole;
    else return;
    TrackOf(body, "Zombie_catapult_pole").picture = PictureOf(picture);
}
// Vehicles tremble when they are nearly broken, and more and more while they break.
void Tremble(const Zombie* z, float at, float* x, float* y) {
    float reach;
    if (z->state == ZombieState::Dying) reach = Curve_BetweenF(3, 0.7f, 1, at, 0, 1);
    else if (z->state != ZombieState::Burnt && z->health < 200) reach = 1;
    else return;
    *x = Random_Between(-reach, reach) + *x;
    *y = Random_Between(-reach, reach) + *y;
}
// The way it looks: dancers turn around for the first step only.
bool IsMirrored(Zombie* z) {
    if (z->type != Z::Dancer && z->type != Z::BackupDancer) return Zombie_WalksRight(z);
    const bool backwards = z->state == ZombieState::DancerComesIn && !z->eating;
    return z->turned ? !backwards : backwards;
}
// What the mower pressed flat follows the animation of that.
void FollowMown(const Zombie* z, Animation* body) {
    Animation* mown = FindAnimation(*z->app, z->mownAnimation);
    if (!mown) return;
    Reanim_Update(mown);
    float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Reanim_AttachMatrix(mown, m, 0);
    const float across = body->scaleX, up = body->scaleY;
    m[0] = m[0] * across;
    m[3] = m[3] * across;
    m[1] = m[1] * up;
    m[4] = m[4] * up;
    m[2] = m[2] * across;
    m[5] = m[5] * up;
    m[2] = m[2] + up;  // surely the place across was meant; what is pressed flat stands at the left edge until the next update
    m[5] = m[5] + body->moveY;
    float* own = &body->scaleX;
    for (int i = 0; i < 9; ++i) own[i] = m[i];
}
}

void Zombie_UpdateAnimation(Zombie* zombie) {
    constexpr double kMiddle = 30, kFeet = 120, kWidth = 90;  // of the body, from its corner
    Animation* body = BodyOf(zombie);
    if (!body || body->gone) return;
    if (zombie->type == Z::Catapult) ShowCatapultArm(zombie, body);
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    float x = static_cast<float>(place.x + 15.0), y = static_cast<float>(static_cast<float>(double(place.bodyY) + place.y - 28.0) + 20.0);
    if (zombie->type == Z::IceMachine || zombie->type == Z::Catapult) Tremble(zombie, body->at, &x, &y);
    const float size = zombie->size;
    if (zombie->type == Z::Football && size < 1) y = static_cast<float>(20.0 - size * 20.0 + y);
    const bool mirrored = IsMirrored(zombie);
    if (mirrored) x = static_cast<float>(size * kWidth + x);
    float* matrix = &body->scaleX;  // three by three
    matrix[3] = matrix[6] = matrix[7] = 0;
    matrix[2] = static_cast<float>(x + kMiddle - kMiddle * size);
    matrix[4] = size;
    matrix[5] = static_cast<float>(y + kFeet - kFeet * size);
    matrix[8] = 1;
    matrix[0] = mirrored ? -size : size;
    FollowMown(zombie, body);
    Reanim_Update(body);
    Reanim_ColourAttached(body);
}
REPLACE_VOID(0x540D00, 0, Zombie_UpdateAnimation, eax)

// The level is lost: it goes on through the door of the house.
void Zombie_WalkIntoHouse(Zombie* zombie) {
    constexpr int kInTheHouse = -4, kSmoke = 59, kRoofOrder = 301002, kDoorOrder = 323100;
    Attachment_EndParticlesOfKind(&zombie->attached, kSmoke);
    zombie->wave = kInTheHouse;
    Zombie_HideWater538b50(zombie);
    if (zombie->state == ZombieState::PoleRuns) {
        zombie->state = ZombieState::PoleWalks;
        Zombie_ChooseWalkAnimation(zombie, 0);
    }
    const Z type = zombie->type;
    if (IsRoof(zombie->board)) {  // lowered from the roof
        zombie->x = type == Z::Football ? -194.0f : type == Z::IceMachine ? -208.0f : -180.0f;
        zombie->y = IsGiant(type) ? 255.0f : 250.0f;
        zombie->heightKind = HeightKind::StreetRoof;
        zombie->drawOrder = kRoofOrder;
        Animation* a = BodyOf(zombie);
        if (a && Reanim_HasTrack(a, "anim_idle") && type != Z::PoleVaulter) Zombie_PlayTrack(zombie, "anim_idle", 0, 0, 15);
        return;
    }
    if (!IsOneOf(zombie->board->scene, Scene::Day, Scene::Night, Scene::Pool, Scene::Fog)) return;
    zombie->drawOrder = kDoorOrder;
    zombie->y = IsGiant(type) ? 320.0f : type == Z::IceMachine ? 305.0f : 290.0f;
    if (HasPool(zombie->board)) zombie->x = static_cast<float>(zombie->x - (type == Z::Football ? 10.0 : 80.0));
}
REPLACE_VOID(0x549310, 0, Zombie_WalkIntoHouse, eax)

// The common body carries everything any of them can have: only what this one has is shown.
void Zombie_HideParts(Animation* animation, ZombieKind type) {
    constexpr int kWithHead = 3;
    const auto set = [&](const char* part, int group) { Reanim_SetGroupByPrefix(animation, part, group); };
    const auto setOne = [&](const char* track, int group) { Reanim_SetTrackGroup(animation, track, group); };
    for (const char* part : {"anim_cone", "anim_bucket", "anim_screendoor", "Zombie_flaghand", "Zombie_duckytube", "anim_tongue", "Zombie_mustache"}) set(part, kHidden);
    for (const char* part : {"Zombie_outerarm_hand", "Zombie_outerarm_lower", "Zombie_outerarm_upper", "anim_innerarm"}) set(part, kShown);
    for (const char* part : {"Zombie_outerarm_screendoor", "Zombie_innerarm_screendoor", "Zombie_innerarm_screendoor_hand"}) set(part, kHidden);
    switch (type) {
        case Z::Cone: set("anim_cone", kShown); set("anim_hair", kHidden); break;
        case Z::Bucket: set("anim_bucket", kShown); set("anim_hair", kHidden); break;
        case Z::ScreenDoor: Zombie_ShowArms(animation, true); break;
        case Z::Newspaper: set("Zombie_paper_paper", kHidden); break;
        case Z::Flag: case Z::OwnFace:
            set("anim_innerarm", kHidden);
            setOne("Zombie_flaghand", kShown);
            setOne("Zombie_innerarm_screendoor", kShown);
            if (type == Z::OwnFace) setOne("anim_head1", kWithHead);
            break;
        case Z::DuckyTube: set("Zombie_duckytube", kShown); break;
        default: break;
    }
}
REPLACE_VOID(0x5388B0, 0, Zombie_HideParts, eax, esi)

void Zombie_SetUpReanim(Zombie* zombie) {
    constexpr int kWaterRow = 2;
    zombie->boxes[1] = {20, 0, 50, 115};
    Animation* a = BodyOf(zombie);
    if (!a) return;
    Zombie_HideParts(a, zombie->type);
    const Board* board = zombie->board;
    if (board) {
        Zombie_ShowMustache(zombie, board->moustaches);
        Zombie_ShowGlasses(zombie, board->sunglasses);
    }
    if (!(board && board->rowKinds[zombie->row] == kWaterRow) && zombie->type != Z::DuckyTube) return;
    Zombie_HideTrack(zombie, "zombie_duckytube", kShown);
    for (const char* part : {"Zombie_duckytube", "Zombie_outerarm_hand", "Zombie_innerarm3"}) Zombie_ShowWater(zombie, part, true);
    Zombie_SetTrackFlags(zombie, "Zombie_whitewater");
    Zombie_SetTrackFlags(zombie, "Zombie_whitewater2");
}
REPLACE_VOID(0x538BB0, 0, Zombie_SetUpReanim, edi)

Animation* Zombie_LoadReanim(Zombie* zombie, int kind) {
    Animation* a = App_AddReanim(zombie->app, 0, 0, 0, kind);
    zombie->animation = a->id;
    a->loop = 0;
    a->hanging = true;
    if (!IsOnlyShown(*zombie)) { Zombie_ChooseWalkAnimation(zombie, 0); return a; }
    if (RandomBelow(4) > 0 && Reanim_HasTrack(a, "anim_idle2")) Zombie_PlayTrack(zombie, "anim_idle2", 0, 0, static_cast<float>(RandomFloatBelow(12) + 12.0));
    else if (Reanim_HasTrack(a, "anim_idle")) Zombie_PlayTrack(zombie, "anim_idle", 0, 0, static_cast<float>(RandomFloatBelow(6) + 12.0));
    a->at = RandomFloatBelow(0.99f);
    return a;
}
REPLACE(0x538CC0, 4, Zombie_LoadReanim, s0, eax)

// Everything this type can turn into, so that nothing is loaded in the middle of a level.
void Zombie_PreloadReanim(ZombieKind type) {
    static constexpr Z kOfTheBoss[] = {Z::Cone, Z::Bucket, Z::Football, Z::PoleVaulter, Z::JackInTheBox, Z::Ladder, Z::IceMachine, Z::Catapult, Z::Pogo, Z::Newspaper, Z::ScreenDoor, Z::Giant};
    const auto load = [](int kind) { Reanim_EnsureLoaded(kind, 1); };
    const int own = g_zombieRows[static_cast<int>(type)].animation;
    if (own != -1) load(own);
    switch (type) {
        case Z::Digger: load(58); load(38); break;
        case Z::Boss:
            load(93); load(82); load(81);
            for (const Z z : kOfTheBoss) load(g_zombieRows[static_cast<int>(z)].animation);
            break;
        case Z::Dancer: load(142); break;
        case Z::Giant: case Z::RedEyedGiant: load(56); load(37); load(41); break;
        case Z::IceMachine: load(56); load(39); break;
        case Z::Catapult: load(40); break;
        default: break;
    }
    load(67); load(36); load(94);
}
REPLACE_VOID(0x54B540, 0, Zombie_PreloadReanim, eax)

// Comes up on a square of the lawn, or out of the pool with water running down.
void Zombie_RiseFromGrave(Zombie* zombie, int column, int row) {
    constexpr int kDrops = 93, kEarthLayer = 307000, kEarth = 23, kEarthHammer = 53, kSoundRises = 79, kSoundHammer = 80;
    Board* board = zombie->board;
    zombie->x = static_cast<float>(Board_ColumnToPixelX(board, column, zombie->row) - 25);
    zombie->y = Zombie_PosYForRow(zombie, row);
    zombie->row = row;
    zombie->drawOrder = RowOrder(row, kLayerZombies);
    zombie->place.x = Whole(zombie->x);
    zombie->place.y = Whole(zombie->y);
    zombie->height = -200;
    zombie->state = ZombieState::RisesFromGrave;
    zombie->stateTime = 150;
    if (HasPool(board)) {
        zombie->height = -150;
        zombie->inWater = true;
        zombie->stateTime = 50;
        zombie->heightKind = HeightKind::Ground;
        Zombie_ChooseWalkAnimation(zombie, 0);
        for (const char* part : {"Zombie_duckytube", "Zombie_whitewater", "Zombie_outerarm_hand", "Zombie_innerarm3"}) Zombie_ShowWater(zombie, part, false);
        Animation* body = SurelyBodyOf(zombie);
        const auto drip = [&](const char* track, float x, float y) {
            Particles* drops = Effects_AddParticles(zombie->app->effects->particles, 0, 0, 0, kDrops);
            if (!drops) return;
            Particles_ScaleAll(drops, zombie->size);
            Reanim_AttachParticles(body, track, drops, x, y);
        };
        if (zombie->type == Z::Cone) drip("anim_cone", 37, 20);
        else if (zombie->type == Z::Bucket) drip("anim_bucket", 37, 20);
        else drip("anim_head1", 30, 20);
        drip("Zombie_outerarm_upper", 5, 5);
        drip("Zombie_duckytube", 77, 20);
        Zombie_Splash(zombie, false);
        return;
    }
    const int x = zombie->place.x + 60, y = zombie->place.y + (Zombie_OnRaisedGround(zombie) ? 80 : 110);
    const bool hammer = IsHammerLevel(*zombie->app);
    PlayVaried(zombie->app, hammer ? kSoundHammer : kSoundRises);
    Effects_AddParticles(zombie->app->effects->particles, static_cast<float>(x), static_cast<float>(y), RowOrder(row, kEarthLayer), hammer ? kEarthHammer : kEarth);

}
REPLACE_VOID(0x546760, 4, Zombie_RiseFromGrave, ebx, eax, s0)
}  // namespace pvzre
