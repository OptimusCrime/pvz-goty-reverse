// Reading the list of resources: its groups and their pictures, sounds and fonts (re/resources.md).
#include "framework/tables/file_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/misc/resource_shared.h"
#include "framework/tables/our_file_tables.h"

namespace pvzre {  // written elsewhere
struct PictureResource; namespace definitions { PictureResource* PictureRecord_Construct(PictureResource* record); }
struct Resource; namespace definitions { Resource* ResourceRecord_Construct(Resource* record); }
}  // namespace pvzre

namespace pvzre {
using namespace misc;
XmlParser* XMLParser_Construct(XmlParser* parser);
bool XMLParser_HasFailed(XmlParser* parser);
int XMLParser_GetLineNumber(XmlParser* parser);
Text* XMLParser_GetErrorText(XmlParser* parser, Text* result);
Text* XMLParser_GetFileName(XmlParser* parser, Text* result);
Text* File_GetFileName(Text* result, const Text* path, bool withoutEnding);
Text* File_RemoveTrailingSlash(Text* result, const Text* path);
FontResource* ResourceManager_ConstructFontRes(FontResource* font);
void ResourceManager_ReadIntegerList(const Text* text, Row<int>* numbers);
bool ResourceManager_DoParseResources(ResourceManager* manager);
struct Program; bool SexyAppBase_Is3D(Program* program);
namespace {
constexpr std::uint32_t kOnLine = 0x6FBF90, kInFile = 0x701A20, kNoPath = 0x701A34, kAlreadyDefined = 0x701A54, kInvalidAnimation = 0x701B44, kNoFontSize = 0x701BB4,
                        kUnexpectedElement = 0x701C00, kInvalidSection = 0x6FFD5C, kElementNotExpected = 0x6FFD70, kNoGroupName = 0x701C38, kFileNotFound = 0x701C4C, kNoManifest = 0x701C7C;
struct NewResource { Text id; Resource* resource; };
struct AddedPlace { void* map; void* node; bool added; };
inline void Attributes_Assign(TextMap* map, const TextMap* from) { return Same<void>(containers::StringMap_Assign, map, from); }
inline Resource** Resources_Named(ResourceMap* map, const Text* id) { return Same<Resource**>(containers::ResourceMap_FindOrAdd, map, id); }
inline void Resources_Add(ResourceMap* map, AddedPlace* result, const NewResource* pair) { return Same<void>(containers::GameStringIntMap_AddAgain, map, result, pair); }
inline void ResourceList_Insert(ResourceList* list, void* owner, ResourceNode* before, Resource* const* resource) { pvzre::containers::AddressList_InsertAgain(reinterpret_cast<containers::AddressList*>(list), containers::PlaceAt<containers::AddressList::Place>(owner, before), reinterpret_cast<const containers::AddressList::Value*>(resource)); }
inline void Resource_Construct(Resource* resource) { return Same<void>(definitions::ResourceRecord_Construct, resource); }
inline void PictureResource_Construct(PictureResource* picture) { return Same<void>(definitions::PictureRecord_Construct, picture); }
inline void Animation_Compute(void* animation, int cells, int firstDelay, int lastDelay) { return Same<void>(graphics::AnimInfo_Compute, animation, cells, firstDelay, lastDelay); }
inline bool Program_Is3D(void* program) { return Same<bool>(SexyAppBase_Is3D, program); }
inline void Integers_Clear(Row<int>* row) { return Same<void>(containers::IntVector_Clear, row); }
inline void Integers_Add(Row<int>* row, const int* number) { return Same<void>(containers::IntVector_AddLast, row, number); }

struct LocalElement : XmlElement {
    LocalElement() { XmlElement_Construct(this); }
    LocalElement(const LocalElement&) = delete; LocalElement& operator=(const LocalElement&) = delete;
    ~LocalElement() { XmlElement_Destruct(this); }
};
bool Next(ResourceManager* manager, XmlElement& element) { return CallVirtual(manager->xml, &XmlParserTable::NextElement, &element); }

const Text* Attribute(const XmlElement& element, const char* name) {
    LocalText key(name);
    const auto* const found = element.attributes.Find(key);
    return found ? &found->value : nullptr;
}
bool Has(const XmlElement& element, const char* name) { return Attribute(element, name) != nullptr; }
int NumberOf(const XmlElement& element, const char* name, int otherwise) {
    const Text* const value = Attribute(element, name);
    return value ? Library_ToNumber(Letters(*value)) : otherwise;
}
void AssignIn(const ResourceManager* manager, Text* text, const Text* path) {  // in the folder set for the group
    LocalText whole([&](Text* t) { String_ConcatText(t, &manager->folder, path); });
    String_AssignString(text, &whole);
}
void ForgetError(ResourceManager* manager) {
    String_AssignC(&manager->error, "");
    manager->failed = false;
}
// What all kinds have. 0 if it is no good; a name that is there already gets the new path and attributes if the manager replaces.
template <class T> T* ReadCommon(ResourceManager* manager, const XmlElement* element, T* made, ResourceMap& map) {
    if (CallVirtual(manager, &ResourceManagerTable::ParseCommonResource, element, made, &map)) return made;
    if (!manager->wasThere || !manager->replaces) {
        Delete(made);
        return nullptr;
    }
    ForgetError(manager);
    T* const there = static_cast<T*>(*Resources_Named(&map, &made->id));
    String_AssignString(&there->path, &made->path);
    Attributes_Assign(&there->attributes, &made->attributes);
    Delete(made);
    return there;
}
}  // namespace

// The first fault is kept, with line and file while the list is read.
bool ResourceManager_Fail(ResourceManager* manager, const Text* error) {
    if (manager->failed) return false;
    manager->failed = true;
    if (!manager->xml) {
        String_AssignString(&manager->error, error);
        return false;
    }
    const int line = XMLParser_GetLineNumber(manager->xml);
    char number[16];
    Library_PrintNumber(number, "%d", line);
    String_AssignString(&manager->error, error);
    if (line > 0) {
        LocalText start(GameText(kOnLine));
        LocalText whole([&](Text* t) { String_Concat(t, &start, number); });
        String_AppendString(&manager->error, &whole);
    }
    if (Length(LocalText([&](Text* t) { XMLParser_GetFileName(manager->xml, t); })) == 0) return false;
    LocalText file([&](Text* t) { XMLParser_GetFileName(manager->xml, t); });
    LocalText start([&](Text* t) { String_ConcatLetters(t, GameText(kInFile), &file); });
    LocalText whole([&](Text* t) { String_Concat(t, &start, "'"); });
    String_AppendString(&manager->error, &whole);
    return false;
}
REPLACE(0x60A9D0, 4, ResourceManager_Fail, ecx, s0)

bool ResourceManager_ParseCommonResource(ResourceManager* manager, XmlElement* element, Resource* resource, ResourceMap* map) {
    manager->wasThere = false;
    const Text* path;
    {
        LocalText key("path");
        path = Attributes_Named(&element->attributes, &key);
    }
    if (Length(*path) == 0) return Fail(manager, kNoPath);
    Attributes_Assign(&resource->attributes, &element->attributes);
    resource->madeByProgram = false;
    if (Letters(*path)[0] == '!') {
        String_AssignString(&resource->path, path);
        if (Equal(*path, "!program")) resource->madeByProgram = true;
    } else AssignIn(manager, &resource->path, path);
    LocalText id;
    if (const Text* const given = Attribute(*element, "id")) {
        LocalText whole([&](Text* t) { String_ConcatText(t, &manager->prefix, given); });
        String_AssignString(&id, &whole);
    } else {
        LocalText file([&](Text* t) { File_GetFileName(t, &resource->path, true); });
        LocalText whole([&](Text* t) { String_ConcatText(t, &manager->prefix, &file); });
        String_AssignString(&id, &whole);
    }
    String_AssignString(&resource->group, &manager->group);
    String_AssignString(&resource->id, &id);
    AddedPlace place;
    {
        NewResource pair;
        String_Copy(&pair.id, &id);
        pair.resource = resource;
        Resources_Add(map, &place, &pair);
        String_Free(&pair.id);
    }
    if (!place.added) {
        manager->wasThere = true;
        return Fail(manager, kAlreadyDefined);
    }
    ResourceList* const list = manager->list;
    ResourceList_Insert(list, list->owner, list->end, &resource);
    return true;
}
REPLACE(0x60AC60, 12, ResourceManager_ParseCommonResource, ecx, s0, s1, s2)

bool ResourceManager_ParseSound(ResourceManager* manager, XmlElement* element) {
    auto* const made = static_cast<SoundResource*>(Library_New(sizeof(SoundResource)));
    Resource_Construct(made);
    made->table = kSoundResourceTable;
    made->kind = ResourceKind::Sound;
    made->sound = kNoSound;
    made->volume = -1;  // as the program has it
    made->pan = 0;
    SoundResource* const sound = ReadCommon(manager, element, made, manager->sounds);
    if (!sound) return false;
    if (const Text* const volume = Attribute(*element, "volume")) Library_ScanOne(Letters(*volume), "%lf", &sound->volume);
    if (const Text* const pan = Attribute(*element, "pan")) Library_ScanOne(Letters(*pan), "%d", &sound->pan);
    return true;
}
REPLACE(0x60B0B0, 4, ResourceManager_ParseSound, ecx, s0)

void ResourceManager_ReadIntegerList(const Text* text, Row<int>* numbers) {
    Integers_Clear(numbers);
    for (int at = 0;;) {
        const int number = Library_ToNumber(Letters(*text) + at);
        Integers_Add(numbers, &number);
        at = IndexOf(*text, ',', at);
        if (at == kNotFound) return;
        ++at;
    }
}
REPLACE_VOID(0x60B400, 0, ResourceManager_ReadIntegerList, s0, s1)

namespace {
using graphics::CellOrder;
bool ReadAnimation(ResourceManager* manager, const XmlElement& element, PictureResource* picture) {
    CellOrder kind = CellOrder::None;
    if (const Text* const name = Attribute(element, "anim")) {
        const auto is = [letters = Letters(*name)](const char* word) { return Library_CompareNoCase(letters, word) == 0; };
        if (is("none")) kind = CellOrder::None;
        else if (is("once")) kind = CellOrder::Once;
        else if (is("loop")) kind = CellOrder::Loop;
        else if (is("pingpong")) kind = CellOrder::ForthAndBack;
        else {
            Fail(manager, kInvalidAnimation);
            return false;
        }
    }
    graphics::AnimInfo& animation = picture->animation;
    animation.order = kind;
    if (kind == CellOrder::None) return true;
    const int cells = picture->rows > picture->columns ? picture->rows : picture->columns;
    animation.usualDelay = NumberOf(element, "framedelay", animation.usualDelay);
    const int first = NumberOf(element, "begindelay", 0), last = NumberOf(element, "enddelay", 0);
    if (const Text* const delays = Attribute(element, "perframedelay")) ResourceManager_ReadIntegerList(delays, &animation.delays);
    if (const Text* const frames = Attribute(element, "framemap")) ResourceManager_ReadIntegerList(frames, &animation.cells);
    Animation_Compute(&animation, cells, first, last);
    return true;
}
}  // namespace
bool ResourceManager_ParseImage(ResourceManager* manager, XmlElement* element) {
    auto* const made = static_cast<PictureResource*>(Library_New(sizeof(PictureResource)));
    PictureResource_Construct(made);
    PictureResource* const picture = ReadCommon(manager, element, made, manager->pictures);
    if (!picture) return false;
    picture->palette = !Has(*element, "nopal");
    picture->bits4444 = Has(*element, "a4r4g4b4");
    picture->onCard = Has(*element, "ddsurface");
    picture->dropsBits = Has(*element, "nobits") || (Program_Is3D(manager->program) && Has(*element, "nobits3d")) || (!Program_Is3D(manager->program) && Has(*element, "nobits2d"));
    picture->bits8888 = Has(*element, "a8r8g8b8");
    picture->divides = Has(*element, "minsubdivide");
    picture->findsAlpha = !Has(*element, "noalpha");
    if (const Text* const path = Attribute(*element, "alphaimage")) AssignIn(manager, &picture->alphaPath, path);
    constexpr std::uint32_t kWhite = 0xFFFFFF;
    picture->alphaColor = kWhite;
    if (const Text* const color = Attribute(*element, "alphacolor")) Library_ScanOne(Letters(*color), "%x", &picture->alphaColor);
    if (const Text* const variant = Attribute(*element, "variant")) String_AssignString(&picture->variant, variant);
    if (const Text* const path = Attribute(*element, "alphagrid")) AssignIn(manager, &picture->alphaGridPath, path);
    picture->rows = NumberOf(*element, "rows", 1);
    picture->columns = NumberOf(*element, "cols", 1);
    return ReadAnimation(manager, *element, picture);
}
REPLACE(0x60B480, 4, ResourceManager_ParseImage, ecx, s0)

bool ResourceManager_ParseFont(ResourceManager* manager, XmlElement* element) {
    FontResource* const made = ResourceManager_ConstructFontRes(static_cast<FontResource*>(Library_New(sizeof(FontResource))));
    made->font = made->picture = nullptr;
    FontResource* const font = ReadCommon(manager, element, made, manager->fonts);
    if (!font) return false;
    if (const Text* const path = Attribute(*element, "image")) String_AssignString(&font->picturePath, path);
    if (const Text* const tags = Attribute(*element, "tags")) String_AssignString(&font->tags, tags);
    constexpr const char* kOfWindows = "!sys:";
    constexpr int kOfWindowsLetters = 5;
    font->ofWindows = StartsWith(font->path, kOfWindows);
    if (!font->ofWindows) return true;
    {
        LocalText name([&](Text* t) { String_Part(t, &font->path, kOfWindowsLetters, kWhole); });
        String_AssignString(&font->path, &name);
    }
    const Text* const size = Attribute(*element, "size");
    if (!size) return Fail(manager, kNoFontSize);
    font->size = Library_ToNumber(Letters(*size));
    if (font->size <= 0) return Fail(manager, kNoFontSize);
    font->bold = Has(*element, "bold");
    font->italic = Has(*element, "italic");
    font->shadow = Has(*element, "shadow");
    font->underlined = Has(*element, "underline");
    return true;
}
REPLACE(0x60C3B0, 4, ResourceManager_ParseFont, ecx, s0)

// Folder and start of the names for what follows; each stays until it is set again.
bool ResourceManager_ParseSetDefaults(ResourceManager* manager, XmlElement* element) {
    if (const Text* const path = Attribute(*element, "path")) {
        LocalText folder([&](Text* t) { File_RemoveTrailingSlash(t, path); });
        LocalText whole([&](Text* t) { String_ConcatChar(t, &folder, '/'); });
        String_AssignString(&manager->folder, &whole);
    }
    if (const Text* const prefix = Attribute(*element, "idprefix")) {
        LocalText start([&](Text* t) { File_RemoveTrailingSlash(t, prefix); });
        String_AssignString(&manager->prefix, &start);
    }
    return true;
}
REPLACE(0x60CA10, 4, ResourceManager_ParseSetDefaults, ecx, s0)

bool ResourceManager_ParseResources(ResourceManager* manager) {
    using Reader = Entry<bool(XmlElement* element)> ResourceManagerTable::*;
    constexpr struct { const char* name; Reader reader; } kElements[] = {{"Image", &ResourceManagerTable::ParseImage}, {"Sound", &ResourceManagerTable::ParseSound}, {"Font", &ResourceManagerTable::ParseFont}, {"SetDefaults", &ResourceManagerTable::ParseSetDefaults}};
    for (;;) {
        LocalElement element;
        if (!Next(manager, element)) return false;
        if (element.kind == XmlKind::Letters) return Refuse(manager, kElementNotExpected, element.value);
        if (element.kind == XmlKind::End) return true;
        if (element.kind != XmlKind::Start) continue;
        Reader reader = nullptr;
        for (const auto& known : kElements)
            if (!reader && Equal(element.value, known.name)) reader = known.reader;
        if (!reader) return Refuse(manager, kInvalidSection, element.value);
        if (!CallVirtual(manager, reader, &element) || !Next(manager, element)) return false;
        if (element.kind != XmlKind::End) return Fail(manager, kUnexpectedElement);
    }
}
REPLACE(0x60CC40, 0, ResourceManager_ParseResources, ecx)

namespace {
void ReadGroups(ResourceManager* manager) {
    for (;;) {
        LocalElement element;
        if (!Next(manager, element)) return;
        if (element.kind == XmlKind::Start) {
            if (!Equal(element.value, "Resources")) {
                Refuse(manager, kInvalidSection, element.value);
                return;
            }
            {
                LocalText id("id");
                String_AssignString(&manager->group, Attributes_Named(&element.attributes, &id));
            }
            manager->list = Groups_Named(&manager->groups, &manager->group);
            if (Length(manager->group) == 0) {
                Fail(manager, kNoGroupName);
                return;
            }
            if (!CallVirtual(manager, &ResourceManagerTable::ParseResources)) return;
        } else if (element.kind == XmlKind::Letters) {
            Refuse(manager, kElementNotExpected, element.value);
            return;
        }
    }
}
void FailAsReader(ResourceManager* manager) {
    LocalText error([&](Text* t) { XMLParser_GetErrorText(manager->xml, t); });
    ResourceManager_Fail(manager, &error);
}
}  // namespace
bool ResourceManager_DoParseResources(ResourceManager* manager) {
    if (!XMLParser_HasFailed(manager->xml)) ReadGroups(manager);
    if (XMLParser_HasFailed(manager->xml)) FailAsReader(manager);
    Delete(manager->xml);
    manager->xml = nullptr;
    return !manager->failed;
}
REPLACE(0x60D330, 0, ResourceManager_DoParseResources, ecx)
// Another top element is a fault, yet everything is read.
bool ResourceManager_ParseList(ResourceManager* manager, const Text* path) {
    manager->xml = XMLParser_Construct(static_cast<XmlParser*>(Library_New(sizeof(XmlParser))));
    if (!CallVirtual(manager->xml, &ParserTable::OpenFile, path)) {
        LocalText error([&](Text* t) { String_ConcatLetters(t, GameText(kFileNotFound), path); });
        ResourceManager_Fail(manager, &error);
    }
    LocalElement element;
    while (!XMLParser_HasFailed(manager->xml)) {
        if (!Next(manager, element)) FailAsReader(manager);
        if (element.kind != XmlKind::Start) continue;
        if (!Equal(element.value, "ResourceManifest")) break;
        return ResourceManager_DoParseResources(manager);
    }
    Fail(manager, kNoManifest);
    return ResourceManager_DoParseResources(manager);
}
REPLACE(0x60D780, 4, ResourceManager_ParseList, ecx, s0)
}  // namespace pvzre
