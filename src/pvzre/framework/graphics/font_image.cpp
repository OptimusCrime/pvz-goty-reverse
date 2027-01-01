// The font of pictures: its life, size, tags and the widths of its letters (re/framework_fonts.md).
#include <algorithm>

#include "framework/tables/file_tables.h"
#include "framework/tables/font_tables.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/graphics/font_shared.h"
#include "framework/library.h"

namespace pvzre {  // written elsewhere
struct CommandParser; struct DataElement; Text* DescParser_DataElementToText(CommandParser* parser, Text* result, const DataElement* element, bool inner);
}  // namespace pvzre

namespace pvzre::graphics {
namespace {
constexpr GamePlace<void> kImageFontTable{0x6FDF4C};
constexpr GameTextAt kNoText{0x6EB2E8};

using ActiveList = Chain<ActiveFontLayer>;
inline void Active_Construct(ActiveList* list) { return Same<void>(containers::ActiveLayerList_Construct, list); }
inline void Active_ConstructCopy(ActiveList* list, const ActiveList* from) { return Same<void>(containers::ActiveLayerList_Assign, list, from); }
inline void Active_Destruct(ActiveList* list) { return Same<void>(containers::ActiveLayerList_FreeAll, list); }
inline void DescParser_DataElementToText(void* parser, Text* text, void* element, bool quoted) { return Same<void>(static_cast<Text* (*)(CommandParser*, Text*, const DataElement*, bool)>(pvzre::DescParser_DataElementToText), parser, text, element, quoted); }

// What all kinds of construction begin with.
void Begin(ImageFont* font) {
    Font_Construct(font);
    font->table = kImageFontTable;
    Texts_Construct(&font->tags);
    Active_Construct(&font->active);
    font->scale = 1;
    font->data = FontData_Ref(FontData_Construct(static_cast<FontData*>(Library_New(sizeof(FontData)))));
}
void Finish(ImageFont* font) {
    font->pointSize = font->data->defaultPointSize;
    font->allLayers = false;
    ImageFont_GenerateActiveFontLayers(font);
    font->activeValid = true;
}

// By the size of a letter's width; half and a bit more is rounded away from nothing.
int Rounded(double value) {
    constexpr double kHalf = 0.501;
    return static_cast<int>(value < 0 ? value - kHalf : value + kHalf);
}
}  // namespace

ImageFont* ImageFont_Construct(ImageFont* font) {
    Begin(font);
    return font;
}
REPLACE(0x5A7970, 0, ImageFont_Construct, ecx)

ImageFont* ImageFont_ConstructFromFile(ImageFont* font, void* program, const Text* file) {
    Begin(font);
    FontData_Load(font->data, program, file);
    Finish(font);
    font->whitePictures = false;
    return font;
}
REPLACE(0x5A7AA0, 8, ImageFont_ConstructFromFile, ecx, s0, s1)

// One picture and a file of widths, as older games had them.
ImageFont* ImageFont_ConstructLegacy(ImageFont* font, Image* picture, const Text* file) {
    Begin(font);
    FontData_LoadLegacy(font->data, picture, file);
    Finish(font);
    return font;
}
REPLACE(0x5A7D20, 8, ImageFont_ConstructLegacy, ecx, s0, s1)

ImageFont* ImageFont_ConstructCopy(ImageFont* font, const ImageFont* from) {
    Font_ConstructCopy(font, from);
    font->table = kImageFontTable;
    font->data = from->data;
    font->pointSize = from->pointSize;
    Texts_ConstructCopy(&font->tags, &from->tags);
    font->allLayers = from->allLayers;
    font->activeValid = from->activeValid;
    Active_Construct(&font->active);
    font->scale = from->scale;
    font->whitePictures = from->whitePictures;
    FontData_Ref(font->data);
    if (font->activeValid) Active_ConstructCopy(&font->active, &from->active);
    return font;
}
REPLACE(0x5A7BF0, 4, ImageFont_ConstructCopy, ecx, s0)

void ImageFont_Destruct(ImageFont* font) {
    font->table = kImageFontTable;
    FontData_DeRef(font->data);
    FreeMap(&font->active, Active_Destruct);
    Texts_Free(&font->tags);
    Font_Destruct(font);
}
REPLACE_VOID(0x5A7E70, 0, ImageFont_Destruct, ecx)

ImageFont* ImageFont_Delete(ImageFont* font, int how) { return DeleteWith(font, how, ImageFont_Destruct); }
REPLACE(0x5A7A70, 4, ImageFont_Delete, ecx, s0)

ImageFont* ImageFont_Duplicate(const ImageFont* font) { return ImageFont_ConstructCopy(static_cast<ImageFont*>(Library_New(sizeof(ImageFont))), font); }
REPLACE(0x5AA280, 0, ImageFont_Duplicate, ecx)

std::uint8_t ImageFont_GetMappedChar(const ImageFont* font, char letter) {
    const auto* other = font->data->mapped.Find(letter);
    return static_cast<std::uint8_t>(other ? other->value : letter);
}
REPLACE(0x5A9340, 4, ImageFont_GetMappedChar, ecx, s0)

int ImageFont_StringWidth(ImageFont* font, const Text* text) {
    int width = 0;
    char before = 0;
    for (int i = 0; i < static_cast<int>(text->size); ++i) {
        const char letter = LettersOf(*text)[i];
        width += CallVirtual(font, &FontTable::CharWidthKern, letter, before);
        before = letter;
    }
    return width;
}
REPLACE(0x5A93E0, 4, ImageFont_StringWidth, ecx, s0)

// The widest of its layers, with the distance to the letter before.
int ImageFont_CharWidthKern(ImageFont* font, char letter, char before) {
    CallVirtual(font, &ImageFontTable::Prepare);
    const double size = font->pointSize * font->scale;
    letter = static_cast<char>(ImageFont_GetMappedChar(font, letter));
    if (before) before = static_cast<char>(ImageFont_GetMappedChar(font, before));
    int widest = 0;
    for (const auto* node = font->active.First(); node != font->active.end; node = node->next) {
        FontLayer* layer = node->value.layer;
        const auto scaled = [&](int distance) { return layer->pointSize ? distance * size / layer->pointSize : distance * font->scale; };
        const int width = Rounded(scaled(FontLayer_GetCharData(layer, letter)->width));
        int between = 0;
        if (before) {
            between = layer->spacing;
            if (const auto* pair = FontLayer_GetCharData(layer, before)->kerning.Find(letter)) between = static_cast<int>(scaled(pair->value) + between);
        }
        widest = std::max(widest, width + between);
    }
    return widest;
}
REPLACE(0x5A9460, 8, ImageFont_CharWidthKern, ecx, s0, s1)

int ImageFont_CharWidth(ImageFont* font, char letter) { return CallVirtual(font, &FontTable::CharWidthKern, letter, 0); }
REPLACE(0x5A9780, 4, ImageFont_CharWidth, ecx, s0)

void ImageFont_SetPointSize(ImageFont* font, int pointSize) {
    font->pointSize = pointSize;
    font->activeValid = false;
}
REPLACE_VOID(0x5AA300, 4, ImageFont_SetPointSize, ecx, s0)

void ImageFont_SetScale(ImageFont* font, double scale) {
    font->scale = scale;
    font->activeValid = false;
}
REPLACE_VOID(0x5AA320, 8, ImageFont_SetScale, ecx, s0, s1)

int ImageFont_GetPointSize(const ImageFont* font) { return font->pointSize; }
REPLACE(0x5AA340, 0, ImageFont_GetPointSize, ecx)

int ImageFont_GetDefinedPointSize(const ImageFont* font) { return font->data->defaultPointSize; }
REPLACE(0x5AA360, 0, ImageFont_GetDefinedPointSize, ecx)

// Tags choose the layers. They are kept in capital letters.
bool ImageFont_AddTag(ImageFont* font, const Text* tag) {
    if (CallVirtual(font, &ImageFontTable::HasTag, tag)) return false;
    Text name;
    String_ToUpper(&name, tag);
    Texts_AddLast(&font->tags, &name);
    font->activeValid = false;
    String_Free(&name);
    return true;
}
REPLACE(0x5AA380, 4, ImageFont_AddTag, ecx, s0)

bool ImageFont_RemoveTag(ImageFont* font, const Text* tag) {
    Text name;
    String_ToUpper(&name, tag);
    const Text* place = FindText(font->tags, name);
    const bool found = place != font->tags.behind;
    if (found) {
        TextPlace after;
        Texts_Remove(&font->tags, &after, font->tags.owner, const_cast<Text*>(place));
        font->activeValid = false;
    }
    String_Free(&name);
    return found;
}
REPLACE(0x5AA430, 4, ImageFont_RemoveTag, ecx, s0)

bool ImageFont_HasTag(const ImageFont* font, const Text* tag) { return FindText(font->tags, *tag) != font->tags.behind; }
REPLACE(0x5AA5D0, 4, ImageFont_HasTag, ecx, s0)

// A value of the description as text; empty if there is none.
Text* ImageFont_GetDefine(const ImageFont* font, Text* value, const Text* name) {
    if (void* element = CallVirtual<void*>(font->data, &CommandParserTable::RunCommand, name)) DescParser_DataElementToText(font->data, value, element, 1);
    else String_FromC(value, kNoText);
    return value;
}
REPLACE(0x5AA6A0, 8, ImageFont_GetDefine, ecx, s0, s1)

void ImageFont_Prepare(ImageFont* font) {
    if (font->activeValid) return;
    CallVirtual(font, &ImageFontTable::GenerateActiveFontLayers);
    font->activeValid = true;
}
REPLACE_VOID(0x5AA720, 0, ImageFont_Prepare, ecx)
}  // namespace pvzre::graphics
