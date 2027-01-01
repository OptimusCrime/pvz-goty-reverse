// Zombies: what a hit does to shield, head item and body, and what falls off (re/zombie_life.md).
#include "game/zombies/zombie_originals.h"
#include "game/zombies/zombie_pictures.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
enum { kSoundClang = 46, kSoundFlat = 22, kSoundExplosion = 23, kSoundGroup25 = 25, kSoundGroupPaper = 67, kSoundGroupBossHit = 46, kSoundGroupBossHurt = 45 };
constexpr int kSmoke = 59;  // particles

void Show(Animation* a, const char* track, PictureName picture) { TrackOf(a, track).picture = PictureOf(picture); }
void ShowBoth(Animation* a, const char* one, PictureName first, const char* two, PictureName second) { Show(a, one, first); Show(a, two, second); }

// Zombies that never lose an arm or their head on the way.
bool StaysWhole(Zombie* z) {
    if (IsOneOf(z->type, Z::IceMachine, Z::Bungee, Z::Catapult, Z::Giant, Z::RedEyedGiant, Z::Boss) || z->heightKind == HeightKind::Swims) return true;
    return Zombie_IsFlying(z) || Zombie_BobsledPosition(z) != -1;
}
void AddSized(Zombie* z, float x, float y, int kind) {
    if (Particles* p = App_AddParticles(z->app, x, y, z->drawOrder + 1, kind)) Particles_ScaleAll(p, z->size);
}
void Explode(Zombie* z, int kind) {
    ParticlesNear(z, 80, 60, kind);
    Zombie_Remove(z);
    Zombie_DropLoot(z);
    PlayVaried(z->app, kSoundExplosion);
}
}

void Zombie_DropShield(Zombie* zombie, int flags) {
    float x, y;
    switch (zombie->shield) {
        case ShieldKind::None: return;
        case ShieldKind::Door:
            Zombie_ClearShield(zombie);
            if (flags & kNothingFlies) break;
            Zombie_TrackPosition(zombie, "anim_screendoor", &x, &y);
            AddSized(zombie, x, y, 12);
            break;
        case ShieldKind::Newspaper: {
            constexpr int kExclamation = 115;
            Zombie_StopEating(zombie);
            if (zombie->garlic) { Zombie_ShowGarlicFace(zombie, false); zombie->garlic = false; zombie->garlicTime = 0; }
            zombie->state = ZombieState::PaperLost;
            Zombie_PlayTrack(zombie, "anim_gasp", 3, 10, 8);
            Zombie_ClearShield(zombie);
            if (flags & kNothingFlies) break;
            Zombie_TrackPosition(zombie, "Zombie_paper_paper", &x, &y);
            Particles* paper = App_AddParticles(zombie->app, x, y, zombie->drawOrder + 1, 13);
            if (!(flags & kPastShield)) {
                App_PlaySoundGroup(zombie->app, kSoundGroupPaper);
                Zombie_AttachReanim(zombie, kExclamation, -11, 0);
            }
            if (paper) Particles_ScaleAll(paper, zombie->size);
            break;
        }
        case ShieldKind::Ladder:
            Zombie_ClearShield(zombie);
            if (!(flags & kNothingFlies)) AddSized(zombie, static_cast<float>(zombie->x + 31.0), static_cast<float>(zombie->y + 80.0), 54);
            break;
        default: break;
    }
    zombie->shield = ShieldKind::None;
}
REPLACE_VOID(0x5454E0, 4, Zombie_DropShield, eax, s0)

// The part of the damage that is left.
int Zombie_DamageShield(Zombie* zombie, int damage, int flags) {
    if (!(flags & kNoFlash)) {
        zombie->shieldFlash = 25;
        if (zombie->flash < 0) zombie->flash = 0;
        if (!(flags & kThroughShield)) {
            zombie->shieldShake = 12;
            if (zombie->shield == ShieldKind::Door || zombie->shield == ShieldKind::Ladder) PlayVaried(zombie->app, kSoundClang);
        }
    }
    const int before = Zombie_ShieldStage(zombie), taken = zombie->shieldHealth < damage ? zombie->shieldHealth : damage;
    zombie->shieldHealth -= taken;
    if (zombie->shieldHealth == 0) { Zombie_DropShield(zombie, flags); return damage - taken; }
    const int now = Zombie_ShieldStage(zombie);
    if (now != before && now) {
        Animation* a = BodyOf(zombie);
        const bool worse = now == 2;
        if (zombie->shield == ShieldKind::Door) Show(a, "anim_screendoor", worse ? PictureName::Screendoor3 : PictureName::Screendoor2);
        if (zombie->shield == ShieldKind::Newspaper) Show(a, "Zombie_paper_paper", worse ? PictureName::PaperPaper3 : PictureName::PaperPaper2);
        if (zombie->shield == ShieldKind::Ladder) Show(a, "Zombie_ladder_1", worse ? PictureName::Ladder1Damage2 : PictureName::Ladder1Damage1);
    }
    return damage - taken;
}
REPLACE(0x545690, 8, Zombie_DamageShield, eax, s0, s1)

void Zombie_DropHeadItem(Zombie* zombie, int flags) {
    if (zombie->headItem == HeadItem::None) return;
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    float x = static_cast<float>(double(zombie->x) + place.x + place.headX + 14.0);
    float y = static_cast<float>(double(zombie->y) + place.y + place.headY + place.bodyY + 18.0);
    int particles = -1;
    const auto lose = [&](const char* track, int kind) {
        Zombie_TrackPosition(zombie, track, &x, &y);
        Zombie_HideTrack(zombie, track, -1);
        Zombie_HideTrack(zombie, "anim_hair", 0);
        particles = kind;
    };
    switch (zombie->headItem) {
        case HeadItem::Cone: lose("anim_cone", 8); break;
        case HeadItem::Bucket: lose("anim_bucket", 9); break;
        case HeadItem::Helmet: lose("zombie_football_helmet", 10); break;
        case HeadItem::MinersHat:
            Zombie_TrackPosition(zombie, "Zombie_digger_hardhat", &x, &y);
            Zombie_SetTrackPicture(zombie, "Zombie_digger_hardhat");
            particles = 14;
            break;
        case HeadItem::Sled: if (!(flags & kNothingFlies)) Zombie_BobsledCrash(zombie); break;
        default: break;
    }
    if (!(flags & kNothingFlies) && particles != -1) AddSized(zombie, x, y, particles);
    zombie->headItem = HeadItem::None;
}
REPLACE_VOID(0x545900, 4, Zombie_DropHeadItem, eax, s0)

int Zombie_DamageHeadItem(Zombie* zombie, int damage, int flags) {
    if (!(flags & kNoFlash)) zombie->flash = 25;
    const int before = Zombie_HeadItemStage(zombie), taken = zombie->headItemHealth < damage ? zombie->headItemHealth : damage;
    zombie->headItemHealth -= taken;
    if (flags & kChills) Zombie_SlowDown(zombie, false);
    if (zombie->headItemHealth == 0) { Zombie_DropHeadItem(zombie, flags); return damage - taken; }
    const int now = Zombie_HeadItemStage(zombie);
    if (now == before || !now) return damage - taken;
    Animation* a = BodyOf(zombie);
    const bool worse = now == 2;
    switch (zombie->headItem) {
        case HeadItem::Cone: if (a) Show(a, "anim_cone", worse ? PictureName::Cone3 : PictureName::Cone2); break;
        case HeadItem::Bucket: Show(a, "anim_bucket", worse ? PictureName::Bucket3 : PictureName::Bucket2); break;
        case HeadItem::Helmet: Show(a, "zombie_football_helmet", worse ? PictureName::FootballHelmet3 : PictureName::FootballHelmet2); break;
        case HeadItem::MinersHat: Show(a, "Zombie_digger_hardhat", worse ? PictureName::DiggerHardhat3 : PictureName::DiggerHardhat2); break;
        case HeadItem::Nut: Show(SurelyAnimation(zombie->app, zombie->extraAnimation), "anim_face", worse ? PictureName::WallnutCracked2 : PictureName::WallnutCracked1); break;
        case HeadItem::TallNut: Show(SurelyAnimation(zombie->app, zombie->extraAnimation), "anim_idle", worse ? PictureName::TallnutCracked2 : PictureName::TallnutCracked1); break;
        default: break;
    }
    return damage - taken;
}
REPLACE(0x545AB0, 4, Zombie_DamageHeadItem, s0, eax, ebx)

namespace {
void DamageIceMachine(Zombie* z, int before, int now, int flags) {
    Animation* a = SurelyBodyOf(z);
    const auto broken = [&] { ShowBoth(a, "Zombie_zamboni_1", PictureName::Zamboni1Damage2, "Zombie_zamboni_2", PictureName::Zamboni2Damage2); };
    if (!(flags & kNoFlash)) PlayVaried(z->app, kSoundClang);
    if (flags & kPunctures) broken();
    if (flags & kPunctures || z->health <= 0) { Zombie_DestroyZamboni(z, flags); return; }
    if (before == now) return;
    if (now == 1) ShowBoth(a, "Zombie_zamboni_1", PictureName::Zamboni1Damage1, "Zombie_zamboni_2", PictureName::Zamboni2Damage1);
    if (now == 2) { broken(); Zombie_AttachParticles(z, 27, 72, kSmoke); }
}
void DamageCatapult(Zombie* z, int before, int now, int flags) {
    Animation* a = SurelyBodyOf(z);
    if (flags & kPunctures || z->health <= 0) {
        Show(a, "Zombie_catapult_siding", PictureName::CatapultSidingDamage);
        Zombie_DestroyCatapult(z, flags);
    } else if (before != now) {
        if (now == 1) Show(a, "Zombie_catapult_siding", PictureName::CatapultSidingDamage);
        if (now == 2) Zombie_AttachParticles(z, 47, 77, kSmoke);
    }
}
void DamageGiant(Zombie* z, int before, int now) {
    if (before == now) return;
    Animation* a = SurelyBodyOf(z);
    if (now == 1) ShowBoth(a, "Zombie_gargantua_body1", PictureName::GargantuarBody12, "Zombie_gargantuar_outerarm_lower", PictureName::GargantuarOuterarmLower2);
    if (now == 2) {
        ShowBoth(a, "Zombie_gargantua_body1", PictureName::GargantuarBody13, "Zombie_gargantuar_outerleg_foot", PictureName::GargantuarFoot2);
        ShowBoth(a, "Zombie_gargantuar_outerarm_lower", PictureName::GargantuarOuterarmLower2, "anim_head1", z->type == Z::RedEyedGiant ? PictureName::GargantuarHead2Redeye : PictureName::GargantuarHead2);
    }
}
// It can not die here: that is decided where its end is played.
void DamageBoss(Zombie* z, int healthBefore, int before, int now, int flags) {
    if (!(flags & kNoFlash)) App_PlaySoundGroup(z->app, kSoundGroupBossHit);
    Animation* a = SurelyBodyOf(z);
    if (before != now && now == 1) {
        ShowBoth(a, "Boss_head", PictureName::BossHeadDamage1, "Boss_jaw", PictureName::BossJawDamage1);
        ShowBoth(a, "Boss_outerarm_hand", PictureName::BossOuterarmHandDamage1, "Boss_outerarm_thumb2", PictureName::BossOuterarmThumbDamage1);
        Show(a, "Boss_innerleg_foot", PictureName::BossFootDamage1);
    } else if (before != now && now == 2) {
        ShowBoth(a, "Boss_head", PictureName::BossHeadDamage2, "Boss_jaw", PictureName::BossJawDamage2);
        ShowBoth(a, "Boss_outerarm_hand", PictureName::BossOuterarmHandDamage2, "Boss_outerarm_thumb2", PictureName::BossOuterarmThumbDamage2);
        Show(a, "Boss_outerleg_foot", PictureName::BossFootDamage2);
        Boss_ShowDamage(z, 1);
    }
    const int tenth = z->fullHealth / 10;
    if (healthBefore >= tenth && z->health < tenth) {
        App_AddParticles(z->app, 770, 260, 400000, 80);
        App_PlaySoundGroup(z->app, kSoundGroupBossHurt);
        Boss_ShowDamage(z, 1);
    }
    if (z->health <= 0) z->health = 1;
}
}

void Zombie_DamageBody(Zombie* zombie, int damage, int flags) {
    if (!(flags & kNoFlash)) zombie->flash = 25;
    if (flags & kChills) Zombie_SlowDown(zombie, false);
    const int healthBefore = zombie->health, before = Zombie_BodyStage(zombie);
    zombie->health -= damage;
    const int now = Zombie_BodyStage(zombie);
    switch (zombie->type) {
        case Z::IceMachine: DamageIceMachine(zombie, before, now, flags); break;
        case Z::Catapult: DamageCatapult(zombie, before, now, flags); break;
        case Z::Giant: case Z::RedEyedGiant: DamageGiant(zombie, before, now); break;
        case Z::Boss: DamageBoss(zombie, healthBefore, before, now, flags); break;
        default: Zombie_DieFromDamage(zombie, flags); break;
    }
    if (zombie->health > 0) return;
    zombie->health = 0;
    Zombie_PlayDeath(zombie, flags);
    Zombie_DropLoot(zombie);
}
REPLACE_VOID(0x545DC0, 8, Zombie_DamageBody, edi, s0, s1)

// An arm goes below two thirds of its health, the head below one third.
void Zombie_DieFromDamage(Zombie* zombie, int flags) {
    if (StaysWhole(zombie)) return;
    if (zombie->hasArm && zombie->health < 2 * zombie->fullHealth / 3 && zombie->health > 0) Zombie_DropArm(zombie, flags);
    if (!zombie->hasHead || zombie->health >= zombie->fullHealth / 3) return;
    Zombie_DropHead(zombie, flags);
    Zombie_DropLoot(zombie);
    Zombie_Release(zombie);
    if (Board_IsEnding(zombie->board)) Zombie_PlayDeath(zombie, flags);
    if (zombie->state == ZombieState::SnorkelSwims) Zombie_Remove(zombie);
}
REPLACE_VOID(0x53EE70, 0, Zombie_DieFromDamage, eax, ebx)

namespace {
struct EmitterNode { std::uint32_t id; EmitterNode* next; };
struct Emitter { char before[0x60]; int picture; char rest[0x4C]; };
static_assert(sizeof(Emitter) == 0xB0);
// Which picture out of the strip the particles of a system take.
void SetPictureNumber(Particles* p, int number) {
    char* raw = reinterpret_cast<char*>(p);
    Emitter* block = *reinterpret_cast<Emitter**>(*reinterpret_cast<char**>(raw + 0x8) + 0x1C);
    for (EmitterNode* n = *reinterpret_cast<EmitterNode**>(raw + 0xC); n; n = n->next) block[n->id & 0xFFFF].picture = number;
}
struct KindPicture { ZombieKind type; PictureName picture; };
constexpr KindPicture kHeads[] = {
    {Z::Dancer, PictureName::Dancerhead}, {Z::BobsledTeam, PictureName::Bobsledhead}, {Z::Ladder, PictureName::Ladderhead}, {Z::Imp, PictureName::Imphead},
    {Z::Football, PictureName::Footballhead}, {Z::PoleVaulter, PictureName::Polevaulterhead}, {Z::Snorkel, PictureName::SnorkleHead}, {Z::Digger, PictureName::Diggerhead},
    {Z::DolphinRider, PictureName::Dolphinriderhead}, {Z::Yeti, PictureName::Yetihead}, {Z::BackupDancer, PictureName::Backupdancerhead},
};
constexpr KindPicture kArms[] = {
    {Z::Football, PictureName::FootballLeftarmHand}, {Z::Newspaper, PictureName::PaperLeftarmLower}, {Z::Dancer, PictureName::DiscoOuterarmHand}, {Z::BackupDancer, PictureName::BackupInnerarmHand},
    {Z::BobsledTeam, PictureName::BobsledOuterarmHand}, {Z::Imp, PictureName::ImpArm2}, {Z::Yeti, PictureName::YetiOuterarmHand}, {Z::JackInTheBox, PictureName::Jackboxarm},
    {Z::Digger, PictureName::Diggerarm}, {Z::PoleVaulter, PictureName::OuterarmHand}, {Z::Balloon, PictureName::OuterarmHand}, {Z::DolphinRider, PictureName::OuterarmHand},
    {Z::Pogo, PictureName::OuterarmHand}, {Z::Ladder, PictureName::OuterarmHand},
};
template <int N> void TakePictureOf(Particles* p, const KindPicture (&rows)[N], ZombieKind type) {
    for (const KindPicture& row : rows) if (row.type == type) Particles_SetImage(p, PictureOf(row.picture));
}
// What flies off takes size and direction of the zombie.
Particles* Throw(Zombie* z, float x, float y, int order, int kind) {
    Particles* p = App_AddParticles(z->app, x, y, order, kind);
    Zombie_CopyScale53e0c0(z, p);
    Zombie_ScaleParticles(z, p);
    return p;
}
}

void Zombie_DropHead(Zombie* zombie, int flags) {
    if (StaysWhole(zombie) || !zombie->hasHead) return;
    if (zombie->held > 0) { zombie->held = 0; Zombie_SetAnimationSpeed(zombie); }
    zombie->hasHead = false;
    const auto hide = [&](const char* track) { Zombie_HideTrack(zombie, track, -1); };
    hide("anim_head"); hide("anim_hair"); hide("anim_tongue");
    if (flags & kNothingFlies) return;
    if (HasPlantHead(zombie)) {
        Reanim_Free(SurelyAnimation(zombie->app, zombie->extraAnimation));
        zombie->extraAnimation = 0;
        return;
    }
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    float x = static_cast<float>(double(zombie->x) + place.x + place.headX + 11.0);
    float y = static_cast<float>(double(zombie->y) + place.y + place.headY + place.bodyY + 21.0);
    if (zombie->animation) Zombie_TrackPosition(zombie, "anim_head1", &x, &y);
    const int order = zombie->drawOrder + (zombie->type == Z::Dancer ? -1 : 1);
    int kind = zombie->state == ZombieState::Mown ? 72 : zombie->inWater ? 74 : 6;
    switch (zombie->type) {
        case Z::Newspaper: kind = 17; break;
        case Z::Pogo: Zombie_LosePogo(zombie, flags); kind = 61; break;
        case Z::Balloon: hide("anim_hat"); hide("hat"); kind = 18; break;
        case Z::PoleVaulter: Zombie_HidePole(zombie); break;
        case Z::Flag: case Z::OwnFace: Zombie_HideArms(zombie); break;
        default: break;
    }
    if (Particles* head = Throw(zombie, x, y, order, kind)) {
        if (zombie->type == Z::Dancer) { hide("Zombie_disco_chops"); hide("Zombie_disco_glasses"); }
        if (zombie->type == Z::BackupDancer) { hide("Zombie_disco_chops"); hide("Zombie_backup_stash"); }
        TakePictureOf(head, kHeads, zombie->type);
        if (zombie->type == Z::BackupDancer) Particles_ScaleAll(head, 1.05f);
    }
    Animation* a = BodyOf(zombie);
    if (zombie->board->moustaches && Reanim_HasTrack(a, "Zombie_mustache")) {
        hide("Zombie_mustache");
        Particles* moustache = Throw(zombie, x, y, order, 94);
        void* picture = TrackOf(a, "Zombie_mustache").picture;
        if (moustache && picture) Particles_SetImage(moustache, picture);
    }
    if (zombie->board->sunglasses) {
        constexpr PictureName kGlasses[] = {PictureName::HeadSunglasses1, PictureName::HeadSunglasses2, PictureName::HeadSunglasses3, PictureName::HeadSunglasses4};
        if (const void* worn = TrackOf(a, "anim_head1").picture)
            for (int i = 0; i < 4; ++i) {
                if (worn != PictureOf(kGlasses[i])) continue;
                if (Particles* glasses = Throw(zombie, x, y, order, 95)) SetPictureNumber(glasses, i);
                break;
            }
    }
    if (zombie->board->sweets && zombie->state != ZombieState::Mown) Zombie_ScaleParticles(zombie, App_AddParticles(zombie->app, x, y, order, 96));
    App_PlaySoundGroup(zombie->app, kSoundGroup25);
}
REPLACE_VOID(0x53E330, 4, Zombie_DropHead, eax, s0)

namespace {
// Where the arm comes off, and what the stump looks like.
struct ArmRow { ZombieKind type; const char* lower; const char* upper; PictureName stump; };
constexpr ArmRow kStumps[] = {
    {Z::Football, "zombie_football_leftarm_hand", "zombie_football_leftarm_upper", PictureName::FootballLeftarmUpper2},
    {Z::Newspaper, "Zombie_paper_leftarm_lower", "Zombie_paper_leftarm_upper", PictureName::PaperLeftarmUpper2},
    {Z::PoleVaulter, "Zombie_polevaulter_outerarm_lower", "Zombie_polevaulter_outerarm_upper", PictureName::PolevaulterOuterarmUpper2},
    {Z::Balloon, "zombie_outerarm_lower", "Zombie_outerarm_upper", PictureName::BalloonOuterarmUpper2},
    {Z::Imp, "zombie_outerarm_lower", "Zombie_imp_outerarm_upper", PictureName::ImpArm1Bone},
    {Z::Digger, "zombie_outerarm_lower", "Zombie_digger_outerarm_upper", PictureName::DiggerOuterarmUpper2},
    {Z::BobsledTeam, "zombie_outerarm_lower", "Zombie_dolphinrider_outerarm_upper", PictureName::BobsledOuterarmUpper2},
    {Z::JackInTheBox, "Zombie_jackbox_outerarm_lower", "Zombie_jackbox_outerarm_lower", PictureName::JackboxOuterarmLower2},
    {Z::Snorkel, "Zombie_outerarm_lower", "Zombie_snorkle_outerarm_upper", PictureName::SnorkleOuterarmUpper2},
    {Z::DolphinRider, "zombie_outerarm_lower", "Zombie_dolphinrider_outerarm_upper", PictureName::DolphinriderOuterarmUpper2},
    {Z::Pogo, "zombie_outerarm_lower", "Zombie_outerarm_upper", PictureName::PogoOuterarmUpper2},
    {Z::Dancer, "Zombie_disco_outerarm_lower", "Zombie_disco_outerarm_upper", PictureName::DiscoOuterarmUpper2},
    {Z::BackupDancer, "Zombie_disco_outerarm_lower", "Zombie_disco_outerarm_upper", PictureName::BackupOuterarmUpper2},
    {Z::Ladder, "Zombie_outerarm_hand", "Zombie_ladder_outerarm_upper", PictureName::LadderOuterarmUpper2},
    {Z::Yeti, "Zombie_outerarm_hand", "Zombie_yeti_outerarm_upper", PictureName::YetiOuterarmUpper2},
    {Z::Ordinary, "zombie_outerarm_lower", "Zombie_outerarm_upper", PictureName::OuterarmUpper2},  // the last one is for all others
};
const ArmRow& StumpOf(ZombieKind type) {
    const ArmRow* row = kStumps;
    while (row->type != type && row->type != Z::Ordinary) ++row;
    return *row;
}
void HideLowerArm(Zombie* z) {
    const auto hideTracks = [&](const char* one, const char* two) { Zombie_HideTrack(z, one, -1); Zombie_HideTrack(z, two, -1); };
    const auto hideParts = [&](const char* one, const char* two) { Zombie_SetTrackPicture(z, one); Zombie_SetTrackPicture(z, two); };
    switch (z->type) {
        case Z::Football: hideTracks("Zombie_football_leftarm_lower", "Zombie_football_leftarm_hand"); break;
        case Z::Newspaper: hideParts("Zombie_paper_hands", "Zombie_paper_leftarm_lower"); break;
        case Z::PoleVaulter: hideParts("Zombie_polevaulter_outerarm_lower", "Zombie_outerarm_hand"); break;
        case Z::Dancer: hideParts("Zombie_disco_outerarm_lower", "Zombie_disco_outerhand_point"); Zombie_SetTrackPicture(z, "Zombie_disco_outerhand"); break;
        case Z::BackupDancer: hideParts("Zombie_disco_outerarm_lower", "Zombie_disco_outerhand"); break;
        default: hideTracks("Zombie_outerarm_lower", "Zombie_outerarm_hand"); break;
    }
}
}

void Zombie_DropArm(Zombie* zombie, int flags) {
    if (StaysWhole(zombie) || zombie->shield == ShieldKind::Door || zombie->shield == ShieldKind::Newspaper) return;
    if (IsOneOf(zombie->state, ZombieState::SnorkelDives, ZombieState::DolphinWalks, ZombieState::DolphinDives, ZombieState::DolphinRides, ZombieState::DolphinLeaps, ZombieState::PaperReads) || !zombie->hasArm) return;
    zombie->hasArm = false;
    HideLowerArm(zombie);
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    float x = static_cast<float>(double(zombie->x) + place.x + 45.0), y = static_cast<float>(double(zombie->y) + place.y + place.bodyY + 78.0);
    if (Zombie_WalksRight(zombie)) x = static_cast<float>(x + 36.0);
    if (Animation* a = BodyOf(zombie)) {
        const ArmRow& row = StumpOf(zombie->type);
        Zombie_TrackPosition(zombie, row.lower, &x, &y);
        Show(a, row.upper, row.stump);
        if (zombie->type == Z::Pogo) {
            Show(a, "Zombie_pogo_stickhands", PictureName::PogoStickhands2);
            ShowBoth(a, "Zombie_pogo_stick", PictureName::PogoStickDamage2A, "Zombie_pogo_stick2", PictureName::PogoStickDamage2B);
        }
        if (zombie->type == Z::Flag || zombie->type == Z::OwnFace)
            if (Animation* flag = FindAnimation(*zombie->app, zombie->extraAnimation)) Show(flag, "Zombie_flag", PictureName::Flag3);
    }
    if (!zombie->inWater && !(flags & kNothingFlies))
        if (Particles* arm = Throw(zombie, x, y, zombie->drawOrder + 1, zombie->state == ZombieState::Mown ? 73 : 7)) TakePictureOf(arm, kArms, zombie->type);
    App_PlaySoundGroup(zombie->app, kSoundGroup25);
}
REPLACE_VOID(0x53E830, 4, Zombie_DropArm, edi, s0)

// It falls down and goes on foot. facesRight stands for having the stick here.
void Zombie_LosePogo(Zombie* zombie, int flags) {
    if (!zombie->facesRight) return;
    if (!(flags & kNothingFlies)) {
        float x, y;
        const int order = zombie->drawOrder + 1;
        Zombie_TrackPosition(zombie, "Zombie_pogo_stick", &x, &y);
        if (Particles* stick = App_AddParticles(zombie->app, x, static_cast<float>(y + 30.0), order, 16)) Particles_ScaleAll(stick, zombie->size);
    }
    zombie->heightKind = HeightKind::Falls;
    zombie->state = ZombieState::Walks;
    Zombie_ChooseWalkAnimation(zombie, 0);
    zombie->boxes[0] = {36, 17, 42, 115};
    zombie->boxes[1] = {20, 17, 50, 115};
    zombie->shieldHealth = 0;
    zombie->shield = ShieldKind::None;
    zombie->facesRight = false;
}
REPLACE_VOID(0x539B60, 4, Zombie_LosePogo, edi, s0)

// The sled is gone: all four go on by foot after a while.
void Zombie_BobsledCrash(Zombie* zombie) {
    constexpr int kTime = 150;
    zombie->height = 0;
    zombie->boxes[0] = {36, 0, 42, 115};
    zombie->state = ZombieState::SledBreaks;
    zombie->stateTime = kTime;
    Zombie_ChooseWalkAnimation(zombie, 0);
    const Animation* first = SurelyBodyOf(zombie);
    for (int i = 0; i < 3; ++i) {
        Zombie& other = zombie->board->zombies.block[zombie->followers[i] & 0xFFFF];
        other.state = ZombieState::SledBreaks;
        other.stateTime = kTime;
        other.y = Zombie_PosYForRow(zombie, zombie->row);
        other.height = 0;
        Zombie_ChooseWalkAnimation(&other, 0);
        Animation* a = SurelyAnimation(zombie->app, other.animation);
        other.speed = zombie->speed;
        a->at = RandomFloatBelow(1);
        a->rate = first->rate;
    }
}
REPLACE_VOID(0x53C710, 0, Zombie_BobsledCrash, ebx)

void Zombie_DestroyZamboni(Zombie* zombie, int flags) {
    constexpr int kTime = 280;
    if (!(flags & kPunctures)) { Explode(zombie, 63); return; }
    zombie->broken = true;
    PlayVaried(zombie->app, kSoundFlat);
    zombie->state = ZombieState::Dying;
    ParticlesNear(zombie, 29, 114, 62);
    zombie->speed = 0;
    if (RandomBelow(4) == 0 && zombie->x < 600) {
        Zombie_PlayTrack(zombie, "anim_wheelie2", 3, 10, 10);
        zombie->stateTime = kTime;
        return;
    }
    Animation* a = BodyOf(zombie);
    if (Particles* smoke = App_AddParticles(zombie->app, 0, 0, 0, kSmoke)) Reanim_AttachParticles(a, "Zombie_zamboni_1", smoke, 35, 85);
    zombie->stateTime = kTime;
    Zombie_PlayTrack(zombie, "anim_wheelie1", 3, 10, 12);
}
REPLACE_VOID(0x543410, 4, Zombie_DestroyZamboni, eax, s0)

void Zombie_DestroyCatapult(Zombie* zombie, int flags) {
    constexpr int kTime = 280;
    if (!(flags & kPunctures)) { Explode(zombie, 65); return; }
    PlayVaried(zombie->app, kSoundFlat);
    zombie->state = ZombieState::Dying;
    ParticlesNear(zombie, 29, 114, 62);
    zombie->speed = 0;
    Zombie_AttachParticles(zombie, 47, 77, kSmoke);
    zombie->stateTime = kTime;
    Zombie_PlayTrack(zombie, "anim_bounce", 3, 10, 12);
}
REPLACE_VOID(0x543680, 4, Zombie_DestroyCatapult, eax, s0)
}  // namespace pvzre
