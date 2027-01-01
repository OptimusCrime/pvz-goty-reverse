// The main menu (re/screens.md, re/screens_detail.md).
#pragma once
#include "layout.h"
#include "game/intro/intro_shared.h"

namespace pvzre {
struct MainMenu : Widget {
    void* buttonListener;                     // 0xa0: the table for what its buttons tell it
    App* app;                                 // 0xa4
    PictureButton* adventure;                    // 0xa8
    PictureButton* games;                        // 0xac
    PictureButton* puzzles;                      // 0xb0
    PictureButton* options;                      // 0xb4
    PictureButton* quit;                         // 0xb8
    PictureButton* help;                         // 0xbc
    PictureButton* faces;                        // 0xc0
    PictureButton* achievements;                 // 0xc4
    PictureButton* fromAchievements;             // 0xc8
    PictureButton* store;                        // 0xcc
    PictureButton* almanac;                      // 0xd0
    PictureButton* garden;                       // 0xd4
    PictureButton* survival;                     // 0xd8
    PictureButton* changePlayer;                 // 0xdc
    struct ScreenOverlay* overlay;            // 0xe0
    bool starting;                            // 0xe4: the hand has come out of the grave
    int startTime;                            // 0xe8
    bool gamesLocked;                         // 0xec
    bool puzzlesLocked;                       // 0xed
    bool survivalLocked;                      // 0xee
    bool neverPlayed;                         // 0xef
    std::uint32_t leaves;                     // 0xf0
    std::uint32_t animation;                  // 0xf4
    std::uint32_t clouds[6];                  // 0xf8
    int cloudPauses[6];                       // 0x110
    std::uint32_t flowers[3];                 // 0x128
    std::uint32_t grass;                      // 0x134
    std::uint32_t hand;                       // 0x138
    int grassPause;                           // 0x13c
    int sign;                                 // 0x140: MenuSign
    int level;                                // 0x144
    bool loading;                             // 0x148
    ToolTip* toolTip;                         // 0x14c
    bool hasTrophy;                           // 0x150
    bool showsAll;                            // 0x151
    int slideTime;                            // 0x154
    int slideFromX;                           // 0x158
    int slideFromY;                           // 0x15c
    int slideToX;                             // 0x160
    int slideToY;                             // 0x164
    ZombatarDialog* faceMaker;                // 0x168
    void* achievementsPage;                   // 0x16c
};
static_assert(In32Bits(sizeof(MainMenu) == 0x170));
enum MenuSign { kSignOpens, kSignWaits, kSignFalls, kSignHangs };
constexpr int kMenuSlide = 75, kMenuLoading = 48;

void GameSelector_AddLeaves(MainMenu* menu);
bool GameSelector_NoGardenYet(MainMenu* menu);
void GameSelector_PlaceButtons(MainMenu* menu);
void GameSelector_ShowTrophyToolTip(MainMenu* menu);
void GameSelector_SyncTrophies(MainMenu* menu);
void GameSelector_SyncPlayer(void* menu, bool changed);
bool App_AllTrophies(App* app);
bool App_HasSeed(App* app, PlantKind plant);

inline Animation* AnimationOf(const MainMenu* menu, std::uint32_t id) { return &menu->app->effects->animations->block[id & 0xFFFF]; }
inline AnimationTrack& TrackOf(Animation* animation, const char* name) { return animation->tracks[Reanim_TrackNumber(animation, name)]; }
}  // namespace pvzre
