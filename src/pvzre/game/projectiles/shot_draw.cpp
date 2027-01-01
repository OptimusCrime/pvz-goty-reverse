// Shots and their shadows (re/projectiles.md).
#include "game/plants/plant_drawing.h"

#include <cmath>

namespace pvzre {
int Board_PixelToColumn(Board* board, int x, int y);

namespace {
struct ShotLook { PlantPicture picture; float scale; };
ShotLook LookOf(const Projectile& shot) {
    constexpr int kPuffGrows = 30;
    switch (shot.type) {
        case ShotKind::Pea: case ShotKind::ZombiePea: return {PlantPicture::Pea, 1};
        case ShotKind::SnowPea: return {PlantPicture::SnowPea, 1};
        case ShotKind::Spike: return {PlantPicture::Spike, 1};
        case ShotKind::Star: return {PlantPicture::Star, 1};
        case ShotKind::Puff: return {PlantPicture::Puff, Curve_BetweenTimes(0, kPuffGrows, shot.age, 0.3f, 1, kStraight)};
        case ShotKind::Cob: return {PlantPicture::Cob, 0.9f};
        case ShotKind::BossBall: return {PlantPicture::BossBall, 1.1f};
        case ShotKind::Cabbage: return {PlantPicture::Cabbage, 1};
        case ShotKind::Kernel: return {PlantPicture::Kernel, 0.95f};
        case ShotKind::Butter: return {PlantPicture::Butter, 0.8f};
        case ShotKind::Melon: return {PlantPicture::Melon, 1};
        case ShotKind::WinterMelon: return {PlantPicture::WinterMelon, 1};
        default: return {PlantPicture::None, 1};  // burning peas are only what hangs on them
    }
}
bool IsNothing(float number) { return std::fabs(number) < 1e-6f; }
}  // namespace

void Projectile_Draw(Projectile* shot, Graphics* g) {
    constexpr int kFliesBack = 4;
    const ShotLook look = LookOf(*shot);
    void* picture = look.picture == PlantPicture::None ? nullptr : PictureOf(look.picture);
    if (picture) {
        const int width = Image_CellWidth(picture), height = Image_CellHeight(picture);
        const Rect part{shot->frame * width, g_shotRows[static_cast<int>(shot->type)].pictureRow * height, width, height};
        if (IsNothing(shot->angle) && IsNothing(static_cast<float>(look.scale - 1.0))) {
            const Rect to{0, 0, width, height};
            Graphics_DrawImageMirrorStretched(g, picture, &to, &part, shot->way == kFliesBack);
        } else {
            const Board* board = shot->board;
            const float x = static_cast<float>(width * 0.5 + shot->x + board->place.x);
            const float y = static_cast<float>(static_cast<double>(shot->height) + shot->y + height * 0.5 + board->place.y);
            float matrix[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
            Matrix_FromScaleAngle(matrix, x, y, shot->angle, look.scale, look.scale);
            constexpr int kClip = 0, kMode = 9;  // places in the page's settings
            Image_DrawTransformed(picture, g, &part, matrix, &g->look[kClip], &g_colourPlain, g->look[kMode]);
        }
    }
    if (shot->attached) {
        GraphicsCopy on(g);
        on.x = static_cast<float>(static_cast<double>(on.x) - shot->place.x);
        on.y = static_cast<float>(static_cast<double>(on.y) - shot->place.y);
        if (Attachment* attached = g_effects->attachments->Find(shot->attached)) Attachment_DrawAll(attached, &on, false);
    }
}
REPLACE_VOID(0x476570, 4, Projectile_Draw, ecx, s0)

// On the ground below it, larger and paler for large ones, smaller the higher one flies in an arc.
void Projectile_DrawShadow(Projectile* shot, Graphics* g) {
    Board* board = shot->board;
    float x = static_cast<float>(static_cast<double>(shot->x) - shot->place.x), y = static_cast<float>(static_cast<double>(shot->y) - shot->place.y);
    const int found = Board_PixelToColumn(board, shot->place.x, shot->place.y);
    const bool raised = board->squares[found > 0 ? found : 0][shot->row] == SquareKind::High;
    if (shot->startedHigh && !raised) y = static_cast<float>(y + 30.0);
    else if (!shot->startedHigh && raised) y = static_cast<float>(y - 30.0);
    const int cell = IsOneOf(board->scene, Scene::Night, Scene::Fog, Scene::RoofNight, Scene::MushroomGarden, Scene::Aquarium) ? 1 : 0;

    float scale = 1, stretch = 1;
    switch (shot->type) {
        case ShotKind::Pea: case ShotKind::ZombiePea: x = static_cast<float>(x + 3.0); break;
        case ShotKind::SnowPea: x = static_cast<float>(x - 1.0); scale = 1.3f; break;
        case ShotKind::Star: x = static_cast<float>(x + 7.0); break;
        case ShotKind::Cabbage: case ShotKind::Kernel: case ShotKind::Butter: case ShotKind::Melon: case ShotKind::WinterMelon:
            x = static_cast<float>(x + 3.0);
            y = static_cast<float>(y + 10.0);
            scale = 1.6f;
            break;
        case ShotKind::Puff: return;
        case ShotKind::Cob: stretch = 3; x = static_cast<float>(x + 57.0); break;
        case ShotKind::FirePea: scale = 1.4f; break;
        default: break;
    }
    if (shot->way == 1) {
        const float height = -shot->height;
        const float most = height <= 0 ? 0 : height < 200 ? height : 200;
        scale = static_cast<float>(static_cast<double>(static_cast<float>(200.0 / (most + 200.0))) * scale);
    }
    Image_DrawCellScaled(g, PictureOf(PlantPicture::ShotShadows), x, static_cast<float>(static_cast<double>(shot->shadowY) - shot->y + y), cell, 0,
                         static_cast<float>(static_cast<double>(scale) * stretch), scale);
}
REPLACE_VOID(0x476900, 4, Projectile_DrawShadow, eax, s0)
}  // namespace pvzre
