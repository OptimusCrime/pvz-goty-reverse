// What records are before a file is read, and what is put in afterwards where the file says nothing (re/particles.md, re/animation.md, re/data_details.md).
#include "framework/library.h"
#include "game/definitions/definition_shared.h"
#include "game/effects/particle_shared.h"
#include "game/effects/trail_shared.h"

namespace pvzre {
namespace definitions {
using effects::TrailKind;

namespace {
constexpr float kPicturesPerSecond = 12;
constexpr int kOnePicture = 1;
template <class T> T* Emptied(T* record) {
    std::memset(record, 0, sizeof(T));
    return record;
}
bool LoadNamed(const char* name, const RecordLayout& layout, void* record) {
    const OwnText text(name);
    return Definition_Load(&text, &layout, record);
}
FloatNode* NewSingleValue(float value) {
    constexpr CurveKind kNotGiven{0}, kStraight{1};
    FloatNode* const node = static_cast<FloatNode*>(Library_NewArray(sizeof(FloatNode)));
    *node = {0, value, value, kNotGiven, kStraight};
    return node;
}
}  // namespace

// The makers of single records: also called with nothing, for room that was not there.
AnimationFrame* Definition_InitFrame(AnimationFrame* maybe) {
    if (maybe) *maybe = {kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, nullptr, nullptr, names::emptyText};
    return maybe;
}
REPLACE(0x4794C0, 0, Definition_InitFrame, s0)

TrackData* Definition_InitTrack(TrackData* maybe) {
    if (maybe) *maybe = {names::emptyText, nullptr, 0};
    return maybe;
}
REPLACE(0x479500, 0, Definition_InitTrack, s0)

AnimationData* Definition_InitAnimation(AnimationData* maybe) {
    if (maybe) *maybe = {nullptr, 0, kPicturesPerSecond, nullptr};
    return maybe;
}
REPLACE(0x479520, 0, Definition_InitAnimation, s0)

FieldRow* Definition_InitField(FieldRow* maybe) { return maybe ? Emptied(maybe) : nullptr; }
REPLACE(0x523D30, 0, Definition_InitField, s0)

EmitterKind* Definition_InitEmitter(EmitterKind* maybe) {
    if (!maybe) return nullptr;
    Emptied(maybe);
    maybe->frames = kOnePicture;
    maybe->shape = kBox;
    maybe->name = maybe->goesOverTo = names::emptyText;
    return maybe;
}
REPLACE(0x523D50, 0, Definition_InitEmitter, s0)

SystemKind* Definition_InitParticles(SystemKind* maybe) { return maybe ? Emptied(maybe) : nullptr; }
REPLACE(0x523DB0, 0, Definition_InitParticles, s0)

TrailKind* Trail_ConstructDefinition(TrailKind* kind) {
    Emptied(kind);
    kind->mostPoints = effects::kFewestPoints;
    kind->leastDistance = 1;
    return kind;
}
REPLACE(0x529FF0, 0, Trail_ConstructDefinition, ecx)
TrailKind* Definition_InitTrail(TrailKind* maybe) { return maybe ? Trail_ConstructDefinition(maybe) : nullptr; }
REPLACE(0x52A020, 0, Definition_InitTrail, s0)

// One value for all the time. Its curve still says that the file has none, and 0 is what no value means anyway.
void Definition_DefaultCurve(FloatTrack* track, float value) {
    if (track->nodes || value == 0) return;
    track->count = 1;
    track->nodes = NewSingleValue(value);
}
REPLACE_VOID(0x448F90, 0, Definition_DefaultCurve, esi, s0)

bool Particle_LoadDefinition(const char* name, SystemKind* system) {
    constexpr float kNoLimit = -1, kUsualLife = 100, kUnchanged = 1;
    if (!LoadNamed(name, g_particleLayout, system)) return false;
    for (int i = 0; i < system->count; ++i) {
        EmitterKind& kind = system->emitters[i];
        for (FloatTrack* limit : {&kind.leastAlive, &kind.mostAlive, &kind.mostLaunched}) Definition_DefaultCurve(limit, kNoLimit);
        Definition_DefaultCurve(&kind.particleDuration, kUsualLife);
        for (FloatTrack& part : kind.systemColour) Definition_DefaultCurve(&part, kUnchanged);
        Definition_DefaultCurve(&kind.systemBrightness, kUnchanged);
        for (FloatTrack& part : kind.particleColour) Definition_DefaultCurve(&part, kUnchanged);
        for (FloatTrack* factor : {&kind.particleBrightness, &kind.scale, &kind.stretch}) Definition_DefaultCurve(factor, kUnchanged);
        if (kind.picture) static_cast<PictureUse*>(kind.picture)->flags |= kDrawnRepeated;
    }
    return true;
}
REPLACE(0x523DD0, 0, Particle_LoadDefinition, ecx, s0)

bool Trail_Load(const char* name, TrailKind* kind) {
    if (!LoadNamed(name, g_trailLayout, kind)) return false;
    Definition_DefaultCurve(&kind->widthOverLength, 1);
    Definition_DefaultCurve(&kind->widthOverTime, 1);
    Definition_DefaultCurve(&kind->duration, 100);
    Definition_DefaultCurve(&kind->alphaOverLength, 1);
    Definition_DefaultCurve(&kind->alphaOverTime, 1);
    return true;
}
REPLACE(0x52A060, 0, Trail_Load, ecx, edi)

// A frame says only what changes: everything else is as in the frame before.
bool Reanim_LoadDefinition(const Text* name, AnimationData* data) {
    if (!Definition_Load(name, static_cast<const RecordLayout*>(g_animationLayout.At()), data)) return false;
    for (int i = 0; i < data->trackCount; ++i) {
        const TrackData& track = static_cast<TrackData*>(data->tracks)[i];
        AnimationFrame before{0, 0, 0, 0, 1, 1, 0, 1, nullptr, nullptr, names::emptyText};
        for (int n = 0; n < track.frameCount; ++n) {
            AnimationFrame& frame = track.frames[n];
            for (float AnimationFrame::* value : {&AnimationFrame::x, &AnimationFrame::y, &AnimationFrame::skewX, &AnimationFrame::skewY,
                                                  &AnimationFrame::scaleX, &AnimationFrame::scaleY, &AnimationFrame::shown, &AnimationFrame::alpha}) {
                if (frame.*value == kNotSet) frame.*value = before.*value;
            }
            if (!frame.picture) frame.picture = before.picture;
            if (!frame.font) frame.font = before.font;
            if (!*frame.text) frame.text = before.text;
            before = frame;
        }
    }
    return true;
}
REPLACE(0x479540, 0, Reanim_LoadDefinition, eax, s0)
}  // namespace definitions
}  // namespace pvzre
