#pragma once
// The original's records, as far as our functions use them. Offsets and meanings: re/records.md, re/board.md. AT puts a field at its offset;
// once every field of a record is known it becomes an ordinary struct.
#include <cstdint>

namespace pvzre {
#define AT(offset, type, name) struct { char before_##name[offset]; type name; }
#define AT_LIST(offset, type, name, count) struct { char before_##name[offset]; type name count; }  // count: [6] or [9][6]

enum class Mode : int {  // re/screens.md; the numbers are the program's own (application 0x918)
    Adventure = 0, SurvivalFirst = 1, SurvivalNormalLast = 5, SurvivalHardFirst = 6, SurvivalHardLast = 10, SurvivalEndlessFirst = 11, SurvivalLast = 15,
    StormyNight = 21, LastStand = 31, Bobsled = 38, FogFree = 41, Garden = 43, NoFog = 47, Tree = 50
};
enum class Scene : int { Day = 0, Night = 1, Pool = 2, Fog = 3, Roof = 4, RoofNight = 5, Greenhouse = 6, MushroomGarden = 8, Aquarium = 7 };

struct Board; struct Garden; struct Challenge; struct App;

struct Player { union { char all[0x6500];
    AT(0x50, int, level);
    AT(0x54, int, money);      // in tens
    AT(0x58, int, finished);   // adventures
}; };
struct App { union { char all[0xA18];
    AT(0x868, Board*, board);
    AT(0x918, Mode, mode);
    AT(0x93C, Garden*, garden);
    AT(0x94C, Player*, player);
}; };
struct Challenge { union { char all[0x100];
    AT(0x6C, int, rounds);
}; };

struct Zombie { union { char all[0x168];
    AT(0x24, int, type);
    AT(0x28, int, state);
    AT(0x6C, int, wave);       // -2 and -3: shown in the street, not in play
    AT(0xB8, bool, turned);    // fights on the player's side
    AT(0xBA, bool, hasHead);
    AT(0xD8, int, shield);
    AT(0xEC, bool, gone);
    AT(0x164, std::uint32_t, id);
}; };
struct Plant { union { char all[0x14C];
    App* app;
    AT(0x1C, int, row);
    AT(0x24, int, type);
    AT(0x28, int, column);
    AT(0x3C, int, state);
    AT(0x134, int, carried);
    AT(0x141, bool, gone);
    AT(0x142, bool, flat);
    AT(0x144, bool, asleepFlag);  // read by Plant_StandsStill
    AT(0x148, std::uint32_t, id);
}; };
struct Projectile { union { char all[0x94];
    AT(0x50, bool, gone);
    AT(0x58, int, way);
    AT(0x5C, int, type);
    AT(0x70, bool, startedHigh);
    AT(0x90, std::uint32_t, id);
}; };
struct Coin { union { char all[0xD8];
    AT(0x38, bool, gone);
    AT(0x58, int, type);
    AT(0xD0, std::uint32_t, id);
}; };
struct Mower { union { char all[0x48];
    AT(0x14, int, row);
    AT(0x2C, int, state);
    AT(0x30, bool, gone);
    AT(0x44, std::uint32_t, id);
}; };
struct GridItem { union { char all[0xEC];
    AT(0x8, int, type);
    AT(0x10, int, column);
    AT(0x14, int, row);
    AT(0x20, bool, gone);
    AT(0xE8, std::uint32_t, id);
}; };

// A pool of records: one block, slots used so far; a live record's id has something in its upper half (re/board.md).
template <class T> struct Pool { T* block; int used; int rest[5]; };

struct Board { union { char all[0x57D8];
    AT(0xA4, App*, app);
    AT(0xA8, Pool<Zombie>, zombies);
    AT(0xC4, Pool<Plant>, plants);
    AT(0xE0, Pool<Projectile>, projectiles);
    AT(0xFC, Pool<Coin>, coins);
    AT(0x118, Pool<Mower>, mowers);
    AT(0x134, Pool<GridItem>, gridItems);
    AT_LIST(0x180, int, squares, [9][6]);  // kind of each square, by column
    AT(0x178, Challenge*, challenge);
    AT_LIST(0x5F0, int, rowKinds, [6]);
    AT_LIST(0x624, int, iceFrom, [6]);        // how far the ice reaches, by row
    AT_LIST(0x63C, int, iceTime, [6]);
    AT(0x5564, Scene, scene);
    AT(0x5568, int, level);
    AT(0x5578, int, sun);
}; };
static_assert(sizeof(Zombie) == 0x168 && sizeof(Plant) == 0x14C && sizeof(Projectile) == 0x94 && sizeof(Coin) == 0xD8 && sizeof(Mower) == 0x48 && sizeof(GridItem) == 0xEC && sizeof(Board) == 0x57D8);
}  // namespace pvzre
