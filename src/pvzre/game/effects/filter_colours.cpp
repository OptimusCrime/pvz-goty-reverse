// Pictures in other colours, made once and kept: washed out, less colourful, white (re/drawing.md, "Colours and filters").
#include "framework/tables/virtual_call.h"
#include "layout.h"
#include "framework/containers/container_functions.h"
#include "game_data.h"
#include "framework/library.h"
#include "game/board/board_walk.h"
#include "game/drawing/draw_picture_records.h"

namespace pvzre {
// The library's map from a picture to its copy: a search tree whose head node is at once its end.
struct FilterNode { FilterNode* left; FilterNode* parent; FilterNode* right; MemoryPicture* from; MemoryPicture* copy; bool black, isHead; };
struct FilterPlace { void* owner; FilterNode* node; };
struct FilterMap { void* owner; int unused[5]; FilterNode* head; int count; };
struct FilterPair { MemoryPicture* from; MemoryPicture* copy; };
static_assert(In32Bits(sizeof(FilterMap) == 0x20));
static_assert(containers::kSameNodes<FilterNode, containers::NumberMap>);
inline constexpr GamePlace<FilterMap> g_filterCopies{0x732640};  // one for each kind
inline void* FilterMap_Insert(FilterMap* map, containers::NumberMap::Added* result, const FilterPair* pair) { return Same<void*>(containers::GameNumberMap_AddAgain, map, result, pair); }
inline void FilterMap_EraseBranch(FilterNode* node) { containers::GameNumberMap_FreeBelow(reinterpret_cast<containers::NumberMap::Node*>(node)); }

namespace {
enum Filters { kWashedOut = 0, kLessColourful = 1, kWhite = 2, kFilters = 3 };
constexpr double kFull = 255.0, kSixths = 6.0;
float LargerOf(float a, float b) { return b < a ? a : b; }
float SmallerOf(float a, float b) { return a < b ? a : b; }
unsigned ByteOf(float part) {
    const int value = Whole(part * kFull);
    return value <= 0 ? 0 : value < 255 ? value : 255;
}
float PartOf(unsigned value) { return static_cast<float>(static_cast<int>(value) / kFull); }

FilterNode* NextOf(FilterNode* node) {
    if (!node->right->isHead) {
        for (node = node->right; !node->left->isHead;) node = node->left;
        return node;
    }
    FilterNode* above = node->parent;
    for (; !above->isHead && node == above->right; above = above->parent) node = above;
    return above;
}
}  // namespace

// Hue, strength and lightness, each 0 to 1. Grey has no hue and black no strength either: these stay as they were.
void Filter_ToHsl(float red, float green, float blue, float* hue, float* strength, float* lightness) {
    const float most = LargerOf(LargerOf(red, green), blue), least = SmallerOf(SmallerOf(red, green), blue);
    const double sum = static_cast<double>(least) + most;
    const float light = static_cast<float>(sum * 0.5);
    *lightness = light;
    if (light <= 0) return;
    const float range = static_cast<float>(static_cast<double>(most) - least);
    *strength = range;
    if (!(range > 0)) return;
    *strength = static_cast<float>(range / (light > 0.5 ? 2.0 - most - least : sum));
    const auto away = [&](float part) { return static_cast<float>((static_cast<double>(most) - part) / range); };
    const float r = away(red), g = away(green), b = away(blue);
    if (red == most) *hue = static_cast<float>(green == least ? 5.0 + b : 1.0 - g);
    else if (green == most) *hue = static_cast<float>(blue == least ? 1.0 + r : 3.0 - b);
    else *hue = static_cast<float>(red == least ? 3.0 + g : 5.0 - r);
    *hue = static_cast<float>(*hue / kSixths);
}
REPLACE_VOID(0x44B270, 0, Filter_ToHsl, s0, s1, s2, ecx, edx, s3)

void Filter_FromHsl(float hue, float strength, float lightness, float* red, float* green, float* blue) {
    const float most = static_cast<float>(lightness <= 0.5 ? (strength + 1.0) * lightness : static_cast<double>(strength) + lightness - static_cast<double>(strength) * lightness);
    if (most <= 0) { *red = *green = *blue = 0; return; }
    const float least = static_cast<float>(static_cast<double>(lightness) + lightness - most);
    const float range = static_cast<float>((static_cast<double>(most) - least) / most);
    const float turned = static_cast<float>(hue * kSixths);
    const int whole = Whole(turned), sixth = whole <= 0 ? 0 : whole < 5 ? whole : 5;
    const float rest = static_cast<float>(static_cast<double>(turned) - sixth);
    const float step = static_cast<float>(static_cast<double>(range) * most * rest);
    const float rising = static_cast<float>(static_cast<double>(step) + least), falling = static_cast<float>(static_cast<double>(most) - step);
    const auto set = [&](float r, float g, float b) { *red = r; *green = g; *blue = b; };
    switch (sixth) {
        case 0: return set(most, rising, least);
        case 1: return set(falling, most, least);
        case 2: return set(least, most, rising);
        case 3: return set(least, falling, most);
        case 4: return set(rising, least, most);
        case 5: return set(most, least, falling);
    }
}
REPLACE_VOID(0x44B470, 0, Filter_FromHsl, s0, s1, s2, ebx, edi, esi)

void Filter_ChangeHsl(MemoryPicture* picture, float lighter, float stronger) {
    std::uint32_t* pixel = picture->bits;
    float hue = 0, strength = 0, lightness = 0;
    for (int row = 0; row < picture->height; ++row)
        for (int column = 0; column < picture->width; ++column, ++pixel) {
            const std::uint32_t old = *pixel;
            Filter_ToHsl(PartOf(old & 255), PartOf(old >> 8 & 255), PartOf(old >> 16 & 255), &hue, &strength, &lightness);
            strength = static_cast<float>(static_cast<double>(strength) * stronger);
            lightness = static_cast<float>(static_cast<double>(lightness) * lighter);
            float first, second, third;
            Filter_FromHsl(hue, strength, lightness, &first, &second, &third);
            *pixel = (old & 0xFF000000) | ByteOf(third) << 16 | ByteOf(second) << 8 | ByteOf(first);
        }
}
REPLACE_VOID(0x44B6D0, 0, Filter_ChangeHsl, s0, s1, s2)

void Filter_AllWhite(MemoryPicture* picture) {
    std::uint32_t* pixel = picture->bits;
    for (int row = 0; row < picture->height; ++row)
        for (int column = 0; column < picture->width; ++column) *pixel++ |= 0xFFFFFF;
}
REPLACE_VOID(0x44B880, 0, Filter_AllWhite, esi)

MemoryPicture* Filter_MakeImage(MemoryPicture* from, int kind) {
    MemoryPicture* const copy = NewEmptyPicture(from->width, from->height);
    PageOn page(copy);
    Graphics_DrawImage(&page, from, 0, 0);
    Image_FillEdges(copy);
    if (kind == kWashedOut) Filter_ChangeHsl(copy, 1.8f, 0.2f);
    else if (kind == kLessColourful) Filter_ChangeHsl(copy, 1.2f, 0.3f);
    else if (kind == kWhite) Filter_AllWhite(copy);
    ++copy->changes;
    copy->columns = from->columns;
    copy->rows = from->rows;
    return copy;
}
REPLACE(0x44B8C0, 0, Filter_MakeImage, s0, s1)

void* Filter_GetPicture(int kind, void* picture) {
    MemoryPicture* const from = static_cast<MemoryPicture*>(picture);
    FilterMap* const map = &g_filterCopies[kind];
    FilterNode* found = map->head;
    for (FilterNode* node = found->parent; !node->isHead;) {
        if (node->from < from) node = node->right;
        else { found = node; node = node->left; }
    }
    if (found != map->head && found->from == from) return found->copy;
    MemoryPicture* const copy = Filter_MakeImage(from, kind);
    const FilterPair pair{from, copy};
    containers::NumberMap::Added added;
    FilterMap_Insert(map, &added, &pair);
    return copy;
}
REPLACE(0x44BA30, 0, Filter_GetPicture, eax, s0)

void Filter_FreeCopies() {
    for (int kind = 0; kind < kFilters; ++kind) {
        FilterMap* const map = &g_filterCopies[kind];
        for (FilterNode* node = map->head->left; node != map->head; node = NextOf(node))
            if (node->copy) CallVirtual(node->copy, &DeletableTable::Delete, 1);
        for (FilterNode* node = map->head->parent; !node->isHead;) {
            FilterMap_EraseBranch(node->right);
            FilterNode* const left = node->left;
            Library_Delete(node);
            node = left;
        }
        FilterNode* const head = map->head;
        head->parent = head->left = head->right = head;
        map->count = 0;
    }
}
REPLACE_VOID(0x44B600, 0, Filter_FreeCopies, eax)
}  // namespace pvzre
