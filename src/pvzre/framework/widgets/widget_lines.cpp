// The lines of a list: added, changed, taken out, sorted. Lists beside each other are the columns of one table and always change together (re/framework_input.md).
#include "framework/tables/widget_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/library.h"
#include "framework/widgets/widget_rows.h"

namespace pvzre {
struct TextPlace { void* owner; Text* text; };  // a place in a row of texts
inline void Lines_AddLast(Row<Text>* lines, const Text* text) { return Same<void>(containers::StringVector_AddLast, lines, text); }
inline TextPlace* Lines_Insert(Row<Text>* lines, TextPlace* result, void* owner, Text* at, const Text* text) { return reinterpret_cast<TextPlace*>(pvzre::containers::StringVector_InsertOne(reinterpret_cast<containers::StringVector*>(lines), reinterpret_cast<containers::StringVectorPlace*>(result), containers::PlaceAt<containers::StringVectorPlace>(owner, at), reinterpret_cast<const containers::String*>(text))); }
inline void Lines_Destruct(Row<Text>* lines) { return Same<void>(containers::StringVector_Destruct, lines); }
inline void Lines_Assign(Row<Text>* lines, const Row<Text>* from) { return Same<void>(containers::StringVector_Assign, lines, from); }
inline void LineColours_Assign(Row<Colour>* colours, const Row<Colour>* from) { return Same<void>(containers::ColourVector_Assign, colours, from); }

namespace {
constexpr int kNone = -1, kTextColour = 2;
constexpr GameTextAt g_noText{0x6EDF14};  // what the other columns get for a new line
constexpr GameTextAt g_fillLetter{0x6FBF48};  // in front of short sort keys
template <class Act> void ForColumns(List* list, Act act) {  // from the first one on
    while (list->before) list = list->before;
    for (; list; list = list->next) act(list);
}
void TellBar(List* list) {
    if (list->bar) CallVirtual(list->bar, &ScrollbarTable::SetMaxValue, static_cast<Real>(list->lines.Count()));
}
void InsertText(Row<Text>& lines, int line, const Text* text) {
    TextPlace done;
    Lines_Insert(&lines, &done, lines.owner, lines.first + line, text);
}
struct EmptyLine : OwnText { EmptyLine() { String_FromC(this, g_noText); } };
int Compare(const Text& a, const Text& b) {
    const int order = std::memcmp(LettersOf(a), LettersOf(b), std::min(a.size, b.size));
    return order ? order : a.size < b.size ? -1 : a.size > b.size;
}
}  // namespace

Text* ListWidget_GetStringAt(List* list, Text* result, int line) { return String_Copy(result, &list->lines.first[line]); }
REPLACE(0x554710, 8, ListWidget_GetStringAt, ecx, s0, s1)

void ListWidget_SetLine(List* list, int line, const Text* text) {
    String_AssignString(&list->lines.first[line], text);
    Tell(list, &ContainerTable::MarkDirty);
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
            Tell(column, &ContainerTable::MarkDirty);
        });
    } else {
        line = list->lines.Count();
        ForColumns(list, [=](List* column) {
            if (column == list) Lines_AddLast(&column->lines, text);
            else Lines_AddLast(&column->lines, &static_cast<const Text&>(EmptyLine()));
            Row_Insert(column->lineColours, column->lineColours.Count(), list->colours.first[kTextColour]);
            Tell(column, &ContainerTable::MarkDirty);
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
            for (Text* text = lines.first + line; text + 1 != lines.behind; ++text) String_AssignString(text, text + 1);
            String_Free(lines.behind - 1);
            --lines.behind;
            Row_Erase(column->lineColours, line);
            Tell(column, &ContainerTable::MarkDirty);
        });
    TellBar(list);
}
REPLACE_VOID(0x554DD0, 4, ListWidget_RemoveLine, ecx, s0)

void ListWidget_RemoveAll(List* list) {
    ForColumns(list, [](List* column) {
        for (Text* text = column->lines.first; text != column->lines.behind; ++text) String_Free(text);
        column->lines.behind = column->lines.first;
        column->lineColours.behind = column->lineColours.first;
        column->selected = column->hovered = kNone;
        Tell(column, &ContainerTable::MarkDirty);
    });
    TellBar(list);
}
REPLACE_VOID(0x554F40, 0, ListWidget_RemoveAll, ecx)

// What a line is sorted by: its text, filled up in front, and the keys of the columns behind, or those first.
Text* ListWidget_GetSortKey(List* list, Text* result, int line) {
    OwnText key(&list->lines.first[line]);
    while (key.size < static_cast<std::uint32_t>(list->keyLength)) {
        OwnText longer;
        String_ConcatLetters(&longer, g_fillLetter, &key);
        String_AssignString(&key, &longer);
    }
    if (!list->sortsBackwards && !list->next) return String_Copy(result, &key);
    OwnText others;
    CallVirtual(list->next, &ListTable::GetSortKey, &others, line);
    return list->sortsBackwards ? String_ConcatText(result, &others, &key) : String_ConcatText(result, &key, &others);
}
REPLACE(0x553FF0, 8, ListWidget_GetSortKey, ecx, s0, s1)

struct CountedTexts { int count; Text texts[1]; };  // an array as the compiler lays it out: its number in front
constexpr int kTextsPlace = offsetof(CountedTexts, texts);

// Takes away one text or a whole array of them, whose number stands in front of it.
void* ListWidget_SortCleanUp(Text* text, int how) {
    constexpr int kWithMemory = 1, kArray = 2;
    if (how & kArray) {
        auto* const block = reinterpret_cast<CountedTexts*>(reinterpret_cast<char*>(text) - kTextsPlace);
        for (int i = block->count; i-- > 0;) String_Free(&text[i]);
        if (how & kWithMemory) Library_DeleteArray(block);
        return block;
    }
    String_Free(text);
    if (how & kWithMemory) Library_Delete(text);
    return text;
}
REPLACE(0x5546A0, 4, ListWidget_SortCleanUp, ecx, s0)

void ListWidget_Sort(List* list, bool ascending) {
    const int count = list->lines.Count();
    int* order = static_cast<int*>(Library_NewArray(count * sizeof(int)));
    auto* const block = static_cast<CountedTexts*>(Library_NewArray(kTextsPlace + count * sizeof(Text)));
    block->count = count;
    Text* keys = block->texts;
    for (int i = 0; i < count; ++i) MakeEmpty(keys[i]);
    for (int i = 0; i < count; ++i) {
        order[i] = i;
        OwnText key;
        CallVirtual(list, &ListTable::GetSortKey, &key, i);
        String_AssignString(&keys[i], &key);
    }
    for (int round = 1; round < count; ++round)
        for (int i = 0; i < count - round; ++i) {
            const int earlier = Compare(keys[i], keys[i + 1]);
            if (ascending ? earlier <= 0 : earlier >= 0) continue;
            std::swap(order[i], order[i + 1]);
            OwnText kept(&keys[i]);
            String_AssignString(&keys[i], &keys[i + 1]);
            String_AssignString(&keys[i + 1], &kept);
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
        Tell(column, &ContainerTable::MarkDirty);
        Row_Destruct(colours);
        Lines_Destruct(&lines);
    });
    Library_DeleteArray(order);
    ListWidget_SortCleanUp(keys, 3);
}
REPLACE_VOID(0x554270, 4, ListWidget_Sort, ecx, s0)
}  // namespace pvzre
