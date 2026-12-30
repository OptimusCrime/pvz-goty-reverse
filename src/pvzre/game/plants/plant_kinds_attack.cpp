// Plants with an action of their own: squash, doom-shroom, blover, umbrella, cob cannon, cactus, chomper (re/plants.md).
#include "game/plants/plant_parts.h"

namespace pvzre {
int Plant_TargetFlags(Plant* plant, int way);
int Plant_DrawOrder(Plant* plant);
Rect* Plant_Reach(Rect* box, Plant* plant, int way);
Zombie* Plant_FindTarget(Plant* plant, int row, int way);
void Plant_PlayTrack(Plant* plant, const char* part, int loop, float rate, int mixing);
void Plant_PlayIdle(Plant* plant, float rate);
void Plant_Remove(Plant* plant);
void Plant_DoSpecial(Plant* plant);
bool Zombie_WalksRight(Zombie* zombie);
bool Zombie_IsBouncing(Zombie* zombie);
int Zombie_BobsledPosition(Zombie* zombie);
bool Board_IsWater(Board* board, int column, int row);
bool Board_HasRoof(Board* board);
int Board_PixelToColumn(Board* board, int x, int y);
int Board_ColumnToPixelX(Board* board, int column, int row);
int Board_ColumnToPixelY(Board* board, int column, int row);

// Everything under the squash as it comes down; a football player from a little further away.
void Plant_SquashLand(Plant* plant) {
    const int flags = Plant_TargetFlags(plant, 0);
    Rect reach;
    Plant_Reach(&reach, plant, 0);
    for (Zombie& z : Zombies{plant->board}) {
        if (!IsBossOrInRow(z, plant->row) || !Zombie_CanBeTarget(&z, flags)) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        if (OverlapAcross(reach, body) > (z.type == ZombieKind::Football ? -20 : 0)) Zombie_TakeDamage(&z, 18, 1800);
    }
}
REPLACE_VOID(0x466A90, 4, Plant_SquashLand, s0)

// The nearest zombie of the row, but the one it has looked at already if that one still counts.
Zombie* Plant_FindSquashTarget(Plant* plant) {
    const int flags = Plant_TargetFlags(plant, 0);
    Rect reach;
    Plant_Reach(&reach, plant, 0);
    Zombie* best = nullptr;
    int bestGap = 0;
    for (Zombie& z : Zombies{plant->board}) {
        if (!IsBossOrInRow(z, plant->row) || !z.hasHead || Zombie_IsPulledUnder(&z) || !Zombie_CanBeTarget(&z, flags)) continue;
        Rect body;
        Zombie_HitBox(&body, &z);
        const bool vaultsBehind = z.state == 11 && body.x < plant->place.x + 20;
        if (!vaultsBehind && (IsOneOf(z.state, 11, 12, 58, 52, 53, 54) || Zombie_BobsledPosition(&z) != -1)) continue;
        const int gap = -OverlapAcross(reach, body);
        if (gap > (z.eating ? 110 : 70)) continue;
        const bool fast = IsOneOf(z.state, 13, 11, 55) || IsOneOf(z.type, ZombieKind::Imp, ZombieKind::Football) || App_IsVasePuzzle(plant->app);
        if (!Zombie_WalksRight(&z) && body.x + body.width < reach.x - (fast ? 60 : 0)) continue;
        if (z.id == plant->target) return &z;
        if (!best || gap < bestGap) { best = &z; bestGap = gap; }
    }
    return best;
}
REPLACE(0x466B80, 4, Plant_FindSquashTarget, s0)

// Waits (0), looks (3), goes up (4), flies over (5), falls (6), lies there (7).
void Plant_UpdateSquash(Plant* plant) {
    Rect& place = plant->place;
    Board* board = plant->board;
    if (plant->state == 0) {
        Zombie* z = Plant_FindSquashTarget(plant);
        if (!z) return;
        plant->target = z->id;
        plant->targetX = static_cast<int>(Zombie_XAfter(z, 0)) - place.width / 2;
        plant->state = 3;
        plant->stateTime = 80;
        Plant_PlayTrack(plant, plant->targetX < place.x ? "anim_lookleft" : "anim_lookright", kHold, 24, 10);
        App_PlaySoundGroup(plant->app, 41);
        return;
    }
    if (plant->state == 3) {
        if (plant->stateTime) return;
        Plant_PlayTrack(plant, "anim_jumpup", kHold, 24, 20);
        plant->state = 4;
        plant->stateTime = 45;
        return;
    }
    if (plant->state == 4) {
        if (plant->stateTime) return;
        if (Zombie* z = Plant_FindSquashTarget(plant)) plant->targetX = static_cast<int>(Zombie_XAfter(z, 30)) - place.width / 2;
        plant->state = 5;
        plant->stateTime = 50;
        plant->drawOrder = 10000 * plant->row + 305000;
        return;
    }
    int column = Board_PixelToColumn(board, plant->targetX, place.y);
    if (column < 0) column = 0;
    const int ground = Board_ColumnToPixelY(board, column, plant->row) + 8;
    constexpr int kAbove = 120;
    if (plant->state == 5) {
        const int startY = Board_ColumnToPixelY(board, plant->column, plant->startRow), startX = Board_ColumnToPixelX(board, plant->column, plant->startRow);
        place.x = Curve_WholeNumber(50, 20, plant->stateTime, startX, plant->targetX, kSoft);
        place.y = Curve_WholeNumber(50, 20, plant->stateTime, startY, ground - kAbove, kSoft);
        if (plant->stateTime) return;
        Plant_PlayTrack(plant, "anim_jumpdown", kHold, 60, 0);
        plant->state = 6;
        plant->stateTime = 10;
    } else if (plant->state == 6) {
        place.y = Curve_WholeNumber(10, 0, plant->stateTime, ground - kAbove, ground, kStraight);
        if (plant->stateTime == 5) Plant_SquashLand(plant);
        if (plant->stateTime) return;
        if (Board_IsWater(board, column, plant->row)) {
            App_AddReanim(plant->app, Whole(place.x - 11), Whole(place.y + 20), plant->drawOrder + 1, 32);
            App_PlaySoundGroup(plant->app, 1);
            PlaySample(plant->app, g_soundIntoWater);
            Plant_Remove(plant);
            return;
        }
        plant->state = 7;
        plant->stateTime = 100;
        board->shakeTime = 12;
        board->shakeX = 1;
        board->shakeY = 4;
        App_PlaySoundGroup(plant->app, 40);
        const float down = Board_HasRoof(board) ? 69.0f : 80.0f;
        App_AddParticles(plant->app, Whole(place.x + 40), static_cast<float>(static_cast<double>(place.y) + down), plant->drawOrder + 4, 97);
    } else if (plant->state == 7) {
        if (plant->stateTime == 0) Plant_Remove(plant);
    }
}
REPLACE_VOID(0x466D70, 4, Plant_UpdateSquash, s0)

// Trembles, the more the further up, until it goes off.
void Plant_UpdateDoomOrIceCharge(Plant* plant) {
    if (plant->asleep || plant->state == 2) return;
    plant->state = 2;
    plant->effectTime = 100;
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    Reanim_SetPart(body, "anim_explode");
    body->rate = 23;
    body->loop = kHold;
    TrackOf(*body, "DoomShroom_head1").shake = 1;
    TrackOf(*body, "DoomShroom_head2").shake = 2;
    TrackOf(*body, "DoomShroom_head3").shake = 2;
    App_PlaySoundGroup(plant->app, 57);
}
REPLACE_VOID(0x467180, 0, Plant_UpdateDoomOrIceCharge, eax)

void Plant_UpdateBlover(Plant* plant) {
    Animation& body = BodyOf(plant);
    if (body.loops > 0 && body.loop != kLoop) {
        Reanim_SetPart(&body, "anim_loop");
        body.loop = kLoop;
    }
    if (plant->state != 2 && plant->effectTime == 0) Plant_DoSpecial(plant);
}
REPLACE_VOID(0x4672B0, 0, Plant_UpdateBlover, edi)

void Plant_RemoveWhenShown(Plant* plant) { if (plant->state == 2 && BodyOf(plant).loops > 0) Plant_Remove(plant); }
REPLACE_VOID(0x467310, 0, Plant_RemoveWhenShown, ecx)

// The umbrella opens (40), is open and drawn over everything in its row (41), folds up again (0).
void Plant_UpdateUmbrella(Plant* plant) {
    if (plant->state == 40) {
        if (plant->stateTime) return;
        plant->state = 41;
        plant->drawOrder = 10000 * plant->row + 315000;
    } else if (plant->state == 41 && BodyOf(plant).loops > 0) {
        Plant_PlayIdle(plant, 0);
        plant->state = 0;
        plant->drawOrder = Plant_DrawOrder(plant);
    }
}
REPLACE_VOID(0x467350, 0, Plant_UpdateUmbrella, eax)

// Empty (35), loads (36), ready with its cob blinking (37), fires (38).
void Plant_UpdateCobCannon(Plant* plant) {
    if (plant->state == 35) {
        if (plant->stateTime) return;
        plant->state = 36;
        Plant_PlayTrack(plant, "anim_charge", kHold, 12, 20);
    } else if (plant->state == 36) {
        Animation& body = BodyOf(plant);
        if (Reanim_PassedTime(&body, 0.5f)) App_PlaySoundGroup(plant->app, 64);
        if (body.loops > 0) { plant->state = 37; Plant_PlayIdle(plant, 12); }
    } else if (plant->state == 37) {
        Animation& body = BodyOf(plant);
        AnimationTrack& cob = TrackOf(body, "CobCannon_cob");
        int room[4];
        const int* colour = &Colour_Flash(reinterpret_cast<Colour*>(room), 75, plant->board->counter)->red;
        for (int i = 0; i < 4; ++i) cob.colour[i] = colour[i];
    } else if (plant->state == 38) {
        if (Reanim_PassedTime(&BodyOf(plant), 0.48f)) App_PlaySoundGroup(plant->app, 76);
    }
}
REPLACE_VOID(0x4673D0, 0, Plant_UpdateCobCannon, eax)

// Low (30), rises (31) when something flies in its row, high (32), comes down again (33).
void Plant_UpdateCactus(Plant* plant) {
    if (plant->shotTime > 0) return;
    Animation& body = BodyOf(plant);
    if (plant->state == 31) {
        if (body.loops <= 0) return;
        plant->state = 32;
        Plant_PlayTrack(plant, "anim_idlehigh", kLoop, 0, 20);
        if (App_IsZombiePuzzle(plant->app)) body.rate = 0;
        plant->actionTime = 1;
    } else if (plant->state == 32) {
        if (Plant_FindTarget(plant, plant->row, 0)) return;
        plant->state = 33;
        Plant_PlayTrack(plant, "anim_lower", kHold, body.data->rate, 20);
    } else if (plant->state == 33) {
        if (body.loops <= 0) return;
        plant->state = 30;
        Plant_PlayIdle(plant, 0);
    } else if (Plant_FindTarget(plant, plant->row, 0)) {
        plant->state = 31;
        Plant_PlayTrack(plant, "anim_rise", kHold, body.data->rate, 20);
        App_PlaySoundGroup(plant->app, 63);
    }
}
REPLACE_VOID(0x467590, 0, Plant_UpdateCactus, eax)

// Waits (1), bites (10), has something in its mouth (11) or not (12), chews (13), swallows (14).
void Plant_UpdateChomper(Plant* plant) {
    Animation* body = FindAnimation(plant->app, plant->animations[0]);
    const auto start = [&](const char* part, float rate) {
        Reanim_PlayTrack(body, 20);
        body->rate = rate;
        body->loop = kHold;
        body->loops = 0;
        Reanim_SetPart(body, part);
    };
    switch (plant->state) {
        case 1:
            if (!Plant_FindTarget(plant, plant->row, 0)) return;
            start("anim_bite", 24);
            plant->state = 10;
            plant->stateTime = 70;
            break;
        case 10: {
            if (plant->stateTime) return;
            App_PlaySoundGroup(plant->app, 61);
            Zombie* z = Plant_FindTarget(plant, plant->row, 0);
            const bool tooLarge = z && IsOneOf(z->type, ZombieKind::Giant, ZombieKind::RedEyedGiant, ZombieKind::Boss);
            const bool gotAway = !z || (z->frozen <= 0 && z->held <= 0 && (Zombie_IsBouncing(z) || IsOneOf(z->state, 11, 12)));
            if (tooLarge) {
                App_PlaySoundGroup(plant->app, 1);
                Zombie_TakeDamage(z, 0, 40);
                plant->state = 12;
            } else if (gotAway) {
                plant->state = 12;
            } else {
                Zombie_DieWithLoot(z);
                plant->state = 11;
            }
            break;
        }
        case 11:
            if (body->loops <= 0) return;
            body->rate = 15;
            body->loop = kLoop;
            body->loops = 0;
            Reanim_SetPart(body, "anim_chew");
            if (App_IsZombiePuzzle(plant->app)) body->rate = 0;
            plant->state = 13;
            plant->stateTime = 4000;
            break;
        case 13:
            if (plant->stateTime) return;
            start("anim_swallow", 12);
            plant->state = 14;
            break;
        case 12: case 14:
            if (body->loops <= 0) return;
            Plant_PlayIdle(plant, body->data->rate);
            plant->state = 1;
            break;
        default: break;
    }
}
REPLACE_VOID(0x4676C0, 0, Plant_UpdateChomper, eax)
}  // namespace pvzre
