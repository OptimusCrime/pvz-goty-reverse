// The dialog that asks which plant the copying one shall be (re/seed_choice.md).
#include "layout.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
bool App_HasSeed(App* app, PlantKind plant);
bool SeedChooser_IsChosen(SeedChooser* chooser, PlantKind plant);
void SeedChooser_TakePacket(SeedChooser* chooser, SeedPacket* packet);
void SeedChooser_ImitaterButton(SeedChooser* chooser);
void SeedPacket_Draw(Graphics* g, float x, float y, PlantKind type, PlantKind copied, float notReady, int brightness, bool showsCost, bool dimmed);
void ToolTip_Draw(ToolTip* tip, Graphics* g);
void ToolTip_FreeTexts(ToolTip* tip);
void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks);
struct ImitaterScreen;  // the same dialog, as its drawing knows it (draw_screen_imitater.cpp)
int ImitaterScreen_PlantAt(ImitaterScreen* screen, int x, int y);
void ImitaterScreen_UpdateToolTip(ImitaterScreen* screen);
void ImitaterScreen_Pointer(ImitaterScreen* screen);
namespace {
struct CopySeedDialog : BaseDialog { ToolTip* toolTip; PlantKind pointed; };
static_assert(In32Bits(offsetof(CopySeedDialog, pointed) == 0x190));
constexpr std::uint32_t kTable = 0x6F92A0, kListenerTable = 0x6F93D8;
constexpr int kNumber = 49, kPlants = 40;
constexpr Mode kWithoutSun = static_cast<Mode>(31);  // plants that give sun or need the night are of no use there
ImitaterScreen* Drawn(CopySeedDialog* dialog) { return reinterpret_cast<ImitaterScreen*>(dialog); }
bool Refused(const SeedChooser* chooser, PlantKind plant) {
    if (chooser->app->mode != kWithoutSun) return false;
    return plant == PlantKind::Sunflower || plant == PlantKind::SunShroom || plant == PlantKind::TwinSunflower || plant == PlantKind::SeaShroom || plant == PlantKind::PuffShroom;
}
void Hide(ButtonWidget* button) {
    button->hidden = true;
    button->takesMouse = false;
}
void MakeEmpty(Text& text) {
    text.capacity = sizeof text.inside - 1;
    text.size = 0;
    text.inside[0] = 0;
}
ToolTip* NewToolTip() {
    ToolTip* const tip = static_cast<ToolTip*>(Library_New(sizeof(ToolTip)));
    for (int i = 0; i < 3; ++i) MakeEmpty(FieldAt<Text>(tip, i * static_cast<int>(sizeof(Text))));
    tip->x = tip->y = tip->width = tip->height = 0;
    tip->shown = true;
    tip->centredOnX = false;
    tip->least = 0;
    tip->most = kScreenHeight;
    FieldAt<int>(tip, 0x70) = tip->blinks = 0;
    return tip;
}
}  // namespace

void* CopySeedDialog_Construct(void* place) {
    CopySeedDialog* const dialog = static_cast<CopySeedDialog*>(place);
    {
        OwnText foot(GameText(0x6EEB20)), words(GameText(0x6EB2E8)), heading(GameText(0x6F8E80));
        BaseDialog_Construct(dialog, g_app, kNumber, true, &heading, &words, &foot, 1);
    }
    SetTables(dialog, kTable, kListenerTable);
    Dialog_LayOut(dialog, 500 - dialog->place.width, 600 - dialog->place.height, true);
    dialog->toolTip = NewToolTip();
    dialog->cutsToSize = false;
    dialog->pointed = PlantKind::None;
    Hide(dialog->left);
    Hide(dialog->right);
    return dialog;
}
REPLACE(0x4912D0, 4, CopySeedDialog_Construct, s0)

CopySeedDialog* CopySeedDialog_Destruct(CopySeedDialog* dialog, int flags) {
    ToolTip* const tip = dialog->toolTip;
    SetTables(dialog, kTable, kListenerTable);
    if (tip) {
        ToolTip_FreeTexts(tip);
        Library_Delete(tip);
    }
    BaseDialog_Destruct(dialog);
    if (flags & 1) Library_Delete(dialog);
    return dialog;
}
REPLACE(0x4914B0, 4, CopySeedDialog_Destruct, ecx, s0)

void CopySeedDialog_Update(CopySeedDialog* dialog) {
    BaseDialog_Update(dialog);
    ImitaterScreen_UpdateToolTip(Drawn(dialog));
    ImitaterScreen_Pointer(Drawn(dialog));
}
REPLACE_VOID(0x491620, 0, CopySeedDialog_Update, ecx)

void CopySeedDialog_Draw(CopySeedDialog* dialog, Graphics* g) {
    BaseDialog_Draw(dialog, g);
    Graphics_SetLinearBlend(g, 1);
    constexpr int kInRow = 8, kRow = 71, kColumn = 51, kTop = 114, kFromMiddle = -210, kDark = 115, kBright = 255;
    for (int i = 0; i < kPlants; ++i) {
        const PlantKind plant = static_cast<PlantKind>(i);
        if (!App_HasSeed(dialog->app, plant)) continue;
        const int x = dialog->place.width / 2 + i % kInRow * kColumn + kFromMiddle, y = i / kInRow * kRow + kTop;
        SeedChooser* const chooser = dialog->app->seedChooser;
        bool dark = Refused(chooser, plant);
        if (!dark) {
            int unfit = Board_PlantFitsScene(chooser->board, plant);
            if (unfit & 1 && SeedChooser_IsChosen(chooser, PlantKind::CoffeeBean)) unfit &= ~1;  // it would be woken
            dark = unfit != 0;
        }
        SeedPacket_Draw(g, static_cast<float>(x), static_cast<float>(y), PlantKind::Imitater, plant, 0, dark ? kDark : kBright, true, false);
    }
    ToolTip_Draw(dialog->toolTip, g);
}
REPLACE_VOID(0x491690, 4, CopySeedDialog_Draw, ecx, s0)

void CopySeedDialog_MouseDown(CopySeedDialog* dialog, int x, int y, int clicks) {
    const PlantKind plant = static_cast<PlantKind>(ImitaterScreen_PlantAt(Drawn(dialog), x, y));
    if (plant == PlantKind::None) return Widget_MouseDownCounted(dialog, x, y, clicks);
    if (Refused(dialog->app->seedChooser, plant)) return;
    SeedChooser* const chooser = dialog->app->seedChooser;
    SeedPacket& packet = chooser->packets[static_cast<int>(PlantKind::Imitater)];
    packet.state = static_cast<int>(PacketPlace::InChoice);
    packet.copied = plant;
    packet.x = dialog->app->seedChooser->copying->x;
    packet.y = dialog->app->seedChooser->copying->y;
    SeedChooser_TakePacket(dialog->app->seedChooser, &packet);
    SeedChooser_ImitaterButton(dialog->app->seedChooser);
    CloseDialog(dialog->app, dialog->id);
}
REPLACE_VOID(0x491A40, 12, CopySeedDialog_MouseDown, ecx, s0, s1, s2)
}  // namespace pvzre
