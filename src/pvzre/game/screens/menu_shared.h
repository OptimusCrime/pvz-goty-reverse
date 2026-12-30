// The main menu (re/screens.md, re/screens_detail.md).
#pragma once
#include "game/intro/intro_shared.h"

namespace pvzre {
struct MenuButton { union { char all[0x120];
    AT(0x40, int, x);
    AT(0x44, int, y);
    AT(0x64, bool, visible);
    AT(0x65, bool, takesPointer);
    AT(0x66, bool, disabled);
    AT(0x68, bool, down);
    AT(0x69, bool, over);
    AT(0xC8, void*, picture);
    AT(0xCC, void*, pictureOver);
    AT(0xD0, void*, pictureDown);
    AT(0x119, bool, locked);       // while the menu opens
}; };
struct MainMenu { union { char all[0x170];
    AT(0x20, void*, manager);
    AT(0x40, int, x);
    AT(0x44, int, y);
    AT(0xA4, App*, app);
    AT(0xA8, MenuButton*, adventure);
    AT(0xAC, MenuButton*, games);
    AT(0xB0, MenuButton*, puzzles);
    AT(0xB4, MenuButton*, options);
    AT(0xB8, MenuButton*, quit);
    AT(0xBC, MenuButton*, help);
    AT(0xC0, MenuButton*, faces);
    AT(0xC4, MenuButton*, achievements);
    AT(0xC8, MenuButton*, fromAchievements);
    AT(0xCC, MenuButton*, store);
    AT(0xD0, MenuButton*, almanac);
    AT(0xD4, MenuButton*, garden);
    AT(0xD8, MenuButton*, survival);
    AT(0xDC, MenuButton*, changePlayer);
    AT(0xE0, struct ScreenOverlay*, overlay);
    AT(0xE4, bool, starting);      // the hand has come out of the grave
    AT(0xE8, int, startTime);
    AT(0xEC, bool, gamesLocked);
    AT(0xED, bool, puzzlesLocked);
    AT(0xEE, bool, survivalLocked);
    AT(0xEF, bool, neverPlayed);
    AT(0xF0, std::uint32_t, leaves);
    AT(0xF4, std::uint32_t, animation);
    AT_LIST(0xF8, std::uint32_t, clouds, [6]);
    AT_LIST(0x110, int, cloudPauses, [6]);
    AT_LIST(0x128, std::uint32_t, flowers, [3]);
    AT(0x134, std::uint32_t, grass);
    AT(0x138, std::uint32_t, hand);
    AT(0x13C, int, grassPause);
    AT(0x140, int, sign);          // MenuSign
    AT(0x144, int, level);
    AT(0x148, bool, loading);
    AT(0x14C, ToolTip*, toolTip);
    AT(0x150, bool, hasTrophy);
    AT(0x151, bool, showsAll);
    AT(0x154, int, slideTime);
    AT(0x158, int, slideFromX);
    AT(0x15C, int, slideFromY);
    AT(0x160, int, slideToX);
    AT(0x164, int, slideToY);
    AT(0x168, void*, faceMaker);
    AT(0x16C, void*, achievementsPage);
}; };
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
