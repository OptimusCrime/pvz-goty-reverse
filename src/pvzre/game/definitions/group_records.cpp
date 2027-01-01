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
inline void AnimInfo_Construct(void* cells) { return Same<void>(static_cast<graphics::AnimInfo* (*)(graphics::AnimInfo*)>(pvzre::graphics::AnimInfo_Construct), cells); }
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

ResourceRecord* ResourceRecord_Construct(ResourceRecord* record) {
    record->table = g_recordTable;
    MakeEmpty(record->id);
    MakeEmpty(record->group);
    MakeEmpty(record->path);
    AttributeMap_Construct(&record->attributes);
    return record;
}
REPLACE(0x51F660, 4, ResourceRecord_Construct, s0)

void ResourceRecord_Destruct(ResourceRecord* record) {
    record->table = g_recordTable;
    AttributeMap_Free(&record->attributes);
    Library_Delete(record->attributes);
    FreeText(record->path);
    FreeText(record->group);
    FreeText(record->id);
}
REPLACE_VOID(0x51F4C0, 0, ResourceRecord_Destruct, ecx)

ResourceRecord* ResourceRecord_Delete(ResourceRecord* record, int how) {
    ResourceRecord_Destruct(record);
    if (how & 1) Library_Delete(record);
    return record;
}
REPLACE(0x51F620, 4, ResourceRecord_Delete, ecx, s0)

PictureRecord* PictureRecord_Construct(PictureRecord* record) {
    ResourceRecord_Construct(record);
    record->table = g_pictureTable;
    SharedImageRef_ConstructEmpty(&record->picture);
    MakeEmpty(record->alphaPicture);
    MakeEmpty(record->alphaGrid);
    MakeEmpty(record->variant);
    AnimInfo_Construct(&record->cells);
    record->kind = ResourceKind::Picture;
    return record;
}
REPLACE(0x51F580, 4, PictureRecord_Construct, s0)

// Its four lists of numbers, the last one first: which cell when, and for how long.
void Picture_FreeAnimData(CellMovement* cells) {
    for (int i = 3; i >= 0; --i) {
        NumberList& list = cells->lists[i];
        const bool grows = i % 2 != 0;  // the other two have a fixed size and are left as they are
        if (list.items || !grows) Library_Delete(list.items);
        if (grows) list.items = list.end = list.roomEnd = nullptr;
    }
}
REPLACE_VOID(0x51F6D0, 0, Picture_FreeAnimData, esi)

void PictureRecord_Destruct(PictureRecord* record) {
    Picture_FreeAnimData(&record->cells);
    FreeText(record->variant);
    FreeText(record->alphaGrid);
    FreeText(record->alphaPicture);
    SharedImageRef_Destruct(&record->picture);
    ResourceRecord_Destruct(record);
}
REPLACE_VOID(0x51F720, 4, PictureRecord_Destruct, s0)

PictureRecord* PictureRecord_Delete(PictureRecord* record, int how) {
    PictureRecord_Destruct(record);
    if (how & 1) Library_Delete(record);
    return record;
}
REPLACE(0x51F640, 4, PictureRecord_Delete, ecx, s0)

// A picture that the program itself has loaded: later requests find it by its name.
void Resources_EnterPicture(ResourceManager* manager, const Text* name, const SharedPicture* picture) {
    PictureRecord* const record = PictureRecord_Construct(static_cast<PictureRecord*>(Library_New(sizeof(PictureRecord))));
    SharedImageRef_Assign(&record->picture, picture);
    String_AssignPart(&record->path, name, 0, kToTheEnd);
    struct Entry { OwnText name; ResourceRecord* record; } entry;
    String_AssignPart(&entry.name, name, 0, kToTheEnd);
    entry.record = record;
    char added[12];
    PictureMap_FindOrAdd(&manager->pictures, added, &entry);
}
REPLACE_VOID(0x5216B0, 8, Resources_EnterPicture, s0, edi, s1)
}  // namespace definitions
}  // namespace pvzre
