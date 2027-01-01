// A list of texts, or one column of a table of them (re/framework_input.md). Adding, removing and sorting lines: widget_lines.cpp.
#include "framework/widgets/widget_rows.h"
#include "game/object_calls.h"

namespace pvzre {
struct ListListener;  // the part of the list its bar tells what happens

void ListWidget_SetHovered(List* list, int line, bool tells);

namespace {
constexpr int kNone = -1, kEdge = 4;
namespace tells_list { constexpr int Clicked = 0, Closed = 4, Hovered = 8; }
int LineHeight(const List& list) { return list.lineHeight != kNone ? list.lineHeight : FontSays(list.font, font_slot::Height); }
template <class Act> void ForColumns(List* list, Act act) {  // from the first one on
    while (list->before) list = list->before;
    for (; list; list = list->next) act(list);
}
}  // namespace

void ListWidget_RemovedFromManager(List* list, WidgetManager* manager) {
    WidgetContainer_RemovedFromManager(list, manager);
    if (list->listener) CallVirtual<void>(list->listener, tells_list::Closed, list->id);
}
REPLACE_VOID(0x553FA0, 4, ListWidget_RemovedFromManager, ecx, s0)

void ListWidget_Resize(List* list, int x, int y, int width, int height) {
    Widget_Resize(list, x, y, width, height);
    const int line = LineHeight(*list);
    const double seen = list->place.height > line + 2 * kEdge ? (list->place.height - 2.0 * kEdge) / line : 1.0;
    list->linesSeen = seen;
    if (list->bar) CallVirtual<void>(list->bar, slot::BarSetPage, seen);
}
REPLACE_VOID(0x554750, 16, ListWidget_Resize, ecx, s0, s1, s2, s3)

int ListWidget_GetLineCount(List* list) { return list->lines.Count(); }
REPLACE(0x554C40, 0, ListWidget_GetLineCount, ecx)

int ListWidget_FindLine(List* list, const Text* text) {
    for (int i = 0; i < list->lines.Count(); ++i) if (std::strcmp(LettersOf(list->lines.first[i]), LettersOf(*text)) == 0) return i;
    return kNone;
}
REPLACE(0x554C60, 4, ListWidget_FindLine, ecx, s0)

void ListWidget_SetColorOfText(List* list, const Text* text, const Colour* colour) {
    const int line = CallVirtual<int>(list, slot::ListFind, text);
    CallVirtual<void>(list, slot::ListSetLineColour, line, colour);
}
REPLACE_VOID(0x554CD0, 8, ListWidget_SetColorOfText, ecx, s0, s1)

void ListWidget_SetColor(List* list, int index, const Colour* colour) { Widget_SetColor(list, index, colour); }
REPLACE_VOID(0x554D10, 8, ListWidget_SetColor, ecx, s0, s1)

void ListWidget_SetLineColor(List* list, int line, const Colour* colour) {
    if (line < 0 || line >= list->lines.Count()) return;
    ForColumns(list, [=](List* column) {
        column->lineColours.first[line] = *colour;
        Tell(column, slot::Mark);
    });
}
REPLACE_VOID(0x554D30, 8, ListWidget_SetLineColor, ecx, s0, s1)

int ListWidget_GetOptimalWidth(List* list) {
    int widest = 0;
    for (int i = 0; i < list->lines.Count(); ++i) {
        const auto width = [=] { return TextWidth(list->font, &list->lines.first[i]); };
        if (widest <= width()) widest = width();  // asked twice, as there
    }
    return widest + 4 * kEdge;
}
REPLACE(0x555080, 0, ListWidget_GetOptimalWidth, ecx)

int ListWidget_GetOptimalHeight(List* list) {
    const int height = LineHeight(*list);
    return height * list->lines.Count() + 2 * kEdge;
}
REPLACE(0x555140, 0, ListWidget_GetOptimalHeight, ecx)

void ListWidget_OrderInManagerChanged(List* list) {
    constexpr int kProgramManager = 0x320;
    const auto place = [=](Widget* widget) { CallVirtual<void>(*reinterpret_cast<WidgetManager**>(reinterpret_cast<char*>(g_program) + kProgramManager), slot::PutInFront, widget, list); };
    if (list->next) place(list->next);
    if (list->bar) place(list->bar);
}
REPLACE_VOID(0x5551A0, 0, ListWidget_OrderInManagerChanged, ecx)

void ListWidget_Draw(List* list, Graphics* paper) {
    const Colour* colours = list->colours.first;
    const int width = list->place.width, height = list->place.height;
    Graphics_SetColor(paper, &colours[0]);
    Graphics_FillRect(paper, 0, 0, width, height);
    PaperCopy texts(paper);
    Graphics_ClipRect(&texts, kEdge, kEdge, width - 2 * kEdge, height - 2 * kEdge);
    PaperCopy bars(paper);  // behind a line, over the whole width
    Graphics_ClipRect(&bars, 0, kEdge, width, height - 2 * kEdge);
    Graphics_SetFont(&texts, list->font);
    const int first = static_cast<int>(list->top), full = first + static_cast<int>(list->linesSeen) + 1, count = list->lines.Count();
    const int last = count - 1 < full ? count - 1 : full;
    const int line = LineHeight(*list), down = list->lineHeight != kNone ? (line - FontSays(list->font, font_slot::Height)) / 2 : 0;
    for (int i = first; i <= last; ++i) {
        const int y = static_cast<int>((i - list->top) * line) + kEdge;
        if (i == list->selected || (i == list->hovered && list->fillsHovered)) {
            Graphics_SetColor(&bars, &colours[4]);
            Graphics_FillRect(&bars, 0, y, width, line);
        }
        const bool special = i == list->selected && list->colours.Count() > 5;
        Graphics_SetColor(&texts, i == list->hovered ? &colours[3] : special ? &colours[5] : &list->lineColours.first[i]);
        const Text* text = &list->lines.first[i];
        const int x = list->align == 0 ? kEdge : list->align == 1 ? (width - TextWidth(list->font, text)) / 2 : width - TextWidth(list->font, text) - kEdge;
        Graphics_DrawString(&texts, text, x, FontSays(list->font, font_slot::Ascent) + y + down);
    }
    if (list->framed) {
        Graphics_SetColor(paper, &colours[1]);
        Graphics_DrawRect(paper, 0, 0, width - 1, height - 1);
    }
}
REPLACE_VOID(0x555230, 4, ListWidget_Draw, ecx, s0)

// All columns go along. The double comes in two halves on the stack.
void ListWidget_ScrollPosition(ListListener* listPart, int id, int lowWord, int highWord) {
    List* list = reinterpret_cast<List*>(reinterpret_cast<char*>(listPart) - offsetof(List, scrollListener));
    if (list->next) CallVirtual<void>(&list->next->scrollListener, kListenerFirst, id, lowWord, highWord);
    const int words[] = {lowWord, highWord};
    std::memcpy(&list->top, words, sizeof words);
    Tell(list, slot::Mark);
}
REPLACE_VOID(0x555780, 12, ListWidget_ScrollPosition, ecx, s0, s1, s2)

void ListWidget_SetHovered(List* list, int line, bool tells) {
    const int before = list->hovered;
    list->hovered = line;
    if (before != line && tells && list->listener) CallVirtual<void>(list->listener, tells_list::Hovered, list->id, before, line);
}
REPLACE_VOID(0x5557E0, 8, ListWidget_SetHovered, ecx, s0, s1)

void ListWidget_MouseMove(List* list, int, int y) {
    const int height = LineHeight(*list);
    int line = static_cast<int>(static_cast<double>(y - kEdge) / height + list->top);
    if (line < 0 || line >= list->lines.Count()) line = kNone;
    if (line == list->hovered) return;
    ForColumns(list, [=](List* column) {
        ListWidget_SetHovered(column, line, true);
        Tell(column, slot::Mark);
    });
    SetPointer(list, list->hovered != kNone && list->handOnLines ? Pointer::Hand : Pointer::Arrow);
}
REPLACE_VOID(0x555860, 8, ListWidget_MouseMove, ecx, s0, s1)

void ListWidget_MouseDown(List* list, int, int, int, int clicks) {
    if (list->hovered != kNone && list->listener) CallVirtual<void>(list->listener, tells_list::Clicked, list->id, list->hovered, clicks);
}
REPLACE_VOID(0x555990, 16, ListWidget_MouseDown, ecx, s0, s1, s2, s3)

void ListWidget_MouseLeave(List* list) {
    ForColumns(list, [](List* column) {
        ListWidget_SetHovered(column, kNone, true);
        Tell(column, slot::Mark);
    });
    SetPointer(list, Pointer::Arrow);
}
REPLACE_VOID(0x5559F0, 0, ListWidget_MouseLeave, ecx)

void ListWidget_SetSelected(List* list, int line) {
    ForColumns(list, [=](List* column) {
        column->selected = line;
        Tell(column, slot::Mark);
    });
}
REPLACE_VOID(0x555A60, 4, ListWidget_SetSelected, ecx, s0)

void ListWidget_MouseWheel(List* list, int way) {
    constexpr int kLines = 5;
    if (!list->bar || way == 0) return;
    CallVirtual<void>(list->bar, slot::BarSetValue, way > 0 ? list->bar->value - kLines : list->bar->value + kLines);
}
REPLACE_VOID(0x555AC0, 4, ListWidget_MouseWheel, ecx, s0)
}  // namespace pvzre
