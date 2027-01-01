// Fields for names and boxes to tick, as the game makes them for its dialogs (re/dialogs.md).
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/tables/our_dialog_tables.h"

namespace pvzre {
struct EditListener;
Edit* EditWidget_Construct(Edit* edit, int id, void* listener);
void EditWidget_Destruct(Edit* edit);
void EditWidget_KeyDown(Edit* edit, int key);
void EditWidget_KeyChar(Edit* edit, char letter);
Checkbox* Checkbox_Construct(Checkbox* box, Picture* picture, Picture* checked, int id, void* listener);
struct NameField {
    Edit edit;                                // 0x0
    char unknown124[0x28];
    BaseDialog* dialog;                       // 0x14c
    bool startsLarge;                         // 0x150: the next letter becomes a capital
};
static_assert(In32Bits(sizeof(NameField) == 0x154));
namespace {
constexpr int kEscape = 27, kRename = 32, kColours = 5, kBlinkTime = 14;
constexpr GamePlace<const ColourRGB> g_fieldColours{0x727148};
VARIABLE(void*, g_nameFont, 0x72EC00)
VARIABLE(Picture*, g_boxFree, 0x72F8CC)
VARIABLE(Picture*, g_boxTicked, 0x72EB58)
}  // namespace

Edit* NameField_Construct(BaseDialog* dialog, void* listener) {
    NameField* const field = static_cast<NameField*>(Library_New(sizeof(NameField)));
    EditWidget_Construct(&field->edit, 0, listener);
    SetTable(field, kNameFieldTable);
    field->dialog = dialog;
    field->startsLarge = dialog->id != kRename;
    CallVirtual(field, &EditTable::SetFont, g_nameFont, nullptr);  // the font, and none that the text must fit in
    CallVirtual(field, &WidgetTable::SetColors, g_fieldColours.At(), kColours);
    field->edit.blinkTime = kBlinkTime;
    return &field->edit;
}
REPLACE(0x45C830, 0, NameField_Construct, edi, s0)

Edit* EditField_Delete(Edit* field, int how) { return EndAndFree(field, how, EditWidget_Destruct); }
REPLACE(0x45C780, 4, EditField_Delete, ecx, s0)

void EditField_KeyDown(NameField* field, int key) {
    EditWidget_KeyDown(&field->edit, key);
    if (key == kEscape) CallVirtual(field->dialog, &WidgetTable::KeyDown, kEscape);
}
REPLACE_VOID(0x45C7A0, 4, EditField_KeyDown, ecx, s0)

void EditField_KeyChar(NameField* field, char letter) {
    if (field->startsLarge && Library_IsLetter(letter)) {
        letter = static_cast<char>(Library_ToUpper(letter));
        field->startsLarge = false;
    }
    EditWidget_KeyChar(&field->edit, letter);
}
REPLACE_VOID(0x45C7E0, 4, EditField_KeyChar, ecx, s0)

void EditListener_TextDefault(EditListener*, int, const Text*) {}
REPLACE_VOID(0x433970, 8, EditListener_TextDefault, ecx, s0, s1)
bool EditListener_AllowDefault(EditListener*, int, int) { return true; }
REPLACE(0x433980, 8, EditListener_AllowDefault, ecx, s0, s1)

Checkbox* Checkbox_Make(int id, void* listener, bool checked) {
    Checkbox* const box = Checkbox_Construct(static_cast<Checkbox*>(Library_New(sizeof(Checkbox))), g_boxFree, g_boxTicked, id, listener);
    box->checked = checked;
    box->seeThrough = box->partlySeeThrough = true;
    return box;
}
REPLACE(0x45C8F0, 0, Checkbox_Make, s0, s1, s2)

void GameDialog_ButtonSound(BaseDialog* dialog, int, int) { PlaySample(dialog->app, g_soundButton); }
REPLACE_VOID(0x45D500, 8, GameDialog_ButtonSound, ecx, s0, s1)
}  // namespace pvzre
