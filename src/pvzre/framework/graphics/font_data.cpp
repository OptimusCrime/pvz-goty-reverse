// What a font's description says: counted by the fonts that use it (re/framework_fonts.md).
#include "framework/graphics/font_shared.h"
#include "game/object_calls.h"

namespace pvzre::graphics {
namespace {
void* const kDataTable = reinterpret_cast<void*>(0x6FDF08);
const char* const kUndefinedLayer = reinterpret_cast<const char*>(0x6FD998);

using DefineMap = Tree<Text, Element*>;
using LayerMap = Tree<Text, FontLayer*>;
using LetterMap = Tree<char, char>;
static_assert(offsetof(LayerMap::Node, value) == 0x28);

THIS_AND(0x6101C0, void, DescParser_Construct, (void* parser), )
THIS_AND(0x6102A0, void, DescParser_Destruct, (void* parser), )
THIS_AND(0x5C0D90, void, Mapped_Construct, (LetterMap* map, const char* order, const char* room), STACK(2) STACK(1))
THIS_AND(0x5C11F0, void, Mapped_Destruct, (LetterMap* map), )
THIS_AND(0x5E7080, void, LayersByName_Construct, (LayerMap* map, const char* order, const char* room), STACK(2) STACK(1))
THIS_AND(0x61BCD0, void, LayersByName_Destruct, (LayerMap* map), )
THIS_AND(0x5BE4D0, void, Layers_Construct, (Chain<FontLayer>* list), )
THIS_AND(0x5BE550, void, Layers_Destruct, (Chain<FontLayer>* list), )
THIS_AND(0x5E3970, void, LayersByName_Find, (LayerMap* map, TreePlace<LayerMap::Node>* found, const Text* name), STACK(2) STACK(1))
struct NamedLayer { Text name; FontLayer* layer; };
THIS_AND(0x5BE640, void, LayersByName_Add, (LayerMap* map, TreeAdded<LayerMap::Node>* added, const NamedLayer* layer), STACK(2) STACK(1))
THIS_AND(0x5C1300, void, Layers_Insert, (Chain<FontLayer>* list, void* owner, ChainNode<FontLayer>* place, const FontLayer* layer), STACK(3) STACK(2) STACK(1))
}  // namespace

FontData* FontData_Construct(FontData* data) {
    DescParser_Construct(data);
    data->table = kDataTable;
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
    data->table = kDataTable;
    for (DefineMap::Node& define : *reinterpret_cast<DefineMap*>(&data->defines)) {
        Text name;  // the original copies the entry
        String_Copy(&name, &define.key);
        if (define.value) CallVirtual<void*>(define.value, kDelete, 1);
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
    if (--data->users == 0) CallVirtual<void*>(data, kDelete, 1);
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
        CallVirtual<bool>(data, kParserError, static_cast<const Text*>(&what));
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
