// Where recording and playing back step into functions that are ours. In the original's they change its instructions (moves.h, progress.h, play_start.h). Without a recording all are empty.
#pragma once

namespace pvzre {
inline void (*g_atStart)() = nullptr;                                           // in GameApp_Init, before the properties: whoever plays a recording waits here until it is loaded
inline bool (*g_moveMouse)(void* windows, int x, int y) = nullptr;               // for the moves that ProcessMessage hands on
inline const unsigned char* g_loadingEnded = nullptr;                            // the title's own copy of "the loading thread has ended"
inline bool g_soundListAsks = false;                                             // set by the game's list of sounds just before it asks for a voice or whether one still plays (sounds.h); the hook takes it back
}  // namespace pvzre
