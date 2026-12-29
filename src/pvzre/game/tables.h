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

inline Effects*& g_effects = *reinterpret_cast<Effects**>(0x731C48);

struct PotPlace { int x, y, column, row; };
inline PotPlace (&g_aquariumPots)[32] = *reinterpret_cast<PotPlace (*)[32]>(0x725120);
inline PotPlace (&g_greenhousePots)[8] = *reinterpret_cast<PotPlace (*)[8]>(0x725320);
inline PotPlace (&g_mushroomPots)[8] = *reinterpret_cast<PotPlace (*)[8]>(0x7253A0);

// The global random numbers: 624 words and the place of the next.
inline std::uint32_t (&g_randomState)[625] = *reinterpret_cast<std::uint32_t (*)[625]>(0x7E2E00);

// Pictures that take another's place when a plant is worn: 1 below two thirds of its health, 2 below one third.
inline void*& g_pictureTallNutWorn2 = *reinterpret_cast<void**>(0x72F414);
inline void*& g_pictureGarlicWorn1 = *reinterpret_cast<void**>(0x72EFA0);
inline void*& g_pictureGarlicWorn2 = *reinterpret_cast<void**>(0x72EE1C);
inline void*& g_picturePumpkinWorn1 = *reinterpret_cast<void**>(0x72F6D4);
inline void*& g_picturePumpkinWorn2 = *reinterpret_cast<void**>(0x72F5A4);

// Sounds, as the program numbers them once they are loaded.
inline int& g_soundBuzzer = *reinterpret_cast<int*>(0x72F8F0);

struct SoundKind { int kind; float pitchRange; int samples[10]; int flags; };
static_assert(sizeof(SoundKind) == 0x34);
inline SoundKind*& g_soundKinds = *reinterpret_cast<SoundKind**>(0x731C90);

// A function out of an object's table of virtual functions, by its place in bytes.
template <class Result, class... Arguments> Result CallVirtual(void* object, int place, Arguments... arguments) {
    using Function = Result(__thiscall*)(void*, Arguments...);
    return (*reinterpret_cast<Function**>(object))[place / 4](object, arguments...);
}
inline void PlaySample(App* app, int sound) { CallVirtual<void>(app, 0xD8, sound); }
}  // namespace pvzre
