#pragma once
// The credits: three scenes of a song and then the names (re/screens_detail.md, re/credits_and_board_details.md).
#include "layout.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
constexpr int kMostNames = 120;
struct CreditScreen : Widget {
    void* buttonListener;                     // 0xa0: the table for what its buttons tell it
    char unknownA4[0x4];
    App* app;                                 // 0xa8
    int scene;                                // 0xac: 0 to 2 of the song, 3 the names
    int sceneTime;                            // 0xb0: of the names
    std::uint32_t animation;                  // 0xb4
    std::uint32_t underBrain;                 // 0xb8: the effect below the brain
    int blinkIn;                              // 0xbc
    union {
        void* parts[3];                       // 0xc0
        struct {
            DialogButton* toMenu;             // 0xc0
            PictureButton* again;             // 0xc4
        };
    };
    bool brainShown;                          // 0xcc
    float brainX;                             // 0xd0
    float brainY;                             // 0xd4
    int updates;                              // 0xd8
    int loaded;                               // 0xdc
    int timer[6];                             // 0xe0
    bool everyUpdate;                         // 0xf8: one step an update, whatever the song says
    bool halted;                              // 0xf9
    double volumeBefore;                      // 0x100: of the music, put back at the end
    bool loadingBegun;                        // 0x108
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
inline int FramesOf(const Animation* animation) { return animation->data->tracks->frameCount; }
}  // namespace pvzre
