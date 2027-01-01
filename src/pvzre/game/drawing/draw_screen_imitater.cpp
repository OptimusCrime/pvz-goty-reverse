// The window in which the imitater's plant is chosen (re/seed_choice.md): which packet the pointer is on, and what is said about it.
#include "layout.h"
#include "game/drawing/draw_screens.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
int SeedChooser_PlantFits(SeedChooser* chooser, PlantKind plant);
bool Seed_NotForNow(PlantKind plant);
Text* Plant_ToolTipText(Text* result, PlantKind type);
void ToolTip_SetBody(ToolTip* tip, const Text* text);
void ToolTip_SetHeading(ToolTip* tip, const Text* text);
void ToolTip_SetWarning(ToolTip* tip, const Text* text);

struct ImitaterScreen {
    char unknown0[0x40];
    int x;                                    // 0x40
    int y;                                    // 0x44
    int width;                                // 0x48
    char unknown4C[0x120];
    App* app;                                 // 0x16c
    char unknown170[0x1c];
    ToolTip* tip;                             // 0x18c
    int pointed;                              // 0x190: the plant the hint is about, -1 none
};
static_assert(In32Bits(sizeof(ImitaterScreen) == 0x194));

namespace {
constexpr int kPlants = 40, kNone = -1, kPacketWidth = 50, kPacketHeight = 70;
Shift PlaceOf(const ImitaterScreen* screen, int plant) { return {plant % 8 * 51 + screen->width / 2 - 210, plant / 8 * 71 + 114}; }
Mode ModeOf(const ImitaterScreen* screen) { return screen->app->seedChooser->app->mode; }
}  // namespace

int ImitaterScreen_PlantAt(ImitaterScreen* screen, int x, int y) {
    for (int plant = 0; plant < kPlants; ++plant) {
        if (!App_HasSeed(screen->app, static_cast<PlantKind>(plant))) continue;
        const Shift at = PlaceOf(screen, plant);
        if (x >= at.x && x < at.x + kPacketWidth && y >= at.y && y < at.y + kPacketHeight) return plant;
    }
    return kNone;
}
REPLACE(0x491500, 8, ImitaterScreen_PlantAt, ebx, s0, s1)

void ImitaterScreen_Pointer(ImitaterScreen* screen) {
    enum { kArrow = 0, kHand = 1 };
    const Keys* const keys = screen->app->keys;
    const int plant = ImitaterScreen_PlantAt(screen, keys->pointerX - screen->x, keys->pointerY - screen->y);
    const bool choosable = plant != kNone && !(ModeOf(screen) == Mode::LastStand && Seed_NotForNow(static_cast<PlantKind>(plant)));
    App_SetCursor(screen->app, choosable ? kHand : kArrow);
}
REPLACE_VOID(0x4915A0, 0, ImitaterScreen_Pointer, eax)

void ImitaterScreen_SlotPlace(ImitaterScreen* screen, int plant, int* x, int* y) {
    const Shift at = PlaceOf(screen, plant);
    *x = at.x;
    *y = at.y;
}
REPLACE_VOID(0x491640, 8, ImitaterScreen_SlotPlace, eax, ecx, s0, s1)

void ImitaterScreen_UpdateToolTip(ImitaterScreen* screen) {
    constexpr int kPointerInside = 0x104, kUnwise = 1;
    const Keys* const keys = screen->app->keys;
    int plant = kNone;
    if (FieldAt<bool>(screen->app->keys, kPointerInside) && screen->app->focus) {
        plant = ImitaterScreen_PlantAt(screen, keys->pointerX - screen->x, keys->pointerY - screen->y);
        if (plant != kNone && plant == screen->pointed) return;
    }
    screen->tip->shown = false;
    screen->pointed = kNone;
    if (plant == kNone) return;
    const PlantKind kind = static_cast<PlantKind>(plant);
    const int problems = SeedChooser_PlantFits(screen->app->seedChooser, kind);
    std::uintptr_t warning = 0x6EB2E8;  // the empty text
    if (ModeOf(screen) == Mode::LastStand && Seed_NotForNow(kind)) warning = 0x6F8E98;
    else if (problems) warning = problems & kUnwise ? 0x6F8EB4 : 0x6F8EC8;
    {
        const OwnText text(GameText(warning));
        ToolTip_SetWarning(screen->tip, &text);
    }
    {
        MadeText name;
        ToolTip_SetHeading(screen->tip, Plant_Name(&name, PlantKind::Imitater, kind));
    }
    {
        MadeText about;
        ToolTip_SetBody(screen->tip, Plant_ToolTipText(&about, kind));
    }
    const Shift at = PlaceOf(screen, plant);
    screen->tip->x = (kPacketWidth - screen->tip->width) / 2 + at.x;
    screen->tip->y = at.y + kPacketHeight;
    screen->tip->shown = true;
    screen->pointed = plant;
}
REPLACE_VOID(0x491800, 0, ImitaterScreen_UpdateToolTip, edi)
}  // namespace pvzre
