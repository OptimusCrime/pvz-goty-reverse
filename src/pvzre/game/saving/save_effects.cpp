// Saved levels: numbers, bytes and the links of running effects. Pointers go into the file as numbers (re/saved_level.md). Every function goes both ways.
#include <cstring>

#include "game/effects/effects.h"
#include "game/definitions/known_definitions.h"
#include "game/effects/animation_shared.h"
#include "game/effects/particle_shared.h"
#include "game/saving/save_shared.h"

namespace pvzre {
void SyncPicture(void** picture, SavedFile* file);

namespace {
constexpr int kParticleKinds = 0x6A, kTrailKinds = 1, kAnimationKinds = 0x90, kNone = -1;
constexpr int kEmitterRow = sizeof(EmitterKind);

int BytesLeft(const SavedFile* file) { return (file->bits - file->readAt + 7) / 8; }
// 0 once the file has failed.
int ReadNumber(SavedFile* file) {
    if (static_cast<std::uint32_t>(BytesLeft(file)) < sizeof(int)) file->failed = true;
    return file->failed ? 0 : Buffer_ReadLong(file);
}
// Which row of a table; none is left as it is and spoils the file.
template <class T> void SyncRow(T** row, char* table, int size, int rows, SavedFile* file) {
    if (file->reading) {
        const int number = ReadNumber(file);
        if (number == kNone) *row = nullptr;
        else if (number >= 0 && number < rows) *row = reinterpret_cast<T*>(table + size * number);
        else file->failed = true;
        return;
    }
    int number = 0;
    while (number < rows && table + size * number != reinterpret_cast<char*>(*row)) ++number;
    Buffer_WriteLong(file, number < rows ? number : kNone);
}
}  // namespace

// The length first. What can not be read becomes zero.
void SyncBytes(void* bytes, int count, SavedFile* file) {
    if (!file->reading) {
        Buffer_WriteLong(file, count);
        Buffer_WriteBytes(file, bytes, count);
        return;
    }
    if (ReadNumber(file) != count || count > BytesLeft(file)) file->failed = true;
    if (file->failed) std::memset(bytes, 0, count);
    else Buffer_ReadBytes(file, bytes, count);
}
REPLACE_VOID(0x48F9B0, 0, SyncBytes, ebx, edi, esi)

void SyncAnimationKind(AnimationData** data, SavedFile* file) {
    if (!file->reading) return SyncRow(data, reinterpret_cast<char*>(g_animationData), sizeof(AnimationData), kAnimationKinds, file);
    const int kind = ReadNumber(file);
    if (kind == kNone) *data = nullptr;
    else if (kind >= 0 && kind < kAnimationKinds) {
        Reanim_EnsureLoaded(kind, 1);
        *data = &g_animationData[kind];
    } else file->failed = true;
}
REPLACE_VOID(0x48FA40, 0, SyncAnimationKind, eax, edi)

void SyncParticleType(void** data, SavedFile* file) { SyncRow(data, reinterpret_cast<char*>(g_particles.kinds), sizeof(SystemKind), kParticleKinds, file); }
REPLACE_VOID(0x48FAF0, 0, SyncParticleType, eax, esi)

void SyncTrailType(void** data, SavedFile* file) { SyncRow(data, reinterpret_cast<char*>(g_trails.kinds), sizeof(TrailKind), kTrailKinds, file); }
REPLACE_VOID(0x48FB90, 0, SyncTrailType, edi, esi)

// Each id is a block of its own. A list that is read starts empty; its old links are lost.
void SyncIdList(EffectList* list, SavedFile* file, BlockPool* links) {
    std::uint32_t id;
    if (!file->reading) {
        Buffer_WriteLong(file, list->count);
        for (EffectLink* link = list->first; link;) {
            id = link->id;
            link = link->next;
            SyncBytes(&id, sizeof(id), file);
        }
        return;
    }
    list->first = list->last = nullptr;
    list->count = 0;
    list->store = links;
    for (int left = ReadNumber(file); left > 0; --left) {
        SyncBytes(&id, sizeof(id), file);
        List_AddLast(list, &id);
    }
}
REPLACE_VOID(0x48FCD0, 0, SyncIdList, s0, ecx, eax)

struct ParticleKind { char* emitters; int emitterCount; };

void SyncEmitter(Emitter* emitter, SavedFile* file, Particles* system) {
    const char* const kinds = static_cast<ParticleKind*>(system->data)->emitters;
    if (file->reading) {
        const int number = ReadNumber(file);
        emitter->system = system;
        emitter->kind = kinds + kEmitterRow * number;
    } else {
        Buffer_WriteLong(file, static_cast<int>((static_cast<const char*>(emitter->kind) - kinds) / kEmitterRow));
    }
    SyncPicture(&emitter->picture, file);
    ParticlePools* const pools = system->pools;
    SyncIdList(&emitter->particles, file, &pools->particleLinks);
    if (!file->reading) return;
    for (EffectLink* link = emitter->particles.first; link; link = link->next) pools->particles.block[link->id & 0xFFFF].emitter = emitter;
}
REPLACE_VOID(0x48FDA0, 0, SyncEmitter, ebx, eax, s0)

void SyncParticleSystem(Board* board, Particles* system, SavedFile* file) {
    SyncParticleType(&system->data, file);
    if (file->reading) system->pools = board->app->effects->particles;
    SyncIdList(&system->emitters, file, &system->pools->emitterLinks);
    for (EffectLink* link = system->emitters.first; link;) {
        const std::uint32_t id = link->id;
        link = link->next;
        SyncEmitter(&system->pools->emitters.block[id & 0xFFFF], file, system);
    }
}
REPLACE_VOID(0x48FE60, 0, SyncParticleSystem, s0, s1, eax)

void SyncAnimation(Board* board, Animation* animation, SavedFile* file) {
    SyncAnimationKind(&animation->data, file);
    if (file->reading) animation->pool = board->app->effects->animations;
    if (animation->data->trackCount == 0) return;
    const int size = animation->data->trackCount * static_cast<int>(sizeof(AnimationTrack));
    if (file->reading) {
        BlockPool* blocks = BlockPool_OfSize(size);
        ++blocks->used;
        if (!blocks->free) Pool_Grow(blocks);
        void* block = blocks->free;
        blocks->free = *static_cast<void**>(block);
        std::memset(block, 0, size);
        animation->tracks = static_cast<AnimationTrack*>(block);
    }
    SyncBytes(animation->tracks, size, file);
    for (int i = 0; i < animation->data->trackCount; ++i) {
        AnimationTrack& track = animation->tracks[i];
        SyncPicture(&track.picture, file);
        if (file->reading) track.before.text = g_noLetters;
    }
}
REPLACE_VOID(0x48FEE0, 0, SyncAnimation, s0, s1, s2)
}  // namespace pvzre
