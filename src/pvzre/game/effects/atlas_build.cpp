// Gathers the pictures of an animation in one, so that it is drawn at once (re/drawing.md, "Atlas").
#include <cmath>

#include "game/effects/atlas_shared.h"
#include "game/board/board_walk.h"

namespace pvzre {
struct AtlasTrack { const char* name; AnimationFrame* frames; int frameCount; };
struct AtlasTimer { char all[0x20]; };
struct Stopwatch; Stopwatch* PerfTimer_Construct(Stopwatch* watch);
inline void PerfTimer_Construct(AtlasTimer* timer) { return Same<void>(static_cast<Stopwatch* (*)(Stopwatch*)>(pvzre::PerfTimer_Construct), timer); }
struct Stopwatch; void PerfTimer_Start(Stopwatch* watch);
inline void PerfTimer_Start(AtlasTimer* timer) { return Same<void>(static_cast<void (*)(Stopwatch*)>(pvzre::PerfTimer_Start), timer); }
struct Stopwatch; double PerfTimer_GetDuration(Stopwatch* watch);
inline double PerfTimer_GetDuration(AtlasTimer* timer) { return Same<double>(static_cast<double (*)(Stopwatch*)>(pvzre::PerfTimer_GetDuration), timer); }
ORIGINAL(0x69FD92, void*, Atlas_NewBlock, (int size), STACK(0))

namespace {
constexpr int kGap = 2, kWidest = 2048, kLargestTaken = 254, kNumbersBelow = 1000;  // a frame's picture below this is a number already
int NextPowerOfTwo(int size) {
    int power = 1;
    while (power < size) power *= 2;
    return power;
}
bool IsSmall(const PixelImage* picture) { return picture->width <= kLargestTaken && picture->height <= kLargestTaken; }
int NumberOf(const AnimationAtlas* atlas, const PixelImage* picture) {
    for (int i = 0; i < atlas->count; ++i) if (atlas->entries[i].picture == picture) return i;
    return -1;
}
template <class F> void EachFrame(AnimationData* data, const F& act) {
    AtlasTrack* const tracks = static_cast<AtlasTrack*>(data->tracks);
    for (int t = 0; t < data->trackCount; ++t)
        for (int i = 0; i < tracks[t].frameCount; ++i) act(tracks[t].frames[i]);
}
}  // namespace

AnimationAtlas* Atlas_Clear(AnimationAtlas* atlas) {
    std::memset(atlas, 0, sizeof *atlas);
    return atlas;
}
REPLACE(0x4781B0, 0, Atlas_Clear, eax)

PixelImage* Atlas_NewPicture(int width, int height) { return NewEmptyPicture(width, height); }
REPLACE(0x4781F0, 0, Atlas_NewPicture, ecx, ebx)

int Atlas_ChooseWidth(const AnimationAtlas* atlas) {
    int area = 0, widest = 0;
    for (int i = 0; i < atlas->count; ++i) {
        const AtlasEntry& entry = atlas->entries[i];
        area += entry.width * entry.height;
        if (widest <= entry.width + kGap) widest = entry.width + kGap;
    }
    const float side = static_cast<float>(std::sqrt(static_cast<double>(area)));
    const int square = Whole(side > 0 ? side + 0.5 : side - 0.5);
    const int width = square > widest ? square : widest;
    return NextPowerOfTwo(width < kWidest ? width : kWidest);
}
REPLACE(0x4782D0, 0, Atlas_ChooseWidth, eax)

// Is this place free of the first few entries, and within the width?
bool Atlas_Fits(const AtlasEntry* entries, int count, const Rect* place, int width) {
    const int right = place->x + place->width;
    if (right > width) return false;
    for (int i = 0; i < count; ++i) {
        const AtlasEntry& other = entries[i];
        const int left = other.x - 1, top = other.y - 1;
        if (left + other.width + kGap > place->x && top + other.height + kGap > place->y && left < right && top < place->y + place->height) return false;
    }
    return true;
}
REPLACE(0x478380, 16, Atlas_Fits, s0, s1, s2, s3)

// Looks for a place to the right of an earlier entry, or below one.
bool Atlas_FindPlace(const AtlasEntry* entries, AtlasEntry* entry, int count, int width, bool toTheRight) {
    Rect place{0, 0, entry->width + kGap, entry->height + kGap};
    for (int i = 0; i < count; ++i) {
        const AtlasEntry& other = entries[i];
        place.x = toTheRight ? other.x + other.width + 1 : other.x;
        place.y = toTheRight ? other.y : other.y + other.height + 1;
        if (!Atlas_Fits(entries, count, &place, width)) continue;
        entry->x = place.x + (toTheRight ? 1 : 0);
        entry->y = place.y + (toTheRight ? 0 : 1);
        return true;
    }
    return false;
}
REPLACE(0x478410, 20, Atlas_FindPlace, s0, s1, s2, s3, s4)

void Atlas_Arrange(AnimationAtlas* atlas, int* width, int* height) {
    Atlas_Sort(atlas->entries, atlas->entries + atlas->count, atlas->count, Atlas_Compare);
    *width = Atlas_ChooseWidth(atlas);
    *height = 0;
    for (int i = 0; i < atlas->count; ++i) {
        AtlasEntry* const entry = &atlas->entries[i];
        const int most = *width;
        if (i == 0) entry->x = entry->y = 1;
        else if (!Atlas_FindPlace(atlas->entries, entry, i, most, true)) Atlas_FindPlace(atlas->entries, entry, i, most, false);
        const int needed = NextPowerOfTwo(entry->y + entry->height);
        if (needed > *height) *height = needed;
    }
}
REPLACE_VOID(0x4784D0, 8, Atlas_Arrange, esi, s0, s1)

// Afterwards the frames have the number of their picture, from 1, instead of the picture. 0: a small one that was not taken, as it has several cells.
void AnimationAtlas_Build(AnimationAtlas* atlas, AnimationData* data) {
    AtlasTimer timer;
    PerfTimer_Construct(&timer);
    PerfTimer_Start(&timer);
    EachFrame(data, [&](AnimationFrame& frame) {
        PixelImage* const picture = static_cast<PixelImage*>(frame.picture);
        if (!picture || !IsSmall(picture) || NumberOf(atlas, picture) >= 0 || picture->columns != 1 || picture->rows != 1) return;
        AtlasEntry& entry = atlas->entries[atlas->count++];
        entry.height = picture->height;
        entry.width = picture->width;
        entry.picture = picture;
    });
    int width, height;
    Atlas_Arrange(atlas, &width, &height);
    EachFrame(data, [&](AnimationFrame& frame) {
        PixelImage* const picture = static_cast<PixelImage*>(frame.picture);
        if (reinterpret_cast<std::intptr_t>(picture) >= kNumbersBelow && IsSmall(picture)) frame.picture = reinterpret_cast<void*>(NumberOf(atlas, picture) + 1);
    });
    PixelImage* const all = Atlas_NewPicture(width, height);
    atlas->picture = all;
    PageOn page(all);
    for (int i = 0; i < atlas->count; ++i) Graphics_DrawImage(&page, atlas->entries[i].picture, atlas->entries[i].x, atlas->entries[i].y);
    Image_FillEdges(atlas->picture);
}
REPLACE_VOID(0x4785D0, 4, AnimationAtlas_Build, ecx, s0)

// Once for every animation, unless its kind says no.
void Animation_EnsureAtlas(int kind, AnimationData* data) {
    struct AnimationFile { int kind; const char* name; int flags; };
    constexpr int kNoAtlas = 1;
    if (data->atlas || (static_cast<AnimationFile*>(g_animationFiles)[kind].flags & kNoAtlas)) return;
    AtlasTimer timer;
    PerfTimer_Construct(&timer);
    PerfTimer_Start(&timer);
    void* const room = Atlas_NewBlock(sizeof(AnimationAtlas));
    AnimationAtlas* const atlas = room ? Atlas_Clear(static_cast<AnimationAtlas*>(room)) : nullptr;
    data->atlas = atlas;
    AnimationAtlas_Build(atlas, data);
    if (Whole(PerfTimer_GetDuration(&timer)) > 0) PerfTimer_GetDuration(&timer);  // once written to a log
}
REPLACE_VOID(0x4799E0, 0, Animation_EnsureAtlas, eax, esi)
}  // namespace pvzre
