// The layers of a font and their letters (re/framework_fonts.md).
#include "framework/tables/picture_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/containers/game_lists.h"
#include "game_data.h"
#include "framework/graphics/font_shared.h"

namespace pvzre {  // written elsewhere
struct Program; void* SexyAppBase_CopyImage(Program* program, void* picture);
}  // namespace pvzre

namespace pvzre::graphics {
static_assert(sizeof(containers::FontLayer) == sizeof(FontLayer) && sizeof(containers::ActiveFontLayer) == sizeof(ActiveFontLayer));
namespace {
constexpr GamePlace<void> kActiveLayerTable{0x6FDF40};
constexpr Colour kNothing = {0, 0, 0, 0};

using KerningMap = Tree<char, int>;
using PlaceMap = Tree<char, Rect>;
using LetterAdded = TreeAdded<CharMap::Node>;
// Order and room are the empty objects of the library that sort and give memory.
inline void Kerning_Construct(KerningMap* map, const char* order, const char* room) { return Same<void>(containers::KerningMap_Construct, map, order, room); }
inline void Kerning_Destruct(KerningMap* map) { return Same<void>(containers::KerningMap_FreeAll, map); }
inline void Kerning_ConstructCopy(KerningMap* map, const KerningMap* from) { return Same<void>(containers::KerningMap_ConstructCopy, map, from); }
inline void Letters_Construct(CharMap* map, const char* order, const char* room) { return Same<void>(containers::CharDataMap_Construct, map, order, room); }
inline void Letters_ConstructCopy(CharMap* map, const CharMap* from) { return Same<void>(containers::CharDataMap_ConstructCopy, map, from); }
inline void Letters_Destruct(CharMap* map) { return Same<void>(containers::CharDataMap_FreeAll, map); }
inline void Letters_Add(CharMap* map, LetterAdded* added, const NamedChar* letter) { return Same<void>(containers::CharDataMap_Add, map, added, letter); }
inline void Places_Construct(PlaceMap* map, const char* order, const char* room) { return Same<void>(containers::LetterRectMap_Construct, map, order, room); }
inline void Places_ConstructCopy(PlaceMap* map, const PlaceMap* from) { return Same<void>(containers::LetterRectMap_ConstructCopy, map, from); }
inline void Places_Destruct(PlaceMap* map) { return Same<void>(containers::LetterRectMap_FreeAll, map); }
inline void Settings_Construct(void* map) { return Same<void>(containers::GameStringMap_Construct, map); }
inline void Settings_ConstructCopy(void* map, const void* from) { return Same<void>(containers::StringMap_ConstructCopy, map, from); }
inline void Settings_Destruct(void* map) { return Same<void>(containers::GameStringMap_Destruct, map); }
inline Image* Program_CopyImage(void* program, const Image* image) { return Same<Image*>(SexyAppBase_CopyImage, program, image); }

void Copy(CharData* data, const CharData& from) {
    data->image = from.image;
    data->x = from.x;
    data->y = from.y;
    Kerning_ConstructCopy(&data->kerning, &from.kerning);
    data->width = from.width;
    data->order = from.order;
}
}  // namespace

CharData* CharData_Construct(CharData* data) {
    data->image = {};
    data->x = data->y = 0;
    Kerning_Construct(&data->kerning, &kEmpty, &kEmpty);
    data->width = data->order = 0;
    return data;
}
REPLACE(0x5A1AC0, 0, CharData_Construct, ecx)

void CharData_Destruct(CharData* data) { FreeMap(&data->kerning, Kerning_Destruct); }
REPLACE_VOID(0x5A2150, 0, CharData_Destruct, ecx)

// The same for a letter with its record, as they lie in the map.
void CharData_Destroy(NamedChar* letter) { CharData_Destruct(&letter->data); }
REPLACE_VOID(0x5A21D0, 0, CharData_Destroy, ecx)

FontLayer* FontLayer_Construct(FontLayer* layer, FontData* data) {
    Settings_Construct(&layer->settings);
    MakeEmpty(layer->name);
    Texts_Construct(&layer->requiredTags);
    Texts_Construct(&layer->excludedTags);
    Letters_Construct(&layer->letters, &kEmpty, &kEmpty);
    SharedImageRef_ConstructEmpty(&layer->picture);
    MakeEmpty(layer->pictureName);
    layer->data = data;
    layer->mode = kModeOfCanvas;
    layer->x = layer->y = 0;
    layer->spacing = 0;
    layer->minPoint = layer->maxPoint = kNoLimit;
    layer->pointSize = 0;
    layer->ascent = layer->ascentPadding = layer->height = layer->defaultHeight = 0;
    layer->factor = g_white;
    layer->addition = kNothing;
    layer->lineSpacingOffset = layer->order = 0;
    layer->alphaCorrection = true;
    return layer;
}
REPLACE(0x5A1B30, 4, FontLayer_Construct, ecx, s0)

void FontLayer_FreeMap(CharMap* letters) { FreeMap(letters, Letters_Destruct); }
REPLACE_VOID(0x5A1D20, 0, FontLayer_FreeMap, ecx)

// Everything but the name of the picture's file.
FontLayer* FontLayer_ConstructCopy(FontLayer* layer, const FontLayer* from) {
    layer->data = from->data;
    Settings_ConstructCopy(&layer->settings, &from->settings);
    String_Copy(&layer->name, &from->name);
    Texts_ConstructCopy(&layer->requiredTags, &from->requiredTags);
    Texts_ConstructCopy(&layer->excludedTags, &from->excludedTags);
    Letters_ConstructCopy(&layer->letters, &from->letters);
    layer->factor = from->factor;
    layer->addition = from->addition;
    SharedImageRef_ConstructCopy(&layer->picture, &from->picture);
    MakeEmpty(layer->pictureName);
    layer->mode = from->mode;
    layer->x = from->x;
    layer->y = from->y;
    layer->spacing = from->spacing;
    layer->minPoint = from->minPoint;
    layer->maxPoint = from->maxPoint;
    layer->pointSize = from->pointSize;
    layer->ascent = from->ascent;
    layer->ascentPadding = from->ascentPadding;
    layer->height = from->height;
    layer->defaultHeight = from->defaultHeight;
    layer->lineSpacingOffset = from->lineSpacingOffset;
    layer->order = from->order;
    layer->alphaCorrection = from->alphaCorrection;
    return layer;
}
REPLACE(0x5A1D90, 4, FontLayer_ConstructCopy, ecx, s0)

void FontLayer_Destruct(FontLayer* layer) {
    String_Free(&layer->pictureName);
    SharedImageRef_Destruct(&layer->picture);
    FontLayer_FreeMap(&layer->letters);
    Texts_Free(&layer->excludedTags);
    Texts_Free(&layer->requiredTags);
    String_Free(&layer->name);
    Settings_Destruct(&layer->settings);
}
REPLACE_VOID(0x5A7000, 0, FontLayer_Destruct, ecx)

// A letter the layer does not have is entered empty.
CharData* FontLayer_GetCharData(FontLayer* layer, char letter) {
    if (CharMap::Node* known = layer->letters.Find(letter)) return &known->value;
    CharData empty;
    CharData_Construct(&empty);
    NamedChar named{};  // the bytes behind the letter are copied, too
    named.letter = letter;
    Copy(&named.data, empty);
    LetterAdded added;
    Letters_Add(&layer->letters, &added, &named);
    CharData_Destruct(&named.data);
    CharData_Destruct(&empty);
    return &added.place.node->value;
}
REPLACE(0x5A1FE0, 4, FontLayer_GetCharData, ecx, s0)

ActiveFontLayer* ActiveFontLayer_Construct(ActiveFontLayer* active) {
    active->table = kActiveLayerTable;
    Places_Construct(&active->places, &kEmpty, &kEmpty);
    active->picture = nullptr;
    active->ownsPicture = false;
    return active;
}
REPLACE(0x5A76F0, 0, ActiveFontLayer_Construct, ecx)

void ActiveFontLayer_FreeMap(PlaceMap* map) { FreeMap(map, Places_Destruct); }
REPLACE_VOID(0x5A7770, 0, ActiveFontLayer_FreeMap, ecx)

ActiveFontLayer* ActiveFontLayer_ConstructCopy(ActiveFontLayer* active, const ActiveFontLayer* from) {
    active->table = kActiveLayerTable;
    active->layer = from->layer;
    active->picture = from->picture;
    active->ownsPicture = from->ownsPicture;
    Places_ConstructCopy(&active->places, &from->places);
    if (active->ownsPicture) active->picture = Program_CopyImage(active->layer->data->program, active->picture);
    return active;
}
REPLACE(0x5A77D0, 4, ActiveFontLayer_ConstructCopy, ecx, s0)

void ActiveFontLayer_Destruct(ActiveFontLayer* active) {
    active->table = kActiveLayerTable;
    if (active->ownsPicture && active->picture) CallVirtual(active->picture, &PictureTable::Delete, 1);
    ActiveFontLayer_FreeMap(&active->places);
}
REPLACE_VOID(0x5A7890, 0, ActiveFontLayer_Destruct, ecx)

ActiveFontLayer* ActiveFontLayer_Delete(ActiveFontLayer* active, int how) { return DeleteWith(active, how, ActiveFontLayer_Destruct); }
REPLACE(0x5A7740, 4, ActiveFontLayer_Delete, ecx, s0)
}  // namespace pvzre::graphics
