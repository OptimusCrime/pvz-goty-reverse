// Parts whose name begins with "attacher__": their text says which other animation hangs there, what it plays and how fast (re/animation.md, re/effects.md).
#include <cmath>
#include <initializer_list>

#include "framework/texts.h"
#include "framework/library.h"
#include "framework/misc/text_print.h"
#include "game/effects/animation_shared.h"

namespace pvzre {  // written elsewhere
struct AnimationFrame; namespace definitions { struct AttacherWish; void Animation_ParseAttacher(const AnimationFrame* frame, AttacherWish* wish); }
}  // namespace pvzre

namespace pvzre {
struct AttacherWish { Text file, track; float rate; int loop; };
AnimationFrame* Reanim_ConstructFrame(AnimationFrame* frame);
void Reanim_FrameAt(Animation* animation, FrameTime* time);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
void Reanim_Free(Animation* animation);
void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y);
bool Reanim_HasTrack(Animation* animation, const char* track);
void Reanim_PlayTrack(Animation* animation, int mixing);
void Attachment_FreeById(std::uint32_t* attached);
Attachment* Attachment_FindUsed(std::uint32_t* attached);
Animation* Attachment_FirstReanim(std::uint32_t* attached);
AttachedPart* Attachment_Create(std::uint32_t* attached, int kind, std::uint32_t id, float x, float y);
void Attachment_SetColours(Attachment* attachment, const int* colour, bool hasAdded, const int* added, bool hasOverlay, const int* overlay);
inline void Animation_ParseAttacher(const AnimationFrame* frame, AttacherWish* wish) { return Same<void>(static_cast<void (*)(const AnimationFrame*, definitions::AttacherWish*)>(pvzre::definitions::Animation_ParseAttacher), frame, wish); }
Colour* Colour_Multiply(Colour* result, const Colour* a, const Colour* b);

namespace {
constexpr float kAlmostNothing = 9.999999974752427e-07f, kWalkingRate = 12.0f;
constexpr int kNoKind = -1, kMixing = 20;
struct AnimationFile { int kind; const char* name; int flags; };
struct OwnLetters : Text {
    OwnLetters() { capacity = 15; size = 0; inside[0] = 0; }
    ~OwnLetters() { if (capacity >= 16) Library_Delete(elsewhere); }
    OwnLetters(const OwnLetters&) = delete;
};
struct OwnWish : AttacherWish {
    OwnWish() { for (Text* t : {&file, &track}) { t->capacity = 15; t->size = 0; t->inside[0] = 0; } }
    ~OwnWish() { for (Text* t : {&track, &file}) if (t->capacity >= 16) Library_Delete(t->elsewhere); }
    OwnWish(const OwnWish&) = delete;
};
int KindNamed(const Text& name) {
    if (name.size == 0) return kNoKind;
    OwnLetters file;
    Text_Format(&file, "reanim\\%s.reanim", CharactersOf(name));
    for (int i = 0; i < g_animationFileCount; ++i) {
        const AnimationFile& known = static_cast<const AnimationFile*>(g_animationFiles)[i];
        if (Library_CompareNoCase(CharactersOf(file), known.name) == 0) return known.kind;
    }
    return kNoKind;
}
}  // namespace

// So that the feet stay where they step: the other animation walks as fast as this part moves while its text stays the same.
void Attacher_MatchGround(Animation* animation, int track, Animation* walker) {
    FrameTime now;
    const TrackData& part = TrackOf(animation, track);
    Reanim_FrameAt(animation, &now);
    int begin = now.first, end = now.first;
    while (begin > animation->firstFrame && part.frames[begin - 1].text == part.frames[begin].text) --begin;
    const int last = animation->firstFrame + animation->frameCount - 1;
    while (end < last && part.frames[end + 1].text == part.frames[end].text) ++end;
    const int length = end - begin;
    if (kAlmostNothing > std::fabs(animation->rate)) { walker->rate = 0; return; }
    const float way = static_cast<float>(-(static_cast<double>(part.frames[end - 1].x) - part.frames[begin].x));
    const float duration = static_cast<float>(length / static_cast<double>(animation->rate));
    if (kAlmostNothing > std::fabs(duration)) { walker->rate = 0; return; }

    const int ground = Reanim_TrackNumber(walker, names::partGround);
    const AnimationFrame* const steps = TrackOf(walker, ground).frames + walker->firstFrame;
    const float step = static_cast<float>(static_cast<double>(steps[walker->frameCount - 1].x) - steps[0].x);
    if (step < kAlmostNothing || way < kAlmostNothing) { walker->rate = 0; return; }
    const float rounds = static_cast<float>(static_cast<double>(way) / step);
    AnimationFrame moment;
    Reanim_ConstructFrame(&moment);
    Reanim_TrackState(walker, ground, &moment);
    if (Attachment* const attachment = Attachment_FindUsed(&animation->tracks[track].attached)) {
        const float even = static_cast<float>(static_cast<double>(walker->at) * step), gone = static_cast<float>(static_cast<double>(moment.x) - steps[0].x);
        PartsOf(attachment)[0].matrix[2] = static_cast<float>(static_cast<double>(even) - gone);
    }
    walker->rate = static_cast<float>(static_cast<double>(walker->frameCount) * rounds / duration);
}
REPLACE_VOID(0x47BF30, 8, Attacher_MatchGround, esi, s0, s1)

void Attacher_Update(Animation* animation, int track) {
    AnimationTrack& own = animation->tracks[track];
    AnimationFrame moment;
    Reanim_ConstructFrame(&moment);
    Reanim_TrackState(animation, track, &moment);
    OwnWish wish;
    Animation_ParseAttacher(&moment, &wish);
    const int kind = KindNamed(wish.file);
    if (kind == kNoKind) { Attachment_FreeById(&own.attached); return; }

    Animation* other = Attachment_FirstReanim(&own.attached);
    if (!other || other->kind != kind) {
        Attachment_FreeById(&own.attached);
        Pool<Animation>* const pool = g_effects->animations;
        other = Effects_AddReanim(pool);
        other->pool = pool;
        other->drawOrder = 0;
        Reanim_EnsureLoaded(kind, 0);
        other->kind = kind;
        Reanim_Initialise(other, &g_animationData[kind], 0, 0);
        other->loop = wish.loop;
        other->rate = wish.rate;
        Attachment_Create(&own.attached, kAnimation, other->id, 0, 0);
        other->hanging = true;
        animation->baseFrame = -2;
    }
    if (wish.track.size != 0) {
        int first, count;
        Reanim_SetTrackRange(other, CharactersOf(wish.track), &first, &count);
        if (other->firstFrame != first || other->frameCount != count) {
            Reanim_PlayTrack(other, kMixing);
            other->at = 0 <= other->rate ? 0 : kJustBelowOne;
            other->lastTime = -1;
            Reanim_SetTrackRange(other, CharactersOf(wish.track), &other->firstFrame, &other->frameCount);
        }
        if (wish.rate == kWalkingRate && String_Compare(&wish.track, 0, wish.track.size, "anim_walk", 9) == 0 && Reanim_HasTrack(other, names::partGround)) Attacher_MatchGround(animation, track, other);
        else other->rate = wish.rate;
        other->loop = wish.loop;
    }
    int colour[4];
    Colour_Multiply(reinterpret_cast<Colour*>(colour), reinterpret_cast<const Colour*>(own.colour), reinterpret_cast<const Colour*>(animation->tint));
    const int alpha = Rounded(static_cast<float>(static_cast<double>(colour[3]) * moment.alpha));
    colour[3] = alpha <= 0 ? 0 : alpha < 255 ? alpha : 255;
    const bool hasAdded = animation->hasAdded, hasOverlay = animation->hasOverlay;
    if (Attachment* const attachment = FindAttachment(own.attached)) Attachment_SetColours(attachment, colour, hasAdded, animation->added, hasOverlay, animation->overlay);
}
REPLACE_VOID(0x47C130, 8, Attacher_Update, s0, s1)
}  // namespace pvzre
