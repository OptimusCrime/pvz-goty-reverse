// Zombies: drawing (re/zombie_life.md). The colours say what has happened to one: hit, slowed, charmed, burnt.
#include "game/zombies/zombie_drawing.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
constexpr Colour kCharmed{128, 64, 192, kFull}, kCold{75, 75, kFull, kFull}, kPoisoned{100, 150, 25, kFull};

struct Look { Colour tint{kFull, kFull, kFull, kFull}, added = kNothingAdded; bool hasAdded = false; };
Colour With(Colour colour, int alpha) { colour.alpha = alpha; return colour; }
int Within(int value) { return value <= 0 ? 0 : value >= kFull ? kFull : value; }
void SetLook(Animation* a, const Look& look) {
    const auto copy = [](int* to, const Colour& from) { to[0] = from.red; to[1] = from.green; to[2] = from.blue; to[3] = from.alpha; };
    copy(a->tint, look.tint);
    copy(a->added, look.added);
    a->hasAdded = look.hasAdded;
}
bool IsCold(const Zombie* z) { return z->slowed > 0 || z->frozen > 0; }

Look LookFor(Zombie* z, int alpha) {
    Look look;
    look.tint.alpha = alpha;
    const auto stain = [&](const Colour& colour) { look = {With(colour, alpha), With(colour, alpha), true}; };
    if (z->state == ZombieState::Burnt) {
        look.tint = {0, 0, 0, alpha};
    } else if (z->type == Z::Boss && z->state != ZombieState::Dying && z->health < z->fullHealth / 10) {  // nearly beaten: it throbs
        constexpr int kPeriod = 40, kSwing = 9;
        const int now = z->board->counter % kPeriod, light = Curve_WholeNumber(0, kPeriod - 1, now, 155, 255, kSwing);
        look.tint = {light, light, light, alpha};
        if (IsCold(z)) look.tint.red = look.tint.green = Curve_WholeNumber(0, kPeriod - 1, now, 65, 75, kSwing);
    } else if (z->turned) {
        stain(kCharmed);
    } else if (IsCold(z)) {
        stain(kCold);
    } else if (z->heightKind == HeightKind::Swims && z->health < 100) {
        stain(kPoisoned);
    }
    if (z->flash > 0 && Zombie_BobsledPosition(z) == -1) {
        const Colour glow = Glow(z->flash), old = look.added;
        look.added = {Within(old.red + glow.red), Within(old.green + glow.green), Within(old.blue + glow.blue), Within(old.alpha + glow.alpha)};
        look.hasAdded = true;
    }
    return look;
}
// Its shield flashes on its own and trembles to the side.
void DrawShield(const Zombie* z, Animation* body, Graphics* g, int alpha) {
    constexpr int kShieldGroup = 1, kLongest = 12;
    constexpr double kReach = 3;
    Look look;
    look.tint.alpha = alpha;
    if (z->state == ZombieState::Burnt) look.tint = {0, 0, 0, alpha};
    else if (z->shieldFlash > 0) { look.added = Glow(z->shieldFlash); look.hasAdded = true; }
    SetLook(body, look);
    float aside = 0;
    if (z->shieldShake > 0) {
        const float over = static_cast<float>((z->shieldShake - kLongest) / double(-kLongest));
        aside = over <= 0 ? 3.0f : over >= 1 ? 0.0f : static_cast<float>((0 - kReach) * over + kReach);
    }
    g->x = g->x + aside;
    Reanim_Draw(body, g, kShieldGroup);
    g->x = g->x - aside;
}
}

void Zombie_DrawAnimation(Zombie* zombie, Graphics* g, const BodyPlace* place, int group) {
    constexpr int kHandGroup = 3, kFaceGroup = 4;
    Animation* body = BodyOf(zombie);
    if (!body) return;
    if (place->clip > kNoCut) {
        const int height = Whole(static_cast<float>(120.0 - place->clip + 71.0)), y = Whole(static_cast<float>(double(place->y) + place->bodyY - 78.0));
        Graphics_SetClipRect(g, Whole(place->x - 200.0), y, 520, height);
    }
    const int alpha = zombie->fade < 0 ? kFull : Within(zombie->fade * kFull / 10);
    const Look look = LookFor(zombie, alpha);
    SetLook(body, look);
    switch (zombie->type) {
        case Z::BobsledTeam:
            Zombie_DrawBobsled(zombie, g, place, true);
            Reanim_Draw(body, g, group);
            Zombie_DrawBobsled(zombie, g, place, false);
            break;
        case Z::Bungee: Zombie_DrawBungee(zombie, g); break;
        case Z::Dancer: Zombie_DrawDancerLight(g, zombie); break;
        default: Reanim_Draw(body, g, group); break;
    }
    if (zombie->shield != ShieldKind::None) DrawShield(zombie, body, g, alpha);
    if (zombie->shield >= ShieldKind::Door && zombie->shield <= ShieldKind::Ladder) {  // the hand that holds it
        SetLook(body, look);
        Reanim_Draw(body, g, kHandGroup);
    }
    if (zombie->type == Z::OwnFace) {
        SetLook(body, look);
        Reanim_Draw(body, g, kHandGroup);
        Reanim_Draw(body, g, kFaceGroup);
    }
    Graphics_ClearClipRect(g);
}
REPLACE_VOID(0x541A40, 12, Zombie_DrawAnimation, ecx, s0, s1, s2)

// Ice at the feet of a frozen one: once behind it, once in front.
void Zombie_DrawIceBlock(Zombie* zombie, Graphics* g, const BodyPlace* place, bool front) {
    if (zombie->inWater || zombie->type == Z::Boss) return;
    float x = 46, y = static_cast<float>(place->bodyY + 92.0), scale = 1;
    const auto lower = [&](double by) { y = static_cast<float>(y + by); };
    switch (zombie->type) {
        case Z::Pogo: x = 36; lower(20); break;
        case Z::Giant: case Z::RedEyedGiant: x = 26; lower(-7); scale = 1.6f; break;
        case Z::Bungee: x = 1; lower(-23); scale = 1.2f; break;
        case Z::Digger: x = 19; break;
        case Z::Catapult: x = 78; break;
        case Z::Balloon: x = 37; lower(27); break;
        default: break;
    }
    Image_DrawScaled(PictureOf(front ? PictureName::Icetrap : PictureName::Icetrap2), g, x, y, scale, scale);
}
REPLACE_VOID(0x542A80, 4, Zombie_DrawIceBlock, eax, edx, ecx, s0)

// The butter on its head.
void Zombie_HeadPosition(Zombie* zombie, const BodyPlace* place, Graphics* g) {
    float x = static_cast<float>(double(place->x) + zombie->x + place->headX + 11.0);
    float y = static_cast<float>(double(place->y) + zombie->y + place->headY + place->bodyY + 21.0), scale = 1;
    if (zombie->state == ZombieState::PaperLost) Zombie_TrackPosition(zombie, "anim_head_look", &x, &y);
    else if (zombie->type == Z::Catapult) Zombie_TrackPosition(zombie, "Zombie_catapult_driver_head", &x, &y);
    else if (zombie->animation) Zombie_TrackPosition(zombie, "anim_head1", &x, &y);
    x = static_cast<float>(x - (zombie->x + 29.0));
    y = static_cast<float>(y - (zombie->y + 36.0));
    const auto move = [&](double right, double down) { x = static_cast<float>(x + right); y = static_cast<float>(y + down); };
    switch (zombie->type) {
        case Z::Pogo: move(0, -5); break;
        case Z::Giant: case Z::RedEyedGiant: move(-5, -15); scale = 1.2f; break;
        case Z::Bungee: scale = 1.2f; break;
        case Z::SquashHead: move(6, -9); break;
        case Z::NutHead: move(-6, -1); break;
        case Z::TallNutHead: move(-24, -39); break;
        default: break;
    }
    Image_DrawScaled(PictureOf(PictureName::CornpultButterSplat), g, x, y, scale, scale);
}
REPLACE_VOID(0x542BC0, 4, Zombie_HeadPosition, ecx, eax, s0)

namespace {
// Smoke, splashes and what else hangs on it, drawn at the place of the zombie although the page has moved there already.
void DrawAttached(const Zombie* z, const BodyPlace& p, Graphics* g) {
    GraphicsCopy copy(g);
    const float left = static_cast<float>(z->place.x), top = static_cast<float>(z->place.y);
    copy.x = copy.x - left;
    copy.y = static_cast<float>(static_cast<float>(double(copy.y) - top) + double(p.bodyY));
    if (p.clip > kNoCut) {
        const int height = Whole(static_cast<float>(120.0 - p.clip + 21.0)), y = Whole(double(top) + static_cast<float>(p.y - 28.0));
        Graphics_ClipRect(&copy, Whole(double(left) + p.x - 400.0), y, 920, height);
    }
    Attachment_DrawById(z->attached, &copy, false);
}
}

void Zombie_Draw(Zombie* zombie, Graphics* g) {
    constexpr int kBeingLookedAt = -3;
    constexpr auto kInvisible = static_cast<Mode>(21);
    if (zombie->heightKind == HeightKind::Hangs) return;
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    if (zombie->app->state == AppState::Lost && !Zombie_ClipAtDoor(zombie, g)) return;
    if (zombie->frozen > 0) Zombie_DrawIceBlock(zombie, g, &place, false);
    if (zombie->app->mode != kInvisible || zombie->wave == kBeingLookedAt) {
        if (zombie->animation) Zombie_DrawAnimation(zombie, g, &place, 0);
        else Zombie_DrawFlag540860(zombie, g, &place);
    }
    if (zombie->frozen > 0) Zombie_DrawIceBlock(zombie, g, &place, true);
    if (zombie->held > 0) Zombie_HeadPosition(zombie, &place, g);
    if (zombie->attached) DrawAttached(zombie, place, g);
    Graphics_ClearClipRect(g);
}
REPLACE_VOID(0x542D60, 0, Zombie_Draw, edi, ebx)

namespace {
struct ShadowPlace { double right, left, down; };  // walking to the right, to the left
ShadowPlace ShadowOf(const Zombie* z, double size) {
    switch (z->type) {
        case Z::Football: return {-size * 11.0, size * 21.0 + 20.0, 16};
        case Z::Newspaper: return {5, 29, 0};
        case Z::PoleVaulter: return {-5, 36, 11};
        case Z::BobsledTeam: return {13, 20, 13};
        case Z::Imp: return {13, 25, 7};
        case Z::Digger: return {14, 17, 5};
        case Z::Snorkel: return {-2, 35, 5};
        case Z::DolphinRider: return {15, 19, 11};
        case Z::Yeti: return {20, 3, 20};
        case Z::Giant: case Z::RedEyedGiant: return {27, 27, 7};
        default: break;
    }
    return BodyOf(z) ? ShadowPlace{11, 23, 0} : ShadowPlace{-2, 35, 0};
}
// Small while it hangs high above the lawn.
float BungeeShadow(float height) {
    const float down = static_cast<float>((Whole(height) - 2000) / -1900.0);
    if (down <= 0) return 0.1f;
    return down >= 1 ? 1.5f : static_cast<float>(down * 1.3999999985098839 + 0.10000000149011612);
}
}

void Zombie_DrawShadow(Zombie* zombie, Graphics* g) {
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    if (zombie->app->state == AppState::Lost && !Zombie_ClipAtDoor(zombie, g)) return;
    const Z type = zombie->type;
    float y = static_cast<float>(double(place.bodyY) + place.y), scale = zombie->size, x = static_cast<float>(double(zombie->size) * 20.0 - 20.0 + place.x);
    const auto lower = [&](double by) { y = static_cast<float>(y + by); };
    const bool dark = !IsOnlyShown(*zombie) && IsOneOf(zombie->board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, static_cast<Scene>(6), static_cast<Scene>(8));
    const ShadowPlace at = ShadowOf(zombie, zombie->size);
    const bool isGiant = IsGiant(type);
    if (type == Z::Imp) scale = static_cast<float>(scale * 0.6000000238418579);
    if (isGiant) scale = static_cast<float>(scale * 1.5);
    x = static_cast<float>((!isGiant && Zombie_WalksRight(zombie) ? at.right : at.left) + x);
    if (at.down != 0) lower(at.down);
    if (type == Z::Newspaper) lower(4);
    if (type == Z::Balloon) lower(13);
    if (type == Z::Bungee) {
        x = static_cast<float>(x - 12.0);
        scale = BungeeShadow(zombie->height);
    }
    const bool falls = zombie->heightKind == HeightKind::OnLadder || zombie->heightKind == HeightKind::Falls || zombie->state == ZombieState::ImpFlies || type == Z::Bungee;
    if (falls || (zombie->state >= ZombieState::PogoBounces && zombie->state <= ZombieState::PogoLeapsFar) || Zombie_IsFlying(zombie)) {  // the shadow stays on the ground
        y = zombie->height + y;
        if (zombie->raised) lower(-30);
    }
    if (zombie->inWater) {
        Image_DrawScaledCentre(PictureOf(PictureName::WhitewaterShadow), g, x, static_cast<float>(y + 67.0), scale, scale);
    } else {
        Image_DrawCellScaledCentre(g, PictureOf(dark ? PictureName::Plantshadow2 : PictureName::Plantshadow), x, static_cast<float>(y + 92.0), 0, scale, scale);
    }
    Graphics_ClearClipRect(g);
}
REPLACE_VOID(0x548C40, 4, Zombie_DrawShadow, eax, s0)
}  // namespace pvzre
