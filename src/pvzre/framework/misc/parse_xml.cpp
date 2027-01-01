// The XML reader: one element after the other (re/framework_app.md).
#include "framework/tables/file_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/parse_shared.h"
#include "framework/misc/windows_calls.h"
#include "game/tables.h"
#include "framework/tables/our_file_tables.h"

namespace pvzre {
using namespace misc;
EncodingParser* EncodingParser_Construct(EncodingParser* parser);
void EncodingParser_Destruct(EncodingParser* parser);
bool EncodingParser_OpenFile(EncodingParser* parser, const Text* path);
void EncodingParser_SetStringSource(EncodingParser* parser, const WideText* text);
Text* String_DecodeXml(Text* result, const Text* text);
WideText* WideString_DecodeXml(WideText* result, const WideText* text);
Text* String_FromWideUnchecked(Text* result, const WideText* text);
namespace {
struct Place { TextMap* map; TextNode* node; bool added; };
struct Pair { Text key, value; };
inline Place* Attributes_Add(TextMap* map, Place* result, const Pair* pair) { return Same<Place*>(containers::StringMap_Add, map, result, pair); }
inline Text* Attributes_Named(TextMap* map, const Text* key) { return Same<Text*>(containers::StringMap_FindOrAdd, map, key); }
inline void Order_Add(containers::NumberPairList& list, const Place* place) { return Same<void>(containers::NumberPairList_AddLastAgain, &list, place); }
inline void Attributes_Clear(TextMap* map) { return Same<void>(containers::GameStringMap_Clear, map); }
inline void Order_Clear(containers::NumberPairList& list) { return Same<void>(containers::AddressList_ClearThird, &list); }

// What it complains about, as the original words it.
constexpr std::uint32_t kUnableToOpen = 0x6FF430, kIllegalLetter = 0x6FF448, kInternalError = 0x6FF45C, kUnexpectedStart = 0x6FF46C, kUnexpectedEnd = 0x6FF488,
                        kNotTheStart = 0x6FF498, kEnd = 0x6FF4B0, kUnexpectedClose = 0x6FF4B8, kUnexpectedEndOfFile = 0x6FF4CC;

bool EndsWith(const Text& text, char letter) { return Length(text) > 0 && Letters(text)[Length(text) - 1] == letter; }
}  // namespace
void XMLParser_Fail(XmlParser* parser, const Text* error);
bool XMLParser_AddAttribute(XmlParser* parser, XmlElement* element, const Text* key, const Text* value);
bool XMLParser_AddAttributeEncoded(XmlParser* parser, XmlElement* element, const Text* key, const Text* value);
void XMLParser_Destruct(XmlParser* parser);

XmlParser* XMLParser_Construct(XmlParser* parser) {
    EncodingParser_Construct(parser);
    parser->table = kXmlParserTable;
    String_ConstructEmpty(&parser->fileName);
    String_ConstructEmpty(&parser->error);
    String_ConstructEmpty(&parser->section);
    parser->file = nullptr;
    parser->line = 0;
    parser->givesComments = false;
    return parser;
}
REPLACE(0x5F4C00, 0, XMLParser_Construct, ecx)
XmlParser* XMLParser_Delete(XmlParser* parser, int flags) {
    XMLParser_Destruct(parser);
    if (flags & 1) Library_Delete(parser);
    return parser;
}
REPLACE(0x5F4C60, 4, XMLParser_Delete, ecx, s0)
void XMLParser_Destruct(XmlParser* parser) {
    parser->table = kXmlParserTable;
    String_Free(&parser->section);
    String_Free(&parser->error);
    String_Free(&parser->fileName);
    EncodingParser_Destruct(parser);
}
REPLACE_VOID(0x5F4C90, 0, XMLParser_Destruct, ecx)
void XMLParser_Fail(XmlParser* parser, const Text* error) {
    parser->failed = true;
    String_AssignString(&parser->error, error);
}
REPLACE_VOID(0x5F4CD0, 4, XMLParser_Fail, ecx, s0)
void XMLParser_Init(XmlParser* parser) {
    String_AssignC(&parser->section, "");
    parser->line = 1;
    parser->failed = false;
    String_AssignC(&parser->error, "");
}
REPLACE_VOID(0x5F4D00, 0, XMLParser_Init, ecx)

namespace {
bool AddTo(TextMap& attributes, containers::NumberPairList& order, const Text* key, const Text* value) {
    Pair pair;
    String_Copy(&pair.key, key);
    String_Copy(&pair.value, value);
    Place room, place = *Attributes_Add(&attributes, &room, &pair);
    String_Free(&pair.value);
    String_Free(&pair.key);
    if (!place.added) String_AssignString(&place.node->value, value);
    else if (!Equal(*key, "/")) Order_Add(order, &place);
    return place.added;
}
}  // namespace
bool XMLParser_AddAttribute(XmlParser*, XmlElement* element, const Text* key, const Text* value) { return AddTo(element->attributes, element->order, key, value); }
REPLACE(0x5F4D40, 12, XMLParser_AddAttribute, ecx, s0, s1, s2)
bool XMLParser_AddAttributeEncoded(XmlParser*, XmlElement* element, const Text* key, const Text* value) { return AddTo(element->attributesAsWritten, element->orderAsWritten, key, value); }
REPLACE(0x5F4E50, 12, XMLParser_AddAttributeEncoded, ecx, s0, s1, s2)

bool XMLParser_OpenFile(XmlParser* parser, const Text* path) {
    if (EncodingParser_OpenFile(parser, path)) {
        String_AssignString(&parser->fileName, path);
        XMLParser_Init(parser);
        return true;
    }
    parser->line = 0;
    LocalText error([&](Text* t) { String_ConcatLetters(t, GameText(kUnableToOpen), path); });
    LocalText narrow([&](Text* t) { String_CopyForPath(t, &error); });
    XMLParser_Fail(parser, &narrow);
    return false;
}
REPLACE(0x5F4F60, 4, XMLParser_OpenFile, ecx, s0)
void XMLParser_SetStringSource(XmlParser* parser, const WideText* text) {
    XMLParser_Init(parser);
    EncodingParser_SetStringSource(parser, text);
}
REPLACE_VOID(0x5F6B10, 4, XMLParser_SetStringSource, ecx, s0)

bool XMLParser_HasFailed(XmlParser* parser) { return parser->failed; }
REPLACE(0x5F6A50, 0, XMLParser_HasFailed, ecx)
Text* XMLParser_GetErrorText(XmlParser* parser, Text* result) { return String_Copy(result, &parser->error); }
REPLACE(0x5F6A70, 4, XMLParser_GetErrorText, ecx, s0)
int XMLParser_GetLineNumber(XmlParser* parser) { return parser->line; }
REPLACE(0x5F6AB0, 0, XMLParser_GetLineNumber, ecx)
Text* XMLParser_GetFileName(XmlParser* parser, Text* result) { return String_Copy(result, &parser->fileName); }
REPLACE(0x5F6AD0, 4, XMLParser_GetFileName, ecx, s0)

namespace {
// One element while it is read.
class ElementReader {
public:
    ElementReader(XmlParser& p, XmlElement& e) : parser(p), element(e) {}
    enum class Step { More, Finished, Failed };

    // True: the element is complete. False: the end or an error.
    bool Read() {
        for (;;) {
            char16_t letter;
            const auto got = CallVirtual(&parser, &ParserTable::GetChar, &letter);
            if (got == LetterResult::Wrong) return Complain(kIllegalLetter);
            if (got == LetterResult::End) return Complain(kInternalError);
            if (got != LetterResult::Good) {
                if (element.kind != XmlKind::None) Complain(kUnexpectedEndOfFile);
                return false;
            }
            if (letter == '\n') ++parser.line;
            const Step step = Take(letter);
            if (step == Step::Failed) return false;
            if (step == Step::Finished) break;
        }
        if (Length(key) > 0) {
            AddDecoded(key);
            AddPair(XMLParser_AddAttribute, key);  // the other list was meant here
        }
        String_AssignString(&element.valueAsWritten, &element.value);
        LocalText decoded([&](Text* t) { String_DecodeXml(t, &element.value); });
        String_AssignString(&element.value, &decoded);
        return true;
    }

private:
    using Add = bool(XmlParser*, XmlElement*, const Text*, const Text*);
    static void Empty(WideText& text) { WideString_AssignLetters(&text, u"", 0); }
    bool Complain(std::uint32_t message) {
        LocalText error(GameText(message));
        XMLParser_Fail(&parser, &error);
        return false;
    }
    Step Refuse(std::uint32_t message) { Complain(message); return Step::Failed; }

    void AddPair(Add& add, const WideText& name) {
        LocalText itsValue([&](Text* t) { String_FromWideUnchecked(t, &value); });
        LocalText itsKey([&](Text* t) { String_FromWideUnchecked(t, &name); });
        add(&parser, &element, &itsKey, &itsValue);
    }
    void AddDecoded(const WideText& name) {
        LocalWideText wideValue([&](WideText* t) { WideString_DecodeXml(t, &value); });
        LocalText itsValue([&](Text* t) { String_FromWideUnchecked(t, &wideValue); });
        LocalWideText wideKey([&](WideText* t) { WideString_DecodeXml(t, &name); });
        LocalText itsKey([&](Text* t) { String_FromWideUnchecked(t, &wideKey); });
        XMLParser_AddAttribute(&parser, &element, &itsKey, &itsValue);
    }

    Step Take(char16_t letter) {
        if (element.kind == XmlKind::Comment) return TakeComment(letter);
        if (element.kind == XmlKind::Instruction) return TakeInstruction(letter);
        bool belongs = false;  // to a name, a value or the letters between elements
        if (letter == '"') {
            quoted = !quoted;
            belongs = element.kind == XmlKind::None || element.kind == XmlKind::Letters;
            if (!quoted) quoteEnded = true;
        } else if (quoted) belongs = true;
        else if (letter == '<') {
            if (element.kind == XmlKind::Letters) {
                CallVirtual(&parser, &ParserTable::PutChar, &letter);
                return Step::Finished;
            }
            if (element.kind != XmlKind::None) return Refuse(kUnexpectedStart);
            element.kind = XmlKind::Start;
        } else if (letter == '>') return Close();
        else if (letter == '/' && IsStartWithoutName()) element.kind = XmlKind::End;
        else if (letter == '?' && IsStartWithoutName()) element.kind = XmlKind::Instruction;
        else if (Library_IsBlankWide(letter)) {
            if (!Equal(element.value, "")) blankBefore = true;
            if (element.kind == XmlKind::Start && Equal(element.value, "!--")) element.kind = XmlKind::Comment;
        } else if (letter > ' ') belongs = true;
        else return Refuse(kIllegalLetter);
        if (belongs) Keep(letter);
        return Step::More;
    }
    bool IsStartWithoutName() const { return element.kind == XmlKind::Start && Equal(element.value, ""); }

    static bool CutTail(Text& text, int letters) {
        LocalText cut([&](Text* t) { String_Part(t, &text, 0, Length(text) - letters); });
        String_AssignString(&text, &cut);
        return true;
    }
    Step TakeComment(char16_t letter) {  // up to -->
        Text& text = element.instruction;
        String_AddChar(&text, static_cast<char>(letter));
        const int length = Length(text);
        if (letter != '>' || length < 3 || Letters(text)[length - 2] != '-' || Letters(text)[length - 3] != '-') return Step::More;
        CutTail(text, 3);
        return Step::Finished;
    }
    Step TakeInstruction(char16_t letter) {  // up to ?>, the name apart from what follows the first blank
        Text& text = Length(element.instruction) != 0 || Library_IsBlankWide(letter) ? element.instruction : element.value;
        String_AddChar(&text, static_cast<char>(letter));
        const int length = Length(text);
        if (letter != '>' || length < 2 || Letters(text)[length - 2] != '?') return Step::More;
        CutTail(text, 2);
        return Step::Finished;
    }

    Step Close() {
        if (element.kind == XmlKind::Start) {
            CloseStart();
            return Step::Finished;
        }
        if (element.kind != XmlKind::End) return Refuse(kUnexpectedClose);
        Text& section = parser.section;
        const int slash = LastIndexOf(section, '/');
        if (slash == kNotFound && Length(section) == 0) return Refuse(kUnexpectedEnd);
        LocalText innermost([&](Text* t) { String_Part(t, &section, slash + 1, kWhole); });
        if (String_Compare(&innermost, 0, Length(innermost), Letters(element.value), Length(element.value)) != 0) {
            LocalText first([&](Text* t) { String_ConcatLetters(t, GameText(kEnd), &element.value); });
            LocalText second([&](Text* t) { String_Concat(t, &first, GameText(kNotTheStart)); });
            LocalText third([&](Text* t) { String_ConcatText(t, &second, &innermost); });
            LocalText error([&](Text* t) { String_Concat(t, &third, "'"); });
            XMLParser_Fail(&parser, &error);
            return Step::Failed;
        }
        const int from = slash == kNotFound ? 0 : slash;
        String_Erase(&section, from, Length(section) - from);
        return Step::Finished;
    }
    // An element without content (<a/>) is followed by an end made up here.
    void CloseStart() {
        bool alone = false;
        if (Equal(key, u"/")) alone = true;
        else {
            if (Length(key) > 0) {
                {
                    LocalWideText decoded([&](WideText* t) { WideString_DecodeXml(t, &key); });
                    WideString_AssignPart(&lastKey, &decoded, 0, kWhole);
                }
                WideString_AssignPart(&lastKeyAsWritten, &key, 0, kWhole);
                AddDecoded(key);
                AddPair(XMLParser_AddAttributeEncoded, key);
                Empty(key);
                Empty(value);
            }
            if (Length(lastKey) > 0) alone = SlashBehindValue();
            else if (EndsWith(element.value, '/')) alone = CutTail(element.value, 1);
        }
        if (alone) {
            Text end;
            {
                LocalText start([&](Text* t) { String_ConcatLetters(t, "</", &element.value); });
                String_Concat(&end, &start, ">");
            }
            {
                LocalWideText wide([&](WideText* t) { String_ToWide(t, &end); });
                CallVirtual(&parser, &ParserTable::PutString, &wide);
            }
            Empty(key);
            String_Free(&end);
        }
        if (Length(parser.section) != 0) String_AppendC(&parser.section, "/");
        String_AppendString(&parser.section, &element.value);
    }
    bool SlashBehindValue() {
        bool alone = false;
        Text written;
        {
            LocalText name([&](Text* t) { String_FromWideUnchecked(t, &lastKey); });
            String_Copy(&written, Attributes_Named(&element.attributes, &name));
        }
        if (EndsWith(written, '/')) {
            LocalText cut([&](Text* t) { String_Part(t, &written, 0, Length(written) - 1); });
            LocalText decoded([&](Text* t) { String_DecodeXml(t, &cut); });
            LocalText name([&](Text* t) { String_FromWideUnchecked(t, &lastKey); });
            XMLParser_AddAttribute(&parser, &element, &name, &decoded);
            alone = true;
        }
        {
            LocalText name([&](Text* t) { String_FromWideUnchecked(t, &lastKeyAsWritten); });
            String_AssignString(&written, Attributes_Named(&element.attributesAsWritten, &name));
        }
        if (EndsWith(written, '/')) {
            LocalText cut([&](Text* t) { String_Part(t, &written, 0, Length(written) - 1); });
            LocalText name([&](Text* t) { String_FromWideUnchecked(t, &lastKeyAsWritten); });
            XMLParser_AddAttributeEncoded(&parser, &element, &name, &cut);
            alone = true;
        }
        String_Free(&written);
        return alone;
    }

    // A letter that belongs to the element: to its name, to the name or the value of an attribute, or to the letters between elements.
    void Keep(char16_t letter) {
        const auto narrow = static_cast<char>(letter);
        if (element.kind == XmlKind::None) element.kind = XmlKind::Letters;
        if (element.kind != XmlKind::Start) {
            if (blankBefore) {  // several blanks become one
                String_AppendC(&element.value, " ");
                blankBefore = false;
            }
            String_AddChar(&element.value, narrow);
            return;
        }
        if (blankBefore) {
            const bool goesOn = attributeBegun && (equalsSeen || letter == '=') && !(equalsSeen && (Length(value) > 0 || quoteEnded));
            if (!goesOn) {
                if (attributeBegun) {
                    AddDecoded(key);
                    AddPair(XMLParser_AddAttributeEncoded, key);
                    Empty(key);
                    Empty(value);
                    Empty(lastKey);
                    Empty(lastKeyAsWritten);
                } else attributeBegun = true;
                equalsSeen = false;
            }
            blankBefore = false;
        }
        if (!attributeBegun) String_AddChar(&element.value, narrow);
        else if (letter == '=') {  // also one inside the value: it is lost there
            equalsSeen = true;
            quoteEnded = false;
        } else WideString_AppendRepeated(equalsSeen ? &value : &key, 1, letter);
    }

    XmlParser& parser;
    XmlElement& element;
    bool blankBefore = false, quoted = false, quoteEnded = false, attributeBegun = false, equalsSeen = false;
    LocalWideText key, value, lastKey, lastKeyAsWritten;
};
}  // namespace

bool XMLParser_NextElement(XmlParser* parser, XmlElement* element) {
    for (;;) {
        element->kind = XmlKind::None;
        String_AssignString(&element->section, &parser->section);
        String_AssignC(&element->value, "");
        String_AssignC(&element->valueAsWritten, "");
        Attributes_Clear(&element->attributes);
        Attributes_Clear(&element->attributesAsWritten);
        String_Erase(&element->instruction, 0, kWhole);
        Order_Clear(element->order);
        Order_Clear(element->orderAsWritten);
        if (!ElementReader(*parser, *element).Read()) return false;
        if (element->kind != XmlKind::Comment || parser->givesComments) return true;
    }
}
REPLACE(0x5F5050, 4, XMLParser_NextElement, ecx, s0)
}  // namespace pvzre
