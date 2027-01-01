#pragma once
// What the files about animations and attachments share (re/animation.md).
#include <cctype>
#include <cmath>

#include "layout.h"
#include "framework/library.h"
#include "game/modes/mode_shared.h"

namespace pvzre {
struct TrackData { const char* name; AnimationFrame* frames; int frameCount; };
struct FrameTime { float part; int first, next; };  // between two frames
static_assert(In32Bits(sizeof(AnimationFrame) == 0x2C && sizeof(AnimationTrack) == 0x60));
enum AttachedKind { kParticles = 0, kTrail = 1, kAnimation = 2, kAttachment = 3 };
constexpr float kNotSet = -10000.0f, kJustBelowOne = 0.9999998807907104f;

inline TrackData& TrackOf(const Animation* animation, int number) { return static_cast<TrackData*>(animation->data->tracks)[number]; }
inline AttachedPart* PartsOf(Attachment* attachment) { return reinterpret_cast<AttachedPart*>(attachment->all); }
inline Pool<Trail>& Trails() { return *static_cast<Pool<Trail>*>(g_effects->trails); }
inline Particles* FindParticles(std::uint32_t id) { return g_effects->particles->systems.Find(id); }
inline Animation* FindHanging(std::uint32_t id) { return g_effects->animations->Find(id); }
inline Attachment* FindAttachment(std::uint32_t id) { return g_effects->attachments->Find(id); }
inline int Rounded(float value) { return Whole(value > 0 ? value + 0.5 : value - 0.5); }

// Names of parts are the same in small and capital letters. With a length only that many letters count.
inline bool SameName(const char* a, const char* b, int length = -1) {
    for (; length != 0; ++a, ++b, --length) {
        if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) return false;
        if (!*a) return true;
    }
    return true;
}
inline void SetIdentity(float* m) { for (int i = 0; i < 9; ++i) m[i] = i % 4 == 0 ? 1.0f : 0.0f; }
// left x right, every sum rounded as it grows.
inline void MultiplyStepwise(float* out, const float* left, const float* right) {
    float m[9];
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column) {
            float sum = 0;
            for (int i = 0; i < 3; ++i) sum = static_cast<float>(static_cast<double>(left[3 * row + i]) * right[3 * i + column] + sum);
            m[3 * row + column] = sum;
        }
    for (int i = 0; i < 9; ++i) out[i] = m[i];
}
inline Point Transformed(const float* m, float x, float y) {
    return {static_cast<float>(static_cast<double>(m[0]) * x + static_cast<double>(m[1]) * y + m[2]), static_cast<float>(static_cast<double>(m[3]) * x + static_cast<double>(m[4]) * y + m[5])};
}
// Gives a pool of records and its block back; the number for the next id stays.
template <class T> void DissolvePool(Pool<T>* pool, void (*freeAll)(Pool<T>*)) {
    if (!pool->block) return;
    freeAll(pool);
    Library_DeleteArray(pool->block);
    pool->block = nullptr;
    pool->used = pool->capacity = pool->firstFree = pool->live = 0;
    pool->name = nullptr;
}
template <class T> T* NextLive(Pool<T>* pool, T* record) {
    for (record = record ? record + 1 : pool->block; record < pool->block + pool->used; ++record) if (record->id & 0xFFFF0000) return record;
    return nullptr;
}
template <class T> void GiveBack(Pool<T>* pool, T* record) {
    const std::uint32_t slot = record->id & 0xFFFF;
    record->id = pool->firstFree;
    pool->firstFree = slot;
    --pool->live;
}
}  // namespace pvzre
