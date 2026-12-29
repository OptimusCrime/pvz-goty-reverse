// The packet of a plant or, in the zombie puzzles, of a zombie: in the bank, at the choice, in vases and in the hand (re/drawing_details.md, re/board_small_parts.md).
#include "game/board_drawing.h"
#include "game/draw_shared.h"

namespace pvzre {
struct ImageFont;
int Plant_Cost(PlantKind type, PlantKind copied);
int Board_PlantCostNow(Board* board, PlantKind type, PlantKind copied);
ORIGINAL(0x421680, bool, Seed_IsUpgradeInEndless, (PlantKind type, Board* board), STACK(1) REG(eax, 0))
void Text_DrawWithTransform(const Text* text, Graphics* g, ImageFont* font, const float* matrix, const Colour* colour);
void Image_DrawCellScaled(Graphics* g, void* picture, float x, float y, int column, int row, float scaleX, float scaleY);
ORIGINAL(0x44BA30, void*, Filter_GetPicture, (int kind, void* picture), STACK(1) REG(eax, 0))

namespace {
inline void*& g_picturePacketCells = *reinterpret_cast<void**>(0x72EE64);
inline void*& g_pictureBigPacket = *reinterpret_cast<void**>(0x72EEF0);
inline void*& g_picturePacketPlants = *reinterpret_cast<void**>(0x72EBA0);  // some plants, drawn small by hand
inline void*& g_fontPrice = *reinterpret_cast<void**>(0x72EF74);
inline const Colour& g_black = *reinterpret_cast<const Colour*>(0x7AACB8);
const char* const g_patternPrice = reinterpret_cast<const char*>(0x6EDB50);
const char* const g_patternRisingPrice = reinterpret_cast<const char*>(0x6F93F4);

float ScaleX(const Graphics& g) { return reinterpret_cast<const float&>(g.clip[0]); }
float ScaleY(const Graphics& g) { return reinterpret_cast<const float&>(g.clip[1]); }
void SetScale(Graphics& g, float x, float y) {
    reinterpret_cast<float&>(g.clip[0]) = x;
    reinterpret_cast<float&>(g.clip[1]) = y;
}
int Number(PlantKind type) { return static_cast<int>(type); }

// The packets after the plants' own numbers: tools of the puzzles in 54 to 59, zombies from 60 on (re/tables.md).
constexpr int kFirstTool = 54, kLastTool = 59;
int CellOfPacket(PlantKind type, int kind) {
    constexpr int kPurple = 1, kGreen = 2;
    if (type == PlantKind::Imitater) return 0;
    if (kind >= 40 && kind <= 47) return kPurple;
    switch (Number(type)) {
        case 54: return 4;
        case 55: return 3;
        case 56: return 5;
        case 57: return 6;
        case 58: return 7;
        case 59: return 8;
        default: return kGreen;
    }
}

void DrawColoured(Graphics* g, const Colour& colour) {
    Graphics_SetColor(g, &colour);
    Graphics_SetColorizeImages(g, true);
}

struct PlantInPacket { float x = 5, y = 8, size = 0.5f; };
PlantInPacket PlaceInPacket(int kind) {
    switch (kind) {
        case 23: return {12, 22, 0.3f};
        case 35: return {0, 9, 0.55f};
        case 47: return {6, 22, 0.26f};
        case 26: return {9, 13, 0.5f};
        case 31: return {5, 12, 0.5f};
        case 4: case 6: case 10: case 12: case 15: case 17: case 19: case 21: case 22: case 25: case 30: case 46: return {8, 12, 0.4f};
        case 41: case 42: return {7, 14, 0.45f};
        case 43: return {8, 13, 0.45f};
        case 18: case 37: return {5, 10, 0.5f};
        case 34: return {13, 14, 0.4f};
        case 32: return {15, 14, 0.4f};
        case 39: case 44: return {18, 19, 0.35f};
        case 11: return {10, 15, 0.4f};
        case 28: return {12, 12, 0.45f};
        case 27: return {8, 17, 0.4f};
        case 29: return {6, 8, 0.5f};
        case 40: return {2, 8, 0.5f};
        case 60: case 61: case 63: return {-3, -7, 0.35f};
        case 62: return {-8, -12, 0.35f};
        case 64: case 65: case 69: case 71: return {-3, -10, 0.35f};
        case 66: return {1, -1, 0.3f};
        case 67: return {-7, -9, 0.33f};
        case 68: return {-3, -5, 0.35f};
        case 70: return {12, 3, 0.23f};
        case 73: return {4, 3, 0.23f};
        case 74: return {-12, -17, 0.4f};
        default: return {};
    }
}

int ColumnOfSmallPlant(int kind) {
    constexpr int kKinds[] = {4, 6, 12, 23, 27, 30, 41, 47, 32, 34, 39, 44, 46};
    for (int i = 0; i < 13; ++i) if (kKinds[i] == kind) return i;
    return -1;
}

void DrawPrice(const Text& price, Graphics* g, float x, float y) {
    constexpr int kRight = 32, kBottom = 54, kDraw = 0x28;
    constexpr float kLarge = 1.8f;
    const int width = CallVirtual<int>(g_fontPrice, 0x1C, &price), left = kRight - width, top = CallVirtual<int>(g_fontPrice, 0x4) + kBottom;
    const float scaleX = ScaleX(*g), scaleY = ScaleY(*g);
    if (scaleX == 1 && scaleY == 1) {
        const Colour colour = g_black;
        Words shown;
        String_Free(&shown);
        Text_Lookup(&shown, &price);
        CallVirtual<void>(g_fontPrice, kDraw, g, Whole(static_cast<double>(left) + x), Whole(static_cast<double>(top) + y), &shown, &colour, &g->look[kClipAt]);
        return;
    }
    const float matrix[9] = {scaleX, 0, static_cast<float>(static_cast<double>(left) * scaleX + x), 0, scaleY, static_cast<float>(static_cast<double>(top) * scaleY + y), 0, 0, 1};
    if (scaleX > kLarge) Graphics_SetLinearBlend(g, false);
    Text_DrawWithTransform(&price, g, static_cast<ImageFont*>(g_fontPrice), matrix, &g_black);
    Graphics_SetLinearBlend(g, true);
}
}  // namespace

// The plant on a packet. Large packets, in the almanac, show it as it is on the lawn.
void SeedPacket_DrawPlant(Graphics* g, PlantKind copied, float x, float y, PlantKind type, float right, float down, float size) {
    constexpr int kGrey = 0, kLighterGrey = 1;
    void* picture = g_picturePacketPlants;
    PlantKind kind = type;
    if (type == PlantKind::Imitater && copied != PlantKind::None) {
        kind = copied;
        const int number = Number(copied);
        picture = Filter_GetPicture(number == 4 || number == 12 || number == 16 || number == 17 || number == 36 ? kLighterGrey : kGrey, picture);
    }
    const int column = ColumnOfSmallPlant(Number(kind));
    if (column >= 0 && ScaleX(*g) <= 1) return Image_DrawCellScaled(g, picture, x, y, column, 0, ScaleX(*g), ScaleY(*g));
    GraphicsCopy page(g);
    SetScale(page, static_cast<float>(static_cast<double>(size) * ScaleX(*g)), static_cast<float>(static_cast<double>(size) * ScaleY(*g)));
    PlantImage_Draw(&page, type, static_cast<float>(static_cast<double>(x) + right), static_cast<float>(static_cast<double>(y) + down), copied, 0);
}
REPLACE_VOID(0x4959B0, 0, SeedPacket_DrawPlant, ecx, ebx, s0, s1, s2, s3, s4, s5)

// The packet, dark from above as long as it is not ready, and its price.
void SeedPacket_Draw(Graphics* g, float x, float y, PlantKind type, PlantKind copied, float notReady, int brightness, bool showsCost, bool dimmed) {
    constexpr int kHalfBright = 128, kDark = 64, kWidth = 50;
    constexpr double kHeight = 68;
    constexpr int kGiantNut = 50, kGiant = 72;
    const PlantKind kind = type == PlantKind::Imitater && copied != PlantKind::None ? copied : type;
    const int number = Number(kind);
    if (brightness != kFull) DrawColoured(g, {brightness, brightness, brightness, kFull});
    else if (notReady > 0) DrawColoured(g, {kHalfBright, kHalfBright, kHalfBright, kFull});

    const int cell = CellOfPacket(type, number);
    const float scaleX = ScaleX(*g), scaleY = ScaleY(*g);
    if (scaleX > 1) Image_DrawCellScaled(g, g_pictureBigPacket, x, y, 0, 0, static_cast<float>(scaleX * 0.5), static_cast<float>(scaleY * 0.5));
    else Image_DrawCellScaled(g, g_picturePacketCells, x, y, cell, 0, scaleX, scaleY);

    const bool hasPlant = number < kFirstTool || number > kLastTool;
    PlantInPacket place = PlaceInPacket(number);
    if (g_newRecordsApp->mode == Mode::BigPlants && (number == 1 || number == 3 || number == 38)) {
        place.x = 16;
        place.y = 34;
    }
    if (number == kGiantNut) place = {52, 58, static_cast<float>(place.size * 0.75)};
    else if (number == kGiant) place = {-18, -38, 0.37f};
    const float right = static_cast<float>(static_cast<double>(scaleX) * place.x), down = static_cast<float>(static_cast<double>(static_cast<float>(place.y + 1.0)) * scaleY);
    if (hasPlant) SeedPacket_DrawPlant(g, copied, x, y, type, right, down, place.size);

    if (notReady > 0) {
        const int height = Nearest(static_cast<float>(notReady * kHeight)) + 2;
        GraphicsCopy page(g);
        DrawColoured(&page, {kDark, kDark, kDark, kFull});
        Graphics_ClipRect(&page, Whole(x), Whole(y), kWidth, height);
        Image_DrawCellScaled(&page, g_picturePacketCells, x, y, cell, 0, scaleX, scaleY);
        if (hasPlant) SeedPacket_DrawPlant(&page, copied, x, y, type, right, down, place.size);
    }
    if (showsCost) {
        Words price;
        {
            MadeWords made;
            Board* const board = g_app->board;
            if (board && Seed_IsUpgradeInEndless(kind, board)) {
                if (dimmed) Text_FormatNumber(&made, g_patternPrice, Board_PlantCostNow(board, type, copied));
                else Text_FormatNumber(&made, g_patternRisingPrice, Plant_Cost(type, copied));
            } else Text_FormatNumber(&made, g_patternPrice, Plant_Cost(type, copied));
            String_AssignPart(&price, &made, 0, -1);
        }
        DrawPrice(price, g, x, y);
    }
    Graphics_SetColorizeImages(g, false);
}
REPLACE_VOID(0x495D30, 0, SeedPacket_Draw, s0, s1, s2, s3, s4, s5, s6, s7, s8)
}  // namespace pvzre
