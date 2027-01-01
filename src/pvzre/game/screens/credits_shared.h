#pragma once
// The credits: three scenes of a song and then the names (re/screens_detail.md, re/credits_and_board_details.md).
#include "layout.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
constexpr int kMostNames = 120;
struct CreditScreen {
    char unknown0[0x48];
    int width;                                // 0x48
    int height;                               // 0x4c
    char unknown50[0x58];
    App* app;                                 // 0xa8
    int scene;                                // 0xac: 0 to 2 of the song, 3 the names
    int sceneTime;                            // 0xb0: of the names
    std::uint32_t animation;                  // 0xb4
    char unknownB8[0x4];
    int blinkIn;                              // 0xbc
    union {
        void* parts[3];                       // 0xc0
        struct {
            void* toMenu;                     // 0xc0
            void* again;                      // 0xc4
        };
    };
    char unknownCC[0xc];
    int updates;                              // 0xd8
    int loaded;                               // 0xdc
    int timer[6];                             // 0xe0
    bool everyUpdate;                         // 0xf8: one step an update, whatever the song says
    bool halted;                              // 0xf9
    double volumeBefore;                      // 0x100: of the music, put back at the end
    char unknown108[0x4];
    int loadedBefore;                         // 0x10c
    float scroll;                             // 0x110
    int length;                               // 0x114: of all names
    int names;                                // 0x118
    Text whats[kMostNames];                   // 0x11c
    Text whos[kMostNames];                    // 0xe3c
};
static_assert(In32Bits(sizeof(CreditScreen) == 0x1b60));
struct CreditEntry { float frame; int mouth; int x; int hop; };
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
