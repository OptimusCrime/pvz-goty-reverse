// What happens in the scenes of the credits' song, step by step (re/credits_and_board_details.md).
#include <cstring>

#include "game_data.h"
#include "game/screens/credits_shared.h"
#include "game/screens/make_shared.h"

namespace pvzre {
void Sound_Play(SoundVoices* sounds, int kind, float pitch);
void Sound_Release(SoundVoices* sounds, int kind);
void Effects_Update(Effects* effects);
void Credits_StartBlink(CreditScreen* screen);
void Credits_UpdateTongue(CreditScreen* screen, Animation* animation, int time);
void Credits_FindEntry(CreditScreen* screen, const CreditEntry** from, const CreditEntry** to, float* share);
Animation* Reanim_FindInside(Animation* animation, int kind);
bool Reanim_PassedTime(Animation* animation, float time);
void Reanim_TrackState(Animation* animation, int track, AnimationFrame* out);
float Curve_BetweenF(CurveKind curve, float start, float end, float now, float from, float to);
void Reanim_Update(Animation* animation);
ORIGINAL(0x526BC0, void, ParticleSystem_SetPosition, (Particles* system, float x, float y), STACK(2) STACK(1) REG(edi, 0))

namespace {
enum Scene { kFirst = 0, kSecond = 1, kThird = 2, kNames = 3 };
enum CreditParticles { kGlowOfSpot = 0, kBeat = 100, kBeatLast = 101, kBeatWords = 102, kUnderBrain = 104 };
enum Mouth { kShut, kSings1, kSings2, kSings3, kSings4, kSings5 };
constexpr int kParticleOrder = 400000, kSinger = 7, kSecondSinger = 124, kBubble = 138, kNoMouth = 4;
constexpr int kLongNote = 0x55, kThunder = 0x33;
constexpr int kButtonsAfter = 50;  // updates of the names
constexpr float kMiddleX = 400, kMiddleY = 300;
constexpr CurveKind kEaseOut = 4, kBounce = 10;
VARIABLE(void*, g_headSings1, 0x72F07C)
VARIABLE(void*, g_headSings2, 0x72EFF4)
VARIABLE(void*, g_headSings3, 0x72ECFC)
VARIABLE(void*, g_headSings4, 0x72F2B4)
VARIABLE(void*, g_headSings5, 0x72F620)
VARIABLE(void*, g_headWinks, 0x72F2C8)
const Colour& g_black = GameVariable<const Colour>(0x7AACB8);
constexpr float Narrow(double value) { return static_cast<float>(value); }

// The scene that is shown; frames are counted from its beginning.
class Stage {
public:
    explicit Stage(CreditScreen* screen) : screen_(screen), show(AnimationOf(screen)), step_(Narrow(1.0 / (FramesOf(show) - 1))) {}
    double At(double frame) const { return step_ * frame; }
    bool Passes(double frame) const { return Reanim_PassedTime(show, Narrow(At(frame))); }
    // A beat of the song at each of these frames, the last one included.
    bool PassesBeat(double first, double last, double every) const {
        for (double frame = first; frame <= last; frame += every) if (Passes(frame)) return true;
        return false;
    }
    AnimationTrack& Track(Animation* of, const char* name) const { return of->tracks[Reanim_TrackNumber(of, name)]; }
    Particles* Add(int kind, float x = kMiddleX, float y = kMiddleY) const { return Effects_AddParticles(screen_->app->effects->particles, x, y, kParticleOrder, kind); }

private:
    CreditScreen* screen_;

public:
    Animation* show;

private:
    float step_;  // the share of one frame
};

void PlayAtSomePitch(const App* app, int kind) {
    if (app->mute) return;
    float pitch = 0;
    if (const float range = g_soundKinds[kind].pitchRange; range != 0) pitch = RandomFloatBelow(range);
    Sound_Play(app->sounds, kind, pitch);
}
void SetColour(AnimationTrack& track, const Colour& colour) { std::memcpy(track.colour, &colour, sizeof colour); }

// The next scene begins when the last picture of this one has been shown.
void GoOn(CreditScreen* screen, Stage& stage) {
    const bool ended = stage.show->loops > 0;
    if (screen->scene == kFirst && ended) {
        stage.show = Credits_PlayScene(2, screen);
        screen->scene = kSecond;
    } else if (screen->scene == kSecond && ended) {
        stage.show = Credits_PlayScene(3, screen);
        screen->scene = kThird;
    } else if (screen->scene == kThird && ended) {
        screen->scene = kNames;
    } else if (screen->scene == kNames && ++screen->sceneTime == kButtonsAfter) {
        constexpr int kSetVisible = 0x7C;
        CallVirtual<void>(screen->toMenu, kSetVisible, 1);
        CallVirtual<void>(screen->again, kSetVisible, 1);
    }
}

void UpdateFirst(const CreditScreen* screen, const Stage& stage) {
    if (stage.PassesBeat(128, 142, 2)) stage.Add(kBeat);
    if (stage.Passes(136.5)) stage.Add(kBeatLast);
    if (stage.Passes(330)) PlayAtSomePitch(screen->app, kLongNote);
    if (stage.Passes(336)) Sound_Release(screen->app->sounds, kLongNote);
}
// The words are black on the light stage and white afterwards; those in the bubble are always black.
void UpdateWords(const Stage& stage) {
    AnimationTrack &words = stage.Track(stage.show, GameText(0x6EDF2C)), &moreWords = stage.Track(stage.show, GameText(0x6EDF34));
    const Colour& colour = stage.At(124) > stage.show->at ? g_black : g_plainWhite;
    SetColour(words, colour);
    SetColour(moreWords, colour);
    if (Animation* const bubble = Reanim_FindInside(stage.show, kBubble)) {
        for (const std::uintptr_t name : {0x6EDFE4, 0x6EDFF0, 0x6EDFFC}) SetColour(stage.Track(bubble, GameText(name)), g_black);
        stage.Track(bubble, GameText(0x6EE008)).shake = stage.At(112) < stage.show->at ? 2.0f : 0.0f;
    }
    if (stage.Passes(120)) stage.Add(kBeatWords);
}
template <class Do> void EachSystem(const App* app, Do&& act) {
    const Pool<Particles>& pool = *reinterpret_cast<Pool<Particles>*>(app->effects->particles);
    for (Particles* system = pool.block; system < pool.block + pool.used; ++system) if (system->id >> 16) act(*system);
}
// The effect below the brain stays with the scenery it stands on.
void MoveUnderBrain(CreditScreen* screen, const Stage& stage) {
    constexpr float kUnset = -10000, kRowY = 230;
    std::uint32_t& below = FieldAt<std::uint32_t>(screen, 0xB8);
    AnimationFrame scenery{kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, kUnset, nullptr, nullptr, g_textNothing};
    Reanim_TrackState(stage.show, Reanim_TrackNumber(stage.show, GameText(0x6EDFA8)), &scenery);
    const float x = Narrow(scenery.x + 856.0);
    if (stage.Passes(188)) below = stage.Add(kUnderBrain, x, kRowY)->id;
    Particles* const system = reinterpret_cast<Pool<Particles>*>(screen->app->effects->particles)->Find(below);
    if (!system) return;
    if (stage.Passes(248)) {
        ParticleSystem_End(system);
        below = 0;
    } else ParticleSystem_SetPosition(system, x, kRowY);
}
void UpdateSecond(CreditScreen* screen, const Stage& stage) {
    if (stage.PassesBeat(111.5, 119.5, 4) || stage.PassesBeat(121.5, 127.5, 2) || stage.PassesBeat(131.5, 243.5, 4)) stage.Add(kBeat);
    if (stage.Passes(332.75)) stage.Add(kGlowOfSpot, 678, 352);
    if (stage.Passes(336)) EachSystem(screen->app, [](Particles& system) { if (system.kind == kGlowOfSpot) ParticleSystem_End(&system); });
    if (stage.Passes(342)) stage.Add(kBeat);
    MoveUnderBrain(screen, stage);
}
void UpdateThird(const CreditScreen* screen, const Stage& stage) {
    if (stage.Passes(65)) PlayAtSomePitch(screen->app, kThunder);
    if (stage.PassesBeat(111, 119, 4) || stage.PassesBeat(121, 123, 2) || stage.PassesBeat(219, 247, 4)) stage.Add(kBeat);
}

// The brain hops from word to word; the way in and the way out are longer hops.
struct Hop { float from, to; bool up; };
bool HopBetween(const CreditEntry& from, const CreditEntry& to, Hop* hop) {
    enum { kFirstWord = 0, kEnters = 1, kLandsHard = 2, kRests = 3, kLeaves = 4 };
    const float fromX = static_cast<float>(from.x), toX = static_cast<float>(to.x);
    if (to.hop == kFirstWord) *hop = {-50, Narrow(to.x - 15.0), false};
    else if (to.hop == kEnters) *hop = {Narrow(toX - 50.0), Narrow(toX - 15.0), true};
    else if (to.hop == kLeaves) *hop = {Narrow(from.x - 15.0), 850, false};
    else if (to.hop == kRests) *hop = {Narrow(fromX - 15.0), Narrow(fromX + 25.0), false};
    else if (from.hop == kFirstWord || from.hop == kEnters || from.hop == kLandsHard) *hop = {Narrow(from.x - 15.0), Narrow(to.x - 15.0), false};
    else return false;
    return true;
}
void MoveBrain(CreditScreen* screen, const CreditEntry& from, const CreditEntry& to, float share) {
    constexpr float kHigh = 485, kLow = 505;
    Hop hop;
    if (!HopBetween(from, to, &hop)) return;
    const bool level = to.hop == 3;
    FieldAt<float>(screen, 0xD0) = Curve_BetweenF(kEaseOut, 0, 1, share, hop.from, hop.to);
    FieldAt<float>(screen, 0xD4) = hop.up ? Curve_BetweenF(kEaseOut, 0, 1, share, kHigh, kLow) : Curve_BetweenF(level ? kEaseOut : kBounce, 0, 1, share, kLow, kHigh);
    FieldAt<bool>(screen, 0xCC) = true;
}
// Just after a word has begun and just before the next one the mouth is hardly open.
Mouth MouthBetween(const CreditEntry& from, const CreditEntry& to, float share) {
    const float length = Narrow(static_cast<double>(to.frame) - from.frame), left = Narrow((1.0 - share) * length);
    if (from.mouth != kNoMouth && (Narrow(static_cast<double>(share) * length) < 0.2f || left < 0.4f)) return kSings1;
    constexpr Mouth kMouths[] = {kSings2, kSings3, kSings4, kSings5};
    return from.mouth >= 0 && from.mouth < 4 ? kMouths[from.mouth] : kShut;
}
void Sing(const CreditScreen* screen, const Stage& stage, Mouth mouth) {
    Animation* const singer = Reanim_FindInside(stage.show, kSinger);
    if (!singer) return;
    const char* const head = GameText(0x6EDFD8);
    if (screen->scene == kThird && stage.At(255) < stage.show->at) {  // the last picture: both stand still
        stage.Track(singer, head).picture = g_headWinks;
        Animation* const other = Reanim_FindInside(stage.show, kSecondSinger);
        const auto goBack = [](Animation* animation) { animation->at = Narrow(animation->at - static_cast<double>(animation->rate) * 0.01f / animation->frameCount); };
        goBack(singer);
        goBack(other);
        return;
    }
    void* const heads[] = {nullptr, g_headSings1, g_headSings2, g_headSings3, g_headSings4, g_headSings5};
    stage.Track(singer, head).picture = heads[mouth];
}
}  // namespace

void Credits_Update(CreditScreen* screen) {
    Credits_StartBlink(screen);
    Stage stage(screen);
    App* const app = screen->app;
    Reanim_Update(stage.show);
    Effects_Update(app->effects);
    ++FieldAt<int>(app->poolSurface, 0xC);  // the water moves
    Credits_UpdateTongue(screen, stage.show, 0);
    GoOn(screen, stage);
    if (screen->scene == kFirst) UpdateFirst(screen, stage);
    if (screen->scene == kSecond || screen->scene == kThird) UpdateWords(stage);
    if (screen->scene == kSecond) UpdateSecond(screen, stage);
    if (screen->scene == kThird) UpdateThird(screen, stage);

    const CreditEntry *from, *to;
    float share;
    Credits_FindEntry(screen, &from, &to, &share);
    FieldAt<bool>(screen, 0xCC) = false;
    Mouth mouth = kShut;
    if (from && to) {
        MoveBrain(screen, *from, *to, share);
        mouth = MouthBetween(*from, *to, share);
    }
    Sing(screen, stage, mouth);
}
REPLACE_VOID(0x43A9C0, 4, Credits_Update, s0)
}  // namespace pvzre
