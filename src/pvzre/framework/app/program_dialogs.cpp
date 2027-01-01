// Dialogs by number, windows deleted later, message boxes, the clipboard (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/app/program_shared.h"
#include "framework/widgets/dialog_record.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* String_FromWide(Text* result, const WideText* text, bool* fits);
WideText* String_ToWideForward(WideText* result, const Text* text);
Text* SexyAppBase_GetClipboard(Program* program, Text* result);
void Random_CountForbidden(bool leaves);
struct Dialog; struct Picture; struct Text; Dialog* Dialog_Construct(Dialog* dialog, Picture* box, Picture* maybeButtons, int id, bool modal, const Text* header, const Text* lines, const Text* footer, int kind);
struct Widget; struct WidgetManager; void WidgetManager_AddModal(WidgetManager* manager, Widget* widget);
struct Widget; struct WidgetManager; void WidgetManager_PopModal(WidgetManager* manager, Widget* widget);
struct WidgetManager; void WidgetManager_ReleaseAll(WidgetManager* manager);
namespace {
struct DialogPair { std::intptr_t number; Dialog* dialog; };
struct MapPlace { void* owner; Node<Dialog*, std::intptr_t>* node; };
static_assert(containers::kSameNodes<Node<Dialog*, std::intptr_t>, containers::IntMap>);
struct RingPlace { void* owner; RingNode<Dialog*>* node; };
struct AddedDialog { MapPlace place; bool isNew; };
inline void Dialogs_Add(DialogMap* map, AddedDialog* result, const DialogPair* pair) { return Same<void>(containers::IntMap_Add, map, result, pair); }
inline void Dialogs_Erase(DialogMap* map, MapPlace* result, void* owner, void* node) { pvzre::containers::IntMap_Erase(reinterpret_cast<containers::IntMap*>(map), reinterpret_cast<containers::IntMap::Place*>(result), containers::PlaceAt<containers::IntMap::Place>(owner, node)); }
inline void DialogRing_Insert(Ring<Dialog*>* ring, void* owner, void* before, Dialog* const* dialog) { pvzre::containers::AddressList_InsertAgain(reinterpret_cast<containers::AddressList*>(ring), containers::PlaceAt<containers::AddressList::Place>(owner, before), reinterpret_cast<const containers::AddressList::Value*>(dialog)); }
inline void DialogRing_Erase(Ring<Dialog*>* ring, RingPlace* result, void* owner, void* node) { pvzre::containers::AddressList_EraseAgain(reinterpret_cast<containers::AddressList*>(ring), reinterpret_cast<containers::AddressList::Place*>(result), containers::PlaceAt<containers::AddressList::Place>(owner, node)); }
inline void LateDeletes_Add(Ring<LateDelete>* ring, const LateDelete* widget) { return Same<void>(containers::NumberPairList_AddLast, ring, widget); }
inline RingPlace* LateDeletes_Erase(Ring<LateDelete>* ring, RingPlace* result, void* owner, void* node) { return reinterpret_cast<RingPlace*>(pvzre::containers::AddressList_Erase(reinterpret_cast<containers::AddressList*>(ring), reinterpret_cast<containers::AddressList::Place*>(result), containers::PlaceAt<containers::AddressList::Place>(owner, node))); }
inline Dialog* Dialog_Make(void* room, void* picture, void* buttonPicture, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) { return Same<Dialog*>(Dialog_Construct, room, picture, buttonPicture, number, modal, heading, words, foot, buttons); }
inline void WindowManager_AddModal(WindowManager* windows, Dialog* dialog) { return Same<void>(WidgetManager_AddModal, windows, dialog); }
inline void WindowManager_PopModal(WindowManager* windows, Dialog* dialog) { return Same<void>(WidgetManager_PopModal, windows, dialog); }
inline void WindowManager_ReleaseAll(WindowManager* windows) { return Same<void>(WidgetManager_ReleaseAll, windows); }
constexpr int kNoResult = -1;
}  // namespace

Dialog* SexyAppBase_NewDialog(Program*, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    return Dialog_Make(Library_New(sizeof(Dialog)), nullptr, nullptr, number, modal, heading, words, foot, buttons);
}
REPLACE(0x5CE160, 24, SexyAppBase_NewDialog, ecx, s0, s1, s2, s3, s4, s5)
Dialog* SexyAppBase_DoDialog(Program* program, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    CallVirtual(program, &ProgramTable::CloseDialog, number);
    auto* const dialog = CallVirtual<Dialog*>(program, &ProgramTable::NewDialog, number, modal, heading, words, foot, buttons);
    CallVirtual(program, &ProgramTable::AddDialogWithId, number, dialog);
    return dialog;
}
REPLACE(0x5CE200, 24, SexyAppBase_DoDialog, ecx, s0, s1, s2, s3, s4, s5)
Dialog* SexyAppBase_GetDialog(Program* program, int number) {
    const auto* const node = program->dialogs.Find(number);
    return node ? node->value : nullptr;
}
REPLACE(0x5CE270, 4, SexyAppBase_GetDialog, ecx, s0)
bool SexyAppBase_KillDialogDelete(Program* program, int number, bool removes, bool deletes) {
    auto* const node = program->dialogs.Find(number);
    if (!node) return false;
    Dialog* const dialog = node->value;
    if (dialog->result == kNoResult) dialog->result = 0;
    auto* const end = program->dialogRing.end;
    auto* at = end->next;
    while (at != end && at->value != dialog) at = at->next;
    if (at != end) {
        RingPlace behind;
        DialogRing_Erase(&program->dialogRing, &behind, program->dialogRing.owner, at);
    }
    MapPlace behind;
    Dialogs_Erase(&program->dialogs, &behind, program->dialogs.owner, node);
    if (removes || deletes) CallVirtual(program->windows, &ContainerTable::RemoveWidget, dialog);
    if (CallVirtual(dialog, &DialogTable::IsModal)) {
        CallVirtual(program, &ProgramTable::ModalDialogClosed);
        WindowManager_PopModal(program->windows, dialog);
    }
    if (deletes) CallVirtual(program, &ProgramTable::SafeDeleteWidget, dialog);
    return true;
}
REPLACE(0x5CE300, 12, SexyAppBase_KillDialogDelete, ecx, s0, s1, s2)
bool SexyAppBase_KillDialog(Program* program, int number) { return CallVirtual(program, &ProgramTable::KillDialogDelete, number, true, true); }
REPLACE(0x5CE530, 4, SexyAppBase_KillDialog, ecx, s0)
bool SexyAppBase_KillDialogRemove(Program* program, const Dialog* dialog) { return CallVirtual(program, &ProgramTable::CloseDialog, dialog->id); }
REPLACE(0x5CE560, 4, SexyAppBase_KillDialogRemove, ecx, s0)
int SexyAppBase_GetDialogCount(Program* program) { return static_cast<int>(program->dialogs.count); }
REPLACE(0x5CE590, 0, SexyAppBase_GetDialogCount, ecx)
// A dialog without a size gets half the width of the program, in the middle.
void SexyAppBase_AddDialogWithId(Program* program, int number, Dialog* dialog) {
    CallVirtual(program, &ProgramTable::CloseDialog, number);
    if (dialog->place.width == 0) {
        const int width = program->width / 2, height = CallVirtual(dialog, &DialogTable::GetPreferredHeight, width);
        CallVirtual(dialog, &WidgetTable::Resize, (program->width - width) / 2, program->height / 5, width, height);
    }
    const DialogPair pair{number, dialog};
    AddedDialog added;
    Dialogs_Add(&program->dialogs, &added, &pair);
    DialogRing_Insert(&program->dialogRing, program->dialogRing.owner, program->dialogRing.end, &dialog);
    CallVirtual(program->windows, &ContainerTable::AddWidget, dialog);
    if (!CallVirtual(dialog, &DialogTable::IsModal)) return;
    WindowManager_AddModal(program->windows, dialog);
    CallVirtual(program, &ProgramTable::DialogAdded);
}
REPLACE_VOID(0x5CE5B0, 8, SexyAppBase_AddDialogWithId, ecx, s0, s1)
void SexyAppBase_AddDialog(Program* program, Dialog* dialog) { CallVirtual(program, &ProgramTable::AddDialogWithId, dialog->id, dialog); }
REPLACE_VOID(0x5CE720, 4, SexyAppBase_AddDialog, ecx, s0)

namespace {
// The two buttons of a dialog, handed on to the listener for buttons that lies right before that for dialogs.
void HandOn(void* listener, Entry<void(int button)> ButtonListenerTable::*entry, int dialog, int button) {
    constexpr int kYes = 1000, kNo = 1001, kYesFrom = 2000, kNoFrom = 3000;
    void* const buttons = static_cast<void**>(listener) - 1;
    if (button == kYes) CallVirtual(buttons, entry, dialog + kYesFrom);
    else if (button == kNo) CallVirtual(buttons, entry, dialog + kNoFrom);
}
}  // namespace
void SexyAppBase_ButtonPress(void* listener, int dialog, int button) { HandOn(listener, &ButtonListenerTable::Press, dialog, button); }
REPLACE_VOID(0x5CE750, 8, SexyAppBase_ButtonPress, ecx, s0, s1)
void SexyAppBase_ButtonDepress(void* listener, int dialog, int button) { HandOn(listener, &ButtonListenerTable::Depress, dialog, button); }
REPLACE_VOID(0x5CE7B0, 8, SexyAppBase_ButtonDepress, ecx, s0, s1)

void SexyAppBase_SafeDeleteWidget(Program* program, void* widget) {
    const LateDelete late{program->depth, widget};
    LateDeletes_Add(&program->lateDeletes, &late);
}
REPLACE_VOID(0x5D6340, 4, SexyAppBase_SafeDeleteWidget, ecx, s0)
void SexyAppBase_ProcessSafeDeleteList(Program* program) {
    Random_CountForbidden(false);
    auto* const end = program->lateDeletes.end;
    for (auto* at = end->next; at != end;) {
        if (program->depth > at->value.depth) {
            at = at->next;
            continue;
        }
        Delete(at->value.widget);
        RingPlace behind;
        at = reinterpret_cast<RingNode<LateDelete>*>(LateDeletes_Erase(&program->lateDeletes, &behind, program->lateDeletes.owner, at)->node);
    }
    Random_CountForbidden(true);
}
REPLACE_VOID(0x5DC7F0, 0, SexyAppBase_ProcessSafeDeleteList, ecx)

// Message boxes of Windows; as a screen saver the text goes to a file instead.
bool SexyAppBase_IsScreenSaver(Program* program) { return program->screenSaver; }
// Not joined (0x5cd500): a check of the replay puts code of its own there.
void SexyAppBase_BeginPopup(Program* program) {
    constexpr int kFlipToWindows = 0x28;
    if (program->inWindow || !program->device || !program->device->oldDirectDraw) return;
    CallLibrary<int>(*static_cast<void**>(program->device->oldDirectDraw), kFlipToWindows, program->device->oldDirectDraw);
    program->boxOpen = true;
}
REPLACE_VOID(0x5D5DD0, 0, SexyAppBase_BeginPopup, ecx)
void SexyAppBase_EndPopup(Program* program) {
    if (!program->inWindow) program->boxOpen = false;
    SexyAppBase_ForgetLateTime(program, false);
    SexyAppBase_ReleaseAllKeys(program);
    if (program->windows->buttonsOnPressed == 0) return;
    WindowManager_ReleaseAll(program->windows);
    Call<int>(kReleaseMouse);
}
REPLACE_VOID(0x5D5E30, 0, SexyAppBase_EndPopup, ecx)
int SexyAppBase_MessageBox(Program* program, const Text* words, const Text* heading, int kind) {
    if (SexyAppBase_IsScreenSaver(program)) {
        CallVirtual(program, &ProgramTable::LogScreenSaverError, words);
        return 1;
    }
    CallVirtual(program, &ProgramTable::BeginPopup);
    const int answer = Call<int>(kMessageBox, program->window, Letters(*words), Letters(*heading), kind);
    CallVirtual(program, &ProgramTable::EndPopup);
    return answer;
}
REPLACE(0x5D5E90, 12, SexyAppBase_MessageBox, ecx, s0, s1, s2)
int SexyAppBase_MsgBoxText(Program* program, const WideText* words, const WideText* heading, int kind) {
    if (SexyAppBase_IsScreenSaver(program)) {
        LocalText narrow([words](Text* t) { String_FromWide(t, words, nullptr); });
        CallVirtual(program, &ProgramTable::LogScreenSaverError, &narrow);
        return 1;
    }
    CallVirtual(program, &ProgramTable::BeginPopup);
    const int answer = Call<int>(kMessageBoxWide, program->window, Letters(*words), Letters(*heading), kind);
    CallVirtual(program, &ProgramTable::EndPopup);
    return answer;
}
REPLACE(0x5D5F10, 12, SexyAppBase_MsgBoxText, ecx, s0, s1, s2)
namespace {
constexpr int kErrorBox = 0x10;
constexpr const char* kErrorHeading = "FATAL ERROR";
constexpr const char* kErrorKey = "FATAL_ERROR";
}  // namespace
void SexyAppBase_Popup(Program* program, const Text* words) {
    if (SexyAppBase_IsScreenSaver(program)) {
        CallVirtual(program, &ProgramTable::LogScreenSaverError, words);
        return;
    }
    CallVirtual(program, &ProgramTable::BeginPopup);
    if (!program->ended) {
        LocalText english(kErrorHeading), key(kErrorKey);
        LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalText heading([&](Text* t) { String_CopyForPath(t, &named); });
        Call<int>(kMessageBox, program->window, Letters(*words), Letters(static_cast<const Text&>(heading)), kErrorBox);
    }
    CallVirtual(program, &ProgramTable::EndPopup);
}
REPLACE_VOID(0x5D6000, 4, SexyAppBase_Popup, ecx, s0)
void SexyAppBase_PopupWide(Program* program, const WideText* words) {
    if (SexyAppBase_IsScreenSaver(program)) {
        LocalText narrow([words](Text* t) { String_FromWide(t, words, nullptr); });
        CallVirtual(program, &ProgramTable::LogScreenSaverError, &narrow);
        return;
    }
    CallVirtual(program, &ProgramTable::BeginPopup);
    if (!program->ended) {
        LocalText english(kErrorHeading), key(kErrorKey);
        LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalWideText heading([&](WideText* t) { String_ToWideForward(t, &named); });
        Call<int>(kMessageBoxWide, program->window, Letters(*words), Letters(static_cast<const WideText&>(heading)), kErrorBox);
    }
    CallVirtual(program, &ProgramTable::EndPopup);
}
REPLACE_VOID(0x5D6170, 4, SexyAppBase_PopupWide, ecx, s0)
}  // namespace pvzre
