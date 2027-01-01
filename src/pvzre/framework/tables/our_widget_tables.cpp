#include "framework/tables/our_widget_tables.h"

namespace pvzre {
// Defined beside the kinds they belong to. A declaration here that does not fit its function does not link.
struct BarListener;
struct ButtonWidget;
struct Checkbox;
struct Colour;
struct ColourRGB;
struct Dialog;
struct DialogButton;
struct DialogListener;
struct Edit;
struct Graphics;
struct Hyperlink;
struct List;
struct ListListener;
struct Picture;
struct Rect;
struct RoundFlags;
struct Scrollbar;
struct Scrollbutton;
struct Shift;
struct Slider;
struct Text;
struct Widget;
struct WidgetManager;
Widget* WidgetContainer_Delete(Widget* container, int how);
Rect* WidgetContainer_GetRect(Widget* widget, Rect* result);
bool WidgetContainer_Intersects(Widget* widget, Widget* other);
void WidgetContainer_AddWidget(Widget* container, Widget* child);
void WidgetContainer_RemoveWidget(Widget* container, Widget* child);
bool WidgetContainer_HasWidget(Widget* container, Widget* child);
void WidgetContainer_RemoveAll(Widget* container, bool andDelete, bool andInside);
bool WidgetContainer_IsBelow(Widget* container, Widget* one, Widget* other);
void WidgetContainer_MarkAllDirty(Widget* container);
void WidgetContainer_BringToFront(Widget* container, Widget* child);
void WidgetContainer_BringToBack(Widget* container, Widget* child);
void WidgetContainer_PutBehind(Widget* container, Widget* child, Widget* other);
void WidgetContainer_PutInFront(Widget* container, Widget* child, Widget* other);
Shift* WidgetContainer_GetAbsolutePosition(Widget* widget, Shift* result);
void WidgetContainer_MarkDirtyChild(Widget* container, Widget* child);
void WidgetContainer_MarkDirty(Widget* widget);
void WidgetContainer_MarkDirtyFullChild(Widget* container, Widget* child);
void WidgetContainer_MarkDirtyFull(Widget* widget);
void WidgetContainer_AddedToManager(Widget* widget, WidgetManager* manager);
void WidgetContainer_RemovedFromManager(Widget* widget, WidgetManager* manager);
void WidgetContainer_Update(Widget* widget);
void WidgetContainer_UpdateAll(Widget* widget, RoundFlags* flags);
void WidgetContainer_UpdateAllF(Widget* widget, RoundFlags* flags, float part);
void WidgetContainer_DrawAll(Widget* widget, RoundFlags* flags, Graphics* paper);
void WidgetContainer_SystemColoursChangedAll(Widget* widget);
WidgetManager* WidgetManager_Delete(WidgetManager* manager, int how);
void WidgetManager_ForgetWidget(WidgetManager* manager, Widget* widget);
void WidgetManager_SetFocus(WidgetManager* manager, Widget* widget);
Slider* Slider_Delete(Slider* slider, int how);
void Widget_Update(void* widget);
void Widget_SetVisible(Widget* widget, bool visible);
void Widget_SetColors(Widget* widget, const Colour* colours, int count);
void Widget_SetColorsRGB(Widget* widget, const ColourRGB* colours, int count);
void Widget_SetColor(Widget* widget, int index, const Colour* colour);
Colour* Widget_GetColor(Widget* widget, Colour* result, int index, const Colour* otherwise);
Colour* Widget_GetColorOr(Widget* widget, int index);
void Widget_SetDisabled(Widget* widget, bool disabled);
void Widget_ShowFinger(Widget* widget, bool hand);
void Widget_ResizeTo(Widget* widget, const Rect* place);
void Widget_Resize(Widget* widget, int x, int y, int width, int height);
void Widget_Move(Widget* widget, int x, int y);
bool Widget_WantsFocus(Widget* widget);
void Widget_DrawOverlayWithPriority(Widget* widget, Graphics* paper, int);
void Widget_GotFocus(Widget* widget);
void Widget_LostFocus(Widget* widget);
void Widget_KeyDown(Widget* widget, int key);
void Widget_MouseDownCounted(Widget* widget, int x, int y, int clicks);
void Widget_MouseUpCounted(Widget* widget, int x, int y, int clicks);
Rect* Widget_WriteCenteredLineShadow(Widget* widget, Rect* result, Graphics* paper, int y, const Text* text, int red, int green, int blue, int alpha, int shadowRed, int shadowGreen, int shadowBlue, int shadowAlpha, const Shift* shadow);
Rect* Widget_WriteCenteredLine(Widget* widget, Rect* result, Graphics* paper, int y, const Text* text);
int Widget_WriteString(Widget*, Graphics* paper, const Text* text, int x, int y, int width, int align, bool draws, int from, int letters);
int Widget_WriteWordWrapped(Widget*, Graphics* paper, const Rect* place, const Text* text, int lineHeight, int align);
int Widget_GetWordWrappedHeight(Widget*, Graphics* paper, int width, const Text* text, int lineHeight);
int Widget_GetDigitCount(Widget*, int number);
void Widget_WriteNumberFromStrip(Widget*, Graphics* paper, int number, int x, int y, Picture* digits, int gap);
bool Widget_Contains(Widget* widget, int x, int y);
Rect* Widget_GetInsetRect(Widget* widget, Rect* result);
void ButtonListener_ButtonPressTwice(void* part, int button, int);
Dialog* Dialog_Delete(Dialog* dialog, int how);
void Dialog_AddedToManager(Dialog* dialog, WidgetManager* manager);
void Dialog_RemovedFromManager(Dialog* dialog, WidgetManager* manager);
void Dialog_Update(Dialog* dialog);
void Dialog_Draw(Dialog* dialog, Graphics* paper);
void Dialog_OrderInManagerChanged(Dialog* dialog);
void Dialog_SetColor(Dialog* dialog, int index, const Colour* colour);
void Dialog_Resize(Dialog* dialog, int x, int y, int width, int height);
void Dialog_MouseDown(Dialog* dialog, int x, int y, int, int clicks);
void Widget_MouseDownDefault(Widget* widget, int x, int y, int clicks);
void Dialog_MouseUp(Dialog* dialog, int, int, int, int);
void Widget_MouseUpDefault(Widget* widget, int x, int y, int clicks);
void Widget_MouseMoveDefault(Widget* widget, int x, int y);
void Dialog_MouseDrag(Dialog* dialog, int x, int y);
void Dialog_SetButtonFont(Dialog* dialog, void* font);
void Dialog_SetHeaderFont(Dialog* dialog, void* font);
void Dialog_SetLinesFont(Dialog* dialog, void* font);
int Dialog_GetPreferredHeight(Dialog* dialog, int width);
bool Dialog_IsModal(Dialog* dialog);
int Dialog_WaitForResult(Dialog* dialog, bool removes);
void Dialog_ButtonPress(DialogListener* listenerPart, int button);
void Dialog_ButtonDepress(DialogListener* listenerPart, int button);
ButtonWidget* ButtonWidget_Delete(ButtonWidget* button, int how);
void ButtonWidget_Update(ButtonWidget* button);
void ButtonWidget_Draw(ButtonWidget* button, Graphics* paper);
void ButtonWidget_SetDisabled(ButtonWidget* button, bool disabled);
void ButtonWidget_MouseEnter(ButtonWidget* button);
void ButtonWidget_MouseLeave(ButtonWidget* button);
void ButtonWidget_MouseMove(ButtonWidget* button, int x, int y);
void ButtonWidget_MouseDown(ButtonWidget* button, int, int, int, int clicks);
void ButtonWidget_MouseUp(ButtonWidget* button, int, int, int, int);
void ButtonWidget_DrawButtonImage(ButtonWidget* button, Graphics* paper, Picture* picture, const Rect* part, int x, int y);
void ButtonWidget_SetFont(ButtonWidget* button, void* font);
bool ButtonWidget_IsButtonDown(ButtonWidget* button);
DialogButton* DialogButton_DeleteBase(DialogButton* button, int how);
void DialogButton_Draw(DialogButton* button, Graphics* paper);
void HyperlinkWidget_Draw(Hyperlink* link, Graphics* paper);
void HyperlinkWidget_MouseEnter(Hyperlink* link);
void HyperlinkWidget_MouseLeave(Hyperlink* link);
Scrollbutton* ScrollbuttonWidget_Delete(Scrollbutton* button, int how);
void ScrollbuttonWidget_Draw(Scrollbutton* button, Graphics* paper);
Scrollbar* ScrollbarWidget_Delete(Scrollbar* bar, int how);
void ScrollbarWidget_RemoveAllWidgets(Scrollbar* bar, bool deletes, bool deeper);
void ScrollbarWidget_Update(Scrollbar* bar);
void ScrollbarWidget_Draw(Scrollbar* bar, Graphics* paper);
void ScrollbarWidget_MouseDown(Scrollbar* bar, int x, int y, int, int);
void ScrollbarWidget_MouseUp(Scrollbar* bar, int, int, int, int);
void ScrollbarWidget_MouseDrag(Scrollbar* bar, int x, int y);
void ScrollbarWidget_SetInvisIfNoScroll(Scrollbar* bar, bool hides);
void ScrollbarWidget_SetMaxValue(Scrollbar* bar, double most);
void ScrollbarWidget_SetPageSize(Scrollbar* bar, double page);
void ScrollbarWidget_SetValue(Scrollbar* bar, double value);
void ScrollbarWidget_SetHorizontal(Scrollbar* bar, bool lying);
void ScrollbarWidget_SetButtonPictures(Scrollbar* bar, Picture* normal, Picture* down, Picture* disabled);
void ScrollbarWidget_SetThumbPicture(Scrollbar* bar, Picture* picture);
void ScrollbarWidget_SetTrackPictures(Scrollbar* bar, Picture* track, Picture* held);
void ScrollbarWidget_SetButtonColors(Scrollbar* bar, const Colour* colours, int count);
void ScrollbarWidget_SetButtonColorsRGB(Scrollbar* bar, const ColourRGB* colours, int count);
void ScrollbarWidget_SetButtonColor(Scrollbar* bar, int index, const Colour* colour);
void ScrollbarWidget_ResizeWithButtons(Scrollbar* bar, int x, int y, int width, int height);
bool ScrollbarWidget_IsAtEnd(Scrollbar* bar);
void ScrollbarWidget_GoToEnd(Scrollbar* bar);
void ScrollbarWidget_DrawThumbForward(Scrollbar* bar, Graphics* paper, int x, int y, int width, int height);
void ScrollbarWidget_DrawThumb(Scrollbar* bar, Graphics* paper, int x, int y, int width, int height);
int ScrollbarWidget_GetTrackSize(Scrollbar* bar);
int ScrollbarWidget_GetThumbSize(Scrollbar* bar);
int ScrollbarWidget_GetThumbPosition(Scrollbar* bar);
void ScrollbarWidget_ClampValue(Scrollbar* bar);
void ScrollbarWidget_SetThumbPosition(Scrollbar* bar, int position);
int ScrollbarWidget_CompareWithThumb(Scrollbar* bar, int x, int y);
void ScrollbarWidget_ButtonPress(BarListener* barPart, int button);
void ScrollbarWidget_ButtonDownTick(BarListener* barPart, int button);
void Slider_Draw(Slider* slider, Graphics* paper);
void Slider_MouseLeave(Slider* slider);
void Slider_MouseMove(Slider* slider, int x, int y);
void Slider_MouseDown(Slider* slider, int x, int y, int);
void Slider_MouseUp(Slider* slider, int, int);
void Slider_MouseDrag(Slider* slider, int x, int y);
void Slider_SetValue(Slider* slider, double value);
List* ListWidget_Delete(List* list, int how);
void ListWidget_RemovedFromManager(List* list, WidgetManager* manager);
void ListWidget_Draw(List* list, Graphics* paper);
void ListWidget_OrderInManagerChanged(List* list);
void ListWidget_SetColor(List* list, int index, const Colour* colour);
void ListWidget_Resize(List* list, int x, int y, int width, int height);
void ListWidget_MouseLeave(List* list);
void ListWidget_MouseMove(List* list, int, int y);
void ListWidget_MouseDown(List* list, int, int, int, int clicks);
void ListWidget_MouseDownForward(Widget* widget, int x, int y, int clicks);
void ListWidget_MouseWheel(List* list, int way);
Text* ListWidget_GetSortKey(List* list, Text* result, int line);
void ListWidget_Sort(List* list, bool ascending);
Text* ListWidget_GetStringAt(List* list, Text* result, int line);
int ListWidget_AddLine(List* list, const Text* text, bool sorted);
void ListWidget_SetLine(List* list, int line, const Text* text);
int ListWidget_GetLineCount(List* list);
int ListWidget_FindLine(List* list, const Text* text);
void ListWidget_SetColorOfText(List* list, const Text* text, const Colour* colour);
void ListWidget_SetLineColor(List* list, int line, const Colour* colour);
void ListWidget_RemoveLine(List* list, int line);
void ListWidget_RemoveAll(List* list);
int ListWidget_GetOptimalWidth(List* list);
int ListWidget_GetOptimalHeight(List* list);
void ListWidget_SetSelected(List* list, int line);
void ListWidget_ScrollPosition(ListListener* listPart, int id, double top);
Edit* EditWidget_Delete(Edit* edit, int how);
void EditWidget_MarkDirty(Edit* edit);
void EditWidget_Update(Edit* edit);
void EditWidget_Draw(Edit* edit, Graphics* paper);
void EditWidget_Resize(Edit* edit, int x, int y, int width, int height);
void EditWidget_GotFocus(Edit* edit);
void EditWidget_LostFocus(Edit* edit);
void EditWidget_KeyChar(Edit* edit, char letter);
void EditWidget_KeyDown(Edit* edit, int key);
void EditWidget_MouseEnter(Edit* edit);
void EditWidget_MouseLeave(Edit* edit);
void EditWidget_MouseDown(Edit* edit, int x, int y, int, int clicks);
void EditWidget_MouseUp(Edit* edit, int x, int y, int, int);
void EditWidget_MouseDrag(Edit* edit, int x, int y);
void EditWidget_ProcessKey(Edit* field, int key, char letter);
void EditWidget_HiliteWord(Edit* edit);
void EditWidget_SetFont(Edit* edit, void* font, void* maybeWidthFont);
void EditWidget_SetText(Edit* edit, const Text* text, bool fromStart);
bool EditWidget_IsPartOfWord(Edit*, char letter);
int EditWidget_GetCharAt(Edit* edit, int x, int);
void EditWidget_FocusCursor(Edit* edit, bool bigJump);
void Checkbox_Draw(Checkbox* box, Graphics* paper);
void Checkbox_MouseDown(Checkbox* box, int, int, int, int);
void Checkbox_SetChecked(Checkbox* box, bool checked, bool tell);
bool Checkbox_IsChecked(Checkbox* box);

ContainerTable MakeContainerTable() {
    ContainerTable table{};
    table.Delete = Ours<WidgetContainer_Delete>;
    table.GetRect = Ours<WidgetContainer_GetRect>;
    table.Intersects = Ours<WidgetContainer_Intersects>;
    table.AddWidget = Ours<WidgetContainer_AddWidget>;
    table.RemoveWidget = Ours<WidgetContainer_RemoveWidget>;
    table.HasWidget = Ours<WidgetContainer_HasWidget>;
    table.ForgetWidget = DoesNothing;
    table.RemoveAll = Ours<WidgetContainer_RemoveAll>;
    table.SetFocus = DoesNothing;
    table.IsBelow = Ours<WidgetContainer_IsBelow>;
    table.MarkAllDirty = Ours<WidgetContainer_MarkAllDirty>;
    table.BringToFront = Ours<WidgetContainer_BringToFront>;
    table.BringToBack = Ours<WidgetContainer_BringToBack>;
    table.PutBehind = Ours<WidgetContainer_PutBehind>;
    table.PutInFront = Ours<WidgetContainer_PutInFront>;
    table.GetAbsolutePosition = Ours<WidgetContainer_GetAbsolutePosition>;
    table.MarkDirtyChild = Ours<WidgetContainer_MarkDirtyChild>;
    table.MarkDirty = Ours<WidgetContainer_MarkDirty>;
    table.MarkDirtyFullChild = Ours<WidgetContainer_MarkDirtyFullChild>;
    table.MarkDirtyFull = Ours<WidgetContainer_MarkDirtyFull>;
    table.AddedToManager = Ours<WidgetContainer_AddedToManager>;
    table.RemovedFromManager = Ours<WidgetContainer_RemovedFromManager>;
    table.Update = Ours<WidgetContainer_Update>;
    table.UpdateAll = Ours<WidgetContainer_UpdateAll>;
    table.UpdateF = DoesNothing;
    table.UpdateAllF = Ours<WidgetContainer_UpdateAllF>;
    table.Draw = DoesNothing;
    table.DrawAll = Ours<WidgetContainer_DrawAll>;
    table.SystemColoursChangedAll = Ours<WidgetContainer_SystemColoursChangedAll>;
    table.SystemColoursChanged = DoesNothing;
    return table;
}

ContainerTable MakeWidgetManagerTable() {
    ContainerTable table = kContainerTable.Ours();
    table.Delete = Ours<WidgetManager_Delete>;
    table.ForgetWidget = Ours<WidgetManager_ForgetWidget>;
    table.SetFocus = Ours<WidgetManager_SetFocus>;
    return table;
}

WidgetTable MakeWidgetTable() {
    WidgetTable table{kContainerTable.Ours()};
    table.Delete = Ours<Slider_Delete>;
    table.Update = Ours<Widget_Update>;
    table.OrderInManagerChanged = DoesNothing;
    table.SetVisible = Ours<Widget_SetVisible>;
    table.SetColors = Ours<Widget_SetColors>;
    table.SetColorsRGB = Ours<Widget_SetColorsRGB>;
    table.SetColor = Ours<Widget_SetColor>;
    table.GetColor = Ours<Widget_GetColor>;
    table.GetColorOr = Ours<Widget_GetColorOr>;
    table.SetDisabled = Ours<Widget_SetDisabled>;
    table.ShowFinger = Ours<Widget_ShowFinger>;
    table.ResizeTo = Ours<Widget_ResizeTo>;
    table.Resize = Ours<Widget_Resize>;
    table.Move = Ours<Widget_Move>;
    table.WantsFocus = Ours<Widget_WantsFocus>;
    table.DrawOverlayWithPriority = Ours<Widget_DrawOverlayWithPriority>;
    table.DrawOverlay = DoesNothing;
    table.GotFocus = Ours<Widget_GotFocus>;
    table.LostFocus = Ours<Widget_LostFocus>;
    table.KeyChar = DoesNothing;
    table.KeyDown = Ours<Widget_KeyDown>;
    table.KeyUp = DoesNothing;
    table.MouseEnter = DoesNothing;
    table.MouseLeave = DoesNothing;
    table.MouseMove = DoesNothing;
    table.MouseDownButton = DoesNothing;
    table.MouseDownCounted = Ours<Widget_MouseDownCounted>;
    table.MouseUpButton = DoesNothing;
    table.MouseUpCounted = Ours<Widget_MouseUpCounted>;
    table.MouseUp = DoesNothing;
    table.MouseDrag = DoesNothing;
    table.MouseWheel = DoesNothing;
    table.IsPointVisible = SaysYes;
    table.WriteCenteredLineShadow = Ours<Widget_WriteCenteredLineShadow>;
    table.WriteCenteredLine = Ours<Widget_WriteCenteredLine>;
    table.WriteString = Ours<Widget_WriteString>;
    table.WriteWordWrapped = Ours<Widget_WriteWordWrapped>;
    table.GetWordWrappedHeight = Ours<Widget_GetWordWrappedHeight>;
    table.GetDigitCount = Ours<Widget_GetDigitCount>;
    table.WriteNumberFromStrip = Ours<Widget_WriteNumberFromStrip>;
    table.Contains = Ours<Widget_Contains>;
    table.GetInsetRect = Ours<Widget_GetInsetRect>;
    return table;
}

ButtonListenerTable MakeButtonListenerTable() {
    ButtonListenerTable table{};
    table.PressCounted = Ours<ButtonListener_ButtonPressTwice>;
    table.Press = DoesNothing;
    table.Depress = DoesNothing;
    table.DownTick = DoesNothing;
    table.MouseEnter = DoesNothing;
    table.MouseLeave = DoesNothing;
    table.MouseMove = DoesNothing;
    return table;
}

ScrollListenerTable MakeScrollListenerTable() {
    ScrollListenerTable table{};
    table.ScrollPosition = DoesNothing;
    return table;
}

DialogTable MakeDialogTable() {
    DialogTable table{kWidgetTable.Ours()};
    table.Delete = Ours<Dialog_Delete>;
    table.AddedToManager = Ours<Dialog_AddedToManager>;
    table.RemovedFromManager = Ours<Dialog_RemovedFromManager>;
    table.Update = Ours<Dialog_Update>;
    table.Draw = Ours<Dialog_Draw>;
    table.OrderInManagerChanged = Ours<Dialog_OrderInManagerChanged>;
    table.SetColor = Ours<Dialog_SetColor>;
    table.Resize = Ours<Dialog_Resize>;
    table.MouseDownButton = Ours<Dialog_MouseDown>;
    table.MouseDownCounted = Ours<Widget_MouseDownDefault>;
    table.MouseUpButton = Ours<Dialog_MouseUp>;
    table.MouseUpCounted = Ours<Widget_MouseUpDefault>;
    table.MouseUp = Ours<Widget_MouseMoveDefault>;
    table.MouseDrag = Ours<Dialog_MouseDrag>;
    table.SetButtonFont = Ours<Dialog_SetButtonFont>;
    table.SetHeaderFont = Ours<Dialog_SetHeaderFont>;
    table.SetLinesFont = Ours<Dialog_SetLinesFont>;
    table.GetPreferredHeight = Ours<Dialog_GetPreferredHeight>;
    table.IsModal = Ours<Dialog_IsModal>;
    table.WaitForResult = Ours<Dialog_WaitForResult>;
    return table;
}

ButtonListenerTable MakeDialogButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<Dialog_ButtonPress>;
    table.Depress = Ours<Dialog_ButtonDepress>;
    return table;
}

ButtonTable MakeButtonTable() {
    ButtonTable table{kWidgetTable.Ours()};
    table.Delete = Ours<ButtonWidget_Delete>;
    table.Update = Ours<ButtonWidget_Update>;
    table.Draw = Ours<ButtonWidget_Draw>;
    table.SetDisabled = Ours<ButtonWidget_SetDisabled>;
    table.MouseEnter = Ours<ButtonWidget_MouseEnter>;
    table.MouseLeave = Ours<ButtonWidget_MouseLeave>;
    table.MouseMove = Ours<ButtonWidget_MouseMove>;
    table.MouseDownButton = Ours<ButtonWidget_MouseDown>;
    table.MouseDownCounted = Ours<Widget_MouseDownDefault>;
    table.MouseUpButton = Ours<ButtonWidget_MouseUp>;
    table.MouseUpCounted = Ours<Widget_MouseUpDefault>;
    table.MouseUp = Ours<Widget_MouseMoveDefault>;
    table.DrawButtonImage = Ours<ButtonWidget_DrawButtonImage>;
    table.SetFont = Ours<ButtonWidget_SetFont>;
    table.IsButtonDown = Ours<ButtonWidget_IsButtonDown>;
    return table;
}

ButtonTable MakeDialogButtonTable() {
    ButtonTable table = kButtonTable.Ours();
    table.Delete = Ours<DialogButton_DeleteBase>;
    table.Draw = Ours<DialogButton_Draw>;
    return table;
}

ButtonTable MakeHyperlinkTable() {
    ButtonTable table = kButtonTable.Ours();
    table.Draw = Ours<HyperlinkWidget_Draw>;
    table.MouseEnter = Ours<HyperlinkWidget_MouseEnter>;
    table.MouseLeave = Ours<HyperlinkWidget_MouseLeave>;
    return table;
}

ButtonTable MakeScrollbuttonTable() {
    ButtonTable table = kButtonTable.Ours();
    table.Delete = Ours<ScrollbuttonWidget_Delete>;
    table.Draw = Ours<ScrollbuttonWidget_Draw>;
    return table;
}

ScrollbarTable MakeScrollbarTable() {
    ScrollbarTable table{kWidgetTable.Ours()};
    table.Delete = Ours<ScrollbarWidget_Delete>;
    table.RemoveAll = Ours<ScrollbarWidget_RemoveAllWidgets>;
    table.Update = Ours<ScrollbarWidget_Update>;
    table.Draw = Ours<ScrollbarWidget_Draw>;
    table.MouseDownButton = Ours<ScrollbarWidget_MouseDown>;
    table.MouseDownCounted = Ours<Widget_MouseDownDefault>;
    table.MouseUpButton = Ours<ScrollbarWidget_MouseUp>;
    table.MouseUp = Ours<Widget_MouseMoveDefault>;
    table.MouseDrag = Ours<ScrollbarWidget_MouseDrag>;
    table.SetInvisIfNoScroll = Ours<ScrollbarWidget_SetInvisIfNoScroll>;
    table.SetMaxValue = Ours<ScrollbarWidget_SetMaxValue>;
    table.SetPageSize = Ours<ScrollbarWidget_SetPageSize>;
    table.SetValue = Ours<ScrollbarWidget_SetValue>;
    table.SetHorizontal = Ours<ScrollbarWidget_SetHorizontal>;
    table.SetButtonPictures = Ours<ScrollbarWidget_SetButtonPictures>;
    table.SetThumbPicture = Ours<ScrollbarWidget_SetThumbPicture>;
    table.SetTrackPictures = Ours<ScrollbarWidget_SetTrackPictures>;
    table.SetButtonColors = Ours<ScrollbarWidget_SetButtonColors>;
    table.SetButtonColorsRGB = Ours<ScrollbarWidget_SetButtonColorsRGB>;
    table.SetButtonColor = Ours<ScrollbarWidget_SetButtonColor>;
    table.ResizeWithButtons = Ours<ScrollbarWidget_ResizeWithButtons>;
    table.IsAtEnd = Ours<ScrollbarWidget_IsAtEnd>;
    table.GoToEnd = Ours<ScrollbarWidget_GoToEnd>;
    table.DrawThumbForward = Ours<ScrollbarWidget_DrawThumbForward>;
    table.DrawThumb = Ours<ScrollbarWidget_DrawThumb>;
    table.GetTrackSize = Ours<ScrollbarWidget_GetTrackSize>;
    table.GetThumbSize = Ours<ScrollbarWidget_GetThumbSize>;
    table.GetThumbPosition = Ours<ScrollbarWidget_GetThumbPosition>;
    table.ClampValue = Ours<ScrollbarWidget_ClampValue>;
    table.SetThumbPosition = Ours<ScrollbarWidget_SetThumbPosition>;
    table.CompareWithThumb = Ours<ScrollbarWidget_CompareWithThumb>;
    return table;
}

ButtonListenerTable MakeScrollbarButtonsTable() {
    ButtonListenerTable table = kButtonListenerTable.Ours();
    table.Press = Ours<ScrollbarWidget_ButtonPress>;
    table.DownTick = Ours<ScrollbarWidget_ButtonDownTick>;
    return table;
}

SliderTable MakeSliderTable() {
    SliderTable table{kWidgetTable.Ours()};
    table.Draw = Ours<Slider_Draw>;
    table.MouseLeave = Ours<Slider_MouseLeave>;
    table.MouseMove = Ours<Slider_MouseMove>;
    table.MouseDownCounted = Ours<Slider_MouseDown>;
    table.MouseUp = Ours<Slider_MouseUp>;
    table.MouseDrag = Ours<Slider_MouseDrag>;
    table.SetValue = Ours<Slider_SetValue>;
    table.HasTransparencies = SaysYes;
    return table;
}

ListTable MakeListTable() {
    ListTable table{kWidgetTable.Ours()};
    table.Delete = Ours<ListWidget_Delete>;
    table.RemovedFromManager = Ours<ListWidget_RemovedFromManager>;
    table.Draw = Ours<ListWidget_Draw>;
    table.OrderInManagerChanged = Ours<ListWidget_OrderInManagerChanged>;
    table.SetColor = Ours<ListWidget_SetColor>;
    table.Resize = Ours<ListWidget_Resize>;
    table.MouseLeave = Ours<ListWidget_MouseLeave>;
    table.MouseMove = Ours<ListWidget_MouseMove>;
    table.MouseDownButton = Ours<ListWidget_MouseDown>;
    table.MouseDownCounted = Ours<ListWidget_MouseDownForward>;
    table.MouseWheel = Ours<ListWidget_MouseWheel>;
    table.GetSortKey = Ours<ListWidget_GetSortKey>;
    table.Sort = Ours<ListWidget_Sort>;
    table.GetStringAt = Ours<ListWidget_GetStringAt>;
    table.AddLine = Ours<ListWidget_AddLine>;
    table.SetLine = Ours<ListWidget_SetLine>;
    table.GetLineCount = Ours<ListWidget_GetLineCount>;
    table.FindLine = Ours<ListWidget_FindLine>;
    table.SetColorOfText = Ours<ListWidget_SetColorOfText>;
    table.SetLineColor = Ours<ListWidget_SetLineColor>;
    table.RemoveLine = Ours<ListWidget_RemoveLine>;
    table.RemoveAll = Ours<ListWidget_RemoveAll>;
    table.GetOptimalWidth = Ours<ListWidget_GetOptimalWidth>;
    table.GetOptimalHeight = Ours<ListWidget_GetOptimalHeight>;
    table.SetSelected = Ours<ListWidget_SetSelected>;
    return table;
}

ScrollListenerTable MakeListScrollTable() {
    ScrollListenerTable table = kScrollListenerTable.Ours();
    table.ScrollPosition = Ours<ListWidget_ScrollPosition>;
    return table;
}

EditTable MakeEditTable() {
    EditTable table{kWidgetTable.Ours()};
    table.Delete = Ours<EditWidget_Delete>;
    table.MarkDirty = Ours<EditWidget_MarkDirty>;
    table.Update = Ours<EditWidget_Update>;
    table.Draw = Ours<EditWidget_Draw>;
    table.Resize = Ours<EditWidget_Resize>;
    table.WantsFocus = SaysYes;
    table.GotFocus = Ours<EditWidget_GotFocus>;
    table.LostFocus = Ours<EditWidget_LostFocus>;
    table.KeyChar = Ours<EditWidget_KeyChar>;
    table.KeyDown = Ours<EditWidget_KeyDown>;
    table.MouseEnter = Ours<EditWidget_MouseEnter>;
    table.MouseLeave = Ours<EditWidget_MouseLeave>;
    table.MouseDownButton = Ours<EditWidget_MouseDown>;
    table.MouseDownCounted = Ours<Widget_MouseDownDefault>;
    table.MouseUpButton = Ours<EditWidget_MouseUp>;
    table.MouseUpCounted = Ours<Widget_MouseUpDefault>;
    table.MouseUp = Ours<Widget_MouseMoveDefault>;
    table.MouseDrag = Ours<EditWidget_MouseDrag>;
    table.ProcessKey = Ours<EditWidget_ProcessKey>;
    table.HiliteWord = Ours<EditWidget_HiliteWord>;
    table.SetFont = Ours<EditWidget_SetFont>;
    table.SetText = Ours<EditWidget_SetText>;
    table.IsPartOfWord = Ours<EditWidget_IsPartOfWord>;
    table.GetCharAt = Ours<EditWidget_GetCharAt>;
    table.FocusCursor = Ours<EditWidget_FocusCursor>;
    return table;
}

CheckboxTable MakeCheckboxTable() {
    CheckboxTable table{kWidgetTable.Ours()};
    table.Draw = Ours<Checkbox_Draw>;
    table.MouseDownButton = Ours<Checkbox_MouseDown>;
    table.MouseDownCounted = Ours<ListWidget_MouseDownForward>;
    table.SetChecked = Ours<Checkbox_SetChecked>;
    table.IsChecked = Ours<Checkbox_IsChecked>;
    return table;
}

void FillWidgetTables() {
    kContainerTable.Fill();
    kWidgetManagerTable.Fill();
    kWidgetTable.Fill();
    kButtonListenerTable.Fill();
    kScrollListenerTable.Fill();
    kDialogTable.Fill();
    kDialogButtonsTable.Fill();
    kButtonTable.Fill();
    kDialogButtonTable.Fill();
    kHyperlinkTable.Fill();
    kScrollbuttonTable.Fill();
    kScrollbarTable.Fill();
    kScrollbarButtonsTable.Fill();
    kSliderTable.Fill();
    kListTable.Fill();
    kListScrollTable.Fill();
    kEditTable.Fill();
    kCheckboxTable.Fill();
}
}  // namespace pvzre
