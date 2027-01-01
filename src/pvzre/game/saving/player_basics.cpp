// The player's record: starting values, faces of the player's own making; the choice of a player (re/user_file.md).
#include "framework/tables/widget_tables.h"
#include "game/app/app_originals.h"

namespace pvzre {
bool App_AdventureDone(App* app);
bool App_HasSeed(App* app, PlantKind plant);

namespace {
void Zero(Player* player, int from, int to) { for (int at = from; at < to; ++at) reinterpret_cast<char*>(player)[at] = 0; }
constexpr int kFaceSize = 72;
}  // namespace

struct ZombieFace { int parts[18]; };
void Player_AddZombatar(Player* player, const ZombieFace* face) {
    if (player->madeFaces < 100) {
        for (int part = 0; part < 18; ++part) player->madeFace[player->madeFaces][part] = face->parts[part];
        ++player->madeFaces;
    }
    Player_Save(player);
}
REPLACE_VOID(0x470A90, 0, Player_AddZombatar, eax, edx)

// The later faces move down. Unless the first goes, one more than there are is moved along.
void Player_DeleteZombatar(Player* player, const int* which) {
    const int face = *which, count = player->madeFaces;
    if (face < 0 || face > count - 1) return;
    if (face < count - 1) {
        char* const to = reinterpret_cast<char*>(player->madeFace[face]);
        const int bytes = (face == 0 ? count - 1 : count - face) * kFaceSize;
        for (int at = 0; at < bytes; ++at) to[at] = to[at + kFaceSize];
    }
    --player->madeFaces;
}
REPLACE_VOID(0x470AC0, 0, Player_DeleteZombatar, esi, eax)

// As a new player; the name and number stay.
void Player_Reset(Player* player) {
    player->level = 1;
    Zero(player, offsetof(Player, achievements), offsetof(Player, achievementsNew) + 21);  // achievements
    Zero(player, offsetof(Player, money), offsetof(Player, unused381) + 1);  // money, what was won, bought, seen
    Zero(player, offsetof(Player, pots), offsetof(Player, madeFace));  // the garden, the number of made faces
    Zero(player, offsetof(Player, gamesWon), offsetof(Player, achievementsTaken) + 1);  // the small games
}
REPLACE_VOID(0x470980, 0, Player_Reset, esi)

// Steps of the loading bar for the plants and zombies this player may see.
int App_CountPreload(App* app) {
    constexpr int kStep = 68, kPlants = 53;
    int units = 10;
    if (!app->player) return units * kStep;
    for (int plant = 0; plant < kPlants; ++plant) {
        const bool has = plant == static_cast<int>(PlantKind::GatlingPea) ? app->player->bought[wares::kFirstPlant] > 0 : App_HasSeed(app, static_cast<PlantKind>(plant));
        if (has || App_AdventureDone(app)) ++units;
    }
    for (int kind = 0; kind < 34; ++kind) {
        if (!App_AdventureDone(app) && app->player->level < g_zombieRows[kind].firstLevel) continue;
        if (!IsOneOf(static_cast<ZombieKind>(kind), ZombieKind::Boss, ZombieKind::Catapult, ZombieKind::Giant, ZombieKind::Digger, ZombieKind::IceMachine)) ++units;
    }
    return units * kStep;
}
REPLACE(0x45AF40, 0, App_CountPreload, eax)

// The dialog with the players is answered.
void App_SelectUser(App* app, bool chosen) {
    constexpr int kUsers = 29;
    void* const dialog = OpenDialog(app, kUsers);
    if (!dialog) return;
    if (chosen) {
        Player* player;
        {
            MadeText name;
            UserDialog_SelectedName(dialog, &name);
            player = PlayerList_ByName(app->players, &name);
        }
        if (player) {
            app->player = player;
            CallVirtual(app->windows, &ContainerTable::MarkAllDirty);
            if (app->mainMenu) GameSelector_SyncPlayer(app->mainMenu, true);
        }
    }
    CloseDialog(app, kUsers);
}
REPLACE_VOID(0x4559A0, 4, App_SelectUser, edi, s0)
}  // namespace pvzre
