#pragma once
// What the introduction of a level, the neighbour and the lessons share.
#include "game/app/app_originals.h"
#include "game/board/board_walk.h"
#include "game/object_calls.h"

namespace pvzre {
void Sound_Play(SoundVoices* sounds, int kind, float pitch);
void Sound_Release(SoundVoices* sounds, int kind);

ORIGINAL(0x5A12E0, int, Image_GetHeight, (void* picture), REG(ecx, 0))

// One of the sounds of a group, a little higher or lower each time.
inline void PlayGroup(const App& app, int group) {
    if (app.mute) return;
    const float range = g_soundKinds[group].pitchRange;
    Sound_Play(app.sounds, group, range != 0 ? RandomFloatBelow(range) : 0.0f);
}
inline void FadeMusic(App* app, int updates) {
    if (app->music->tune != -1) app->music->fadeLeft = app->music->fadeLength = updates;
}
inline void MoveTo(void* widget, int x, int y) { CallVirtual<void>(widget, kWidgetMove, x, y); }
constexpr int kSmoothCurve = 4;     // starts and ends slowly
}  // namespace pvzre
