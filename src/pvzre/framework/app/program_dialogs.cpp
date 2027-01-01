// Dialogs by number, windows deleted later, message boxes, the clipboard (re/framework_app.md).
#include "framework/containers/container_functions.h"
#include "framework/app/program_shared.h"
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
struct DialogPair { int number; FrameworkDialog* dialog; };
struct MapPlace { void* owner; Node<FrameworkDialog*, int>* node; };
struct RingPlace { void* owner; RingNode<FrameworkDialog*>* node; };
struct AddedDialog { MapPlace place; bool isNew; };
inline void Dialogs_Add(DialogMap* map, AddedDialog* result, const DialogPair* pair) { return Same<void>(containers::IntMap_Add, map, result, pair); }
inline void Dialogs_Erase(DialogMap* map, MapPlace* result, void* owner, void* node) { pvzre::containers::IntMap_Erase(reinterpret_cast<containers::IntMap*>(map), reinterpret_cast<containers::IntMap::Place*>(result), containers::PlaceAt<containers::IntMap::Place>(owner, node)); }
inline void DialogRing_Insert(Ring<FrameworkDialog*>* ring, void* owner, void* before, FrameworkDialog* const* dialog) { pvzre::containers::AddressList_InsertAgain(reinterpret_cast<containers::AddressList*>(ring), containers::PlaceAt<containers::AddressList::Place>(owner, before), reinterpret_cast<const containers::AddressList::Value*>(dialog)); }
inline void DialogRing_Erase(Ring<FrameworkDialog*>* ring, RingPlace* result, void* owner, void* node) { pvzre::containers::AddressList_EraseAgain(reinterpret_cast<containers::AddressList*>(ring), reinterpret_cast<containers::AddressList::Place*>(result), containers::PlaceAt<containers::AddressList::Place>(owner, node)); }
inline void LateDeletes_Add(Ring<LateDelete>* ring, const LateDelete* widget) { return Same<void>(containers::NumberPairList_AddLast, ring, widget); }
inline RingPlace* LateDeletes_Erase(Ring<LateDelete>* ring, RingPlace* result, void* owner, void* node) { return reinterpret_cast<RingPlace*>(pvzre::containers::AddressList_Erase(reinterpret_cast<containers::AddressList*>(ring), reinterpret_cast<containers::AddressList::Place*>(result), containers::PlaceAt<containers::AddressList::Place>(owner, node))); }
inline FrameworkDialog* Dialog_Make(void* room, void* picture, void* buttonPicture, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) { return Same<FrameworkDialog*>(Dialog_Construct, room, picture, buttonPicture, number, modal, heading, words, foot, buttons); }
inline void WindowManager_AddModal(WindowManager* windows, FrameworkDialog* dialog) { return Same<void>(WidgetManager_AddModal, windows, dialog); }
inline void WindowManager_PopModal(WindowManager* windows, FrameworkDialog* dialog) { return Same<void>(WidgetManager_PopModal, windows, dialog); }
inline void WindowManager_ReleaseAll(WindowManager* windows) { return Same<void>(WidgetManager_ReleaseAll, windows); }
namespace place { constexpr int Add = 0xC, Remove = 0x10; }                                          // in the table of the windows
namespace dialogPlace { constexpr int SetFrame = 0xA0, HeightFor = 0x124, IsModal = 0x128; }          // in a dialog's table
constexpr int kNoResult = -1;
}  // namespace

FrameworkDialog* SexyAppBase_NewDialog(Program*, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    return Dialog_Make(Library_New(sizeof(FrameworkDialog)), nullptr, nullptr, number, modal, heading, words, foot, buttons);
}
REPLACE(0x5CE160, 24, SexyAppBase_NewDialog, ecx, s0, s1, s2, s3, s4, s5)
FrameworkDialog* SexyAppBase_DoDialog(Program* program, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    CallVirtual<void>(program, slot::KillDialog, number);
    auto* const dialog = CallVirtual<FrameworkDialog*>(program, slot::NewDialog, number, modal, heading, words, foot, buttons);
    CallVirtual<void>(program, slot::AddDialog, number, dialog);
    return dialog;
}
REPLACE(0x5CE200, 24, SexyAppBase_DoDialog, ecx, s0, s1, s2, s3, s4, s5)
FrameworkDialog* SexyAppBase_GetDialog(Program* program, int number) {
    const auto* const node = program->dialogs.Find(number);
    return node ? node->value : nullptr;
}
REPLACE(0x5CE270, 4, SexyAppBase_GetDialog, ecx, s0)
bool SexyAppBase_KillDialogDelete(Program* program, int number, bool removes, bool deletes) {
    auto* const node = program->dialogs.Find(number);
    if (!node) return false;
    FrameworkDialog* const dialog = node->value;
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
    if (removes || deletes) CallVirtual<void>(program->windows, place::Remove, dialog);
    if (CallVirtual<bool>(dialog, dialogPlace::IsModal)) {
        CallVirtual<void>(program, slot::ModalClosed);
        WindowManager_PopModal(program->windows, dialog);
    }
    if (deletes) CallVirtual<void>(program, slot::DeleteLater, dialog);
    return true;
}
REPLACE(0x5CE300, 12, SexyAppBase_KillDialogDelete, ecx, s0, s1, s2)
bool SexyAppBase_KillDialog(Program* program, int number) { return CallVirtual<bool>(program, slot::KillAndDelete, number, 1, 1); }
REPLACE(0x5CE530, 4, SexyAppBase_KillDialog, ecx, s0)
bool SexyAppBase_KillDialogRemove(Program* program, const FrameworkDialog* dialog) { return CallVirtual<bool>(program, slot::KillDialog, dialog->number); }
REPLACE(0x5CE560, 4, SexyAppBase_KillDialogRemove, ecx, s0)
int SexyAppBase_GetDialogCount(Program* program) { return static_cast<int>(program->dialogs.count); }
REPLACE(0x5CE590, 0, SexyAppBase_GetDialogCount, ecx)
// A dialog without a size gets half the width of the program, in the middle.
void SexyAppBase_AddDialogWithId(Program* program, int number, FrameworkDialog* dialog) {
    CallVirtual<void>(program, slot::KillDialog, number);
    if (dialog->width == 0) {
        const int width = program->width / 2, height = CallVirtual<int>(dialog, dialogPlace::HeightFor, width);
        CallVirtual<void>(dialog, dialogPlace::SetFrame, (program->width - width) / 2, program->height / 5, width, height);
    }
    const DialogPair pair{number, dialog};
    AddedDialog added;
    Dialogs_Add(&program->dialogs, &added, &pair);
    DialogRing_Insert(&program->dialogRing, program->dialogRing.owner, program->dialogRing.end, &dialog);
    CallVirtual<void>(program->windows, place::Add, dialog);
    if (!CallVirtual<bool>(dialog, dialogPlace::IsModal)) return;
    WindowManager_AddModal(program->windows, dialog);
    CallVirtual<void>(program, slot::ModalOpened);
}
REPLACE_VOID(0x5CE5B0, 8, SexyAppBase_AddDialogWithId, ecx, s0, s1)
void SexyAppBase_AddDialog(Program* program, FrameworkDialog* dialog) { CallVirtual<void>(program, slot::AddDialog, dialog->number, dialog); }
REPLACE_VOID(0x5CE720, 4, SexyAppBase_AddDialog, ecx, s0)

namespace {
// The two buttons of a dialog, handed on to the listener for buttons that lies right before that for dialogs.
void HandOn(void* listener, int slotOfListener, int dialog, int button) {
    constexpr int kYes = 1000, kNo = 1001, kYesFrom = 2000, kNoFrom = 3000;
    void* const buttons = static_cast<char*>(listener) - 4;
    if (button == kYes) CallVirtual<void>(buttons, slotOfListener, dialog + kYesFrom);
    else if (button == kNo) CallVirtual<void>(buttons, slotOfListener, dialog + kNoFrom);
}
}  // namespace
void SexyAppBase_ButtonPress(void* listener, int dialog, int button) { HandOn(listener, 4, dialog, button); }
REPLACE_VOID(0x5CE750, 8, SexyAppBase_ButtonPress, ecx, s0, s1)
void SexyAppBase_ButtonDepress(void* listener, int dialog, int button) { HandOn(listener, 8, dialog, button); }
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
    if (program->inWindow || !program->device || !program->device->surface) return;
    CallLibrary<int>(*static_cast<void**>(program->device->surface), kFlipToWindows, program->device->surface);
    program->boxOpen = true;
}
REPLACE_VOID(0x5D5DD0, 0, SexyAppBase_BeginPopup, ecx)
void SexyAppBase_EndPopup(Program* program) {
    if (!program->inWindow) program->boxOpen = false;
    SexyAppBase_ForgetLateTime(program, false);
    SexyAppBase_ReleaseAllKeys(program);
    if (program->windows->buttonsDown == 0) return;
    WindowManager_ReleaseAll(program->windows);
    Call<int>(kReleaseMouse);
}
REPLACE_VOID(0x5D5E30, 0, SexyAppBase_EndPopup, ecx)
int SexyAppBase_MessageBox(Program* program, const Text* words, const Text* heading, int kind) {
    if (SexyAppBase_IsScreenSaver(program)) {
        CallVirtual<void>(program, slot::SaverError, words);
        return 1;
    }
    CallVirtual<void>(program, slot::BeginBox);
    const int answer = Call<int>(kMessageBox, program->window, Letters(*words), Letters(*heading), kind);
    CallVirtual<void>(program, slot::EndBox);
    return answer;
}
REPLACE(0x5D5E90, 12, SexyAppBase_MessageBox, ecx, s0, s1, s2)
int SexyAppBase_MsgBoxText(Program* program, const WideText* words, const WideText* heading, int kind) {
    if (SexyAppBase_IsScreenSaver(program)) {
        LocalText narrow([words](Text* t) { String_FromWide(t, words, nullptr); });
        CallVirtual<void>(program, slot::SaverError, static_cast<Text*>(&narrow));
        return 1;
    }
    CallVirtual<void>(program, slot::BeginBox);
    const int answer = Call<int>(kMessageBoxWide, program->window, Letters(*words), Letters(*heading), kind);
    CallVirtual<void>(program, slot::EndBox);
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
        CallVirtual<void>(program, slot::SaverError, words);
        return;
    }
    CallVirtual<void>(program, slot::BeginBox);
    if (!program->ended) {
        LocalText english(kErrorHeading), key(kErrorKey);
        LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalText heading([&](Text* t) { String_CopyForPath(t, &named); });
        Call<int>(kMessageBox, program->window, Letters(*words), Letters(static_cast<const Text&>(heading)), kErrorBox);
    }
    CallVirtual<void>(program, slot::EndBox);
}
REPLACE_VOID(0x5D6000, 4, SexyAppBase_Popup, ecx, s0)
void SexyAppBase_PopupWide(Program* program, const WideText* words) {
    if (SexyAppBase_IsScreenSaver(program)) {
        LocalText narrow([words](Text* t) { String_FromWide(t, words, nullptr); });
        CallVirtual<void>(program, slot::SaverError, static_cast<Text*>(&narrow));
        return;
    }
    CallVirtual<void>(program, slot::BeginBox);
    if (!program->ended) {
        LocalText english(kErrorHeading), key(kErrorKey);
        LocalText named([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalWideText heading([&](WideText* t) { String_ToWideForward(t, &named); });
        Call<int>(kMessageBoxWide, program->window, Letters(*words), Letters(static_cast<const WideText&>(heading)), kErrorBox);
    }
    CallVirtual<void>(program, slot::EndBox);
}
REPLACE_VOID(0x5D6170, 4, SexyAppBase_PopupWide, ecx, s0)
}  // namespace pvzre
