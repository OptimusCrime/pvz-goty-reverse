// What a font's description says: counted by the fonts that use it (re/framework_fonts.md).
#include "framework/tables/file_tables.h"
#include "framework/tables/virtual_call.h"
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/graphics/font_shared.h"
#include "framework/tables/our_graphics_tables.h"

namespace pvzre {  // written elsewhere
struct CommandParser; void DescParser_Destruct(CommandParser* parser);
struct CommandParser; CommandParser* DescParser_Construct(CommandParser* parser);
}  // namespace pvzre

namespace pvzre::graphics {
namespace {
constexpr GameTextAt kUndefinedLayer{0x6FD998};

using DefineMap = Tree<Text, Element*>;
using LayerMap = Tree<Text, FontLayer*>;
static_assert(containers::kSameNodes<LayerMap::Node, containers::StringIntMap>);
using LetterMap = Tree<char, char>;
static_assert(In32Bits(offsetof(LayerMap::Node, value) == 0x28));

inline void DescParser_Construct(void* parser) { return Same<void>(static_cast<CommandParser* (*)(CommandParser*)>(pvzre::DescParser_Construct), parser); }
inline void DescParser_Destruct(void* parser) { return Same<void>(static_cast<void (*)(CommandParser*)>(pvzre::DescParser_Destruct), parser); }
inline void Mapped_Construct(LetterMap* map, const char* order, const char* room) { return Same<void>(containers::LetterMap_Construct, map, order, room); }
inline void Mapped_Destruct(LetterMap* map) { return Same<void>(containers::LetterMap_FreeAll, map); }
inline void LayersByName_Construct(LayerMap* map, const char* order, const char* room) { return Same<void>(containers::StringBoolMap_Construct, map, order, room); }
inline void LayersByName_Destruct(LayerMap* map) { return Same<void>(containers::StringIntMap_FreeAll, map); }
inline void Layers_Construct(Chain<FontLayer>* list) { return Same<void>(containers::FontLayerList_Construct, list); }
inline void Layers_Destruct(Chain<FontLayer>* list) { return Same<void>(containers::FontLayerList_Destruct, list); }
inline void LayersByName_Find(LayerMap* map, TreePlace<LayerMap::Node>* found, const Text* name) { return Same<void>(containers::StringIntMap_Find, map, found, name); }
struct NamedLayer { Text name; FontLayer* layer; };
inline void LayersByName_Add(LayerMap* map, TreeAdded<LayerMap::Node>* added, const NamedLayer* layer) { return Same<void>(containers::StringIntMap_Add, map, added, layer); }
inline void Layers_Insert(Chain<FontLayer>* list, void* owner, ChainNode<FontLayer>* place, const FontLayer* layer) { pvzre::containers::FontLayerList_Insert(reinterpret_cast<containers::FontLayerList*>(list), containers::PlaceAt<containers::FontLayerList::Place>(owner, place), reinterpret_cast<const containers::FontLayerList::Value*>(layer)); }
}  // namespace

FontData* FontData_Construct(FontData* data) {
    DescParser_Construct(data);
    data->table = kFontDataTable;
    Mapped_Construct(&data->mapped, &kEmpty, &kEmpty);
    Layers_Construct(&data->layers);
    LayersByName_Construct(reinterpret_cast<LayerMap*>(&data->layersByName), &kEmpty, &kEmpty);
    MakeEmpty(data->file);
    MakeEmpty(data->errorHeading);
    data->loaded = false;
    data->program = nullptr;
    data->users = data->defaultPointSize = 0;
    return data;
}
REPLACE(0x5A2200, 0, FontData_Construct, ecx)

void FontData_FreeMapped(LetterMap* map) { FreeMap(map, Mapped_Destruct); }
REPLACE_VOID(0x5A2330, 0, FontData_FreeMapped, ecx)

void FontData_FreeLayersByName(LayerMap* map) { FreeMap(map, LayersByName_Destruct); }
REPLACE_VOID(0x5A23A0, 0, FontData_FreeLayersByName, ecx)

void FontData_Destruct(FontData* data) {
    data->table = kFontDataTable;
    for (DefineMap::Node& define : *reinterpret_cast<DefineMap*>(&data->names)) {
        Text name;  // the original copies the entry
        String_Copy(&name, &define.key);
        if (define.value) CallVirtual(define.value, &DeletableTable::Delete, 1);
        String_Free(&name);
    }
    String_Free(&data->errorHeading);
    String_Free(&data->file);
    FontData_FreeLayersByName(reinterpret_cast<LayerMap*>(&data->layersByName));
    Layers_Destruct(&data->layers);
    FontData_FreeMapped(&data->mapped);
    DescParser_Destruct(data);
}
REPLACE_VOID(0x5A2410, 0, FontData_Destruct, ecx)

FontData* FontData_Delete(FontData* data, int how) { return DeleteWith(data, how, FontData_Destruct); }
REPLACE(0x5A2300, 4, FontData_Delete, ecx, s0)

FontData* FontData_Ref(FontData* data) {
    ++data->users;
    return data;
}
REPLACE(0x5A2630, 0, FontData_Ref, ecx)

void FontData_DeRef(FontData* data) {
    if (--data->users == 0) CallVirtual(data, &DeletableTable::Delete, 1);
}
REPLACE_VOID(0x5A2650, 0, FontData_DeRef, ecx)

bool FontData_DataToLayer(FontData* data, const Element* element, FontLayer** layer) {
    *layer = nullptr;
    if (element->isList) return false;
    Text name;
    String_ToUpper(&name, &element->text);
    LayerMap& layers = *reinterpret_cast<LayerMap*>(&data->layersByName);
    TreePlace<LayerMap::Node> found;
    LayersByName_Find(&layers, &found, &name);
    const bool known = found.node != layers.head;
    if (known) *layer = found.node->value;
    else {
        Text what;
        String_FromC(&what, kUndefinedLayer);
        CallVirtual(data, &CommandParserTable::Error, &what);
        String_Free(&what);
    }
    String_Free(&name);
    return known;
}
REPLACE(0x5A2880, 8, FontData_DataToLayer, ecx, s0, s1)

// A new last layer, empty or like another.
FontLayer* FontData_AddLayer(FontData* data, const FontLayer* like) {
    FontLayer made;
    if (like) FontLayer_ConstructCopy(&made, like);
    else FontLayer_Construct(&made, data);
    Layers_Insert(&data->layers, &data->layers, data->layers.end, &made);
    FontLayer_Destruct(&made);
    return &data->layers.end->before->value;
}
// No, if another layer has the name.
bool FontData_NameLayer(FontData* data, FontLayer* layer, const Text& name) {
    NamedLayer entry;
    String_Copy(&entry.name, &name);
    entry.layer = layer;
    TreeAdded<LayerMap::Node> added;
    LayersByName_Add(reinterpret_cast<LayerMap*>(&data->layersByName), &added, &entry);
    String_Free(&entry.name);
    return added.isNew;
}
}  // namespace pvzre::graphics
