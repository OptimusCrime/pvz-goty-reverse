// Animations and what hangs on them are drawn in groups (re/animation.md).
#include "game/animation_shared.h"
#include "game/mode_drawing.h"

namespace pvzre {
// Pieces of one picture, collected to be drawn at once.
struct Triangles { void* picture; char pieces[768 * 20]; int count, mode; };
static_assert(sizeof(Triangles) == 0x3C0C);
ORIGINAL(0x44A860, void, TriangleGroup_Clear, (Triangles* triangles), REG(eax, 0))
ORIGINAL(0x44A8A0, void, Triangles_DrawAll, (Triangles* triangles, Graphics* g), STACK(1) REG(esi, 0))
ORIGINAL(0x47A310, bool, Animation_DrawTrack, (Animation* animation, Graphics* g, int track, Triangles* triangles), STACK(3) STACK(2) STACK(1) STACK(0))

void Reanim_Draw(Animation* animation, Graphics* g, int group) {
    if (animation->gone) return;
    Triangles triangles;
    TriangleGroup_Clear(&triangles);
    for (int i = 0; i < animation->data->trackCount; ++i) {
        const AnimationTrack& track = animation->tracks[i];
        if (track.group != group) continue;
        const bool drawn = Animation_DrawTrack(animation, g, i, &triangles);
        if (track.attached == 0) continue;
        Triangles_DrawAll(&triangles, g);  // what hangs on the part lies over what came before
        if (Attachment* attachment = FindAttachment(track.attached)) Attachment_DrawAll(attachment, g, !drawn);
    }
    Triangles_DrawAll(&triangles, g);
}
REPLACE_VOID(0x47AEB0, 8, Reanim_Draw, ecx, s0, s1)

void Reanim_DrawAll(Animation* animation, Graphics* g) {
    constexpr int kGroups = 18;
    for (int group = 0; group < kGroups; ++group) Reanim_Draw(animation, g, group);
}
REPLACE_VOID(0x47ADF0, 0, Reanim_DrawAll, edi, esi)

// Where the part it hangs on is not drawn, what follows that part is not drawn either.
void Attachment_DrawAll(Attachment* attachment, Graphics* g, bool partHidden) {
    for (int i = 0; i < attachment->count; ++i) {
        const AttachedPart& part = PartsOf(attachment)[i];
        if (partHidden && part.followsTrack) continue;
        if (part.kind == kParticles) { if (Particles* p = FindParticles(part.id)) ParticleSystem_Draw(p, g); }
        else if (part.kind == kTrail) { if (Trail* t = Trails().Find(part.id)) Trail_Draw(t, g); }
        else if (part.kind == kAnimation) { if (Animation* a = FindHanging(part.id)) Reanim_DrawAll(a, g); }
        else if (part.kind == kAttachment) { if (Attachment* n = FindAttachment(part.id)) Attachment_DrawAll(n, g, partHidden); }
    }
}
REPLACE_VOID(0x406830, 8, Attachment_DrawAll, ecx, s0, s1)

void Attachment_DrawById(std::uint32_t id, Graphics* g, bool partHidden) {
    if (Attachment* attachment = FindAttachment(id)) Attachment_DrawAll(attachment, g, partHidden);
}
REPLACE_VOID(0x406EB0, 0, Attachment_DrawById, edx, s0, s1)
}  // namespace pvzre
