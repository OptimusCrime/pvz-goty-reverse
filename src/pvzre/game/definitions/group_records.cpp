// What the list keeps of each picture, sound and font: made empty, freed, entered (re/resources.md, re/data_details.md).
#include "framework/containers/container_functions.h"
#include "framework/graphics/graphics_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/definitions/group_shared.h"

namespace pvzre {
namespace definitions {
inline void* AttributeMap_Construct(void* map) { return Same<void*>(containers::GameStringMap_ConstructAgain, map); }
inline void AttributeMap_Free(void* map) { return Same<void>(containers::GameStringMap_FreeAll, map); }
inline void* PictureMap_FindOrAdd(void* map, void* result, const void* entry) { return Same<void*>(containers::GameStringIntMap_AddAgain, map, result, entry); }

namespace {
inline constexpr GamePlace<const void> g_recordTable{0x701FF8};
inline constexpr GamePlace<const void> g_pictureTable{0x702004};
constexpr int kToTheEnd = -1;

void MakeEmpty(Text& text) {
    text.capacity = kLettersInside;
    text.size = 0;
    text.inside[0] = 0;
}
void FreeText(Text& text) {
    FreeLetters(text);
    MakeEmpty(text);
}
}  // namespace

Resource* ResourceRecord_Construct(Resource* record) {
    record->table = g_recordTable;
    MakeEmpty(record->id);
    MakeEmpty(record->group);
    MakeEmpty(record->path);
    AttributeMap_Construct(&record->attributes);
    return record;
}
REPLACE(0x51F660, 4, ResourceRecord_Construct, s0)

void ResourceRecord_Destruct(Resource* record) {
    record->table = g_recordTable;
    AttributeMap_Free(&record->attributes);
    Library_Delete(record->attributes.owner);
    FreeText(record->path);
    FreeText(record->group);
    FreeText(record->id);
}
REPLACE_VOID(0x51F4C0, 0, ResourceRecord_Destruct, ecx)

Resource* ResourceRecord_Delete(Resource* record, int how) {
    ResourceRecord_Destruct(record);
    if (how & 1) Library_Delete(record);
    return record;
}
REPLACE(0x51F620, 4, ResourceRecord_Delete, ecx, s0)

PictureResource* PictureRecord_Construct(PictureResource* record) {
    ResourceRecord_Construct(record);
    record->table = g_pictureTable;
    SharedImageRef_ConstructEmpty(&record->picture);
    MakeEmpty(record->alphaPath);
    MakeEmpty(record->alphaGridPath);
    MakeEmpty(record->variant);
    graphics::AnimInfo_Construct(&record->animation);
    record->kind = ResourceKind::Picture;
    return record;
}
REPLACE(0x51F580, 4, PictureRecord_Construct, s0)

// Its two rows of numbers: which cell when, and for how long.
void Picture_FreeAnimData(graphics::AnimInfo* cells) {
    for (Row<int>* const row : {&cells->cells, &cells->delays}) {
        if (row->first) Library_Delete(row->first);
        row->first = row->behind = row->room = nullptr;
        Library_Delete(row->owner);
    }
}
REPLACE_VOID(0x51F6D0, 0, Picture_FreeAnimData, esi)

void PictureRecord_Destruct(PictureResource* record) {
    Picture_FreeAnimData(&record->animation);
    FreeText(record->variant);
    FreeText(record->alphaGridPath);
    FreeText(record->alphaPath);
    SharedImageRef_Destruct(&record->picture);
    ResourceRecord_Destruct(record);
}
REPLACE_VOID(0x51F720, 4, PictureRecord_Destruct, s0)

PictureResource* PictureRecord_Delete(PictureResource* record, int how) {
    PictureRecord_Destruct(record);
    if (how & 1) Library_Delete(record);
    return record;
}
REPLACE(0x51F640, 4, PictureRecord_Delete, ecx, s0)

// A picture that the program itself has loaded: later requests find it by its name.
void Resources_EnterPicture(ResourceManager* manager, const Text* name, const PictureRef* picture) {
    PictureResource* const record = PictureRecord_Construct(static_cast<PictureResource*>(Library_New(sizeof(PictureResource))));
    SharedImageRef_Assign(&record->picture, picture);
    String_AssignPart(&record->path, name, 0, kToTheEnd);
    struct Entry { OwnText name; Resource* record; } entry;
    String_AssignPart(&entry.name, name, 0, kToTheEnd);
    entry.record = record;
    char added[12];
    PictureMap_FindOrAdd(&manager->pictures, added, &entry);
}
REPLACE_VOID(0x5216B0, 8, Resources_EnterPicture, s0, edi, s1)
}  // namespace definitions
}  // namespace pvzre
