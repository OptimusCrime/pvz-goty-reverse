#pragma once
// The original's records, as far as our functions use them. Offsets and meanings: re/records.md, re/board.md. AT puts a field at its offset;
// once every field of a record is known it becomes an ordinary struct.
#include <cstdint>

#include "game/kinds.h"

namespace pvzre {
#define AT(offset, type, name) struct { char before_##name[offset]; type name; }
#define AT_LIST(offset, type, name, count) struct { char before_##name[offset]; type name count; }  // count: [6] or [9][6]

enum class Mode : int {  // re/screens.md; the numbers are the program's own (application 0x918)
    Adventure = 0, SurvivalFirst = 1, SurvivalNormalLast = 5, SurvivalHardFirst = 6, SurvivalHardLast = 10, SurvivalEndlessFirst = 11, SurvivalLast = 15,
    NutBowling = 17, SlotMachine = 18, Beghouled = 20, StormyNight = 21, BeghouledTwist = 24, LastStand = 31, NutBowling2 = 33, Bobsled = 38, FogFree = 41, Garden = 43, NoFog = 47, Tree = 50
};
enum class Scene : int { Day = 0, Night = 1, Pool = 2, Fog = 3, Roof = 4, RoofNight = 5, Greenhouse = 6, MushroomGarden = 8, Aquarium = 7 };

struct Board; struct Garden; struct Challenge; struct App;

struct Rect { int x, y, width, height; };

// A pool of records: one block, slots used so far, slots there are; a live record's id has something in its upper half (re/board.md).
template <class T> struct Pool {
    T* block; std::uint32_t used, capacity; int rest[4];
    // The record with this id, if it is still there.
    T* Find(std::uint32_t id) const {
        const std::uint32_t slot = id & 0xFFFF;
        return id && slot < capacity && block[slot].id == id ? &block[slot] : nullptr;
    }
};

struct AnimationTrack { union { char all[0x60];  // what one part of a running animation has of its own
    AT(0x5C, bool, drawnAsWater);
}; };
struct AnimationData { void* tracks; int trackCount; };
struct Animation { union { char all[0xA0];
    AT(0xC, AnimationData*, data);
    AT(0x58, AnimationTrack*, tracks);
    AT(0x98, std::uint32_t, colour);
    AT(0x9C, std::uint32_t, id);
}; };
struct Effects { void* particles; void* trails; Pool<Animation>* animations; void* attachments; };

struct Player { union { char all[0x6500];
    AT(0x50, int, level);
    AT(0x54, int, money);      // in tens
    AT(0x58, int, finished);   // adventures
}; };
struct App { union { char all[0xA18];
    AT(0x868, Board*, board);
    AT(0x918, Mode, mode);
    AT(0x93C, Garden*, garden);
    AT(0x940, Effects*, effects);
    AT(0x94C, Player*, player);
    AT(0x958, int, counter);   // updates since the start
}; };
struct Garden { App* app; Board* board; };
struct Challenge { union { char all[0x100];
    App* app;
    AT(0x6C, int, rounds);
}; };

struct Zombie { union { char all[0x168];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, ZombieKind, type);
    AT(0x28, int, state);      // re/zombies.md
    AT(0x64, int, heightKind);
    AT(0x68, int, stateTime);
    AT(0x6C, int, wave);       // -2 and -3: shown in the street, not in play
    AT(0x84, float, height);
    AT_LIST(0x8C, Rect, boxes, [2]);  // its body; where it bites
    AT(0xAC, int, slowed);
    AT(0xB0, int, held);
    AT(0xB4, int, frozen);
    AT(0xB8, bool, turned);    // fights on the player's side
    AT(0xBA, bool, hasHead);
    AT(0xBC, bool, facesRight);
    AT(0xBE, bool, raised);
    AT(0xC8, int, health);
    AT(0xCC, int, fullHealth);
    AT(0xD0, int, headItemHealth);
    AT(0xD4, int, headItemFull);
    AT(0xD8, int, shield);
    AT(0xDC, int, shieldHealth);
    AT(0xE0, int, shieldFull);
    AT(0xEC, bool, gone);
    AT(0xF0, std::uint32_t, leader);
    AT_LIST(0xF4, std::uint32_t, followers, [4]);
    AT(0x118, std::uint32_t, animation);
    AT(0x120, float, angle);
    AT(0x164, std::uint32_t, id);
}; };
struct HeldMetal { float x, y; float toX, toY; int kind; };  // what a magnet has pulled off
struct Plant { union { char all[0x14C];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, PlantKind, type);
    AT(0x28, int, column);
    AT(0x3C, int, state);
    AT_LIST(0x60, Rect, boxes, [2]);
    AT_LIST(0x94, std::uint32_t, animations, [4]);  // body and up to three heads
    AT_LIST(0xC8, HeldMetal, metal, [5]);
    AT(0x134, int, carried);
    AT(0x138, PlantKind, copied);
    AT(0x141, bool, gone);
    AT(0x142, bool, flat);
    AT(0x144, bool, asleepFlag);  // read by Plant_StandsStill
    AT(0x148, std::uint32_t, id);
}; };
struct Projectile { union { char all[0x94];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x3C, float, speedX);
    AT(0x50, bool, gone);
    AT(0x58, int, way);        // how it moves
    AT(0x5C, ShotKind, type);
    AT(0x70, bool, startedHigh);
    AT(0x90, std::uint32_t, id);
}; };
struct Coin { union { char all[0xD8];
    AT(0x38, bool, gone);
    AT(0x50, bool, collected);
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
    AT(0x5590, int, sunBlinks);
    AT(0x5594, int, wavesStarted);
    AT(0x577B, bool, sunglasses);
}; };
static_assert(sizeof(Zombie) == 0x168 && sizeof(Plant) == 0x14C && sizeof(Projectile) == 0x94 && sizeof(Coin) == 0xD8 && sizeof(Mower) == 0x48 && sizeof(GridItem) == 0xEC && sizeof(Board) == 0x57D8);
}  // namespace pvzre
