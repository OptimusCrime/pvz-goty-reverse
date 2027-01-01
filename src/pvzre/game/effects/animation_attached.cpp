// What hangs on parts of animations and on other things: up to sixteen effects that move, are coloured and end with their owner (re/animation.md, "Attachments").
#include <cstring>

#include "game/effects/animation_shared.h"
#include "game/definitions/known_definitions.h"

namespace pvzre {
void Reanim_ColourAttached(Animation* animation);

namespace {
// Runs over the parts still there, one function for each kind; without one the kind is passed over.
template <class P, class T, class A, class B> void EachPart(Attachment* attachment, const P& particles, const T& trail, const A& animation, const B& nested, bool passOverKept = false) {
    for (int i = 0; i < attachment->count; ++i) {
        AttachedPart& part = PartsOf(attachment)[i];
        if (passOverKept && part.keepsColour) continue;  // asked before the part is looked up
        switch (part.kind) {
            case kParticles: if (Particles* p = FindParticles(part.id)) particles(*p, part); break;
            case kTrail: if (Trail* t = Trails().Find(part.id)) trail(*t, part); break;
            case kAnimation: if (Animation* a = FindHanging(part.id)) animation(*a, part); break;
            case kAttachment: if (Attachment* n = FindAttachment(part.id)) nested(*n, part); break;
        }
    }
}
constexpr auto kPassOver = [](auto&, AttachedPart&) {};
void Forget(Attachment* attachment) {
    attachment->count = 0;
    attachment->gone = true;
}
}  // namespace

Attachment* Attachment_Construct(Attachment* attachment) {
    for (int i = 0; i < 16; ++i) SetIdentity(PartsOf(attachment)[i].matrix);
    attachment->count = 0;
    attachment->gone = false;
    return attachment;
}
REPLACE(0x405F40, 0, Attachment_Construct, ebx)

// Hangs something on: into the attachment there is, or a new one.
AttachedPart* Attachment_Create(std::uint32_t* attached, int kind, std::uint32_t id, float x, float y) {
    Attachment* attachment = FindAttachment(*attached);
    if (!attachment || attachment->gone) {
        attachment = Pool_AddAttachment(g_effects->attachments);
        *attached = attachment->id;
    }
    AttachedPart& part = PartsOf(attachment)[attachment->count];
    part.id = id;
    part.kind = kind;
    part.followsTrack = false;
    SetIdentity(part.matrix);
    part.matrix[2] = x;
    part.matrix[5] = y;
    ++attachment->count;
    return &part;
}
REPLACE(0x407050, 0, Attachment_Create, ebx, s0, s1, s2, s3)

AttachedPart* Attachment_AddReanim(std::uint32_t* attached, Animation* animation, float x, float y) {
    AttachedPart* part = Attachment_Create(attached, kAnimation, animation->id, x, y);
    animation->hanging = true;
    return part;
}
REPLACE(0x4070E0, 0, Attachment_AddReanim, ebx, esi, s0, s1)

AttachedPart* Attachment_AddParticles(std::uint32_t* attached, Particles* maybe, float x, float y) {
    if (!maybe) return nullptr;
    AttachedPart* part = Attachment_Create(attached, kParticles, maybe->id, x, y);
    maybe->hanging = true;
    return part;
}
REPLACE(0x407110, 0, Attachment_AddParticles, ebx, esi, s0, s1)

Attachment* Attachment_FindUsed(std::uint32_t* attached) {
    Attachment* attachment = FindAttachment(*attached);
    return attachment && attachment->count != 0 ? attachment : nullptr;
}
REPLACE(0x407010, 0, Attachment_FindUsed, ecx)

Animation* Attachment_FirstReanim(std::uint32_t* attached) {
    Attachment* attachment = FindAttachment(*attached);
    if (!attachment) return nullptr;
    for (int i = 0; i < attachment->count; ++i) {
        const AttachedPart& part = PartsOf(attachment)[i];
        if (part.kind != kAnimation) continue;
        if (Animation* found = FindHanging(part.id)) return found;
    }
    return nullptr;
}
REPLACE(0x406F90, 0, Attachment_FirstReanim, eax)

// Ends everything that hangs on it.
void Attachment_Free(Attachment* attachment) {
    for (int i = 0; i < attachment->count; ++i) {
        AttachedPart& part = PartsOf(attachment)[i];
        if (part.kind == kParticles) { if (Particles* p = FindParticles(part.id)) ParticleSystem_End(p); }
        else if (part.kind == kTrail) { if (Trail* t = Trails().Find(part.id)) t->gone = true; }
        else if (part.kind == kAnimation) { if (Animation* a = FindHanging(part.id)) Reanim_Free(a); }
        else if (part.kind == kAttachment) { if (Attachment* n = FindAttachment(part.id)) Attachment_Free(n); }
        part.id = 0;
    }
    Forget(attachment);
}
REPLACE_VOID(0x406AE0, 0, Attachment_Free, ecx)

// Lets everything go: it lives on by itself.
void Attachment_Detach(Attachment* attachment) {
    for (int i = 0; i < attachment->count; ++i) {
        AttachedPart& part = PartsOf(attachment)[i];
        if (part.kind == kParticles) { if (Particles* p = FindParticles(part.id)) p->hanging = false; }
        else if (part.kind == kTrail) { if (Trail* t = Trails().Find(part.id)) t->hanging = false; }
        else if (part.kind == kAnimation) { if (Animation* a = FindHanging(part.id)) a->hanging = false; }
        else if (part.kind == kAttachment) { if (Attachment* n = FindAttachment(part.id)) Attachment_Detach(n); }
        part.id = 0;
    }
    Forget(attachment);
}
REPLACE_VOID(0x4069A0, 0, Attachment_Detach, ecx)

void Attachment_FreeById(std::uint32_t* attached) {
    if (*attached == 0) return;
    Attachment* attachment = FindAttachment(*attached);
    *attached = 0;
    if (attachment) Attachment_Free(attachment);
}
REPLACE_VOID(0x406EF0, 0, Attachment_FreeById, esi)

void Attachment_DetachById(std::uint32_t* attached) {
    if (*attached == 0) return;
    Attachment* attachment = FindAttachment(*attached);
    *attached = 0;
    if (attachment) Attachment_Detach(attachment);
}
REPLACE_VOID(0x406F40, 0, Attachment_DetachById, esi)

// One update of everything that hangs on it; what is over is taken out.
void Attachment_Update(Attachment* attachment) {
    for (int i = 0; i < attachment->count;) {
        AttachedPart* part = &PartsOf(attachment)[i];
        bool lives = false;
        if (part->kind == kParticles) { Particles* p = FindParticles(part->id); if (p && !p->gone) { Particles_UpdateSystem(p); lives = true; } }
        else if (part->kind == kTrail) { Trail* t = Trails().Find(part->id); if (t && !t->gone) { Trail_Update(t); lives = true; } }
        else if (part->kind == kAnimation) { Animation* a = FindHanging(part->id); if (a && !a->gone) { Reanim_Update(a); lives = true; } }
        else if (part->kind == kAttachment) { if (Attachment* n = FindAttachment(part->id)) { Attachment_Update(n); lives = true; } }
        if (lives) { ++i; continue; }
        const int after = attachment->count - i - 1;
        if (after > 0) std::memmove(part, part + 1, after * sizeof(AttachedPart));
        --attachment->count;
    }
    if (attachment->count == 0) attachment->gone = true;
}
REPLACE_VOID(0x405FB0, 0, Attachment_Update, ecx)

void Attachment_SetPosition(Attachment* attachment, const Point* place) {
    const auto of = [&](const AttachedPart& part) { return Transformed(part.matrix, place->x, place->y); };
    EachPart(attachment,
        [&](Particles& p, AttachedPart& part) { const Point at = of(part); ParticleSystem_SetPosition(&p, at.x, at.y); },
        [&](Trail& t, AttachedPart& part) { const Point at = of(part); Trail_AddPoint(&t, at.x, at.y); },
        [&](Animation& a, AttachedPart& part) { const Point at = of(part); a.moveX = at.x; a.moveY = at.y; },
        [&](Attachment& n, AttachedPart& part) { const Point at = of(part); Attachment_SetPosition(&n, &at); });
}
REPLACE_VOID(0x406130, 4, Attachment_SetPosition, ecx, s0)

void Attachment_SetMatrix(Attachment* attachment, const float* matrix) {
    float m[9];
    const auto of = [&](const AttachedPart& part) { MultiplyStepwise(m, matrix, part.matrix); };
    EachPart(attachment,
        [&](Particles& p, AttachedPart& part) { of(part); ParticleSystem_SetPosition(&p, m[2], m[5]); },
        [&](Trail& t, AttachedPart& part) { of(part); t.shift = {m[2], m[5]}; },
        [&](Animation& a, AttachedPart& part) { of(part); std::memcpy(a.matrix, m, sizeof m); },
        [&](Attachment& n, AttachedPart& part) { of(part); Attachment_SetMatrix(&n, m); });
}
REPLACE_VOID(0x4066A0, 4, Attachment_SetMatrix, ecx, s0)

void Attachment_UpdateById(std::uint32_t* attached, const float* matrix) {
    Attachment* attachment = FindAttachment(*attached);
    if (!attachment) { *attached = 0; return; }
    Attachment_Update(attachment);
    Attachment_SetMatrix(attachment, matrix);
}
REPLACE_VOID(0x406CD0, 0, Attachment_UpdateById, edi, s0)

void Attachment_UpdateAtPlace(std::uint32_t* attached, float x, float y) {
    Attachment* attachment = FindAttachment(*attached);
    if (!attachment) { *attached = 0; return; }
    Attachment_Update(attachment);
    const Point place{x, y};
    Attachment_SetPosition(attachment, &place);
}
REPLACE_VOID(0x406D20, 0, Attachment_UpdateAtPlace, edi, s0, s1)

void Attachment_SetScale(Attachment* attachment, float size) {
    EachPart(attachment, [&](Particles& p, AttachedPart&) { Particles_ScaleAll(&p, size); }, kPassOver,
        [&](Animation& a, AttachedPart&) { a.scaleX = a.scaleY = size; }, [&](Attachment& n, AttachedPart&) { Attachment_SetScale(&n, size); });
}
REPLACE_VOID(0x406570, 4, Attachment_SetScale, ecx, s0)

void Attachment_SetColour(Attachment* attachment, const int* colour) {
    EachPart(attachment, [&](Particles& p, AttachedPart&) { ParticleSystem_SetColour(&p, colour, names::emptyText); }, kPassOver,
        [&](Animation& a, AttachedPart&) { std::memcpy(a.tint, colour, sizeof a.tint); }, [&](Attachment& n, AttachedPart&) { Attachment_SetColour(&n, colour); });
}
REPLACE_VOID(0x4062B0, 4, Attachment_SetColour, ecx, s0)

void Attachment_SetColours(Attachment* attachment, const int* colour, bool hasAdded, const int* added, bool hasOverlay, const int* overlay) {
    EachPart(attachment,
        [&](Particles& p, AttachedPart&) {
            ParticleSystem_SetColour(&p, colour, nullptr);
            Particles_SetExtraDraw(&p, hasAdded);
        }, kPassOver,
        [&](Animation& a, AttachedPart&) {
            std::memcpy(a.tint, colour, sizeof a.tint);
            std::memcpy(a.added, added, sizeof a.added);
            a.hasAdded = hasAdded;
            std::memcpy(a.overlay, overlay, sizeof a.overlay);
            a.hasOverlay = hasOverlay;
            Reanim_ColourAttached(&a);
        },
        [&](Attachment& n, AttachedPart&) { Attachment_SetColours(&n, colour, hasAdded, added, hasOverlay, overlay); }, true);
}
REPLACE_VOID(0x4063C0, 20, Attachment_SetColours, ecx, s0, s1, s2, s3, s4)

void Attachment_FadeOutParticles(Attachment* attachment) {
    EachPart(attachment, [](Particles& p, AttachedPart&) { Particles_CrossFadeSystem(&p, names::emitterFadeOut); }, kPassOver, kPassOver, kPassOver);
}
REPLACE_VOID(0x406650, 0, Attachment_FadeOutParticles, ebx)

// Ends the hanging animations of one kind only.
void Attachment_FreeKind115(std::uint32_t* attached) {
    constexpr int kAnimationKind = 115;
    if (Attachment* attachment = FindAttachment(*attached))
        EachPart(attachment, kPassOver, kPassOver, [](Animation& a, AttachedPart&) { if (a.kind == kAnimationKind) Reanim_Free(&a); }, kPassOver);
}
REPLACE_VOID(0x406D90, 0, Attachment_FreeKind115, eax)

void Attachment_EndParticlesOfKind(std::uint32_t* attached, int kind) {
    Attachment* attachment = FindAttachment(*attached);
    if (!attachment) return;
    const void* data = g_particles.kinds + kind;
    EachPart(attachment, [&](Particles& p, AttachedPart& part) {
        if (p.data != data) return;
        ParticleSystem_End(&p);
        part.id = 0;
    }, kPassOver, kPassOver, kPassOver);
}
REPLACE_VOID(0x406E10, 0, Attachment_EndParticlesOfKind, eax, s0)

void Attachments_FreeAll(Pool<Attachment>* pool) {
    for (Attachment* a = NextLive<Attachment>(pool, nullptr); a; a = NextLive(pool, a)) {
        Attachment_Free(a);
        GiveBack(pool, a);
    }
    pool->firstFree = pool->used = 0;
}
REPLACE_VOID(0x4071F0, 0, Attachments_FreeAll, edi)

void AttachmentPool_Free(Pool<Attachment>* pool) { DissolvePool(pool, Attachments_FreeAll); }
REPLACE_VOID(0x407140, 0, AttachmentPool_Free, eax)
void Attachments_FreePool(Pool<Attachment>* pool) { DissolvePool(pool, Attachments_FreeAll); }
REPLACE_VOID(0x406C40, 4, Attachments_FreePool, s0)
}  // namespace pvzre
