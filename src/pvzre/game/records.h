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
    NutBowling = 17, SlotMachine = 18, Beghouled = 20, StormyNight = 21, BeghouledTwist = 24, LastStand = 31, NutBowling2 = 33, Bobsled = 38, FogFree = 41, Garden = 43, NoFog = 47, Tree = 50,
    PlantHeads = 16, Rain = 19, Picture = 22, Aquarium = 23, SmallZombies = 25, Gates = 26, Columns = 27, IceAge = 28, DoubleSpeed = 29, Hammer = 30, PlantHeads2 = 32,
    Pogos = 34, Boss = 35, Picture2 = 36, BigSun = 37, BigPlants = 39, Picture3 = 40, Unfinished = 42, HeavyShots = 44, Graves = 45, NutsOnly = 46, Bungees = 48,
    HiddenAnimals = 49, VaseFirst = 51, VaseLast = 60, ZombiePuzzleFirst = 61, ZombiePuzzleLast = 70, Advert = 71, Credits = 72
};
enum class Scene : int { Day = 0, Night = 1, Pool = 2, Fog = 3, Roof = 4, RoofNight = 5, Greenhouse = 6, MushroomGarden = 8, Aquarium = 7 };

struct Board; struct Garden; struct Challenge; struct App; struct Music;

struct Rect { int x, y, width, height; };

// A pool of records: one block, slots used so far, slots there are; a live record's id has something in its upper half (re/board.md).
template <class T> struct Pool {
    T* block; std::uint32_t used, capacity;
    union { int rest[4]; struct { std::uint32_t firstFree, live, nextId; const char* name; }; };
    // The record with this id, if it is still there.
    T* Find(std::uint32_t id) const {
        const std::uint32_t slot = id & 0xFFFF;
        return id && slot < capacity && block[slot].id == id ? &block[slot] : nullptr;
    }
};

struct AnimationTrack { union { char all[0x60];  // what one part of a running animation has of its own
    AT(0x34, float, shake);        // within this many pixels each update
    AT(0x40, std::uint32_t, attached);
    AT(0x44, void*, picture);      // instead of its own
    AT(0x48, int, group);          // 0 drawn, -1 hidden
    AT_LIST(0x4C, int, colour, [4]);
    AT(0x5C, bool, drawnAsWater);
    AT(0x5E, bool, ownColour);
    AT(0x5F, bool, plain);         // no added colour
}; };
struct AnimationData { void* tracks; int trackCount; float rate; };
struct Animation { union { char all[0xA0];
    int kind;
    AT(0x4, float, at);            // place in the part, 0 to 1
    AT(0x8, float, rate);
    AT(0xC, AnimationData*, data);
    AT(0x10, int, loop);
    AT(0x14, bool, gone);
    AT(0x18, int, firstFrame);
    AT(0x1C, int, frameCount);
    AT(0x24, float, scaleX);
    AT(0x2C, float, moveX);
    AT(0x34, float, scaleY);
    AT(0x38, float, moveY);
    AT_LIST(0x48, int, tint, [4]);
    AT(0x58, AnimationTrack*, tracks);
    AT(0x5C, int, loops);
    AT(0x60, void*, pool);         // the animations it lies among
    AT(0x68, int, drawOrder);
    AT_LIST(0x6C, int, added, [4]);
    AT(0x7C, bool, hasAdded);
    AT_LIST(0x80, int, overlay, [4]);
    AT(0x90, bool, hasOverlay);
    AT(0x94, float, lastTime);
    AT(0x98, std::uint32_t, colour);
    AT(0x9C, std::uint32_t, id);
}; };
struct Particles { union { char all[0x2C];  // a particle system
    int kind;
    AT(0x1C, bool, gone);
    AT(0x24, bool, hidden);
    AT(0x28, std::uint32_t, id);
}; };
struct Attachment { union { char all[0x30C];
    AT(0x308, std::uint32_t, id);
}; };
struct ParticlePools { Pool<Particles> systems; };
struct Effects { ParticlePools* particles; void* trails; Pool<Animation>* animations; Pool<Attachment>* attachments; };

struct PottedPlant { union { char all[0x58];  // re/garden.md; times are seconds of the computer's clock
    PlantKind type;
    AT(0x4, int, garden);      // 2: the wheelbarrow
    AT(0x8, int, column);
    AT(0xC, int, row);
    AT(0x10, int, facing);
    AT(0x18, std::int64_t, wateredAt);
    AT(0x20, int, colours);
    AT(0x24, int, age);
    AT(0x28, int, waterings);
    AT(0x2C, int, wateringsWanted);
    AT(0x30, int, wish);
    AT(0x38, std::int64_t, wishMetAt);
    AT(0x40, std::int64_t, grownAt);
    AT(0x48, std::int64_t, chocolateAt);
}; };
struct Player { union { char all[0x6500];
    AT(0x20, int, number);
    AT_LIST(0x24, bool, achievements, [20]);
    AT(0x50, int, level);
    AT(0x54, int, money);      // in tens
    AT(0x58, int, finished);   // adventures
    AT_LIST(0x58, int, best, [100]);  // the same place: by mode, 0 the adventures
    AT_LIST(0x1EC, int, bought, [30]);  // by the shop's numbers (re/shop.md); 20 the snail: when it was last woken
    AT(0x244, int, waterMowers);
    AT(0x248, int, roofMowers);
    AT(0x338, int, snailKnown);     // woken once
    AT(0x340, int, snailFedAt);
    AT(0x37C, int, potCount);
    AT_LIST(0x388, PottedPlant, pots, [200]);
}; };
struct App { union { char all[0xA18];
    AT(0x4E4, int, updates);
    AT(0x868, Board*, board);
    AT(0x884, void*, sounds);
    AT(0x918, Mode, mode);
    AT(0x91C, int, state);
    AT(0x934, bool, freePlanting);
    AT(0x93C, Garden*, garden);
    AT(0x940, Effects*, effects);
    AT(0x94C, Player*, player);
    AT(0x958, int, counter);   // updates since the start
    AT(0x95C, Music*, music);
    AT(0x964, int, neighbour);  // state of the neighbour, 0: not there
    AT(0x9DA, bool, sunglasses);
    AT(0x9DB, bool, sweets);
    AT(0x9DE, bool, otherGroans);  // a typed word
    AT(0x9E5, bool, mute);
}; };
struct Garden { App* app; Board* board; int shown; };  // which garden: PottedPlant::garden
struct Challenge { union { char all[0x100];
    struct { App* app; Board* board; };
    AT(0x8, bool, dragging);       // match three
    AT(0xC, int, dragX);
    AT(0x10, int, dragY);
    AT_LIST(0x14, bool, holes, [9][6]);
    AT_LIST(0x4A, bool, upgrades, [3]);
    AT(0x50, int, chain);
    AT(0x54, int, state);
    AT(0x58, int, stateTime);
    AT(0x5C, int, beltTime);
    AT(0x60, int, points);
    AT(0x64, bool, redLine);
    AT(0x68, PlantKind, lastPacket);
    AT(0x6C, int, rounds);
    AT(0x70, int, pulls);
    AT(0x74, std::uint32_t, animation);  // slot machine, hammer on a vase
    AT(0xA8, int, column);         // square under the pointer, of the vase, of the hint
    AT(0xAC, int, row);
    AT(0xB8, int, line);           // what the tree says
}; };

struct Zombie { union { char all[0x168];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, ZombieKind, type);
    AT(0x28, int, state);      // re/zombies.md
    AT(0x2C, float, x);            // exact place
    AT(0x30, float, y);
    AT(0x34, float, speed);
    AT(0x38, int, frameTime);      // time in the bite or walk frames
    AT(0x3C, int, soundTime);      // to the next groan
    AT(0x40, int, frameLength);
    AT(0x44, int, frameCount);
    AT(0x48, int, frame);
    AT(0x4C, int, lastFrame);
    AT(0x50, bool, otherFace);     // one in five: another groan, tongue
    AT(0x51, bool, eating);
    AT(0x54, int, flash);
    AT(0x58, int, shieldFlash);
    AT(0x5C, int, shieldShake);
    AT(0x60, int, age);
    AT(0x64, int, heightKind);
    AT(0x68, int, stateTime);
    AT(0x6C, int, wave);       // -2 and -3: shown in the street, not in play
    AT(0x70, bool, lootDropped);
    AT(0x74, int, fade);
    AT(0x78, bool, broken);        // a vehicle with a flat tyre
    AT(0x7C, int, ladderColumn);
    AT(0x80, int, targetColumn);
    AT(0x84, float, height);
    AT_LIST(0x8C, Rect, boxes, [2]);  // its body; where it bites
    AT(0xAC, int, slowed);
    AT(0xB0, int, held);
    AT(0xB4, int, frozen);
    AT(0xB8, bool, turned);    // fights on the player's side
    AT(0xB9, bool, blownAway);
    AT(0xBA, bool, hasHead);
    AT(0xBB, bool, hasArm);
    AT(0xBC, bool, facesRight);
    AT(0xBD, bool, inWater);
    AT(0xBE, bool, raised);
    AT(0xBF, bool, garlic);
    AT(0xC0, int, garlicTime);
    AT(0xC4, int, headItem);
    AT(0xC8, int, health);
    AT(0xCC, int, fullHealth);
    AT(0xD0, int, headItemHealth);
    AT(0xD4, int, headItemFull);
    AT(0xD8, int, shield);
    AT(0xDC, int, shieldHealth);
    AT(0xE0, int, shieldFull);
    AT(0xE4, int, balloonHealth);
    AT(0xEC, bool, gone);
    AT(0xF0, std::uint32_t, leader);
    AT_LIST(0xF4, std::uint32_t, followers, [4]);
    AT(0x104, bool, loopSound);
    AT(0x110, std::uint32_t, attached); // what hangs on it
    AT(0x118, std::uint32_t, animation);
    AT(0x11C, float, size);
    AT(0x120, float, angle);
    AT(0x124, float, rate);        // of its animation, frames per second
    AT(0x128, std::uint32_t, targetPlant);
    AT(0x12C, int, stage);         // of the boss
    AT(0x144, std::uint32_t, extraAnimation); // head of a plant, flag ...
    AT(0x164, std::uint32_t, id);
}; };
struct HeldMetal { float x, y; float toX, toY; int kind; };  // what a magnet has pulled off
struct Plant { union { char all[0x14C];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, PlantKind, type);
    AT(0x28, int, column);
    AT(0x2C, int, frameTime);      // time in the old kind of picture frames
    AT(0x30, int, frame);
    AT(0x34, int, frameLength);
    AT(0x38, int, frameCount);
    AT(0x3C, int, state);
    AT(0x40, int, health);
    AT(0x44, int, fullHealth);
    AT(0x48, int, shoots);         // 1: has the timer between actions
    AT(0x4C, int, removeTime);     // until a flat or used up one goes
    AT(0x50, int, effectTime);     // to its special effect
    AT(0x54, int, stateTime);
    AT(0x58, int, actionTime);     // to the next action
    AT(0x5C, int, interval);       // between actions
    AT_LIST(0x60, Rect, boxes, [2]);
    AT(0x80, int, targetX);
    AT(0x84, int, targetY);
    AT(0x88, int, startRow);
    AT(0x8C, std::uint32_t, particles);
    AT(0x90, int, shotTime);       // until the shot leaves
    AT_LIST(0x94, std::uint32_t, animations, [4]);  // body and up to three heads
    AT(0xA4, std::uint32_t, blinkAnimation);
    AT(0xA8, std::uint32_t, lightAnimation);
    AT(0xAC, std::uint32_t, sleepAnimation);
    AT(0xB0, int, blinkTime);      // to the next blink
    AT(0xB4, int, bittenTime);
    AT(0xB8, int, glow);
    AT(0xBC, int, flash);
    AT(0xC0, float, shakeX);
    AT(0xC4, float, shakeY);
    AT_LIST(0xC8, HeldMetal, metal, [5]);
    AT(0x12C, std::uint32_t, target); // zombie it looks at or holds
    AT(0x130, int, wakeTime);
    AT(0x134, int, carried);
    AT(0x138, PlantKind, copied);
    AT(0x140, bool, framesForward);
    AT(0x141, bool, gone);
    AT(0x142, bool, flat);
    AT(0x143, bool, asleep);
    AT(0x144, bool, onBoard);      // the same: stands on the board
    AT(0x144, bool, asleepFlag);  // read by Plant_StandsStill
    AT(0x148, std::uint32_t, id);
}; };
struct Projectile { union { char all[0x94];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, int, frame);
    AT(0x30, float, x);
    AT(0x34, float, y);
    AT(0x38, float, height);       // up is negative
    AT(0x3C, float, speedX);
    AT(0x40, float, speedY);
    AT(0x44, float, speedHeight);
    AT(0x48, float, gravity);
    AT(0x4C, float, shadowY);
    AT(0x50, bool, gone);
    AT(0x58, int, way);        // how it moves
    AT(0x5C, ShotKind, type);
    AT(0x60, int, age);
    AT(0x68, float, angle);
    AT(0x6C, float, turning);
    AT(0x70, bool, startedHigh);
    AT(0x74, int, targets);        // what it may hit, bits as Plant_TargetFlags
    AT(0x78, int, lastTorch);      // column of the torch it passed
    AT(0x7C, std::uint32_t, attached);
    AT(0x80, float, targetX);
    AT(0x84, int, targetRow);
    AT(0x88, std::uint32_t, followed);
    AT(0x90, std::uint32_t, id);
}; };
struct Coin { union { char all[0xD8];
    AT(0x24, float, x);
    AT(0x28, float, y);
    AT(0x2C, float, speedX);
    AT(0x30, float, speedY);
    AT(0x38, bool, gone);
    AT(0x3C, int, fading);
    AT(0x4C, int, age);
    AT(0x50, bool, collected);
    AT(0x54, int, lying);
    AT(0x58, int, type);
    AT(0x5C, int, way);
    AT(0x60, std::uint32_t, attachment);
    AT(0xC8, bool, getsMarker);
    AT(0xC9, bool, marked);
    AT(0xCC, int, timesDropped);  // a packet put back
    AT(0xD0, std::uint32_t, id);
}; };
struct Mower { union { char all[0x48];
    AT(0x14, int, row);
    AT(0x1C, std::uint32_t, animation);
    AT(0x28, int, flatTime);
    AT(0x2C, int, state);
    AT(0x30, bool, gone);
    AT(0x31, bool, visible);
    AT(0x34, int, kind);
    AT(0x44, std::uint32_t, id);
}; };
struct TrailPoint { float x, y, at; };
struct GridItem { union { char all[0xEC];
    AT(0x8, int, type);
    AT(0xC, int, look);
    AT(0x10, int, column);
    AT(0x14, int, row);
    AT(0x18, int, count);
    AT(0x1C, int, drawOrder);
    AT(0x20, bool, gone);
    AT(0x24, float, x);
    AT(0x28, float, y);
    AT(0x34, std::uint32_t, animation);
    AT(0x38, std::uint32_t, particles);
    AT(0x3C, ZombieKind, zombieInside);
    AT(0x40, PlantKind, plantInside);
    AT(0x44, int, inside);
    AT(0x48, bool, lit);
    AT(0x4C, int, light);
    AT(0x50, int, sunInside);
    AT_LIST(0x54, TrailPoint, trail, [12]);  // the snail's
    AT(0xE4, int, trailLength);
    AT(0xE8, std::uint32_t, id);
}; };

// The hand (re/playing.md), the message over the lawn (re/text.md), the opening (re/intro.md) and the bank of packets (re/records.md).
struct Hand { union { char all[0x4C];
    AT(0x24, int, slot);
    AT(0x28, PlantKind, type);
    AT(0x2C, PlantKind, copied);
    AT(0x30, int, holds);
    AT(0x34, std::uint32_t, coin);
    AT(0x38, std::uint32_t, gardenPlant);
    AT(0x40, std::uint32_t, cannon);
}; };
struct Message { union { char all[0x37C];
    AT(0x88, int, timeLeft);
    AT(0x290, int, flyingLetters);  // -1: a plain one
    AT(0x294, int, letterTime);
}; };
struct Intro { union { char all[0x4C];
    struct { App* app; Board* board; };
    AT(0x8, int, time);
    AT(0x40, bool, done);
}; };
struct Packet { union { char all[0x50];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x24, int, waited);
    AT(0x28, int, wait);
    AT(0x2C, int, slot);
    AT(0x30, int, beltWay);    // still to go on the belt
    AT(0x34, PlantKind, type);
    AT(0x38, PlantKind, copied);
    AT(0x3C, int, turning);    // slot machine: time left
    AT(0x40, PlantKind, next);
    AT(0x48, bool, ready);
    AT(0x49, bool, waiting);
    AT(0x4C, int, used);
}; };
struct Bank { union { char all[0x350];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x24, int, count);
    AT_LIST(0x28, Packet, packets, [10]);
    AT(0x34C, int, beltTime);
}; };

struct Board { union { char all[0x57D8];
    AT(0xA4, App*, app);
    AT(0xA8, Pool<Zombie>, zombies);
    AT(0xC4, Pool<Plant>, plants);
    AT(0xE0, Pool<Projectile>, projectiles);
    AT(0xFC, Pool<Coin>, coins);
    AT(0x118, Pool<Mower>, mowers);
    AT(0x134, Pool<GridItem>, gridItems);
    AT(0x150, Hand*, hand);
    AT(0x158, Message*, message);
    AT(0x15C, Bank*, bank);
    AT(0x174, Intro*, intro);
    AT(0x17C, bool, paused);
    AT_LIST(0x180, int, squares, [9][6]);  // kind of each square, by column
    AT(0x178, Challenge*, challenge);
    AT(0x5DC, bool, gravesRise);
    AT_LIST(0x5F0, int, rowKinds, [6]);
    AT(0x620, int, spareMowers);
    AT_LIST(0x624, int, iceFrom, [6]);        // how far the ice reaches, by row
    AT_LIST(0x63C, int, iceTime, [6]);
    AT_LIST(0x6CC, ZombieKind, plan, [100][50]);
    AT_LIST(0x54EC, bool, allowed, [34]);
    AT(0x5558, int, shakeTime);
    AT(0x555C, int, shakeX);
    AT(0x5560, int, shakeY);
    AT(0x5564, Scene, scene);
    AT(0x5568, int, level);
    AT(0x5578, int, sun);
    AT(0x557C, int, waves);
    AT(0x5580, int, counter);      // updates of this level
    AT(0x5590, int, sunBlinks);
    AT(0x5594, int, wavesStarted);
    AT(0x559C, int, lesson);  // step of the lessons
    AT(0x55A0, std::uint32_t, lessonArrow);
    AT_LIST(0x55C0, bool, adviceShown, [68]);
    AT(0x5604, int, advice);  // number of the message shown, -1 for none
    AT(0x560C, int, moneyShown);
    AT(0x5618, int, fadeOut);
    AT(0x561C, int, nextRoundIn);
    AT(0x5624, bool, won);
    AT(0x5628, int, meter);
    AT(0x5630, int, poolFrozen);
    AT(0x5634, int, seed);
    AT(0x5764, bool, moneyDropped);
    AT(0x576C, int, cannonAimTime);
    AT(0x5770, int, cannonAimX);
    AT(0x5774, int, cannonAimY);
    AT(0x577B, bool, sunglasses);
    AT(0x577C, bool, sweets);
    AT(0x577D, bool, dance);       // a typed word
    AT(0x577E, bool, flowers);     // a typed word
    AT(0x5788, int, coinsInARow);
    AT(0x57BC, int, gravesCleared);
    AT(0x57C0, int, plantsCrushed);
    AT(0x57C8, int, coinsCollected);
}; };
static_assert(sizeof(Zombie) == 0x168 && sizeof(Plant) == 0x14C && sizeof(Projectile) == 0x94 && sizeof(Coin) == 0xD8 && sizeof(Mower) == 0x48 && sizeof(GridItem) == 0xEC && sizeof(Board) == 0x57D8);
static_assert(sizeof(Packet) == 0x50 && sizeof(Bank) == 0x350 && sizeof(Hand) == 0x4C && sizeof(Particles) == 0x2C && sizeof(Attachment) == 0x30C);
}  // namespace pvzre
