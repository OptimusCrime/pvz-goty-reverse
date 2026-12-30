#pragma once
// The credits: three scenes of a song and then the names (re/screens_detail.md, re/credits_and_board_details.md).
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
constexpr int kMostNames = 120;
struct CreditScreen { union { char all[0x1B5C];
    AT(0x48, int, width);
    AT(0x4C, int, height);
    AT(0xA8, App*, app);
    AT(0xAC, int, scene);          // 0 to 2 of the song, 3 the names
    AT(0xB0, int, sceneTime);      // of the names
    AT(0xB4, std::uint32_t, animation);
    AT(0xBC, int, blinkIn);
    AT_LIST(0xC0, void*, parts, [3]);
    AT(0xC0, void*, toMenu);
    AT(0xC4, void*, again);
    AT(0xD8, int, updates);
    AT(0xDC, int, loaded);
    AT_LIST(0xE0, int, timer, [6]);
    AT(0xF8, bool, everyUpdate);   // one step an update, whatever the song says
    AT(0xF9, bool, halted);
    AT(0x100, double, volumeBefore);  // of the music, put back at the end
    AT(0x10C, int, loadedBefore);
    AT(0x110, float, scroll);
    AT(0x114, int, length);        // of all names
    AT(0x118, int, names);
    AT_LIST(0x11C, Text, whats, [kMostNames]);
    AT_LIST(0xE3C, Text, whos, [kMostNames]);
}; };
struct CreditEntry { float frame; int mouth; float x; int hop; };
Animation* Credits_PlayScene(int scene, CreditScreen* screen);
void Credits_UpdateMusicTime(CreditScreen* screen, int scene, float frame);
void Credits_SetClock(void* timer, int milliseconds);
void Credits_Pause(CreditScreen* screen);
int Credits_DrawLinePair(const Text* what, int y, Graphics* g, const Text* who);
inline Animation* AnimationOf(const CreditScreen* screen) { return &screen->app->effects->animations->block[screen->animation & 0xFFFF]; }
inline int FramesOf(const Animation* animation) {
    struct Track { const char* name; void* frames; int count; };
    return static_cast<const Track*>(animation->data->tracks)->count;
}
}  // namespace pvzre
