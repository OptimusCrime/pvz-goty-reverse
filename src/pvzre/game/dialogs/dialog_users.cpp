// The dialog with the list of players (re/dialogs.md).
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"

namespace pvzre {
struct EditListener; struct UserListListener;
List* ListWidget_Construct(List* list, int id, void* maybeFont, void* listener);
void Widget_Layout(Widget* widget, int flags, Widget* other, int leftPad, int topPad, int widthPad, int heightPad);
int Dialog_GetPreferredHeight(Dialog* dialog, int width);
void App_ShowCreateUserDialog(App* app);
void App_ShowRenameUserDialog(App* app, const Text* name);
void App_AskDeleteUser(App* app, const Text* name);
void App_SelectUser(App* app, bool chosen);
struct UserDialog : BaseDialog {
    void *listListener, *editListener;
    List* names;
    DialogButton *rename, *remove;
    int count;                       // of players; the line behind them is the one for a new player
};
static_assert(In32Bits(offsetof(UserDialog, listListener) == 0x18C && offsetof(UserDialog, count) == 0x1A0));
namespace {
constexpr std::uint32_t kTable = 0x6FA120, kListenerTable = 0x6FA258, kListTable = 0x6FA274, kEditTable = 0x6FA280;
constexpr int kNumber = 29, kRename = 0, kRemove = 1, kMostPlayers = 8, kColours = 5;
constexpr std::uint32_t kCreateNew = 0x6FA0FC;
namespace list_slot { constexpr int SetSelected = 0x14C, Line = 0x120, AddLine = 0x124, CountLines = 0x12C, RemoveLine = 0x13C; }
constexpr GamePlace<const ColourRGB> g_listColours{0x72693C};
VARIABLE(void*, g_nameFont, 0x72EC00)

// The program's players, a search tree by their names.
struct PlayerNode { PlayerNode *left, *parent, *right; char before[0x24]; Text name; };
static_assert(In32Bits(offsetof(PlayerNode, name) == 0x30));
struct PlayerTree { void* proxy; int unused[5]; PlayerNode* end; };
struct PlayerPlace { void* proxy; PlayerNode* node; };
inline void PlayerPlace_Next(PlayerPlace* place) { return Same<void>(containers::GamePlayerMap_Next, place); }
const Text* NameOf(const Player* player) { return reinterpret_cast<const Text*>(player); }
bool Same(const Text* a, const Text* b) { return String_Compare(a, 0, static_cast<int>(a->size), Letters(b), static_cast<int>(b->size)) == 0; }

int AddLine(UserDialog* dialog, const Text* line) { return CallVirtual<int>(dialog->names, list_slot::AddLine, line, false); }
void AddLineForNew(UserDialog* dialog) {
    TranslatedText line(GameText(kCreateNew));
    AddLine(dialog, &line);
}
void Select(UserDialog* dialog, int row) { CallVirtual<void>(dialog->names, list_slot::SetSelected, row); }
void SetUserTables(UserDialog* dialog) {
    SetTables(dialog, kTable, kListenerTable);
    SetTable(dialog, kListTable, offsetof(UserDialog, listListener));
    SetTable(dialog, kEditTable, offsetof(UserDialog, editListener));
}
template <class Part> UserDialog* From(Part* part, int place) { return reinterpret_cast<UserDialog*>(reinterpret_cast<char*>(part) - place); }
}  // namespace

void* UserDialog_Construct(void* place, App* app) {
    UserDialog* const dialog = static_cast<UserDialog*>(place);
    {
        OwnText foot(g_textNothing), words(g_textNothing), heading(GameText(0x6FA0CC));
        BaseDialog_Construct(dialog, app, kNumber, true, &heading, &words, &foot, 2);
    }
    SetUserTables(dialog);
    dialog->centred = false;
    dialog->names = ListWidget_Construct(static_cast<List*>(Library_New(sizeof(List))), 0, g_nameFont, &dialog->listListener);
    CallVirtual<void>(dialog->names, slot::SetColoursRGB, g_listColours.At(), kColours);
    dialog->names->framed = true;
    dialog->names->align = 1;
    dialog->names->lineHeight = 24;
    dialog->rename = NamedButton(dialog, kRename, GameText(0x6FA0DC));
    dialog->remove = NamedButton(dialog, kRemove, GameText(0x6FA0EC));

    // The one who plays now stands first.
    dialog->count = 0;
    const Player* const now = app->player;
    if (now) {
        Select(dialog, AddLine(dialog, NameOf(now)));
        ++dialog->count;
    }
    const PlayerTree& players = *reinterpret_cast<PlayerTree*>(&FieldAt<char*>(app, 0x948)[4]);
    for (PlayerPlace at{players.proxy, players.end->left}; at.node != players.end; PlayerPlace_Next(&at)) {
        if (now && Same(&at.node->name, NameOf(now))) continue;
        AddLine(dialog, &at.node->name);
        ++dialog->count;
    }
    if (dialog->count < kMostPlayers) AddLineForNew(dialog);
    dialog->tall = true;
    Dialog_LayOut(dialog, 210, 270, true);
    return dialog;
}
REPLACE(0x52AFC0, 8, UserDialog_Construct, s0, s1)

void UserDialog_Destruct(UserDialog* dialog) {
    SetUserTables(dialog);
    Delete(dialog->names);
    Delete(dialog->rename);
    Delete(dialog->remove);
    BaseDialog_Destruct(dialog);
}
REPLACE_VOID(0x52B430, 0, UserDialog_Destruct, ecx)

UserDialog* UserDialog_Delete(UserDialog* object, int how) { return EndAndFree(object, how, UserDialog_Destruct); }
REPLACE(0x52B410, 4, UserDialog_Delete, ecx, s0)

void UserDialog_Resize(UserDialog* dialog, int x, int y, int width, int height) {
    BaseDialog_Resize(dialog, x, y, width, height);
    const Edges &border = dialog->border, &inside = dialog->inside;
    Put(dialog->names, border.left + inside.left + 30, border.top + inside.top + 103, dialog->place.width - border.left - border.right - inside.left - inside.right - 60, 200);
    constexpr int kAboveSameSize = 0x1103;
    Widget_Layout(dialog->rename, kAboveSameSize, dialog->left, 0, 0, 0, 0);
    Widget_Layout(dialog->remove, kAboveSameSize, dialog->right, 0, 0, 0, 0);
}
REPLACE_VOID(0x52B4D0, 16, UserDialog_Resize, ecx, s0, s1, s2, s3)

int UserDialog_GetPreferredHeight(UserDialog* dialog, int width) { return Dialog_GetPreferredHeight(dialog, width) + 190; }
REPLACE(0x52B590, 4, UserDialog_GetPreferredHeight, ecx, s0)

void UserDialog_Added(UserDialog* dialog, WidgetManager* manager) {
    BaseDialog_Added(dialog, manager);
    for (Widget* part : std::initializer_list<Widget*>{dialog->names, dialog->remove, dialog->rename}) Add(dialog, part);
}
REPLACE_VOID(0x52B5B0, 4, UserDialog_Added, ecx, s0)

void UserDialog_Removed(UserDialog* dialog, WidgetManager* manager) {
    BaseDialog_Removed(dialog, manager);
    for (Widget* part : std::initializer_list<Widget*>{dialog->names, dialog->remove, dialog->rename}) Remove(dialog, part);
}
REPLACE_VOID(0x52B600, 4, UserDialog_Removed, ecx, s0)

// Empty while none or the line for a new player is chosen.
Text* UserDialog_SelectedName(void* place, Text* result) {
    UserDialog* const dialog = static_cast<UserDialog*>(place);
    const int row = dialog->names->selected;
    if (row >= 0 && row < dialog->count) {
        CallVirtual<void>(dialog->names, list_slot::Line, result, row);
        return result;
    }
    result->capacity = sizeof result->inside - 1;
    result->size = 0;
    result->inside[0] = 0;
    String_AssignLetters(result, g_textNothing, 0);
    return result;
}
REPLACE(0x52B650, 0, UserDialog_SelectedName, ecx, esi)

// The chosen player is gone; the one before is chosen.
void UserDialog_RowDeleted(UserDialog* dialog) {
    const int row = dialog->names->selected;
    CallVirtual<void>(dialog->names, list_slot::RemoveLine, row);
    if (CallVirtual<int>(dialog->names, list_slot::CountLines) > 1) Select(dialog, row > 0 ? row - 1 : 0);
    if (--dialog->count == kMostPlayers - 1) AddLineForNew(dialog);
}
REPLACE_VOID(0x52B6B0, 0, UserDialog_RowDeleted, edi)

void UserDialog_Draw(UserDialog* dialog, Graphics* g) { BaseDialog_Draw(dialog, g); }
REPLACE_VOID(0x52B770, 4, UserDialog_Draw, ecx, s0)

void UserDialog_RowClicked(UserListListener* listPart, int, int row, int clicks) {
    UserDialog* const dialog = From(listPart, offsetof(UserDialog, listListener));
    if (row == dialog->count) return App_ShowCreateUserDialog(dialog->app);
    Select(dialog, row);
    if (clicks == 2) App_SelectUser(dialog->app, true);
}
REPLACE_VOID(0x52B780, 12, UserDialog_RowClicked, ecx, s0, s1, s2)

void UserDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    UserDialog* const dialog = From(listenerPart, offsetof(Dialog, buttonListener));
    if (dialog->updates > dialog->enabledAt) Dialog_ButtonDepress(listenerPart, button);
    MadeText name;
    UserDialog_SelectedName(dialog, &name);
    if (name.size == 0) return;
    if (button == kRename) App_ShowRenameUserDialog(dialog->app, &name);
    else if (button == kRemove) App_AskDeleteUser(dialog->app, &name);
}
REPLACE_VOID(0x52B7C0, 4, UserDialog_ButtonReleased, ecx, s0)

void UserDialog_TextEntered(EditListener* editPart, int, const Text*) {
    const UserDialog* const dialog = From(editPart, offsetof(UserDialog, editListener));
    constexpr int kButtonOfDialog = 2000, kButtonReleased = 8;
    CallVirtual<void>(dialog->app, kButtonReleased, dialog->id + kButtonOfDialog);
}
REPLACE_VOID(0x52B870, 8, UserDialog_TextEntered, ecx, s0, s1)

bool UserDialog_AllowsCharacter(EditListener*, int, char letter) { return Library_IsDigit(letter) != 0; }
REPLACE(0x52B890, 8, UserDialog_AllowsCharacter, ecx, s0, s1)
}  // namespace pvzre
