// What a font draws in its present size: the layers for it, their pictures brought to that size, the heights (re/framework_fonts.md).
#include <algorithm>
#include <cmath>

#include "framework/tables/picture_tables.h"
#include "framework/containers/container_functions.h"
#include "framework/graphics/font_shared.h"
#include "framework/library.h"

namespace pvzre {  // written elsewhere
struct MemoryPicture; MemoryPicture* MemoryImage_ConstructForApp(MemoryPicture* picture, void* app);
}  // namespace pvzre

namespace pvzre::graphics {
namespace {
using ActiveList = Chain<ActiveFontLayer>;
using PlaceMap = Tree<char, Rect>;
struct NamedPlace { char letter; Rect place; };
struct PlaceAdded { TreePlace<PlaceMap::Node> place; bool isNew; };
constexpr int kGap = 2;  // free columns between two letters
constexpr int kWhiteBits = 0xFFFFFF;

inline void Active_Clear(ActiveList* list) { return Same<void>(containers::ActiveLayerList_Clear, list); }
inline void Active_Insert(ActiveList* list, void* owner, ChainNode<ActiveFontLayer>* before, const ActiveFontLayer* active) { pvzre::containers::ActiveLayerList_Insert(reinterpret_cast<containers::ActiveLayerList*>(list), containers::PlaceAt<containers::ActiveLayerList::Place>(owner, before), reinterpret_cast<const containers::ActiveLayerList::Value*>(active)); }
inline void Places_Add(PlaceMap* map, const NamedPlace* place, PlaceAdded* added) { return Same<void>(containers::GameLetterRectMap_Add, map, added, place); }
inline Rect* Places_ValueOf(PlaceMap* map, const char* letter) { return Same<Rect*>(containers::GameLetterRectMap_FindOrAdd, map, letter); }
inline Image* MemoryImage_ConstructForApp(void* picture, void* program) { return Same<Image*>(static_cast<MemoryPicture* (*)(MemoryPicture*, void*)>(pvzre::MemoryImage_ConstructForApp), picture, program); }

int Rounded(double value) {
    constexpr double kHalf = 0.501;
    return static_cast<int>(value < 0 ? value - kHalf : value + kHalf);
}

// From the size a layer was drawn for to the one that is wanted.
struct Size {
    double wanted, drawn;
    double Of(int distance) const { return distance * wanted / drawn; }
    int Low(int distance) const { return static_cast<int>(std::floor(Of(distance))); }
    int High(int distance) const { return static_cast<int>(std::ceil(Of(distance))); }
    // Whole pixels something takes at least.
    int Span(int from, int length) const { return std::max(High(from + length) - Low(from) - 1, 0); }
};

bool IsFor(const FontLayer& layer, const ImageFont& font) {
    bool used = true;
    for (const Text* tag = layer.requiredTags.first; tag != layer.requiredTags.behind; ++tag) used &= FindText(font.tags, *tag) != font.tags.behind;
    for (const Text* tag = layer.excludedTags.first; tag != layer.excludedTags.behind; ++tag) used &= FindText(font.tags, *tag) == font.tags.behind;
    return used || font.allLayers;
}
void AddPlace(ActiveFontLayer& active, char letter, const Rect& place) {
    const NamedPlace named = {letter, place};
    PlaceAdded added;
    Places_Add(&active.places, &named, &added);
}
Image* NewPicture(const ImageFont& font) { return MemoryImage_ConstructForApp(Library_New(sizeof(MemoryPicture)), font.data->program); }

// If the letters do not all fill the same lines, they get a new picture where they do, with a gap between them.
void MakeEven(FontLayer& layer, const ImageFont& font) {
    int width = 0, top = 0, bottom = 0;
    bool even = true;
    for (const auto& letter : layer.letters) {
        const CharData& data = letter.value;
        const int end = data.y + data.image.height;
        top = std::min(top, data.y);
        bottom = std::max(bottom, end);
        if (top != data.y || bottom != end) even = false;
        if (data.image.width) width += data.image.width + kGap;
    }
    if (even) return;

    Image* whole = NewPicture(font);
    CallVirtual(whole, &MemoryPictureTable::Create, width, bottom - top);
    CallVirtual(whole, &MemoryPictureTable::SetImageMode, true, true);
    OwnGraphics g(whole);
    int x = 0;
    for (auto& letter : layer.letters) {
        CharData& data = letter.value;
        if (Image* picture = SharedImageRef_GetAsMemoryImage(&layer.picture)) Graphics_DrawImagePart(&g, picture, x, data.y - top, &data.image);
        data.y = top;
        --data.x;
        if (data.image.width) data.image = {x, 0, data.image.width + kGap, bottom - top};
        x += data.image.width;
    }
    SharedImageRef_AssignImage(&layer.picture, whole);
    layer.picture.deletesOwn = true;
}

void MakeScaled(ActiveFontLayer& active, FontLayer& layer, const ImageFont& font, const Size& size) {
    Image* scaled = NewPicture(font);
    MakeEven(layer, font);
    int width = 0, height = 0;
    for (const auto& letter : layer.letters) {
        const CharData& data = letter.value;
        const Rect place = {width, 0, size.Span(data.x, data.image.width), size.Span(data.y, data.image.height)};
        height = std::max(height, place.height);
        AddPlace(active, letter.key, place);
        width += place.width;
    }
    active.picture = scaled;
    active.ownsPicture = true;
    CallVirtual(scaled, &MemoryPictureTable::Create, width, height);
    OwnGraphics g(scaled);
    for (const auto& letter : layer.letters)
        if (SharedImageRef_GetAsMemoryImage(&layer.picture)) {
            const Rect* place = Places_ValueOf(&active.places, &letter.key);
            Graphics_DrawImagePartStretched(&g, SharedImageRef_GetAsMemoryImage(&layer.picture), place, &letter.value.image);
        }
    if (font.whitePictures) {
        const int count = scaled->width * scaled->height;
        int* bits = CallVirtual<int*>(scaled, &MemoryPictureTable::GetBits);
        for (int i = 0; i < count; ++i) bits[i] |= kWhiteBits;
    }
    CallVirtual(scaled, &MemoryPictureTable::Palletize);
}
}  // namespace

void ImageFont_GenerateActiveFontLayers(ImageFont* font) {
    if (!font->data->loaded) return;
    Active_Clear(&font->active);
    font->ascent = font->ascentPadding = font->height = font->lineSpacingOffset = 0;
    bool isFirst = true;
    for (auto* node = font->data->layers.First(); node != font->data->layers.end; node = node->next) {
        FontLayer& layer = node->value;
        if (font->pointSize < layer.minPoint || (font->pointSize > layer.maxPoint && layer.maxPoint != kNoLimit) || !IsFor(layer, *font)) continue;

        ActiveFontLayer fresh;
        ActiveFontLayer_Construct(&fresh);
        Active_Insert(&font->active, font->active.owner, font->active.end, &fresh);
        ActiveFontLayer_Destruct(&fresh);
        ActiveFontLayer& active = font->active.end->before->value;
        active.layer = &layer;

        Size size = {font->scale, 1};
        if (font->scale == 1 && (layer.pointSize == 0 || font->pointSize == layer.pointSize)) {
            active.picture = SharedImageRef_GetAsMemoryImage(&layer.picture);
            active.ownsPicture = false;
            for (const auto& letter : layer.letters) AddPlace(active, letter.key, letter.value.image);
        } else {
            if (layer.pointSize) size = {font->pointSize * font->scale, static_cast<double>(layer.pointSize)};
            MakeScaled(active, layer, *font, size);
        }

        font->ascent = std::max(font->ascent, Rounded(size.Of(layer.ascent)));
        font->height = std::max(font->height, Rounded(size.Of(layer.height ? layer.height : layer.defaultHeight)));
        const int padding = Rounded(size.Of(layer.ascentPadding)), betweenLines = Rounded(size.Of(layer.lineSpacingOffset));
        if (isFirst || padding < font->ascentPadding) font->ascentPadding = padding;
        if (isFirst || betweenLines > font->lineSpacingOffset) font->lineSpacingOffset = betweenLines;
        isFirst = false;
    }
}
REPLACE_VOID(0x5A7F10, 0, ImageFont_GenerateActiveFontLayers, ecx)
}  // namespace pvzre::graphics
