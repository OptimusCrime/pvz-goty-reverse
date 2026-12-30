// Where the parts of an animation are at a moment: between two frames, and on the way from the part played before (re/animation.md).
#include "game/effects/animation_shared.h"

namespace pvzre {
float Curve_Value(CurveKind curve, float at, float from, float to);
int Reanim_TrackNumber(Animation* animation, const char* track);

namespace {
float Between(float from, float to, float part) { return static_cast<float>((static_cast<double>(to) - from) * part + from); }

// A turn of more than half a circle is not made; the new angle comes at once.
float NearAngle(float from, float to) {
    if (to > from + 180.0) to = from;
    return to < from - 180.0 ? from : to;
}
}  // namespace

AnimationFrame* Reanim_ConstructFrame(AnimationFrame* frame) {
    *frame = {kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, kNotSet, nullptr, nullptr, names::emptyText};
    return frame;
}
REPLACE(0x479490, 0, Reanim_ConstructFrame, eax)

void Reanim_MixFrames(const AnimationFrame* from, const AnimationFrame* to, AnimationFrame* out, float part) {
    const float skewX = NearAngle(from->skewX, to->skewX), skewY = NearAngle(from->skewY, to->skewY);
    AnimationFrame mixed = *from;
    mixed.x = Between(from->x, to->x, part);
    mixed.y = Between(from->y, to->y, part);
    mixed.scaleX = Between(from->scaleX, to->scaleX, part);
    mixed.scaleY = Between(from->scaleY, to->scaleY, part);
    mixed.alpha = Between(from->alpha, to->alpha, part);
    mixed.skewX = Between(from->skewX, skewX, part);
    mixed.skewY = Between(from->skewY, skewY, part);
    *out = mixed;
}
REPLACE_VOID(0x479DA0, 0, Reanim_MixFrames, ecx, eax, edx, s0)

void Reanim_FrameAt(Animation* animation, FrameTime* time) {
    const int count = animation->frameCount, steps = IsOneOf(animation->loop, 1, 4, 5) ? count : count - 1;
    const float place = static_cast<float>(static_cast<double>(animation->at) * steps + animation->firstFrame);
    const float whole = static_cast<float>(std::floor(static_cast<double>(place)));
    time->part = static_cast<float>(static_cast<double>(place) - whole);
    const int last = animation->firstFrame + count - 1;
    time->first = Rounded(whole);
    if (time->first < last) time->next = time->first + 1;
    else time->first = time->next = last;
}
REPLACE_VOID(0x47AD40, 0, Reanim_FrameAt, eax, edi)

void Reanim_FrameNow(Animation* animation, int track, const FrameTime* time, AnimationFrame* out) {
    const AnimationFrame* frames = TrackOf(animation, track).frames;
    const AnimationFrame &from = frames[time->first], &to = frames[time->next];
    AnimationFrame now = from;
    now.x = Between(from.x, to.x, time->part);
    now.y = Between(from.y, to.y, time->part);
    now.skewX = Between(from.skewX, to.skewX, time->part);
    now.skewY = Between(from.skewY, to.skewY, time->part);
    now.scaleX = Between(from.scaleX, to.scaleX, time->part);
    now.scaleY = Between(from.scaleY, to.scaleY, time->part);
    now.alpha = Between(from.alpha, to.alpha, time->part);
    if (from.shown != -1 && to.shown == -1 && time->part > 0 && animation->tracks[track].vanishes) now.shown = -1;
    *out = now;
}
REPLACE_VOID(0x479F70, 0, Reanim_FrameNow, ecx, eax, edi, esi)

// The frame a part shows now, with what is left of the part played before.
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out) {
    FrameTime time;
    Reanim_FrameAt(animation, &time);
    Reanim_FrameNow(animation, track, &time, out);
    const AnimationTrack& own = animation->tracks[track];
    if (Rounded(out->shown) >= 0 && own.mixLeft > 0) Reanim_MixFrames(out, &own.before, out, static_cast<float>(static_cast<double>(own.mixLeft) / own.mixLength));
}
REPLACE_VOID(0x479EE0, 4, Reanim_TrackState, s0, ebx, eax)

void Reanim_InterpolateTrack(const AnimationFrame* frame, float* matrix) {
    constexpr double kTurn = -0.01745329238474369;  // degrees, the other way round
    const float turnX = static_cast<float>(frame->skewX * kTurn), turnY = static_cast<float>(frame->skewY * kTurn);
    const auto cosine = [](float angle) { return static_cast<float>(std::cos(static_cast<double>(angle))); };
    const auto sine = [](float angle) { return static_cast<float>(std::sin(static_cast<double>(angle))); };
    matrix[0] = static_cast<float>(static_cast<double>(cosine(turnX)) * frame->scaleX);
    matrix[3] = static_cast<float>(-static_cast<double>(sine(turnX)) * frame->scaleX);
    matrix[6] = 0;
    matrix[1] = static_cast<float>(static_cast<double>(sine(turnY)) * frame->scaleY);
    matrix[4] = static_cast<float>(static_cast<double>(cosine(turnY)) * frame->scaleY);
    matrix[7] = 0;
    matrix[2] = frame->x;
    matrix[5] = frame->y;
    matrix[8] = 1;
}
REPLACE_VOID(0x47A040, 0, Reanim_InterpolateTrack, edi, esi)

// The matrix of a part in the pose that things are hung on in.
void Reanim_BasePoseMatrix(Animation* animation, float* matrix, int track) {
    constexpr int kNone = -2, kFirstFrame = -1;
    if (animation->baseFrame == kNone) { SetIdentity(matrix); return; }
    const int frame = animation->baseFrame == kFirstFrame ? animation->firstFrame : animation->baseFrame;
    const FrameTime time{0, frame, frame + 1};
    AnimationFrame now;
    Reanim_FrameNow(animation, track, &time, &now);
    Reanim_InterpolateTrack(&now, matrix);
}
REPLACE_VOID(0x47B040, 4, Reanim_BasePoseMatrix, ecx, ebx, s0)

// How a part has moved since that pose: what hangs on it moves the same way.
void Reanim_AttachMatrix(Animation* animation, float* matrix, int track) {
    AnimationFrame frame;
    Reanim_TrackState(animation, track, &frame);
    float now[9], base[9], back[9];
    Reanim_InterpolateTrack(&frame, now);
    Matrix_Multiply(now, animation->matrix, now);
    Reanim_BasePoseMatrix(animation, base, track);
    Matrix_Invert(back, base);
    MultiplyStepwise(matrix, now, back);
}
REPLACE_VOID(0x47B170, 8, Reanim_AttachMatrix, s0, s1, eax)

float FloatTrack_Value(const FloatTrack* track, float at, float chance) {
    const auto valueAt = [&](const FloatNode& n) { return Curve_Value(n.spread, chance, n.low, n.high); };
    if (track->count == 0) return 0;
    const FloatNode* nodes = track->nodes;
    if (at < nodes[0].time) return valueAt(nodes[0]);
    for (int i = 1; i < track->count; ++i) {
        const FloatNode &from = nodes[i - 1], &to = nodes[i];
        if (to.time < at) continue;
        const float end = valueAt(to), start = valueAt(from);
        return Curve_Value(from.onward, static_cast<float>((static_cast<double>(at) - from.time) / (static_cast<double>(to.time) - from.time)), start, end);
    }
    return valueAt(nodes[track->count - 1]);
}
REPLACE_VOID(0x448E90, 0, FloatTrack_Value, eax, s0, s1)

float Reanim_GroundSpeed(Animation* animation) {
    FrameTime time;
    Reanim_FrameAt(animation, &time);
    const AnimationFrame* ground = TrackOf(animation, Reanim_TrackNumber(animation, names::partGround)).frames;
    return static_cast<float>((static_cast<double>(ground[time.next].x) - ground[time.first].x) * static_cast<double>(0.01f) * animation->rate);
}
REPLACE_VOID(0x47B970, 0, Reanim_GroundSpeed, eax)

bool Reanim_Wheelie2Shown(Animation* animation) {
    FrameTime time;
    Reanim_FrameAt(animation, &time);
    return TrackOf(animation, Reanim_TrackNumber(animation, names::partSecondWheelie)).frames[time.next].shown >= 0;
}
REPLACE(0x47B9D0, 0, Reanim_Wheelie2Shown, eax)
}  // namespace pvzre
