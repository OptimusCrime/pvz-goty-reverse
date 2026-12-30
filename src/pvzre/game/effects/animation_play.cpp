// Playing animations: which part, how fast, what follows its end; and what single parts of them do (re/animation.md, re/effects.md).
#include "game/effects/animation_shared.h"

namespace pvzre {
void Attachment_SetColours(Attachment* attachment, const int* colour, bool hasAdded, const int* added, bool hasOverlay, const int* overlay);
void Attachment_UpdateById(std::uint32_t* attached, const float* matrix);
void Reanim_AttachMatrix(Animation* animation, float* matrix, int track);
void Reanim_BasePoseMatrix(Animation* animation, float* matrix, int track);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);

int Reanim_TrackNumber(Animation* animation, const char* track) {
    for (int i = 0; i < animation->data->trackCount; ++i) if (SameName(TrackOf(animation, i).name, track)) return i;
    return 0;
}
REPLACE(0x47AFA0, 4, Reanim_TrackNumber, ebx, s0)

bool Reanim_HasTrack(Animation* animation, const char* track) {
    for (int i = 0; i < animation->data->trackCount; ++i) if (SameName(TrackOf(animation, i).name, track)) return true;
    return false;
}
REPLACE(0x47B340, 4, Reanim_HasTrack, ebx, s0)

void* Reanim_TrackPicture(Animation* animation, const char* track) { return animation->tracks[Reanim_TrackNumber(animation, track)].picture; }
REPLACE(0x47B4F0, 0, Reanim_TrackPicture, ecx, eax)
void Reanim_SetPictureOfTrack(Animation* animation, const char* track, void* picture) { animation->tracks[Reanim_TrackNumber(animation, track)].picture = picture; }
REPLACE_VOID(0x47B510, 4, Reanim_SetPictureOfTrack, ecx, eax, s0)

// One part, or without a name all, stays until its next frame is reached that is not shown.
void Reanim_KeepUntilGone(Animation* animation, const char* maybe) {
    if (maybe) { animation->tracks[Reanim_TrackNumber(animation, maybe)].vanishes = false; return; }
    for (int i = 0; i < animation->data->trackCount; ++i) animation->tracks[i].vanishes = false;
}
REPLACE_VOID(0x47B530, 0, Reanim_KeepUntilGone, ecx, eax)

void Reanim_SetTrackGroup(Animation* animation, const char* track, int group) {
    for (int i = 0; i < animation->data->trackCount; ++i)
        if (SameName(TrackOf(animation, i).name, track)) { animation->tracks[i].group = group; return; }
}
REPLACE_VOID(0x47BA80, 8, Reanim_SetTrackGroup, ebx, s0, s1)

void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group) {
    int length = 0;
    while (prefix[length]) ++length;
    for (int i = 0; i < animation->data->trackCount; ++i) if (SameName(TrackOf(animation, i).name, prefix, length)) animation->tracks[i].group = group;
}
REPLACE_VOID(0x47BAD0, 12, Reanim_SetGroupByPrefix, s0, s1, s2)

void Reanim_ShowOnlyGlow(Animation* animation) {
    constexpr int kShown = 0, kHidden = -1;
    for (int i = 0; i < animation->data->trackCount; ++i) animation->tracks[i].group = SameName(TrackOf(animation, i).name, names::partGlow) ? kShown : kHidden;
}
REPLACE_VOID(0x47BA20, 4, Reanim_ShowOnlyGlow, s0)

// A part by name: from its first frame shown to its last. One never shown is a single frame, the first of all.
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count) {
    if (animation->data->trackCount == 0) { *first = *count = 0; return; }
    const TrackData& track = TrackOf(animation, Reanim_TrackNumber(animation, name));
    *first = 0;
    *count = 1;
    int i = 0;
    while (i < track.frameCount && !(track.frames[i].shown >= 0)) ++i;
    if (i < track.frameCount) *first = i;
    for (; i < track.frameCount; ++i) if (track.frames[i].shown >= 0) *count = i - *first + 1;
}
REPLACE_VOID(0x47B250, 8, Reanim_SetTrackRange, eax, edx, s0, s1)

bool Reanim_ShowsTrack(Animation* animation, const char* track) {
    int first, count;
    Reanim_SetTrackRange(animation, track, &first, &count);
    return animation->firstFrame == first && animation->frameCount == count;
}
REPLACE(0x47C680, 0, Reanim_ShowsTrack, esi, edx)

// From the start of the part, or from its end when it plays backwards.
void Reanim_SetPart(Animation* animation, const char* track) {
    animation->at = animation->rate >= 0 ? 0.0f : kJustBelowOne;
    animation->lastTime = -1;
    Reanim_SetTrackRange(animation, track, &animation->firstFrame, &animation->frameCount);
}
REPLACE_VOID(0x47B300, 4, Reanim_SetPart, ecx, s0)

// Keeps the pose of now, to go over from it to the next part in so many updates.
void Reanim_PlayTrack(Animation* animation, int mixing) {
    for (int i = 0; i < animation->data->trackCount; ++i) {
        AnimationFrame now;
        Reanim_TrackState(animation, i, &now);
        if (Rounded(now.shown) < 0) continue;
        AnimationTrack& track = animation->tracks[i];
        track.before = now;
        track.mixLeft = track.mixLength = mixing;
        track.before.picture = track.before.font = nullptr;
        track.before.text = names::emptyText;
    }
}
REPLACE_VOID(0x47B390, 8, Reanim_PlayTrack, s0, s1)

void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate) {
    if (mixing > 0) Reanim_PlayTrack(animation, mixing);
    if (rate != 0) animation->rate = rate;
    animation->loop = loop;
    animation->loops = 0;
    Reanim_SetPart(animation, track);
}
REPLACE_VOID(0x47BC70, 12, Reanim_PlayAndStart, esi, s0, s1, eax, s2)

// True in the one update that passes this moment of the part, also over its end.
bool Reanim_PassedTime(Animation* animation, float time) {
    if (animation->frameCount == 0 || !(animation->lastTime >= 0) || !(animation->rate > 0)) return false;
    const float before = animation->lastTime, now = animation->at;
    return before <= now ? before <= time && time < now : before <= time || time < now;
}
REPLACE(0x47BBF0, 4, Reanim_PassedTime, ecx, s0)

// The animation of this kind: itself or one that hangs on its parts.
Animation* Reanim_FindInside(Animation* animation, int kind) {
    if (animation->kind == kind) return animation;
    for (int i = 0; i < animation->data->trackCount; ++i) {
        Animation* hanging = Attachment_FirstReanim(&animation->tracks[i].attached);
        if (!hanging) continue;
        if (Animation* found = Reanim_FindInside(hanging, kind)) return found;
    }
    return nullptr;
}
REPLACE(0x47C6C0, 4, Reanim_FindInside, ecx, s0)

void Reanim_ColourAttached(Animation* animation) {
    for (int i = 0; i < animation->data->trackCount; ++i)
        if (Attachment* attachment = FindAttachment(animation->tracks[i].attached))
            Attachment_SetColours(attachment, animation->tint, animation->hasAdded, animation->added, animation->hasOverlay, animation->overlay);
}
REPLACE_VOID(0x47BB60, 0, Reanim_ColourAttached, ecx)

void Reanim_AttachTo(Animation* child, Animation* owner, const char* track) {
    if (owner->data->trackCount == 0) return;
    if (owner->baseFrame == -1) owner->baseFrame = owner->firstFrame;
    Attachment_Create(&owner->tracks[Reanim_TrackNumber(owner, track)].attached, kAnimation, child->id, 0, 0);
    child->hanging = true;
}
REPLACE_VOID(0x47AFF0, 0, Reanim_AttachTo, esi, eax, edx)

AttachedPart* Reanim_AttachParticles(Animation* animation, const char* track, Particles* maybe, float x, float y) {
    const int number = Reanim_TrackNumber(animation, track);
    float base[9];
    Reanim_BasePoseMatrix(animation, base, number);
    const Point at = Transformed(base, x, y);
    if (!maybe) return nullptr;
    AttachedPart* part = Attachment_Create(&animation->tracks[number].attached, kParticles, maybe->id, at.x, at.y);
    maybe->hanging = true;
    return part;
}
REPLACE(0x47B0D0, 12, Reanim_AttachParticles, ecx, eax, s0, s1, s2)

namespace {
enum LoopKind { kRound = 0, kRoundAll = 1, kOnce = 2, kStays = 3, kOnceAll = 4, kStaysAll = 5 };  // "All": the last frame too stands for its time

// What happens at an end of the part, 1 forwards or 0 backwards.
void PassEnd(Animation& a, bool forwards) {
    const auto passed = [&] { return forwards ? a.at >= 1 : a.at < 0; };
    if (!passed()) return;
    if (IsOneOf(a.loop, kRound, kRoundAll)) {
        do {
            a.at = static_cast<float>(forwards ? a.at - 1.0 : a.at + 1.0);
            ++a.loops;
        } while (passed());
    } else if (a.loop >= kOnce && a.loop <= kStaysAll) {
        a.at = forwards ? 1.0f : 0.0f;
        a.loops = 1;
        if (IsOneOf(a.loop, kOnce, kOnceAll)) a.gone = true;
    }
}
float ShakenBy(float reach) {
    const float lowest = -reach;
    return static_cast<float>(static_cast<double>(RandomFloatBelow(static_cast<float>(static_cast<double>(reach) - lowest))) + lowest);
}
}  // namespace

void Reanim_Update(Animation* animation) {
    if (animation->frameCount == 0 || animation->gone) return;
    animation->lastTime = animation->at;
    animation->at = static_cast<float>(animation->rate * static_cast<double>(0.01f) / animation->frameCount + animation->at);
    PassEnd(*animation, animation->rate > 0);
    constexpr int kAttacherLetters = 10;
    for (int i = 0; i < animation->data->trackCount; ++i) {
        AnimationTrack& track = animation->tracks[i];
        if (track.mixLeft > 0) --track.mixLeft;
        if (track.shake != 0) {
            track.shakenX = ShakenBy(track.shake);
            track.shakenY = ShakenBy(track.shake);
        }
        if (SameName(TrackOf(animation, i).name, names::attacher, kAttacherLetters)) Attacher_Update(animation, i);
        if (track.attached != 0) {
            float matrix[9];
            Reanim_AttachMatrix(animation, matrix, i);
            Attachment_UpdateById(&track.attached, matrix);
        }
    }
}
REPLACE_VOID(0x479B20, 0, Reanim_Update, ecx)
}  // namespace pvzre
