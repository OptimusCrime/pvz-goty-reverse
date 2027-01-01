// Making animations and giving them back: records, tracks and definitions (re/data_details.md).
#include <cstring>

#include "framework/library.h"
#include "game/effects/animation_shared.h"

namespace pvzre {
AnimationFrame* Reanim_ConstructFrame(AnimationFrame* frame);
void Attachment_FreeById(std::uint32_t* attached);

AnimationTrack* Reanim_ClearTrack(AnimationTrack* track) {
    Reanim_ConstructFrame(&track->before);
    track->mixLeft = track->mixLength = 0;
    track->shake = track->shakenX = track->shakenY = 0;
    track->attached = 0;
    track->picture = nullptr;
    track->group = 0;
    for (int i = 0; i < 4; ++i) track->colour[i] = (&g_white.red)[i];
    track->drawnAsWater = false;
    track->vanishes = true;
    track->ownColour = track->plain = false;
    return track;
}
REPLACE(0x4797D0, 0, Reanim_ClearTrack, esi)

Animation* Reanim_SetDefaults(Animation* animation) {
    constexpr int kOnce = 2, kNoKind = -1;
    constexpr std::uint32_t kNoColour = 0xFFFFFFFF;
    animation->kind = kNoKind;
    SetIdentity(animation->matrix);
    for (int i = 0; i < 4; ++i) animation->tint[i] = animation->added[i] = animation->overlay[i] = (&g_white.red)[i];
    animation->hasAdded = animation->hasOverlay = false;
    animation->at = 0;
    animation->rate = 12;
    animation->lastTime = -1;
    animation->data = nullptr;
    animation->loop = kOnce;
    animation->loops = 0;
    animation->gone = animation->hanging = false;
    animation->firstFrame = animation->frameCount = 0;
    animation->baseFrame = -1;
    animation->drawOrder = 0;
    animation->pool = nullptr;
    animation->tracks = nullptr;
    animation->colour = kNoColour;
    return animation;
}
REPLACE(0x479860, 0, Reanim_SetDefaults, esi)

void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y) {
    Animation_EnsureAtlas(animation->kind, data);
    animation->moveX = x;
    animation->moveY = y;
    animation->data = data;
    animation->gone = false;
    animation->rate = data->rate;
    animation->lastTime = -1;
    if (data->trackCount == 0) { animation->frameCount = 0; return; }
    animation->frameCount = static_cast<TrackData*>(data->tracks)[0].frameCount;
    const int size = data->trackCount * static_cast<int>(sizeof(AnimationTrack));
    BlockPool* blocks = BlockPool_OfSize(size);
    ++blocks->used;
    if (!blocks->free) Pool_Grow(blocks);
    void* block = blocks->free;
    blocks->free = *static_cast<void**>(block);
    std::memset(block, 0, size);
    animation->tracks = static_cast<AnimationTrack*>(block);
    for (int i = 0; i < animation->data->trackCount; ++i) Reanim_ClearTrack(&animation->tracks[i]);
}
REPLACE_VOID(0x479A60, 12, Reanim_Initialise, s0, eax, s1, s2)

void Reanim_LoadAndInitialise(Animation* animation, int kind, float x, float y) {
    Reanim_EnsureLoaded(kind, 0);
    animation->kind = kind;
    Reanim_Initialise(animation, &g_animationData[kind], x, y);
}
REPLACE_VOID(0x4799B0, 8, Reanim_LoadAndInitialise, edi, esi, s0, s1)

Animation* Reanim_AddToPool(Pool<Animation>* pool, int kind, float x, float y, int drawOrder) {
    Animation* animation = Effects_AddReanim(pool);
    animation->pool = pool;
    animation->drawOrder = drawOrder;
    Reanim_LoadAndInitialise(animation, kind, x, y);
    return animation;
}
REPLACE(0x47B610, 12, Reanim_AddToPool, eax, ebx, s0, s1, s2)

// Ends it and all that hangs on it; its record is given back later.
void Reanim_Free(Animation* animation) {
    if (animation->gone) return;
    animation->gone = true;
    for (int i = 0; i < animation->data->trackCount; ++i) Attachment_FreeById(&animation->tracks[i].attached);
}
REPLACE_VOID(0x47B470, 0, Reanim_Free, ecx)

void Reanim_FreeWithSlot(Animation* animation) {
    Reanim_Free(animation);
    if (!animation->tracks) return;
    BlockPool* blocks = BlockPool_OfSize(animation->data->trackCount * static_cast<int>(sizeof(AnimationTrack)));
    *reinterpret_cast<void**>(animation->tracks) = blocks->free;
    blocks->free = animation->tracks;
    --blocks->used;
    animation->tracks = nullptr;
}
REPLACE_VOID(0x479970, 0, Reanim_FreeWithSlot, esi)

void Reanim_RemoveFromPool(Pool<Animation>* pool, Animation* animation) {
    Reanim_FreeWithSlot(animation);
    GiveBack(pool, animation);
}
REPLACE_VOID(0x44B210, 0, Reanim_RemoveFromPool, ebx, esi)

void Reanims_FreeAll(Pool<Animation>* pool) {
    for (Animation* a = NextLive<Animation>(pool, nullptr); a; a = NextLive(pool, a)) Reanim_RemoveFromPool(pool, a);
    pool->firstFree = pool->used = 0;
}
REPLACE_VOID(0x44B160, 0, Reanims_FreeAll, ebx)

void ReanimPool_Free(Pool<Animation>* pool) { DissolvePool(pool, Reanims_FreeAll); }
REPLACE_VOID(0x47C720, 0, ReanimPool_Free, eax)
void Reanims_FreePool(Pool<Animation>* pool) { DissolvePool(pool, Reanims_FreeAll); }
REPLACE_VOID(0x47B580, 4, Reanims_FreePool, s0)

// The definition of a kind and the picture its parts were gathered in.
void Reanim_FreeDefinition(AnimationData* data) {
    struct Atlas { char pictures[0x500]; int count; void* texture; };
    if (Atlas* atlas = static_cast<Atlas*>(data->atlas)) {
        constexpr int kDestroy = 0;
        if (atlas->texture) CallVirtual<void>(atlas->texture, kDestroy, 1);
        atlas->texture = nullptr;
        atlas->count = 0;
        Library_Delete(atlas);
        data->atlas = nullptr;
    }
    for (int i = 0; i < data->trackCount; ++i) {  // frames after one another share their text: only the first gives it back
        const TrackData& track = static_cast<TrackData*>(data->tracks)[i];
        const char* last = nullptr;
        for (int n = 0; n < track.frameCount; ++n) {
            const char*& text = track.frames[n].text;
            if (*text && text == last) text = names::emptyText;
            else last = text;
        }
    }
    Definition_Free(g_animationLayout, data);
}
REPLACE_VOID(0x479720, 0, Reanim_FreeDefinition, ebx)

void Reanim_FreeAllDefinitions() {
    for (int i = 0; i < g_animationCount; ++i) Reanim_FreeDefinition(&g_animationData[i]);
    Library_DeleteArray(g_animationData);
    g_animationData = nullptr;
    g_animationFiles = nullptr;
    g_animationCount = g_animationFileCount = 0;
}
REPLACE_VOID(0x47B910, 0, Reanim_FreeAllDefinitions, eax)
}  // namespace pvzre
