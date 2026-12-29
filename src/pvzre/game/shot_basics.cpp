// Shots: where they hit and how (re/projectiles.md).
#include "game/records.h"
#include "replace.h"

namespace pvzre {
bool Projectile_IsSplash(Projectile* shot, Zombie* target);

// For the damage: 1 passes the shield (from above or behind), 2 hurts shield and what is behind it, 4 slows.
int Projectile_DamageFlags(Projectile* shot, Zombie* target) {
    int flags = 0;
    if (Projectile_IsSplash(shot, target)) flags = 2;
    else if (IsOneOf(shot->way, 1, 6) || (shot->way == 7 && shot->speedX < 0)) flags = 1;
    if (IsOneOf(shot->type, ShotKind::SnowPea, ShotKind::WinterMelon)) flags |= 4;
    return flags;
}
REPLACE(0x475240, 0, Projectile_DamageFlags, edi, eax)

Rect* Projectile_HitBox(Rect* box, Projectile* shot) {
    const Rect& p = shot->place;
    switch (shot->type) {
        case ShotKind::Pea: case ShotKind::SnowPea: case ShotKind::ZombiePea: *box = {p.x - 15, p.y, p.width + 15, p.height}; break;
        case ShotKind::Cob: *box = {p.x + p.width / 2 - 115, p.y + p.height / 2 - 115, 230, 230}; break;
        case ShotKind::Melon: case ShotKind::WinterMelon: *box = {p.x + 20, p.y, 60, p.height}; break;
        case ShotKind::FirePea: *box = {p.x, p.y, p.width - 10, p.height}; break;
        case ShotKind::Spike: *box = {p.x - 25, p.y, p.width + 25, p.height}; break;
        default: *box = p;
    }
    return box;
}
REPLACE(0x476C10, 0, Projectile_HitBox, ecx, esi)
}  // namespace pvzre
