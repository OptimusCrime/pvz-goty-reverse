#pragma once
// The original's own variables and property tables, at their addresses (re/tables.md). For the standalone program they become ours.
#include "game/records.h"

namespace pvzre {
struct ZombieRow { ZombieKind type; int animation; int points; int firstLevel; int firstWave; int weight; const char* name; };
struct PlantRow { PlantKind type; void* picture; int animation; int packet; int cost; int recharge; int shoots; int interval; const char* name; };
struct AllowedRow { ZombieKind type; int inLevel[50]; };
static_assert(sizeof(ZombieRow) == 28 && sizeof(PlantRow) == 36 && sizeof(AllowedRow) == 204);

inline App*& g_app = *reinterpret_cast<App**>(0x731C50);
inline App*& g_newRecordsApp = *reinterpret_cast<App**>(0x731CDC);  // the same application, as new records take it
inline ZombieRow (&g_zombieRows)[34] = *reinterpret_cast<ZombieRow (*)[34]>(0x723B18);
inline PlantRow (&g_plantRows)[53] = *reinterpret_cast<PlantRow (*)[53]>(0x726978);
inline AllowedRow (&g_allowed)[34] = *reinterpret_cast<AllowedRow (*)[34]>(0x72AD80);
}  // namespace pvzre
