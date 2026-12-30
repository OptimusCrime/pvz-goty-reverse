// The dialog that asks for a player's name (re/dialogs.md).
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
struct EditListener;
void EditWidget_AddWidthCheckFont(Edit* edit, void* font, int width);
namespace {
struct NameDialog : BaseDialog { void* editListener; App* hears; Edit* edit; };
static_assert(offsetof(NameDialog, edit) == 0x194);
constexpr std::uint32_t kTable = 0x6F2510, kListenerTable = 0x6F93D8, kEditTable = 0x6F2648;
constexpr int kNewPlayer = 30, kRename = 32;
VARIABLE(Picture*, g_editPicture, 0x72F510)
VARIABLE(void*, g_nameFont, 0x72EC00)
ORIGINAL(0x45C830, Edit*, NameField_Construct, (BaseDialog* dialog, void* listener), STACK(1) REG(edi, 0))
ORIGINAL(0x6A0AC3, int, IsLetterOrDigit, (int letter), STACK(0))
}  // namespace

void* NameDialog_Construct(void* place, App* app, bool renames) {
    NameDialog* const dialog = static_cast<NameDialog*>(place);
    {
        OwnText foot(Name(0x6EB2E8)), words(Name(0x6F24DC)), heading(Name(renames ? 0x6F24F0 : 0x6F2500));
        BaseDialog_Construct(dialog, app, renames ? kRename : kNewPlayer, true, &heading, &words, &foot, 2);
    }
    dialog->hears = app;
    SetTables(dialog, kTable, kListenerTable);
    dialog->editListener = reinterpret_cast<void*>(kEditTable);
    dialog->centred = false;
    dialog->edit = NameField_Construct(dialog, &dialog->editListener);
    constexpr int kMostLetters = 12, kWidest = 220;
    dialog->edit->mostLetters = kMostLetters;
    EditWidget_AddWidthCheckFont(dialog->edit, g_nameFont, kWidest);
    Dialog_LayOut(dialog, 110, 40, true);
    return dialog;
}
REPLACE(0x463940, 12, NameDialog_Construct, s0, s1, s2)

void NameDialog_Destruct(NameDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    dialog->editListener = reinterpret_cast<void*>(kEditTable);
    Delete(dialog->edit);
    BaseDialog_Destruct(dialog);
}
REPLACE_VOID(0x463B30, 0, NameDialog_Destruct, ecx)

void NameDialog_Added(NameDialog* dialog, WidgetManager* manager) {
    BaseDialog_Added(dialog, manager);
    Add(dialog, dialog->edit);
    CallVirtual<void>(manager, slot::SetFocus, dialog->edit);
}
REPLACE_VOID(0x463BA0, 4, NameDialog_Added, ecx, s0)

void NameDialog_Removed(NameDialog* dialog, WidgetManager* manager) {
    BaseDialog_Removed(dialog, manager);
    Remove(dialog, dialog->edit);
}
REPLACE_VOID(0x463BE0, 4, NameDialog_Removed, ecx, s0)

void NameDialog_Resize(NameDialog* dialog, int x, int y, int width, int height) {
    BaseDialog_Resize(dialog, x, y, width, height);
    const Edges& inside = dialog->inside;
    Put(dialog->edit, inside.left + 12, dialog->place.height - 155, dialog->place.width - inside.right - inside.left - 24, 28);
}
REPLACE_VOID(0x463C10, 16, NameDialog_Resize, ecx, s0, s1, s2, s3)

void NameDialog_Draw(NameDialog* dialog, Graphics* g) {
    BaseDialog_Draw(dialog, g);
    const Rect& field = dialog->edit->place;
    const Rect frame{field.x - 8, field.y - 4, field.width + 16, field.height + 8};
    Paper_Box(g, &frame, g_editPicture);
}
REPLACE_VOID(0x463C70, 4, NameDialog_Draw, ecx, s0)

// Enter is the same as the button.
void NameDialog_TextEntered(EditListener* editPart, int, const Text*) {
    const NameDialog* const dialog = reinterpret_cast<NameDialog*>(reinterpret_cast<char*>(editPart) - offsetof(NameDialog, editListener));
    constexpr int kButtonOfDialog = 2000, kButtonReleased = 8;
    CallVirtual<void>(dialog->hears, kButtonReleased, dialog->id + kButtonOfDialog);
}
REPLACE_VOID(0x463CD0, 8, NameDialog_TextEntered, ecx, s0, s1)

bool NameDialog_AllowsCharacter(EditListener*, int, char letter) { return IsLetterOrDigit(letter) || letter == ' '; }
REPLACE(0x463CF0, 8, NameDialog_AllowsCharacter, ecx, s0, s1)

NameDialog* NameDialog_Delete(NameDialog* object, int how) { return EndAndFree(object, how, NameDialog_Destruct); }
REPLACE(0x463B10, 4, NameDialog_Delete, ecx, s0)
}  // namespace pvzre
