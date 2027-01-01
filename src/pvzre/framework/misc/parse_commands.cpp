// The reader of descriptions made of commands, such as those of the fonts: Name first, second=(a, b); (re/framework_input.md).
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/parse_elements.h"

namespace pvzre {
using namespace misc;
EncodingParser* EncodingParser_Construct(EncodingParser* parser);
void EncodingParser_Destruct(EncodingParser* parser);
bool EncodingParser_OpenFile(EncodingParser* parser, const Text* path);
bool DescParser_ParseToList(CommandParser* parser, const WideText* line, ListElement* list, bool inner, int* maybeAt);
namespace {
namespace slot { constexpr int Close = 0xC, AtEnd = 0x10, GetLetter = 0x18, PutLetter = 0x1C, Error = 0x24, Meaning = 0x28, Command = 0x2C; }
constexpr std::uint32_t kUnableToOpen = 0x701E9C, kInvalidLetter = 0x701EB4, kInternalError = 0x6FF45C, kMissingCommand = 0x701E8C, kUnexpectedListEnd = 0x701E14,
                        kUnexpectedListStart = 0x701E28, kOpenSingleQuotes = 0x701E40, kOpenDoubleQuotes = 0x701E5C, kOpenList = 0x701E78;
inline void Names_Construct(Map<DataElement*>* map, const void* order, const void* room) { return Same<void>(containers::StringBoolMap_Construct, map, order, room); }
inline void Names_Destruct(Map<DataElement*>* map) { return Same<void>(containers::StringIntMap_FreeAll, map); }

bool Fail(CommandParser* parser, const Text& error) { return CallVirtual<bool>(parser, slot::Error, &error); }
bool Fail(CommandParser* parser, std::uint32_t message) {
    LocalText error(GameText(message));
    return Fail(parser, error);
}
DataElement* Meaning(CommandParser* parser, const Text& name) { return CallVirtual<DataElement*>(parser, slot::Meaning, &name); }
}  // namespace

CommandParser* DescParser_Construct(CommandParser* parser) {
    EncodingParser_Construct(parser);
    parser->table = GameAddress(0x702058);
    String_ConstructEmpty(&parser->error);
    WideString_Tidy(&parser->command, false, 0);
    char order[4], room[4];
    Names_Construct(&parser->names, order, room);
    parser->form = kEndsWithSemicolon;
    return parser;
}
REPLACE(0x6101C0, 0, DescParser_Construct, ecx)
void DescParser_Destruct(CommandParser* parser) {
    parser->table = GameAddress(0x702058);
    Names_Destruct(&parser->names);
    Library_Delete(parser->names.owner);
    WideString_Free(&parser->command);
    String_Free(&parser->error);
    EncodingParser_Destruct(parser);
}
REPLACE_VOID(0x6102A0, 0, DescParser_Destruct, ecx)
CommandParser* DescParser_Delete(CommandParser* parser, int flags) {
    DescParser_Destruct(parser);
    if (flags & 1) Library_Delete(parser);
    return parser;
}
REPLACE(0x610270, 4, DescParser_Delete, ecx, s0)

// Only the first error is kept.
bool DescParser_Error(CommandParser* parser, const Text* error) {
    if (Length(parser->error) == 0) String_AssignString(&parser->error, error);
    return false;
}
REPLACE(0x610340, 4, DescParser_Error, ecx, s0)

// What a word was said to stand for, 0 if nothing.
DataElement* DescParser_RunCommand(CommandParser* parser, const Text* name) {
    LocalText upper([&](Text* t) { String_ToUpper(t, name); });
    const auto* const found = parser->names.Find(upper);
    return found ? found->value : nullptr;
}
REPLACE(0x610370, 4, DescParser_RunCommand, ecx, s0)

// Numbers and quoted words stand for themselves.
bool DescParser_IsImmediate(CommandParser*, const Text* word) {
    const char first = Letters(*word)[0];
    return (first >= '0' && first <= '9') || first == '-' || first == '+' || first == '\'' || first == '"';
}
REPLACE(0x610490, 4, DescParser_IsImmediate, ecx, s0)

Text* DescParser_Unquote(CommandParser*, Text* result, const Text* word) {
    const char quote = Letters(*word)[0];
    if (quote != '\'' && quote != '"') return String_Copy(result, word);
    LocalText made;
    bool afterQuote = true, escaped = false;
    for (std::uint32_t i = 1; i < word->size - 1; ++i) {
        const char letter = Letters(*word)[i];
        if (escaped) {
            String_AddChar(&made, letter);
            escaped = false;
        } else if (letter == quote) {
            if (afterQuote) String_AddChar(&made, quote);
            afterQuote = true;
        } else {
            escaped = letter == '\\';
            if (!escaped) String_AddChar(&made, letter);
            afterQuote = false;
        }
    }
    return String_Copy(result, &made);
}
REPLACE(0x610520, 8, DescParser_Unquote, ecx, s0, s1)

namespace {
bool FailUnknown(CommandParser* parser, const Text& word) {
    LocalText start([&](Text* t) { String_ConcatLetters(t, GameText(0x701DF0), &word); });
    LocalText error([&](Text* t) { String_Concat(t, &start, "\""); });
    Fail(parser, error);
    return false;
}
void AddItem(ListElement* list, DataElement* item) { Elements_Add(&list->items, &item); }
}  // namespace
// The list again with every word replaced by what it stands for.
bool DescParser_Dereference(CommandParser* parser, const ListElement* from, ListElement* to) {
    Elements_Clear(&to->items);
    for (int i = 0; i < from->items.Count(); ++i) {
        const DataElement* const item = from->items.first[i];
        if (item->isList) {
            ListElement* const inner = ListDataElement_Construct(NewElement<ListElement>());
            AddItem(to, inner);
            if (!DescParser_Dereference(parser, static_cast<const ListElement*>(item), inner)) return false;
            continue;
        }
        LocalText word(&static_cast<const SingleElement*>(item)->text);
        if (Length(word) == 0) continue;
        const char first = Letters(word)[0];
        if (first == '\'' || first == '"') {
            auto* const made = NewElement<SingleElement>();
            {
                LocalText plain([&](Text* t) { DescParser_Unquote(parser, t, &word); });
                SingleDataElement_ConstructText(made, &plain);
            }
            AddItem(to, made);
        } else if (DescParser_IsImmediate(parser, &word)) {
            AddItem(to, SingleDataElement_ConstructText(NewElement<SingleElement>(), &word));
        } else {
            LocalText upper([&](Text* t) { String_ToUpper(t, &word); });
            const auto* const found = parser->names.Find(upper);
            if (!found) return FailUnknown(parser, word);
            constexpr int kDuplicate = 4;
            AddItem(to, CallVirtual<DataElement*>(found->value, kDuplicate));
        }
    }
    return true;
}
REPLACE(0x6106C0, 8, DescParser_Dereference, ecx, s0, s1)

Text* DescParser_DataElementToText(CommandParser* parser, Text* result, const DataElement* element, bool inner) {
    if (element->isList) {
        LocalText made(inner ? "(" : "");
        const auto& items = static_cast<const ListElement*>(element)->items;
        for (int i = 0; i < items.Count(); ++i) {
            if (i != 0) String_AppendC(&made, inner ? ", " : " ");
            LocalText item([&](Text* t) { DescParser_DataElementToText(parser, t, items.first[i], true); });
            String_AppendString(&made, &item);
        }
        String_AppendC(&made, inner ? ")" : "");
        return String_Copy(result, &made);
    }
    const auto* const single = static_cast<const SingleElement*>(element);
    if (!single->value) return String_Copy(result, &single->text);
    LocalText value([&](Text* t) { DescParser_DataElementToText(parser, t, single->value, true); });
    LocalText name([&](Text* t) { String_Concat(t, &single->text, "="); });
    return String_ConcatText(result, &name, &value);
}
REPLACE(0x610C00, 12, DescParser_DataElementToText, ecx, s0, s1, s2)

// An element as a text, a number, a row of texts or numbers, or a list. False if it is something else.
bool DescParser_DataToString(CommandParser* parser, const SingleElement* element, Text* text) {
    String_AssignC(text, "");
    if (element->isList || element->value) return false;
    LocalText word(&element->text);
    const DataElement* const meaning = Meaning(parser, word);
    if (meaning && meaning->isList) return false;
    LocalText plain([&](Text* t) { DescParser_Unquote(parser, t, meaning ? &static_cast<const SingleElement*>(meaning)->text : &word); });
    String_AssignString(text, &plain);
    return true;
}
REPLACE(0x610EF0, 8, DescParser_DataToString, ecx, s0, s1)
bool DescParser_DataToInt(CommandParser* parser, const SingleElement* element, int* number) {
    *number = 0;
    LocalText text;
    return DescParser_DataToString(parser, element, &text) && String_ToInteger(GivenText(&text), number);
}
REPLACE(0x611070, 8, DescParser_DataToInt, ecx, s0, s1)
bool DescParser_DataToStringVector(CommandParser* parser, const DataElement* element, Strings* texts) {
    Strings_Clear(texts);
    LocalList plain;
    const ListElement* list = &plain;
    if (element->isList) {
        if (!DescParser_Dereference(parser, static_cast<const ListElement*>(element), &plain)) return false;
    } else {
        LocalText word(&static_cast<const SingleElement*>(element)->text);
        const DataElement* const meaning = Meaning(parser, word);
        if (!meaning) return FailUnknown(parser, word);
        if (!meaning->isList) return false;
        list = static_cast<const ListElement*>(meaning);
    }
    for (int i = 0; i < list->items.Count(); ++i) {
        const DataElement* const item = list->items.first[i];
        if (item->isList) {
            Strings_Clear(texts);
            return false;
        }
        Strings_Add(texts, &static_cast<const SingleElement*>(item)->text);
    }
    return true;
}
REPLACE(0x611160, 8, DescParser_DataToStringVector, ecx, s0, s1)
bool DescParser_DataToList(CommandParser* parser, const DataElement* element, ListElement* list) {
    if (element->isList) return DescParser_Dereference(parser, static_cast<const ListElement*>(element), list);
    const DataElement* const meaning = Meaning(parser, static_cast<const SingleElement*>(element)->text);
    if (!meaning || !meaning->isList) return false;
    ListDataElement_Assign(list, static_cast<const ListElement*>(meaning));
    return true;
}
REPLACE(0x611530, 8, DescParser_DataToList, ecx, s0, s1)
namespace {
inline void Integers_Clear(Row<int>* row) { return Same<void>(containers::IntVector_Clear, row); }
inline void Integers_Add(Row<int>* row, const int* number) { return Same<void>(containers::IntVector_AddLast, row, number); }
inline void Doubles_Clear(Row<double>* row) { return Same<void>(containers::DoubleVector_Clear, row); }
inline void Doubles_Add(Row<double>* row, const double* number) { return Same<void>(containers::DoubleVector_AddLast, row, number); }
template <class Number, class Read, class Add> bool ToNumbers(CommandParser* parser, const DataElement* element, Read read, Add add) {
    LocalStrings texts;
    if (!DescParser_DataToStringVector(parser, element, &texts)) return false;
    for (int i = 0; i < texts.Count(); ++i) {
        Number number;
        if (!read(GivenText(&texts.first[i]), &number)) return false;
        add(&number);
    }
    return true;
}
}  // namespace
bool DescParser_DataToIntVector(CommandParser* parser, const DataElement* element, Row<int>* numbers) {
    Integers_Clear(numbers);
    return ToNumbers<int>(parser, element, String_ToInteger, [&](const int* number) { Integers_Add(numbers, number); });
}
REPLACE(0x6115A0, 8, DescParser_DataToIntVector, ecx, s0, s1)
bool DescParser_DataToDoubleVector(CommandParser* parser, const DataElement* element, Row<double>* numbers) {
    Doubles_Clear(numbers);
    return ToNumbers<double>(parser, element, String_ToDouble, [&](const double* number) { Doubles_Add(numbers, number); });
}
REPLACE(0x6116D0, 8, DescParser_DataToDoubleVector, ecx, s0, s1)

// Words apart by blanks or commas, lists in brackets, name=value. Quotes and backslashes stay in the words.
bool DescParser_ParseToList(CommandParser* parser, const WideText* line, ListElement* list, bool inner, int* maybeAt) {
    int start = 0;
    int& at = maybeAt ? *maybeAt : start;
    bool single = false, twice = false, escaped = false, wordEnded = false;
    SingleElement *named = nullptr, *word = nullptr;  // named waits for its value
    const auto place = [&](DataElement* element) {
        if (named) named->value = element;
        else AddItem(list, element);
        named = nullptr;
    };
    const auto leaveWord = [&] {
        if (wordEnded) word = nullptr;
        wordEnded = false;
    };
    while (at < Length(*line)) {
        const auto letter = static_cast<char>(Letters(*line)[at++]);
        if (!escaped) {
            if (letter == '\'' && !twice) single = !single;
            else if (letter == '"' && !single) twice = !twice;
            if (letter == '\\') {
                escaped = true;
                continue;
            }
            if (!single && !twice) {
                if (letter == ')') {
                    if (inner) return true;
                    Fail(parser, kUnexpectedListEnd);
                    return false;
                }
                if (letter == '(') {
                    leaveWord();
                    if (word) {
                        Fail(parser, kUnexpectedListStart);
                        return false;
                    }
                    ListElement* const child = ListDataElement_Construct(NewElement<ListElement>());
                    if (!DescParser_ParseToList(parser, line, child, true, &at)) return false;
                    place(child);
                    continue;
                }
                if (letter == '=') {
                    named = word;
                    wordEnded = true;
                    continue;
                }
                if (letter == ' ' || letter == '\t' || letter == '\n' || letter == ',') {
                    if (word && Length(word->text) > 0) wordEnded = true;
                    continue;
                }
            }
            leaveWord();
        }
        if (!word) {
            word = SingleDataElement_Construct(NewElement<SingleElement>());
            place(word);
        }
        if (escaped) String_AppendC(&word->text, "\\");
        escaped = false;
        String_AddChar(&word->text, letter);
    }
    if (!single && !twice && !inner) return true;
    Fail(parser, single ? kOpenSingleQuotes : twice ? kOpenDoubleQuotes : kOpenList);
    return false;
}
REPLACE(0x611800, 16, DescParser_ParseToList, ecx, s0, s1, s2, s3)

bool DescParser_ParseDescriptorLine(CommandParser* parser, const WideText* line) {
    LocalList words;
    if (!DescParser_ParseToList(parser, line, &words, false, nullptr)) return false;
    if (words.items.Count() == 0) return true;
    if (words.items.first[0]->isList) {
        Fail(parser, kMissingCommand);
        return false;
    }
    return CallVirtual<bool>(parser, slot::Command, static_cast<ListElement*>(&words));
}
REPLACE(0x611D00, 4, DescParser_ParseDescriptorLine, ecx, s0)

// All commands of a file. A # at the start of a line makes the line a remark.
bool DescParser_LoadDescriptor(CommandParser* parser, const Text* path) {
    parser->line = 0;
    int line = 0;
    bool good = true;
    WideText& command = parser->command;
    String_Erase(&parser->error, 0, kWhole);
    WideString_AssignLetters(&command, u"", 0);
    if (!EncodingParser_OpenFile(parser, path)) {
        LocalText error([&](Text* t) { String_ConcatLetters(t, GameText(kUnableToOpen), path); });
        return Fail(parser, error);
    }
    while (good && !CallVirtual<bool>(parser, slot::AtEnd)) {
        bool remark = false, lineStart = true, indented = false, single = false, twice = false, escaped = false;
        for (;;) {
            char16_t letter;
            const auto got = CallVirtual<LetterResult>(parser, slot::GetLetter, &letter);
            if (got == LetterResult::Failed) break;
            if (got != LetterResult::Good) return Fail(parser, got == LetterResult::Wrong ? kInvalidLetter : kInternalError);
            if (letter == '\r') continue;
            if (letter == '\n') ++line;
            if (lineStart) {
                const bool blank = letter == ' ' || letter == '\t';
                if (blank) indented = true;
                if (blank || letter == '\n') continue;
                if (parser->form & kEndsWithoutIndent && !indented && Length(command) > 0) {
                    CallVirtual<bool>(parser, slot::PutLetter, &letter);
                    break;
                }
                if (letter == '#') remark = true;
                lineStart = false;
            }
            if (letter == '\n') {
                indented = false;
                lineStart = true;
                if (remark) {
                    remark = false;
                    continue;
                }
            }
            if (remark) continue;
            if (letter == '\\' && (single || twice) && !escaped) {
                escaped = true;
                continue;
            }
            if (letter == '\'' && !twice && !escaped) single = !single;
            if (letter == '"' && !single && !escaped) twice = !twice;
            if (letter == ';' && parser->form & kEndsWithSemicolon && !single && !twice) break;
            if (escaped) WideString_AppendRepeated(&command, 1, '\\');
            escaped = false;
            if (Length(command) == 0) parser->line = line + 1;
            WideString_AppendRepeated(&command, 1, letter);
        }
        if (Length(command) > 0) {
            good = DescParser_ParseDescriptorLine(parser, &command);
            if (good) WideString_Erase(&command, 0, kWhole);
        }
    }
    WideString_Erase(&command, 0, kWhole);
    parser->line = 0;
    CallVirtual<bool>(parser, slot::Close);
    return good;
}
REPLACE(0x611E40, 4, DescParser_LoadDescriptor, ecx, s0)
}  // namespace pvzre
