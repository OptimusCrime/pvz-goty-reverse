// Music while a level runs: fading out, and drums that follow the fight (re/music.md).
#include "framework/tables/sound_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
void Music_Stop(Music* music);
void Tune_KeepInStep(Music* music, int leading, int copy);
int Tune_Handle(Music* music, int copy);
int Board_CountZombies(Board* board);
void Music_UpdateBurst(Music* music);

namespace {
constexpr int kNight = 2, kMain = 0, kDrums = 1, kCymbals = 2, kLinear = 1;
enum Burst { kQuiet = 0, kRising = 1, kLoud = 2, kFalling = 3 };
enum DrumState { kSilent = 0, kWaitForBar = 1, kPlaying = 2, kWaitToEnd = 3, kFading = 4 };
void SetVolume(Music* music, int copy, float volume) { CallVirtual(music->output, &MusicTable::SetSongVolume, music->copies[copy], static_cast<double>(volume)); }
float Slide(int length, int left, float from, float to) { return Curve_BetweenTimes(length, 0, left, from, to, kLinear); }
// The number of the bar, a value that differs from bar to bar. The night's score has its patterns, whose last rows count for the next.
int BarOf(std::uint32_t order, bool night) {
    const int row = static_cast<int>(order >> 16), pattern = static_cast<int>(order & 0xFFFF);
    return night ? pattern + (row > 252) : row / 128;
}
}  // namespace

void Music_Update(Music* music) {
    if (music->fadeLeft > 0) {
        if (--music->fadeLeft == 0) Music_Stop(music);
        else {
            const float gone = static_cast<float>(static_cast<double>(music->fadeLeft - music->fadeLength) / -music->fadeLength);
            SetVolume(music, kMain, gone <= 0 ? 1.0f : gone >= 1 ? 0.0f : static_cast<float>(1.0 - gone));
        }
    }
    if (music->app->board && music->app->board->paused) return;
    Music_UpdateBurst(music);
    const int leading = music->copies[kMain];
    if (leading == -1) return;
    if (music->copies[kDrums] != -1) Tune_KeepInStep(music, leading, music->copies[kDrums]);
    if (music->copies[kCymbals] != -1) Tune_KeepInStep(music, music->copies[kMain], music->copies[kCymbals]);
}
REPLACE_VOID(0x461810, 0, Music_Update, eax)

void Music_UpdateBurst(Music* music) {
    App* const app = music->app;
    if (!app->board || app->mode == Mode::Credits || music->tune < 1 || music->tune > 5) return;
    const bool night = music->tune == kNight;  // there the drums take the place of the music; else they and the cymbals come on top
    const std::uint32_t order = MusicOutput_Order(app->musicOutput, music->copies[kMain]);
    if (music->burstTime > 0) --music->burstTime;
    if (music->drumTime > 0) --music->drumTime;
    float main = 1, drums = 0, cymbals = 0;
    const auto drumsNow = [&](DrumState state) { music->drums = state; music->order = static_cast<int>(order); };

    const int left = music->burstTime;
    switch (music->burst) {
        case kQuiet:
            if (Board_CountZombies(app->board) >= 10 || music->wish == 1) { music->burst = kRising; music->burstTime = 400; }
            break;
        case kRising:
            if (!night) {
                cymbals = Slide(400, left, 0, 1);
                if (left == 100) drumsNow(kWaitForBar);
            } else if (music->drums == kSilent) { drumsNow(kWaitForBar); music->burstTime = 400; break; }
            else if (music->drums == kWaitForBar) { music->burstTime = 400; break; }
            else main = Slide(400, left, 1, 0);
            if (left == 0) { music->burst = kLoud; music->burstTime = 800; }
            break;
        case kLoud:
            cymbals = 1;
            if (night) main = 0;
            if (left == 0 && ((Board_CountZombies(app->board) < 4 && music->wish == -1) || music->wish == 2)) {
                music->burst = kFalling;
                if (night) { music->burstTime = 1100; music->drums = kFading; music->drumTime = 800; }
                else { music->burstTime = 800; drumsNow(kWaitToEnd); }
            }
            break;
        case kFalling:
            if (night) main = Slide(400, left, 0, 1);
            else cymbals = Slide(800, left, 1, 0);
            if (left == 0 && music->drums == kSilent) music->burst = kQuiet;
            break;
        default: break;
    }

    const int bar = BarOf(order, night);
    const bool newBar = bar != BarOf(static_cast<std::uint32_t>(music->order), night);
    int drumsFrom = -1;
    switch (music->drums) {
        case kWaitForBar:
            if (!newBar) break;
            drums = 1;
            music->drums = kPlaying;
            if (night) drumsFrom = bar % 2 ? 0x4D : 0x4C;
            break;
        case kPlaying: drums = 1; break;
        case kWaitToEnd:
            drums = 1;
            if (newBar && !night) { music->drums = kFading; music->drumTime = 50; }
            break;
        case kFading:
            drums = Slide(night ? 800 : 50, music->drumTime, 1, 0);
            if (music->drumTime == 0) music->drums = kSilent;
            break;
        default: break;
    }

    if (night) SetVolume(music, kMain, main);
    else SetVolume(music, kCymbals, cymbals);
    SetVolume(music, kDrums, drums);
    if (drumsFrom != -1) CallLibrary<int>(g_scorePlayer, 0x50, Tune_Handle(music, music->copies[kDrums]), static_cast<int>(static_cast<std::uint32_t>(drumsFrom) | 0x80000000u), 0);
}
REPLACE_VOID(0x461410, 0, Music_UpdateBurst, esi)
}  // namespace pvzre
