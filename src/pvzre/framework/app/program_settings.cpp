// What the file of properties says, by name, and reading that file (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "framework/app/program_shared.h"
#include "framework/misc/properties_parser.h"

namespace pvzre {
using namespace misc;
PropertiesParser* PropertiesParser_Construct(PropertiesParser* parser, void* program);
void PropertiesParser_Destruct(PropertiesParser* parser);
bool PropertiesParser_ParseBuffer(PropertiesParser* parser, Buffer* buffer);
Text* PropertiesParser_GetErrorText(PropertiesParser* parser, Text* result);
WideText* String_ToWideForward(WideText* result, const Text* text);
Text* String_FromWideUnchecked(Text* result, const WideText* text);
Text* ResourceManager_GetErrorText(ResourceManager* manager, Text* result);
bool SexyAppBase_LoadProperties(Program* program, const Text* path, bool needed, bool checksSignature);
bool App_ReadBuffer(Program* program, const Text* path, Buffer* buffer, bool unrecorded);
namespace {
template <class Value> struct Added { void* owner; Node<Value>* node; bool isNew; };
struct TextPair { Text name; WideText value; };
struct SwitchPair { Text name; bool value; };
struct NumberPair { Text name; std::intptr_t value; };
struct RealPair { Text name; alignas(8) double value; };
static_assert(containers::kSameNodes<Node<std::intptr_t>, containers::StringIntMap> && containers::kSameNodes<Node<bool>, containers::StringBoolMap>);
static_assert(containers::kSameNodes<Node<double>, containers::StringDoubleMap> && containers::kSameNodes<Node<WideText>, containers::WideStringMap>);
inline void Texts_Add(Map<WideText>* map, Added<WideText>* result, const TextPair* pair) { return Same<void>(containers::WideStringMap_Add, map, result, pair); }
inline void Switches_Add(Map<bool>* map, Added<bool>* result, const SwitchPair* pair) { return Same<void>(containers::StringBoolMap_Add, map, result, pair); }
inline void Numbers_Add(Map<std::intptr_t>* map, Added<std::intptr_t>* result, const NumberPair* pair) { return Same<void>(containers::GameStringIntMap_Add, map, result, pair); }
inline void Reals_Add(Map<double>* map, Added<double>* result, const RealPair* pair) { return Same<void>(containers::StringDoubleMap_Add, map, result, pair); }

template <class Value> Value* Find(const Map<Value>& map, const Text& name) {
    auto* const node = map.Find(name);
    return node ? &node->value : nullptr;
}
}  // namespace

bool SexyAppBase_GetBoolean(Program* program, const Text* name, bool otherwise) {
    const bool* const value = Find(program->switches, *name);
    return value ? *value : otherwise;
}
REPLACE(0x5DDE30, 8, SexyAppBase_GetBoolean, ecx, s0, s1)
int SexyAppBase_GetInteger(Program* program, const Text* name, int otherwise) {
    const std::intptr_t* const value = Find(program->numbers, *name);
    return value ? static_cast<int>(*value) : otherwise;
}
REPLACE(0x5DDEC0, 8, SexyAppBase_GetInteger, ecx, s0, s1)
double SexyAppBase_GetDouble(Program* program, const Text* name, double otherwise) {
    const double* const value = Find(program->reals, *name);
    return value ? *value : otherwise;
}
REPLACE(0x5DDF20, 12, SexyAppBase_GetDouble, ecx, s0, s1, s2)
Text* SexyAppBase_GetString(Program* program, Text* result, const Text* name, const Text* otherwise) {
    const WideText* const value = Find(program->texts, *name);
    return value ? String_FromWideUnchecked(result, value) : String_Copy(result, otherwise);
}
REPLACE(0x5DDFB0, 12, SexyAppBase_GetString, ecx, s0, s1, s2)

void SexyAppBase_FreeStringPair(TextPair* pair) {
    WideString_Free(&pair->value);
    String_Free(&pair->name);
}
REPLACE_VOID(0x5DE140, 0, SexyAppBase_FreeStringPair, ecx)
void SexyAppBase_FreeStringEntry(Text* text) { String_Free(text); }
REPLACE_VOID(0x5DE370, 0, SexyAppBase_FreeStringEntry, ecx)
void SexyAppBase_SetString(Program* program, const Text* name, const WideText* value) {
    TextPair pair;
    String_Copy(&pair.name, name);
    CopyWide(&pair.value, *value);
    Added<WideText> place;
    Texts_Add(&program->texts, &place, &pair);
    SexyAppBase_FreeStringPair(&pair);
    if (!place.isNew) WideString_Assign(&place.node->value, value);
}
REPLACE_VOID(0x5DE050, 8, SexyAppBase_SetString, ecx, s0, s1)
namespace {
template <class Pair, class Value, class Add> void Set(Map<Value>* map, const Text* name, std::type_identity_t<Value> value, Add add) {
    Pair pair;
    String_Copy(&pair.name, name);
    pair.value = value;
    Added<Value> place;
    add(map, &place, &pair);
    String_Free(&pair.name);
    if (!place.isNew) place.node->value = value;
}
}  // namespace
void SexyAppBase_SetBoolean(Program* program, const Text* name, bool value) { Set<SwitchPair>(&program->switches, name, value, Switches_Add); }
REPLACE_VOID(0x5DE160, 8, SexyAppBase_SetBoolean, ecx, s0, s1)
void SexyAppBase_SetInteger(Program* program, const Text* name, int value) { Set<NumberPair>(&program->numbers, name, value, Numbers_Add); }
REPLACE_VOID(0x5DE210, 8, SexyAppBase_SetInteger, ecx, s0, s1)
void SexyAppBase_SetDouble(Program* program, const Text* name, double value) { Set<RealPair>(&program->reals, name, value, Reals_Add); }
REPLACE_VOID(0x5DE2C0, 12, SexyAppBase_SetDouble, ecx, s0, s1, s2)

void SexyAppBase_ResourceError(Program* program, bool ends) {
    {
        LocalText error([program](Text* t) { ResourceManager_GetErrorText(program->resources, t); });
        CallVirtual(program, &ProgramTable::Popup, &error);
    }
    if (ends) SexyAppBase_ExitProgram(program, 0);
}
REPLACE_VOID(0x5DDDA0, 4, SexyAppBase_ResourceError, ecx, s0)

namespace {
struct LocalParser : PropertiesParser {
    explicit LocalParser(Program* program) { PropertiesParser_Construct(this, program); }
    LocalParser(const LocalParser&) = delete; LocalParser& operator=(const LocalParser&) = delete;
    ~LocalParser() { PropertiesParser_Destruct(this); }
};
}  // namespace
bool SexyAppBase_LoadProperties(Program* program, const Text* path, bool needed, bool checksSignature) {
    LocalBuffer buffer;
    if (!App_ReadBuffer(program, path, &buffer, false)) {
        if (!needed) return true;
        LocalText english("Unable to open properties file "), key("UNABLE_OPEN_PROPERTIES");
        LocalText shown([path](Text* t) { String_CopyForPath(t, path); });
        LocalText start([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &start, &shown); });
        CallVirtual(program, &ProgramTable::Popup, &whole);
        return false;
    }
    if (checksSignature && !CallVirtual(program, &ProgramTable::CheckSignature, &buffer, path)) {
        LocalText english("Signature check failed on "), key("PROPERTIES_SIG_FAILED");
        LocalText quoted([path](Text* t) { String_Concat(t, path, "'"); });
        LocalText shown([&](Text* t) { String_CopyForPath(t, &quoted); });
        LocalText start([&](Text* t) { SexyAppBase_GetString(program, t, &key, &english); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &start, &shown); });
        CallVirtual(program, &ProgramTable::Popup, &whole);
        return false;
    }
    LocalParser parser(program);
    if (PropertiesParser_ParseBuffer(&parser, &buffer)) return true;
    LocalText error([&](Text* t) { PropertiesParser_GetErrorText(&parser, t); });
    CallVirtual(program, &ProgramTable::Popup, &error);
    return false;
}
REPLACE(0x5DD8A0, 12, SexyAppBase_LoadProperties, ecx, s0, s1, s2)
bool SexyAppBase_ReadProperties(Program* program) {
    LocalText path("properties\\default.xml");
    return SexyAppBase_LoadProperties(program, &path, true, false);
}
REPLACE(0x5DDD30, 0, SexyAppBase_ReadProperties, ecx)
}  // namespace pvzre
