// Drawing around plants: the shadow, what a magnet holds, the cut-out look of the puzzles against zombies.
#include "game/plants/plant_drawing.h"

#include <cmath>

namespace pvzre {
bool Board_IsNight(Board* board);
int Board_ColumnToPixelY(Board* board, int column, int row);
bool Plant_IsUpgradeSquare(Plant* plant, PlantKind type);
bool Plant_DrawBehind(Plant* plant);
float Plant_DrawOffset(Plant* plant, PlantKind type, Board* board, int column, int row);

namespace {
struct Shadow { float x, y, scale; };
Shadow ShadowOf(const Plant* plant) {
    constexpr float kUsualX = -3;
    switch (plant->type) {
        case PlantKind::Squash: {  // stays below while it jumps
            const float down = plant->board ? static_cast<float>(Board_ColumnToPixelY(plant->board, plant->column, plant->row) - plant->place.y + 51.0) : 51.0f;
            return {kUsualX, static_cast<float>(down + 5.0), 1};
        }
        case PlantKind::PuffShroom: return {kUsualX, 42, 0.5f};
        case PlantKind::SunShroom:
            if (plant->state == PlantState::SunSmall) return {kUsualX, 42, 0.5f};
            if (plant->state == PlantState::SunGrows) return {kUsualX, 42, static_cast<float>(BodyOf(plant).at * 0.5 + 0.5)};  // grows
            return {kUsualX, 42, 1};
        case PlantKind::UmbrellaLeaf: return {-7, 52, 0.5f};
        case PlantKind::FumeShroom: case PlantKind::GloomShroom: return {kUsualX, 47, 1.3f};
        case PlantKind::CabbagePult: case PlantKind::MelonPult: case PlantKind::WinterMelon: return {kUsualX, 47, 1};
        case PlantKind::KernelPult: return {0, 47, 1};
        case PlantKind::ScaredyShroom: return {-9, 55, 1};
        case PlantKind::Chomper: return {-21, 57, 1};
        case PlantKind::FlowerPot: return {-4, 46, 1};
        case PlantKind::TallNut: return {kUsualX, 54, 1.3f};
        case PlantKind::Pumpkin: return {kUsualX, 46, 1.4f};
        case PlantKind::Cactus: return {-8, 50, 1};
        case PlantKind::Plantern: return {kUsualX, 57, 1};
        case PlantKind::CoffeeBean: return {kUsualX, 71 + 10, 1};
        case PlantKind::GiantNut: return {-33, 56, 1.7f};
        default: return {kUsualX, 51, 1};
    }
}
PlantsOn OnSquareOf(const Plant* plant) {
    PlantsOn on{};
    Board_PlantsAt(&on, plant->board, plant->column, plant->row);
    return on;
}
// The colour of what is drawn next.
void Tint(Graphics* g, const Colour& colour) {
    Graphics_SetColorizeImages(g, true);
    Graphics_SetColor(g, &colour);
}
PlantPicture PictureOfHeld(int kind) {
    static constexpr PlantPicture kPictures[] = {
        PlantPicture::None, PlantPicture::Bucket, PlantPicture::Bucket2, PlantPicture::Bucket3, PlantPicture::Helmet, PlantPicture::Helmet2, PlantPicture::Helmet3,
        PlantPicture::Door, PlantPicture::Door2, PlantPicture::Door3, PlantPicture::PogoStick, PlantPicture::PogoStick, PlantPicture::PogoStick, PlantPicture::MusicBox,
        PlantPicture::Ladder, PlantPicture::Ladder2, PlantPicture::Ladder3, PlantPicture::LadderPlaced, PlantPicture::Silver, PlantPicture::Gold, PlantPicture::Diamond, PlantPicture::Pickaxe};
    return kPictures[kind];
}
}  // namespace

// Plants in or low on the ground have none, nor those that stand on or in another plant.
void Plant_DrawShadow(Plant* plant, Graphics* g, float x, float y) {
    if (IsOneOf(plant->type, PlantKind::LilyPad, PlantKind::Starfruit, PlantKind::TangleKelp, PlantKind::SeaShroom, PlantKind::CobCannon, PlantKind::Spikeweed, PlantKind::Spikerock,
                PlantKind::GraveBuster, PlantKind::Cattail) || plant->carried == 2) return;
    if (plant->onBoard) {
        const App* app = plant->board->app;
        if (app->mode == Mode::Garden && app->garden->shown == 0) return;
    }
    const bool dark = plant->board && Board_IsNight(plant->board);
    const Shadow shadow = ShadowOf(plant);
    if (plant->type == PlantKind::CoffeeBean && plant->board) {  // over another plant
        const PlantsOn on = OnSquareOf(plant);
        if (on.plant || on.around) return;
    }
    Image_DrawCellScaledCentre(g, PictureOf(dark ? PlantPicture::ShadowAtNight : PlantPicture::Shadow), static_cast<float>(static_cast<double>(shadow.x) + x),
                               static_cast<float>(static_cast<double>(shadow.y) + y), 0, shadow.scale, shadow.scale);
}
REPLACE_VOID(0x46BAB0, 16, Plant_DrawShadow, s0, s1, s2, s3)

// What a magnet holds, in spite of the name.
void Plant_DrawSeedPacketFace(Plant* plant, Graphics* g) {
    const float down = Plant_DrawOffset(plant, plant->type, plant->board, plant->column, plant->row);
    constexpr float kSize = 0.8f;
    for (const HeldMetal& held : plant->metal) {
        if (!held.kind) continue;
        const double x = static_cast<double>(held.x) - plant->place.x, y = static_cast<double>(held.y) - plant->place.y + down;
        void* picture = PictureOf(PictureOfHeld(held.kind));
        if (held.kind >= 18 && held.kind <= 20) Graphics_DrawImageCelAt(g, picture, static_cast<int>(x), static_cast<int>(y), 0, 0);  // money
        else Image_DrawCellScaled(g, picture, static_cast<float>(x), static_cast<float>(y), held.kind >= 10 && held.kind <= 12 ? held.kind - 10 : 0, 0, kSize, kSize);
    }
}
REPLACE_VOID(0x46B890, 4, Plant_DrawSeedPacketFace, ebx, s0)

// Four times over itself in browns, a little shifted, so that it looks cut out of wood.
void Plant_DrawIZombie(Challenge* challenge, Plant* plant, Graphics* g) {
    Animation* body = FindAnimation(challenge->app, plant->animations[0]);
    if (!body) return;
    constexpr unsigned kNoColour = 0xFFFFFFFF, kFlat = 2;
    Plant_ApplyColourAll(challenge, plant, kFlat);
    const float x = g->x, y = g->y;
    Graphics_SetColorizeImages(g, true);
    const auto draw = [=](double shift, Colour colour) {
        g->x = static_cast<float>(x + shift);
        g->y = static_cast<float>(y + shift);
        Graphics_SetColor(g, &colour);
        Reanim_Draw(body, g, 0);
    };
    draw(4, {122, 86, 58, 255});
    draw(2, {171, 135, 107, 255});
    draw(-2, {171, 135, 107, 255});
    Plant_ApplyColourAll(challenge, plant, kNoColour);
    draw(0, {255, 201, 160, 255});
    Plant_ApplyColourAll(challenge, plant, kNoColour);
    Graphics_SetDrawMode(g, 0);
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x42F420, 4, Plant_DrawIZombie, s0, eax, esi)

// A plant as a picture: on packets, in the almanac, squashed on the lawn.
void PlantImage_Draw(Graphics* g, PlantKind type, float x, float y, PlantKind copied, int look) {
    constexpr int kGrey = 1, kGreyWithBase = 16, kWithRoots = 17;
    GraphicsCopy on(g);
    float right = 0, down = 0;
    if (type == PlantKind::Imitater && copied != PlantKind::None) {
        type = copied;
        look = IsOneOf(type, PlantKind::HypnoShroom, PlantKind::Squash, PlantKind::PotatoMine, PlantKind::Garlic, PlantKind::LilyPad) ? kGreyWithBase : kGrey;
    } else if (look == 0 && type == PlantKind::TangleKelp) {
        look = kWithRoots;
    }
    const auto size = [&](float by) {
        ScaleX(on) = static_cast<float>(static_cast<double>(ScaleX(on)) * by);
        ScaleY(on) = static_cast<float>(static_cast<double>(ScaleY(on)) * by);
    };
    if (g_newRecordsApp->mode == Mode::BigPlants && IsOneOf(type, PlantKind::WallNut, PlantKind::Sunflower, PlantKind::Marigold)) {
        size(1.5f);
        right = -20;
        down = -40;
    }
    if (type == PlantKind::LeftRepeater) {
        right = static_cast<float>(ScaleX(on) * 80.0 + right);
        ScaleX(on) = -ScaleX(on);
    }
    const auto atX = [&] { return static_cast<float>(static_cast<double>(right) + x); };
    const auto atY = [&] { return static_cast<float>(static_cast<double>(down) + y); };
    if (Seed_IsZombiePacket(type)) {
        constexpr PlantKind kPacketGargantuar = static_cast<PlantKind>(72);
        if (type == kPacketGargantuar) {
            size(0.8f);
            right = 20;
            down = 40;
        }
        AlmanacCard_DrawZombieCached(g_app->smallPictures, &on, IZombie_PacketToZombie(static_cast<int>(type)), atX(), atY());
    } else if (type == PlantKind::GiantNut) {
        size(1.4f);
        Image_DrawScaled(PictureOf(PlantPicture::NutBody), &on, static_cast<float>(x - 53.0), static_cast<float>(y - 56.0), ScaleX(on), ScaleY(on));
    } else if (const PlantRow& kind = g_plantRows[static_cast<int>(type)]; kind.animation != -1) {
        AlmanacCard_FindCached(g_app->smallPictures, look, &on, atX(), atY(), type);
    } else {
        Image* picture = kind.picture ? *static_cast<Image**>(kind.picture) : nullptr;
        const int row = type == PlantKind::KernelPult ? 2 : type == PlantKind::TwinSunflower ? 1 : 0;
        Image_DrawCellScaled(&on, picture, atX(), atY(), picture->columns > 2 ? 2 : picture->columns - 1, row, ScaleX(on), ScaleY(on));
    }
}
REPLACE_VOID(0x46C4D0, 0, PlantImage_Draw, s0, s1, s2, s3, edx, ecx)

namespace {
// The pumpkin whose back is drawn together with this plant: the plant stands in it, or it is an empty one itself.
Plant* PumpkinBehind(Plant* plant) {
    const bool isPumpkin = plant->type == PlantKind::Pumpkin;
    if (!plant->onBoard) return isPumpkin ? plant : nullptr;
    Plant* pumpkin = Board_IsPumpkinAt(plant->board, plant->column, plant->row);
    if (!pumpkin) return isPumpkin ? plant : nullptr;
    PlantsOn on{};
    Board_PlantsAt(&on, plant->board, pumpkin->column, pumpkin->row);
    Plant* inside = on.plant;
    if (inside && (inside->drawOrder > pumpkin->drawOrder || inside->carried == 1)) inside = nullptr;
    return inside == plant || (!inside && isPumpkin) ? pumpkin : nullptr;
}
// Without an animation: one picture, that flashes when the packet at the pointer does not fit here.
void DrawAsPicture(Plant* plant, Graphics* g, void* picture, float x, float y) {
    constexpr int kFlashTime = 90, kShovelStep = 16;
    Board* board = plant->board;
    const PlantKind held = board ? Board_PointerSeed(board) : PlantKind::None;
    const auto fits = [&](int column) { return Board_CanPlantAt(board, column, plant->row, held) == 0; };
    if ((Plant_IsUpgradeSquare(plant, held) && fits(plant->column)) || (held == PlantKind::CobCannon && fits(plant->column - 1)) || (board && board->lesson == kShovelStep)) {
        Graphics_SetColorizeImages(g, true);
        int room[4];
        Graphics_SetColor(g, reinterpret_cast<const Colour*>(Colour_Flash(room, board->counter, kFlashTime)));
    }
    Image_DrawCellPlain(picture, g, x, y, plant->frame);
    Graphics_SetColorizeImages(g, false);
    const auto brighter = [&](int strength) {
        Graphics_SetDrawMode(g, 1);
        Tint(g, {255, 255, 255, strength});
        Image_DrawCellPlain(picture, g, x, y, plant->frame);
        Graphics_SetDrawMode(g, 0);
        Graphics_SetColorizeImages(g, false);
    };
    if (plant->highlighted) brighter(196);
    else if (plant->glow > 0) brighter(plant->glow * 3 < 255 ? plant->glow * 3 : 255);
}
}  // namespace

void Plant_Draw(Plant* plant, Graphics* g) {
    App* app = plant->app;
    float x = 0, y = Plant_DrawOffset(plant, plant->type, plant->board, plant->column, plant->row);
    const auto lower = [&](double by) { y = static_cast<float>(y + by); };
    if (plant->type == PlantKind::CoffeeBean && plant->flat) lower(30);
    void* row = g_plantRows[static_cast<int>(plant->type)].picture;
    void* picture = row ? *static_cast<void**>(row) : nullptr;
    if (plant->flat) {
        if (plant->type == PlantKind::FlowerPot) lower(-15);
        if (plant->type == PlantKind::CoffeeBean) lower(-20);
        Graphics_SetScale(g, 1, 0.25f, 0, 0);
        PlantImage_Draw(g, plant->type, 0, static_cast<float>(y + 60.0), plant->copied, 0);
        Graphics_SetScale(g, 1, 1, 0, 0);
        return;
    }
    Plant* pumpkin = PumpkinBehind(plant);
    Plant_DrawShadow(plant, g, 0, y);
    if (plant->type == PlantKind::CoffeeBean) {  // floats up and down
        const int time = plant->row * 97 + plant->column * 61 + (plant->onBoard ? plant->board->counter : app->counter);
        const float wave = static_cast<float>(std::sin(static_cast<double>(static_cast<float>(time * static_cast<double>(0.03f)))));
        lower(static_cast<float>(static_cast<double>(wave) + wave));
    }
    if (pumpkin) {
        GraphicsCopy on(g);
        on.x = static_cast<float>(static_cast<double>(pumpkin->place.x - plant->place.x) + on.x);
        on.y = static_cast<float>(static_cast<double>(pumpkin->place.y - plant->place.y) + on.y);
        Reanim_Draw(&app->effects->animations->block[pumpkin->animations[0] & 0xFFFF], &on, 1);  // not BodyOf: the app is the drawn plant's
    }
    x = plant->shakeX;
    lower(plant->shakeY);
    if (plant->onBoard && app->mode != Mode::Garden && app->mode != Mode::Tree && App_IsZombiePuzzle(app)) {
        Plant_DrawIZombie(plant->board->challenge, plant, g);
    } else if (plant->animations[0]) {
        if (Animation* body = FindAnimation(app, plant->animations[0])) {
            if (!App_Is3D(app) && plant->type == PlantKind::FlowerPot && plant->onBoard && body->rate == 0 && Reanim_ShowsTrack(body, "anim_idle"))
                AlmanacCard_FindCached(app->smallPictures, 0, g, x, y, plant->type);
            else
                Reanim_Draw(body, g, 0);
        }
    } else {
        DrawAsPicture(plant, g, picture, x, y);
    }
    if (plant->type == PlantKind::MagnetShroom && !Plant_DrawBehind(plant)) Plant_DrawSeedPacketFace(plant, g);
}
REPLACE_VOID(0x46BEE0, 8, Plant_Draw, s0, s1)
}  // namespace pvzre
