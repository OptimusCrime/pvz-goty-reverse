// The colours for the parts of a face (re/almanac.md).
#include "game_data.h"
#include "game/screens/face_shared.h"
#include "game/tables/our_screen_tables.h"

namespace pvzre {
namespace {
constexpr GamePlace<const Colour> g_faceColours{0x7AA898};
constexpr int kNone = -1;
int StepAcross(const ZombatarColours* colours) { return Image_GetWidth(g_colourPicture) + colours->gap; }
int StepDown(const ZombatarColours* colours) { return Image_GetHeight(g_colourPicture) + colours->gap; }
}  // namespace

ZombatarColours* ZombatarColours_Construct(ZombatarColours* colours, App* app) {
    Widget_Construct(colours);
    colours->app = app;
    SetTable(colours, kZombatarColoursTable);
    colours->gap = 4;
    colours->inRow = 9;
    colours->chosen = colours->pointed = kNone;
    const int height = Image_GetHeight(g_coloursPicture);
    Widget_Resize(colours, 190, 310, Image_GetWidth(g_coloursPicture), height);
    colours->fromLeft = 23;
    colours->fromTop = 32;
    colours->left = colours->place.x + 23;
    colours->top = colours->place.y + 32;
    colours->plainAlpha = 64;
    colours->pointedAlpha = 128;
    colours->chosenAlpha = 255;
    colours->kind = 0;
    const int start = 47;
    ZombatarColours_SetKind(colours, &start);
    colours->changed = colours->changedBefore = false;
    return colours;
}
REPLACE(0x530FF0, 8, ZombatarColours_Construct, s0, s1)

void ZombatarColours_Destruct(ZombatarColours* colours) {
    SetTable(colours, kZombatarColoursTable);
    WidgetContainer_RemoveAll(colours, true, false);
    Widget_Destruct(colours);
}
REPLACE_VOID(0x531120, 0, ZombatarColours_Destruct, ecx)

void ZombatarColours_Update(ZombatarColours* colours) {
    colours->changedBefore = colours->changed;
    colours->changed = false;
}
REPLACE_VOID(0x531170, 0, ZombatarColours_Update, ecx)

void ZombatarColours_SetKind(ZombatarColours* colours, const int* chosen) {
    colours->pointed = kNone;
    colours->chosen = *chosen;
    switch (colours->kind) {
        case 0: colours->count = 12; colours->first = 0; break;
        case 1: colours->count = 18; colours->first = 12; break;
        case 2: colours->count = 18; colours->first = 30; break;
        case 3: case 4: colours->count = 0; colours->first = kNone; break;
        default: return;
    }
    colours->chosen = *chosen;
}
REPLACE_VOID(0x531500, 0, ZombatarColours_SetKind, eax, ecx)

int ZombatarColours_ColourAt(ZombatarColours* colours, const int* x, const int* y) {
    if (colours->kind < 0 || colours->kind > 2) return kNone;
    int left = colours->fromLeft, top = colours->fromTop, column = 0;
    for (int i = colours->first; i < colours->first + colours->count; ++i, ++column) {
        if (column >= colours->inRow) {
            left = colours->fromLeft;
            column = 0;
            top += StepDown(colours);
        }
        if (*x >= left && *x <= left + Image_GetWidth(g_colourPicture) && *y >= top && *y <= top + Image_GetHeight(g_colourPicture)) return i;
        left += StepAcross(colours);
    }
    return kNone;
}
REPLACE(0x5315B0, 8, ZombatarColours_ColourAt, esi, s0, s1)

void ZombatarColours_MouseUp(ZombatarColours* colours, int x, int y, int) {
    if (colours->parent) {
        x -= colours->parent->place.x;
        y -= colours->parent->place.y;
    }
    const int colour = ZombatarColours_ColourAt(colours, &x, &y);
    if (colour == kNone) return;
    colours->chosen = colour;
    colours->changed = true;
}
REPLACE_VOID(0x531480, 12, ZombatarColours_MouseUp, ecx, s0, s1, s2)

void ZombatarColours_MouseMove(ZombatarColours* colours, int x, int y) { colours->pointed = ZombatarColours_ColourAt(colours, &x, &y); }
REPLACE_VOID(0x5314E0, 8, ZombatarColours_MouseMove, ecx, s0, s1)

void ZombatarColours_Draw(ZombatarColours* colours, Graphics* g) {
    Graphics_DrawImage(g, g_coloursPicture, colours->place.x + 6, colours->place.y);
    if (colours->kind == 3 || colours->kind == 4) {
        const Rect room{colours->place.x + 25, colours->place.y + 45, colours->place.width - 40, colours->place.height};
        OwnText text(GameText(colours->kind == 3 ? 0x6FA46C : 0x6FA44C));
        const Colour white{255, 255, 255, 255};
        Text_DrawWrapped(&text, &room, &white, g, g_pictureButtonFont, 0, false);
        return;
    }
    if (colours->kind < 0 || colours->kind > 4) return;
    int x = colours->left, y = colours->top, column = 0;
    Graphics_SetColorizeImages(g, 1);
    constexpr int kPlainSkin = 29, kPlain = 47;  // these two leave the part as it is
    for (int i = colours->first; i < colours->first + colours->count; ++i, ++column) {
        if (column >= colours->inRow) {
            x = colours->left;
            column = 0;
            y += StepDown(colours);
        }
        Colour colour = g_faceColours[i];
        colour.alpha = i == colours->chosen ? colours->chosenAlpha : i == colours->pointed ? colours->pointedAlpha : colours->plainAlpha;
        Graphics_SetColor(g, &colour);
        Graphics_DrawImage(g, i == kPlainSkin || i == kPlain ? g_noColourPicture : g_colourPicture, x, y);
        x += StepAcross(colours);
    }
    Graphics_SetColorizeImages(g, 0);
}
REPLACE_VOID(0x531190, 4, ZombatarColours_Draw, ecx, s0)

ZombatarColours* ZombatarColours_Delete(ZombatarColours* object, int how) { return EndAndFree(object, how, ZombatarColours_Destruct); }
REPLACE(0x531100, 4, ZombatarColours_Delete, ecx, s0)
}  // namespace pvzre
