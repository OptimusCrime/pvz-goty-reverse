// Zombies: what only some of them draw: the sled, the rope, the lights of the dancer (re/zombie_life.md).
#include "game/zombies/zombie_drawing.h"

namespace pvzre {
using Z = ZombieKind;
namespace {
enum Scenes { kRoofDay = 4, kRoofNight = 5 };

// Four sit in it and each is drawn on its own: which of them draws the inside of the sled and which its side.
struct SledParts { bool inside = false, side = false; };
SledParts PartsToDraw(Zombie* z, int position, bool before) {
    constexpr int kFirst = 0, kThird = 2, kLast = 3;
    if (z->wave == -2) return {before, !before};
    const SledParts both{true, true}, none;
    const auto pushed = [&] { return position == kThird && before ? both : none; };
    if (z->state == ZombieState::SledBreaks) return position == kFirst && !before ? both : none;
    if (z->state == ZombieState::SledPushed || z->state == ZombieState::Burnt) return pushed();
    if (z->state != ZombieState::SledRides) return none;
    if (0.5f > SurelyBodyOf(z)->at) return pushed();
    return {position == kLast && before, position == kFirst && !before};
}
float Part(int time, Real whole) { return static_cast<float>((time - 150) / whole); }  // of the last 150 updates
}

void Zombie_DrawBobsled(Zombie* zombie, Graphics* g, const BodyPlace* place, bool before) {
    constexpr int kGone = 3, kFadeTime = 30, kLeft = 150, kAdd = 1, kEven = 1;
    const int position = Zombie_BobsledPosition(zombie);
    Zombie* first = zombie;
    if (zombie->wave != -2) {
        if (position == -1) return;
        if (position != 0) first = &zombie->board->zombies.block[zombie->leader & 0xFFFF];
    }
    const SledParts parts = PartsToDraw(zombie, position, before);
    float x = static_cast<float>(Real(first->x) + place->x - zombie->x - 76.0), y = 15;
    int stage = kGone;
    PictureName side = PictureName::Bobsled4;
    if (zombie->state == ZombieState::SledBreaks) {  // slides on, sinks and fades
        const int time = zombie->stateTime, alpha = Curve_WholeNumber(kFadeTime, 0, time, kFull, 0, kEven);
        x = static_cast<float>((kLeft - time) * Real(zombie->speed) * 0.5 + x);
        const float slid = Part(time, -150.0);
        float back = 0;
        if (slid >= 1) back = 50;
        else if (slid > 0) back = static_cast<float>(50.0 * static_cast<float>(Real(slid) + slid - Real(slid) * slid));
        x = x - back;
        const float sunk = Part(time, -75.0_r), down = sunk <= 0 ? 5.0f : sunk < 1 ? static_cast<float>(sunk * 5.0_r + 5.0_r) : 10.0f;
        y = static_cast<float>(down + 15.0);
        if (alpha != kFull) DrawTinted(g, {kFull, kFull, kFull, alpha});
    } else {
        stage = Zombie_HeadItemStage(first);
        side = stage == 0 ? PictureName::Bobsled1 : stage == 1 ? PictureName::Bobsled2 : stage == 2 ? PictureName::Bobsled3 : PictureName::Bobsled4;
    }
    const auto draw = [&] {
        if (parts.inside && stage != kGone) Graphics_DrawImageF(g, PictureOf(PictureName::BobsledInside), x, y);
        if (parts.side) Graphics_DrawImageF(g, PictureOf(side), x, y);
    };
    if (zombie->state == ZombieState::Burnt) DrawTinted(g, kNothingAdded);
    draw();
    if (first->flash > 0) {
        Graphics_SetDrawMode(g, kAdd);
        DrawTinted(g, Glow(first->flash));
        draw();
        Graphics_SetDrawMode(g, 0);
    }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x5410C0, 8, Zombie_DrawBobsled, ecx, s0, s1, eax)

// The rope, piece by piece up to the edge of the window. Behind the machine of the boss it ends below that.
void Zombie_DrawBungeeCord(Zombie* zombie, int below, Graphics* g) {
    void* cord = PictureOf(PictureName::Bungeecord);
    const int piece = Whole(Image_CellHeight(cord) * Real(zombie->size));
    float x, y;
    Zombie_TrackPosition(zombie, "Zombie_bungi_body", &x, &y);
    bool cut = false;
    if (!IsOnlyShown(*zombie) && IsBossLevel(*zombie->app)) {
        const Zombie* boss = Board_FindBoss(zombie->board);
        int edge = 55;
        if (boss->state == ZombieState::BossBungeesLeave) edge = Whole(Curve_BetweenF(1, 0, 0.2f, SurelyBodyOf(boss)->at, 55, 0));
        if (zombie->targetColumn > boss->targetColumn) {
            const Rect rest{Whole(0.0_r - g->x), Whole(edge - Real(g->y)), 800, 600};
            Graphics_SetClipRectOf(g, &rest);
            cut = true;
        }
    }
    const float step = static_cast<float>(piece);
    for (y = y - step; y > Real(-piece); y = y - step)
        Image_DrawScaled(cord, g, static_cast<float>(below + 61.0_r - 4.0_r / zombie->size), y - zombie->y, zombie->size, zombie->size);
    if (cut) Graphics_ClearClipRect(g);
}
REPLACE_VOID(0x542220, 8, Zombie_DrawBungeeCord, s0, s1, ebx)

// It hangs before and behind what it carries: another zombie, or the plant it takes.
void Zombie_DrawBungee(Zombie* zombie, Graphics* g) {
    constexpr int kBehind = 0, kInFront = 2, kFlatColumns = 4;
    Animation* body = BodyOf(zombie);
    Board* board = zombie->board;
    Zombie_DrawBungeeCord(zombie, -22, g);
    Reanim_Draw(body, g, kBehind);
    if (Zombie* carried = board->zombies.Find(zombie->leader)) {
        GraphicsCopy copy(g);
        copy.y = copy.y - zombie->height;
        copy.x = static_cast<float>(Real(carried->x) - zombie->x + copy.x);
        BodyPlace place;
        Zombie_PlaceEffects(&place, carried);
        Zombie_DrawAnimation(carried, &copy, &place, 0);
    } else if (Plant* plant = board->plants.Find(zombie->targetPlant)) {
        GraphicsCopy copy(g);
        copy.y = static_cast<float>(30.0_r - zombie->height + copy.y);
        if (zombie->state == ZombieState::BungeeRises && IsSpikes(plant->type)) copy.y = static_cast<float>(copy.y - 34.0);
        const int scene = static_cast<int>(board->scene);
        if (plant->column <= kFlatColumns && (scene == kRoofDay || scene == kRoofNight)) copy.y = static_cast<float>(copy.y + 10.0);
        Plant_Draw(plant, &copy);
    }
    Reanim_Draw(body, g, kInFront);
}
REPLACE_VOID(0x541480, 4, Zombie_DrawBungee, ecx, s0)

// The mark on the lawn where one will come down.
void Zombie_DrawBungeeTarget(Zombie* zombie, Graphics* g) {
    constexpr int kEaseIn = 1;
    if (IsOnlyShown(*zombie) || IsBossLevel(*zombie->app)) return;
    if (zombie->state == ZombieState::BungeeHit || zombie->state == ZombieState::BungeeRises || zombie->leader) return;
    BodyPlace place;
    Zombie_PlaceEffects(&place, zombie);
    float x = static_cast<float>(zombie->place.x + 10.0_r), y = static_cast<float>(zombie->place.y + 60.0_r + place.bodyY + place.y);
    if (zombie->state == ZombieState::BungeeTarget || zombie->state == ZombieState::BungeeComes) {
        const int height = Whole(zombie->height);
        x = Curve_BetweenTimes(3000, 2600, height, 30, 0, kEaseIn) + x;
        y = Curve_BetweenTimes(3000, 2600, height, -600, 0, kEaseIn) + y;
    }
    Graphics_DrawImageF(g, PictureOf(PictureName::Bungeetarget), x, zombie->height + y);
}
REPLACE_VOID(0x5416B0, 4, Zombie_DrawBungeeTarget, edi, s0)

// He dances in a beam of changing colours.
void Zombie_DrawDancerLight(Graphics* g, Zombie* zombie) {
    static constexpr Colour kLights[] = {{250, 250, 160, kFull}, {114, 234, 170, kFull}, {216, 126, 202, kFull}, {90, 110, 140, kFull}, {240, 90, 130, kFull}};
    constexpr int kFirstLight = 700;
    const bool lit = !IsOneOf(zombie->state, ZombieState::DancerComesIn, ZombieState::DancerPointsFirst, ZombieState::Walks, ZombieState::Dying) && zombie->app->state != AppState::Lost;
    const int number = zombie->age < kFirstLight ? 0 : zombie->age / 100 * 7 % 5;
    const auto shine = [&](PictureName picture, float y) {
        if (!lit) return;
        DrawTinted(g, kLights[number]);
        Image_DrawScaled(PictureOf(picture), g, -30, y, 4, 4);
        Graphics_SetColorizeImages(g, false);
    };
    shine(PictureName::Spotlight2, 60);
    Reanim_Draw(BodyOf(zombie), g, 0);
    shine(PictureName::Spotlight, -480);
}
REPLACE_VOID(0x541800, 4, Zombie_DrawDancerLight, eax, s0)
}  // namespace pvzre
