// What all of the game's dialogs have in common: the frame, two or three buttons, a cover (re/dialogs.md).
#include "framework/tables/widget_tables.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/tables/our_dialog_tables.h"

namespace pvzre {
namespace {
constexpr int kHeadRoom = 45;  // the head on the upper edge reaches so far over the frame
const char *const kTextNothing = GameText(0x6EB2E8), *const kTextYes = GameText(0x6F1CE4), *const kTextNo = GameText(0x6F1CF4),
    *const kTextOk = GameText(0x6F1D00), *const kTextCancel = GameText(0x6F1D0C);
constexpr GamePlace<const ColourRGB> g_dialogColours{0x7270F0};

void SetDisabled(ButtonWidget* button, bool disabled) { if (button) CallVirtual(button, &WidgetTable::SetDisabled, disabled); }
void SetAllDisabled(BaseDialog* dialog, bool disabled) {
    SetDisabled(dialog->left, disabled);
    SetDisabled(dialog->right, disabled);
    SetDisabled(dialog->last, disabled);
}
void AddChild(BaseDialog* dialog, Widget* child) { if (child) CallVirtual(dialog, &ContainerTable::AddWidget, child); }
void RemoveChild(BaseDialog* dialog, Widget* child) { if (child) CallVirtual(dialog, &ContainerTable::RemoveWidget, child); }
ButtonWidget* MakeButton(BaseDialog* dialog, int id, const char* name) {
    OwnText text(name);
    return DialogButton_Construct(id, &dialog->buttonListener, &text);
}
int AcrossEdges(const Dialog& d) { return d.border.left + d.border.right + d.inside.left + d.inside.right; }
int LineHeight(const Dialog& d) { return FontSays(d.linesFont, &FontTable::GetLineSpacing) + d.lineSpacing; }
}  // namespace

// Buttons: 1 yes and no, 2 fine and back, 3 all three, 4 one with a text of its own; else none.
void* BaseDialog_Construct(void* place, App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) {
    BaseDialog* const dialog = static_cast<BaseDialog*>(place);
    {
        OwnText nothing(kTextNothing);
        Dialog_Construct(dialog, nullptr, nullptr, number, modal, heading, words, &nothing, 0);
    }
    SetTable(dialog, kBaseDialogTable);
    SetTable(dialog, kGameDialogButtonsTable, offsetof(Dialog, buttonListener));
    dialog->app = app;
    dialog->enabledAt = -1;
    dialog->cover = DialogCover_Construct(static_cast<DialogCover*>(Library_New(sizeof(DialogCover))));
    dialog->cover->owner = dialog;
    dialog->draws = true;
    dialog->tall = false;
    dialog->centred = true;
    { FoundText text(heading); SetText(dialog->header, &text); }
    { FoundText text(words); SetText(dialog->lines, &text); }
    constexpr int kColours = 7;
    constexpr Colour kGold{224, 187, 98, 255};
    Widget_SetColorsRGB(dialog, g_dialogColours, kColours);
    Dialog_SetHeaderFont(dialog, g_dialogHeaderFont);
    Dialog_SetLinesFont(dialog, g_dialogLinesFont);
    dialog->inside = {36, 35, 46, 36};
    Dialog_SetColor(dialog, 0, &kGold);
    Dialog_SetColor(dialog, 1, &kGold);
    dialog->belowHeader = 3;
    dialog->last = nullptr;
    if (buttons == 1 || buttons == 3) {
        dialog->left = MakeButton(dialog, kYes, kTextYes);
        dialog->right = MakeButton(dialog, kNo, kTextNo);
        if (buttons == 3) dialog->last = MakeButton(dialog, kNo, kTextCancel);
    } else if (buttons == 2) {
        dialog->left = MakeButton(dialog, kYes, kTextOk);
        dialog->right = MakeButton(dialog, kNo, kTextCancel);
    } else {
        dialog->left = buttons == 4 ? DialogButton_Construct(kYes, &dialog->buttonListener, foot) : nullptr;
        dialog->right = nullptr;
    }
    App_SetCursor(dialog->app, 0);
    constexpr int kMoreForThree = 200;
    Dialog_LayOut(dialog, buttons == 3 ? kMoreForThree : 0, 0, true);
    return dialog;
}
REPLACE(0x45CB20, 28, BaseDialog_Construct, s0, s1, s2, s3, ecx, s4, s5, s6)

void BaseDialog_Destruct(BaseDialog* dialog) {
    SetTable(dialog, kBaseDialogTable);
    SetTable(dialog, kGameDialogButtonsTable, offsetof(Dialog, buttonListener));
    Delete(dialog->cover);
    Delete(dialog->left);
    Delete(dialog->right);
    Delete(dialog->last);
    Dialog_Destruct(dialog);
}
REPLACE_VOID(0x45D020, 0, BaseDialog_Destruct, ecx)

// Makes it as large as its texts need, in whole pieces of the frame.
void Dialog_LayOut(BaseDialog* dialog, int moreWidth, int moreHeight, bool wider) {
    int needed = AcrossEdges(*dialog) + moreWidth;
    if (dialog->header.size) needed += TextWidth(dialog->headerFont, &dialog->header);
    const int least = WidthOf(g_dialogTopLeft) + WidthOf(g_dialogTop) + WidthOf(g_dialogTopRight);
    int width = needed < least ? least : least + WholePieces(needed - least, WidthOf(g_dialogTop));

    int height = dialog->inside.top + dialog->inside.bottom + dialog->border.top + dialog->border.bottom + moreHeight + kHeadRoom;
    if (dialog->header.size) {
        height -= FontSays(dialog->headerFont, &FontTable::GetAscentPadding);
        height += FontSays(dialog->headerFont, &FontTable::GetHeight) + dialog->belowHeader;
    }
    if (dialog->lines.size) {
        if (wider) width += WidthOf(g_dialogTop);
        PaperCopy paper(static_cast<void*>(nullptr));
        Graphics_SetFont(&paper, dialog->linesFont);
        const int lineHeight = LineHeight(*dialog);
        constexpr int kBelowLines = 30;
        height += CallVirtual(dialog, &WidgetTable::GetWordWrappedHeight, &paper, width - AcrossEdges(*dialog) - 4, &dialog->lines, lineHeight) + kBelowLines;
    }
    height += dialog->buttonHeight + 8;
    const int lowest = HeightOf(g_dialogTopLeft) + HeightOf(dialog->tall ? g_dialogTallLeft : g_dialogBottomLeft) + kHeadRoom;
    height = height < lowest ? lowest : lowest + WholePieces(height - lowest, HeightOf(g_dialogLeft));
    Put(dialog, dialog->place.x, dialog->place.y, width, height);
}
REPLACE_VOID(0x45D0C0, 12, Dialog_LayOut, esi, s0, s1, s2)

void BaseDialog_Added(BaseDialog* dialog, WidgetManager* manager) {
    Dialog_AddedToManager(dialog, manager);
    CallVirtual(dialog, &ContainerTable::AddWidget, dialog->cover);
    AddChild(dialog, dialog->left);
    AddChild(dialog, dialog->right);
    AddChild(dialog, dialog->last);
}
REPLACE_VOID(0x45D300, 4, BaseDialog_Added, ecx, s0)

void BaseDialog_Removed(void* place, void* manager) {
    BaseDialog* const dialog = static_cast<BaseDialog*>(place);
    Dialog_RemovedFromManager(dialog, static_cast<WidgetManager*>(manager));
    RemoveChild(dialog, dialog->left);
    RemoveChild(dialog, dialog->right);
    RemoveChild(dialog, dialog->last);
    CallVirtual(dialog, &ContainerTable::RemoveWidget, dialog->cover);
    DialogCover* const cover = dialog->cover;
    if (!cover->animation) return;
    Reanim_RemoveFromPool(cover->app->effects->animations, cover->animation);
    cover->animation = nullptr;
}
REPLACE_VOID(0x45D360, 4, BaseDialog_Removed, ecx, s0)

// The buttons do nothing before this update of the dialog.
void BaseDialog_SetButtonFont(BaseDialog* dialog, int enabledAt) {
    dialog->enabledAt = enabledAt;
    SetAllDisabled(dialog, true);
}
REPLACE_VOID(0x45D3F0, 4, BaseDialog_SetButtonFont, ecx, s0)

void BaseDialog_Update(BaseDialog* dialog) {
    Dialog_Update(dialog);
    if (dialog->updates == dialog->enabledAt) SetAllDisabled(dialog, false);
    Tell(dialog, &ContainerTable::MarkDirty);
}
REPLACE_VOID(0x45D450, 0, BaseDialog_Update, ecx)

void BaseDialog_ButtonPress(DialogListener* listenerPart, int) { PlaySample(DialogOf(listenerPart)->app, g_soundGrave); }
REPLACE_VOID(0x45D4C0, 4, BaseDialog_ButtonPress, ecx, s0)

void BaseDialog_ButtonReleased(DialogListener* listenerPart, int button) {
    const BaseDialog* const dialog = DialogOf(listenerPart);
    if (dialog->updates > dialog->enabledAt) Dialog_ButtonDepress(listenerPart, button);
}
REPLACE_VOID(0x45D4E0, 4, BaseDialog_ButtonReleased, ecx, s0)

void BaseDialog_KeyDown(BaseDialog* dialog, int key) {
    constexpr int kPause = 19, kLost = 3, kSpace = 0x20, kEnter = 0xD, kEscape = 0x1B;
    if (dialog->id == kPause && dialog->app->board) Board_TypedCheat(dialog->app->board, key);
    if (dialog->id == kLost) return;
    DialogListener* const listener = reinterpret_cast<DialogListener*>(&dialog->buttonListener);
    if (key == kSpace || key == kEnter || key == 'y' || key == 'Y') Dialog_ButtonDepress(listener, kYes);
    else if ((key == kEscape || key == 'n' || key == 'N') && dialog->right) Dialog_ButtonDepress(listener, kNo);
}
REPLACE_VOID(0x45D520, 4, BaseDialog_KeyDown, ecx, s0)

// Places the buttons along the lower edge, and the animation in the middle above.
void BaseDialog_Resize(BaseDialog* dialog, int x, int y, int width, int height) {
    Dialog_Resize(dialog, x, y, width, height);
    const int start = dialog->border.left + dialog->inside.left - 5, tall = HeightOf(g_stoneLeft);
    int top = dialog->place.height - dialog->inside.bottom - dialog->border.bottom - tall + 2;
    const int room = dialog->place.width - AcrossEdges(*dialog) + 8;
    const int ends = WidthOf(g_stoneRight) + WidthOf(g_stoneLeft), piece = WidthOf(g_stoneMiddle);
    const auto Filling = [&](int length) { return ends + WholePieces(length - piece - ends + 1, piece); };  // a button that reaches so far
    if (dialog->tall) top += 5;
    if (dialog->left) {
        if (dialog->right && dialog->last) {
            const int each = Filling(room) / 3;
            Put(dialog->left, start, top, each, tall);
            Put(dialog->right, start + each + 20, top, each, tall);
            Put(dialog->last, start + room - each, top, each, tall);
        } else if (dialog->right) {
            const int half = Filling((room - 10) / 2);
            Put(dialog->left, start, top, half, tall);
            Put(dialog->right, start + room - half, top, half, tall);
        } else {
            const int all = Filling(room);
            Put(dialog->left, (room - all) / 2 + start, top, all, tall);
        }
    }
    DialogCover* const cover = dialog->cover;
    if (cover->animation) Put(cover, dialog->left->place.width / 2 - cover->place.width / 2, Truncated(cover->y + 45.0_r), cover->place.width, cover->place.height);
}
REPLACE_VOID(0x45D5B0, 16, BaseDialog_Resize, ecx, s0, s1, s2, s3)

void BaseDialog_Draw(BaseDialog* dialog, Graphics* g) {
    if (!dialog->draws) return;
    Picture *bottomLeft = g_dialogBottomLeft, *bottom = g_dialogBottom, *bottomRight = g_dialogBottomRight;
    if (dialog->tall) {
        bottomLeft = g_dialogTallLeft;
        bottom = g_dialogTall;
        bottomRight = g_dialogTallRight;
    }
    const int across = (dialog->place.width - WidthOf(g_dialogTopRight) - WidthOf(g_dialogTopLeft)) / WidthOf(g_dialogTop);
    const int down = (dialog->place.height - HeightOf(g_dialogTopLeft) - HeightOf(bottomLeft) - kHeadRoom) / HeightOf(g_dialogLeft);
    const auto Row = [&](Picture* left, Picture* middle, Picture* right, int y) {
        Graphics_DrawImage(g, left, 0, y);
        int x = WidthOf(left);
        for (int i = 0; i < across; ++i, x += WidthOf(middle)) Graphics_DrawImage(g, middle, x, y);
        Graphics_DrawImage(g, right, x, y);
    };
    Row(g_dialogTopLeft, g_dialogTop, g_dialogTopRight, kHeadRoom);
    int y = HeightOf(g_dialogTopRight) + kHeadRoom;
    for (int i = 0; i < down; ++i, y += HeightOf(g_dialogLeft)) Row(g_dialogLeft, g_dialogMiddle, g_dialogRight, y);
    Row(bottomLeft, bottom, bottomRight, y);
    Graphics_DrawImage(g, g_dialogHead, (dialog->place.width - WidthOf(g_dialogHead)) / 2 - 5, 0);

    int top = dialog->inside.top + dialog->border.top + kHeadRoom;
    if (dialog->header.size) {
        top -= FontSays(dialog->headerFont, &FontTable::GetAscentPadding);
        const int line = top + FontSays(dialog->headerFont, &FontTable::GetAscent);
        Graphics_SetFont(g, dialog->headerFont);
        Graphics_SetColor(g, &dialog->colours.first[0]);
        Rect written;
        CallVirtual(dialog, &WidgetTable::WriteCenteredLine, &written, g, line, &dialog->header);
        top = line - FontSays(dialog->headerFont, &FontTable::GetAscent);
        top += FontSays(dialog->headerFont, &FontTable::GetHeight) + dialog->belowHeader;
    }
    Graphics_SetFont(g, dialog->linesFont);
    Graphics_SetColor(g, &dialog->colours.first[1]);
    Rect room{dialog->border.left + dialog->inside.left + 2, top, dialog->place.width - AcrossEdges(*dialog) - 4, 0};
    if (dialog->centred) {
        const int lines = CallVirtual(dialog, &WidgetTable::GetWordWrappedHeight, g, room.width, &dialog->lines, LineHeight(*dialog));
        int rest = dialog->place.height - dialog->inside.bottom - dialog->border.bottom - dialog->buttonHeight - top - 55;
        if (dialog->tall) rest -= 36;
        room.y += (rest - lines) / 2;
    }
    CallVirtual(dialog, &WidgetTable::WriteWordWrapped, g, &room, &dialog->lines, LineHeight(*dialog), dialog->linesAlign);
}
REPLACE_VOID(0x45D840, 4, BaseDialog_Draw, ecx, s0)

BaseDialog* BaseDialog_Delete(BaseDialog* object, int how) { return EndAndFree(object, how, BaseDialog_Destruct); }
REPLACE(0x45E080, 4, BaseDialog_Delete, ecx, s0)
}  // namespace pvzre
