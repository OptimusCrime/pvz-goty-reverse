// The file of properties: named texts, numbers and switches for the program (re/framework_app.md).
#include <bit>

#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/parse_elements.h"
#include "framework/misc/parse_shared.h"

namespace pvzre {  // written elsewhere
struct Program; void SexyAppBase_SetDouble(Program* program, const Text* name, double value);
struct Program; void SexyAppBase_SetInteger(Program* program, const Text* name, int value);
struct Program; void SexyAppBase_SetBoolean(Program* program, const Text* name, bool value);
struct Program; struct WideText; void SexyAppBase_SetString(Program* program, const Text* name, const WideText* value);
}  // namespace pvzre

namespace pvzre {
using namespace misc;
struct Program;
Text* Text_FormatFrom(Text* result, const char* pattern, const void* values);
WideText* Buffer_ToWideString(Buffer* buffer, WideText* result);
Text* String_ToUpperCopy(Text* result, const Text* text);
XmlParser* XMLParser_Construct(XmlParser* parser);
bool XMLParser_HasFailed(XmlParser* parser);
int XMLParser_GetLineNumber(XmlParser* parser);
Text* XMLParser_GetErrorText(XmlParser* parser, Text* result);
Text* XMLParser_GetFileName(XmlParser* parser, Text* result);
struct PropertiesParser {
    void* table;
    std::uint8_t* program;
    XmlParser* xml;
    Text error;
    bool failed;
};
static_assert(In32Bits(offsetof(PropertiesParser, failed) == 0x28));
void PropertiesParser_Fail(PropertiesParser* parser, const Text* error);
bool PropertiesParser_DoParse(PropertiesParser* parser);
namespace {
constexpr GamePlace<void> g_propertiesTable{0x701FD4};
constexpr int kDelete = 0, kSetSource = 0x14, kNextElement = 0x24;  // places in the table of the XML reader
constexpr int kStringLists = 0x714;                                 // in the program
constexpr std::uint32_t kOnLine = 0x6FFD20, kInFile = 0x6FFD2C, kUnexpectedSection = 0x6FFD3C, kInvalidSection = 0x6FFD5C, kElementNotExpected = 0x6FFD70,
                        kInvalidBoolean = 0x6FFDB4, kInvalidInteger = 0x6FFDD8, kInvalidDouble = 0x6FFDFC;
struct StringsPair { Text name; Strings texts; };
inline Text* Attributes_Named(TextMap* map, const Text* key) { return Same<Text*>(containers::StringMap_FindOrAdd, map, key); }
inline void Strings_ConstructCopy(Strings* row, const Strings* from) { return Same<void>(containers::StringVector_ConstructCopy, row, from); }
inline void StringLists_Add(void* map, void* result, const StringsPair* pair) { return Same<void>(containers::StringArrayMap_Add, map, result, pair); }
inline void Program_SetString(void* program, const Text* name, const WideText* text) { return Same<void>(SexyAppBase_SetString, program, name, text); }
inline void Program_SetBoolean(void* program, const Text* name, bool value) { return Same<void>(SexyAppBase_SetBoolean, program, name, value); }
inline void Program_SetInteger(void* program, const Text* name, int value) { return Same<void>(SexyAppBase_SetInteger, program, name, value); }
inline void Program_SetDouble(void* program, const Text* name, double value) { SexyAppBase_SetDouble(static_cast<Program*>(program), name, value); }

struct LocalElement : XmlElement {
    LocalElement() { XmlElement_Construct(this); }
    LocalElement(const LocalElement&) = delete; LocalElement& operator=(const LocalElement&) = delete;
    ~LocalElement() { XmlElement_Destruct(this); }
};
bool Next(PropertiesParser* parser, XmlElement& element) { return CallVirtual<bool>(parser->xml, kNextElement, &element); }
// Complains about a word in quotes.
bool Refuse(PropertiesParser* parser, std::uint32_t message, const Text& word) {
    LocalText start([&](Text* t) { String_ConcatLetters(t, GameText(message), &word); });
    LocalText error([&](Text* t) { String_Concat(t, &start, "'"); });
    PropertiesParser_Fail(parser, &error);
    return false;
}
struct LocalName : LocalText {
    explicit LocalName(XmlElement& element) : LocalText([&](Text* t) {
        LocalText id("id");
        String_Copy(t, Attributes_Named(&element.attributes, &id));
    }) {}
};
}  // namespace

PropertiesParser* PropertiesParser_Construct(PropertiesParser* parser, void* program) {
    parser->table = g_propertiesTable;
    String_ConstructEmpty(&parser->error);
    parser->program = static_cast<std::uint8_t*>(program);
    parser->failed = false;
    parser->xml = nullptr;
    return parser;
}
REPLACE(0x5FB3C0, 4, PropertiesParser_Construct, ecx, s0)
void PropertiesParser_Destruct(PropertiesParser* parser) {
    parser->table = g_propertiesTable;
    String_Free(&parser->error);
}
REPLACE_VOID(0x5FB5E0, 0, PropertiesParser_Destruct, ecx)
PropertiesParser* PropertiesParser_Delete(PropertiesParser* parser, int flags) {
    PropertiesParser_Destruct(parser);
    if (flags & 1) Library_Delete(parser);
    return parser;
}
REPLACE(0x5FB400, 4, PropertiesParser_Delete, ecx, s0)

// The first error, with its line and its file.
void PropertiesParser_Fail(PropertiesParser* parser, const Text* error) {
    if (parser->failed) return;
    parser->failed = true;
    const int line = XMLParser_GetLineNumber(parser->xml);
    String_AssignString(&parser->error, error);
    if (line > 0) {
        LocalText where([&](Text* t) { Text_FormatFrom(t, GameText(kOnLine), &line); });
        String_AppendString(&parser->error, &where);
    }
    const bool hasFile = Length(LocalText([&](Text* t) { XMLParser_GetFileName(parser->xml, t); })) != 0;
    if (!hasFile) return;
    LocalText file([&](Text* t) { XMLParser_GetFileName(parser->xml, t); });
    const char* const letters = Letters(file);
    LocalText where([&](Text* t) { Text_FormatFrom(t, GameText(kInFile), &letters); });
    String_AppendString(&parser->error, &where);
}
REPLACE_VOID(0x5FB430, 4, PropertiesParser_Fail, ecx, s0)
Text* PropertiesParser_GetErrorText(PropertiesParser* parser, Text* result) { return String_Copy(result, &parser->error); }
REPLACE(0x5FCB80, 4, PropertiesParser_GetErrorText, ecx, s0)

// The letters up to the end of an element that holds nothing else.
bool PropertiesParser_ParseSingleElement(PropertiesParser* parser, Text* text) {
    String_AssignC(text, "");
    for (;;) {
        LocalElement element;
        if (!Next(parser, element)) return false;
        if (element.kind == XmlKind::Start) return Refuse(parser, kUnexpectedSection, element.value);
        if (element.kind == XmlKind::Letters) String_AssignString(text, &element.value);
        else if (element.kind == XmlKind::End) return true;
    }
}
REPLACE(0x5FB610, 4, PropertiesParser_ParseSingleElement, ecx, s0)

bool PropertiesParser_ParseStringArray(PropertiesParser* parser, Strings* texts) {
    Strings_Clear(texts);
    for (;;) {
        LocalElement element;
        if (!Next(parser, element)) return false;
        if (element.kind == XmlKind::Start) {
            if (!Equal(element.value, "String")) return Refuse(parser, kInvalidSection, element.value);
            LocalText text;
            if (!PropertiesParser_ParseSingleElement(parser, &text)) return false;
            Strings_Add(texts, &text);
        } else if (element.kind == XmlKind::Letters) return Refuse(parser, kElementNotExpected, element.value);
        else if (element.kind == XmlKind::End) return true;
    }
}
REPLACE(0x5FB7F0, 4, PropertiesParser_ParseStringArray, ecx, s0)

namespace {
bool AnyOf(const Text& text, std::initializer_list<const char*> words) {
    for (const char* word : words)
        if (Equal(text, word)) return true;
    return false;
}
// One property, by the name of its element.
bool ParseProperty(PropertiesParser* parser, XmlElement& element) {
    const Text& kind = element.value;
    if (Equal(kind, "StringArray")) {
        LocalStrings texts;
        if (!PropertiesParser_ParseStringArray(parser, &texts)) return false;
        LocalName name(element);
        StringsPair pair;
        String_Copy(&pair.name, &name);
        Strings_ConstructCopy(&pair.texts, &texts);
        void* place[3];
        StringLists_Add(parser->program + kStringLists, place, &pair);
        Strings_Free(&pair.texts);
        String_Free(&pair.name);
        return true;
    }
    const bool isString = Equal(kind, "String"), isBoolean = Equal(kind, "Boolean"), isInteger = Equal(kind, "Integer");
    if (!isString && !isBoolean && !isInteger && !Equal(kind, "Double")) return Refuse(parser, kInvalidSection, kind);
    LocalText text;
    if (!PropertiesParser_ParseSingleElement(parser, &text)) return false;
    if (isString) {
        LocalName name(element);
        LocalWideText wide([&](WideText* t) { String_ToWide(t, &text); });
        Program_SetString(parser->program, &name, &wide);
    } else if (isBoolean) {
        {
            LocalText upper([&](Text* t) { String_ToUpperCopy(t, &text); });
            String_AssignString(&text, &upper);
        }
        const bool value = AnyOf(text, {"1", "YES", "ON", "TRUE"});
        if (!value && !AnyOf(text, {"0", "NO", "OFF", "FALSE"})) return Refuse(parser, kInvalidBoolean, text);
        LocalName name(element);
        Program_SetBoolean(parser->program, &name, value);
    } else if (isInteger) {
        int value;
        if (!String_ToInteger(GivenText(&text), &value)) return Refuse(parser, kInvalidInteger, text);
        LocalName name(element);
        Program_SetInteger(parser->program, &name, value);
    } else {
        double value;
        if (!String_ToDouble(GivenText(&text), &value)) return Refuse(parser, kInvalidDouble, text);
        LocalName name(element);
        Program_SetDouble(parser->program, &name, value);
    }
    return true;
}
}  // namespace
bool PropertiesParser_ParseProperties(PropertiesParser* parser) {
    for (;;) {
        LocalElement element;
        if (!Next(parser, element)) return false;
        if (element.kind == XmlKind::Start) {
            if (!ParseProperty(parser, element)) return false;
        } else if (element.kind == XmlKind::Letters) return Refuse(parser, kElementNotExpected, element.value);
        else if (element.kind == XmlKind::End) return true;
    }
}
REPLACE(0x5FBB70, 0, PropertiesParser_ParseProperties, ecx)

namespace {
void ParseSections(PropertiesParser* parser) {
    for (;;) {
        LocalElement element;
        if (!Next(parser, element)) return;
        if (element.kind == XmlKind::Start) {
            if (!Equal(element.value, "Properties")) {
                Refuse(parser, kInvalidSection, element.value);
                return;
            }
            if (!PropertiesParser_ParseProperties(parser)) return;
        } else if (element.kind == XmlKind::Letters) {
            Refuse(parser, kElementNotExpected, element.value);
            return;
        }
    }
}
}  // namespace
bool PropertiesParser_DoParse(PropertiesParser* parser) {
    if (!XMLParser_HasFailed(parser->xml)) ParseSections(parser);
    if (XMLParser_HasFailed(parser->xml)) {
        LocalText error([&](Text* t) { XMLParser_GetErrorText(parser->xml, t); });
        PropertiesParser_Fail(parser, &error);
    }
    if (parser->xml) CallVirtual<void*>(parser->xml, kDelete, 1);
    parser->xml = nullptr;
    return !parser->failed;
}
REPLACE(0x5FC750, 0, PropertiesParser_DoParse, ecx)
bool PropertiesParser_ParseBuffer(PropertiesParser* parser, Buffer* buffer) {
    parser->xml = XMLParser_Construct(NewElement<XmlParser>());
    {
        LocalWideText letters([&](WideText* t) { Buffer_ToWideString(buffer, t); });
        CallVirtual<void>(parser->xml, kSetSource, &letters);
    }
    return PropertiesParser_DoParse(parser);
}
REPLACE(0x5FCAB0, 4, PropertiesParser_ParseBuffer, ecx, s0)
}  // namespace pvzre
