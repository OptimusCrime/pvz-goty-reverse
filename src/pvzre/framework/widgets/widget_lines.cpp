// The lines of a list: added, changed, taken out, sorted. Lists beside each other are the columns of one table and always change together (re/framework_input.md).
#include "framework/library.h"
#include "framework/widgets/widget_rows.h"

namespace pvzre {
struct TextPlace { void* owner; Text* text; };  // a place in a row of texts
ORIGINAL(0x529630, void, Lines_AddLast, (Row<Text>* lines, const Text* text), STACK(1) REG(ebx, 0))
ORIGINAL(0x529730, TextPlace*, Lines_Insert, (Row<Text>* lines, TextPlace* result, void* owner, Text* at, const Text* text), STACK(4) STACK(3) STACK(2) STACK(1) REG(eax, 0))
ORIGINAL(0x529580, void, Lines_Destruct, (Row<Text>* lines), REG(esi, 0))
THIS_AND(0x55E0E0, void, Lines_Assign, (Row<Text>* lines, const Row<Text>* from), STACK(1))
THIS_AND(0x55D850, void, LineColours_Assign, (Row<Colour>* colours, const Row<Colour>* from), STACK(1))

namespace {
constexpr int kNone = -1, kTextColour = 2;
constexpr int kBarSetMost = 0x11C, kSortKey = 0x118;
const char* const g_noText = reinterpret_cast<const char*>(0x6EDF14);  // what the other columns get for a new line
const char* const g_fillLetter = reinterpret_cast<const char*>(0x6FBF48);  // in front of short sort keys
template <class Act> void ForColumns(List* list, Act act) {  // from the first one on
    while (list->before) list = list->before;
    for (; list; list = list->next) act(list);
}
void TellBar(List* list) {
    if (list->bar) CallVirtual<void>(list->bar, kBarSetMost, static_cast<double>(list->lines.Count()));
}
void InsertText(Row<Text>& lines, int line, const Text* text) {
    TextPlace done;
    Lines_Insert(&lines, &done, lines.owner, lines.first + line, text);
}
struct EmptyLine : OwnText { EmptyLine() { Label_FromLetters(this, g_noText); } };
int Compare(const Text& a, const Text& b) {
    const int order = std::memcmp(LettersOf(a), LettersOf(b), std::min(a.size, b.size));
    return order ? order : a.size < b.size ? -1 : a.size > b.size;
}
}  // namespace

Text* ListWidget_GetStringAt(List* list, Text* result, int line) { return Label_Copy(result, &list->lines.first[line]); }
REPLACE(0x554710, 8, ListWidget_GetStringAt, ecx, s0, s1)

void ListWidget_SetLine(List* list, int line, const Text* text) {
    Label_Assign(&list->lines.first[line], text);
    Tell(list, slot::Mark);
}
REPLACE_VOID(0x554C00, 8, ListWidget_SetLine, ecx, s0, s1)

int ListWidget_AddLine(List* list, const Text* text, bool sorted) {
    int line = kNone;
    if (sorted)
        for (int i = 0; i < list->lines.Count(); ++i)
            if (std::strcmp(LettersOf(*text), LettersOf(list->lines.first[i])) < 0) {
                line = i;
                break;
            }
    if (line != kNone) {
        ForColumns(list, [=](List* column) {
            if (column == list) InsertText(column->lines, line, text);
            else InsertText(column->lines, line, &static_cast<const Text&>(EmptyLine()));
            Row_Insert(column->lineColours, line, list->colours.first[kTextColour]);
            Tell(column, slot::Mark);
        });
    } else {
        line = list->lines.Count();
        ForColumns(list, [=](List* column) {
            if (column == list) Lines_AddLast(&column->lines, text);
            else Lines_AddLast(&column->lines, &static_cast<const Text&>(EmptyLine()));
            Row_Insert(column->lineColours, column->lineColours.Count(), list->colours.first[kTextColour]);
            Tell(column, slot::Mark);
        });
    }
    TellBar(list);
    return line;
}
REPLACE(0x554820, 8, ListWidget_AddLine, ecx, s0, s1)

void ListWidget_RemoveLine(List* list, int line) {
    if (line != kNone)
        ForColumns(list, [=](List* column) {
            Row<Text>& lines = column->lines;
            for (Text* text = lines.first + line; text + 1 != lines.behind; ++text) Label_Assign(text, text + 1);
            Label_Free(lines.behind - 1);
            --lines.behind;
            Row_Erase(column->lineColours, line);
            Tell(column, slot::Mark);
        });
    TellBar(list);
}
REPLACE_VOID(0x554DD0, 4, ListWidget_RemoveLine, ecx, s0)

void ListWidget_RemoveAll(List* list) {
    ForColumns(list, [](List* column) {
        for (Text* text = column->lines.first; text != column->lines.behind; ++text) Label_Free(text);
        column->lines.behind = column->lines.first;
        column->lineColours.behind = column->lineColours.first;
        column->selected = column->hovered = kNone;
        Tell(column, slot::Mark);
    });
    TellBar(list);
}
REPLACE_VOID(0x554F40, 0, ListWidget_RemoveAll, ecx)

// What a line is sorted by: its text, filled up in front, and the keys of the columns behind, or those first.
Text* ListWidget_GetSortKey(List* list, Text* result, int line) {
    OwnText key(&list->lines.first[line]);
    while (key.size < static_cast<std::uint32_t>(list->keyLength)) {
        OwnText longer;
        Label_JoinLetters(&longer, g_fillLetter, &key);
        Label_Assign(&key, &longer);
    }
    if (!list->sortsBackwards && !list->next) return Label_Copy(result, &key);
    OwnText others;
    CallVirtual<Text*>(list->next, kSortKey, static_cast<Text*>(&others), line);
    return list->sortsBackwards ? Label_Join(result, &others, &key) : Label_Join(result, &key, &others);
}
REPLACE(0x553FF0, 8, ListWidget_GetSortKey, ecx, s0, s1)

// Takes away one text or a whole array of them, whose number stands in front of it.
void* ListWidget_SortCleanUp(Text* text, int how) {
    constexpr int kWithMemory = 1, kArray = 2;
    if (how & kArray) {
        int* block = reinterpret_cast<int*>(text) - 1;
        for (int i = *block; i-- > 0;) Label_Free(&text[i]);
        if (how & kWithMemory) Library_DeleteArray(block);
        return block;
    }
    Label_Free(text);
    if (how & kWithMemory) Library_Delete(text);
    return text;
}
REPLACE(0x5546A0, 4, ListWidget_SortCleanUp, ecx, s0)

void ListWidget_Sort(List* list, bool ascending) {
    const int count = list->lines.Count();
    int* order = static_cast<int*>(Library_NewArray(count * sizeof(int)));
    int* block = static_cast<int*>(Library_NewArray(sizeof(int) + count * sizeof(Text)));
    *block = count;
    Text* keys = reinterpret_cast<Text*>(block + 1);
    for (int i = 0; i < count; ++i) MakeEmpty(keys[i]);
    for (int i = 0; i < count; ++i) {
        order[i] = i;
        OwnText key;
        CallVirtual<Text*>(list, kSortKey, static_cast<Text*>(&key), i);
        Label_Assign(&keys[i], &key);
    }
    for (int round = 1; round < count; ++round)
        for (int i = 0; i < count - round; ++i) {
            const int earlier = Compare(keys[i], keys[i + 1]);
            if (ascending ? earlier <= 0 : earlier >= 0) continue;
            std::swap(order[i], order[i + 1]);
            OwnText kept(&keys[i]);
            Label_Assign(&keys[i], &keys[i + 1]);
            Label_Assign(&keys[i + 1], &kept);
        }
    ForColumns(list, [=](List* column) {
        Row<Text> lines;
        Row<Colour> colours;
        Row_Construct(lines);
        Row_Construct(colours);
        for (int i = 0; i < count; ++i) {
            Lines_AddLast(&lines, &column->lines.first[order[i]]);
            Row_Insert(colours, colours.Count(), column->lineColours.first[order[i]]);
        }
        Lines_Assign(&column->lines, &lines);
        LineColours_Assign(&column->lineColours, &colours);
        Tell(column, slot::Mark);
        Row_Destruct(colours);
        Lines_Destruct(&lines);
    });
    Library_DeleteArray(order);
    ListWidget_SortCleanUp(keys, 3);
}
REPLACE_VOID(0x554270, 4, ListWidget_Sort, ecx, s0)
}  // namespace pvzre
