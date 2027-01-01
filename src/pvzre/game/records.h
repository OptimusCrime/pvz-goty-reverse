#pragma once
// The original's records, as far as our functions use them. Offsets and meanings: re/records.md, re/board.md. AT puts a field at its offset;
// once every field of a record is known it becomes an ordinary struct.
#include <cstdint>

#include "layout.h"
#include "game/kinds.h"

namespace pvzre {
struct Widget; struct WidgetManager;  // widget_shared.h
// Board and screens are windows of the framework too: each begins with a widget.
inline Widget* AsWidget(void* screen) { return static_cast<Widget*>(screen); }
inline WidgetManager* AsManager(void* manager) { return static_cast<WidgetManager*>(manager); }
#define AT(offset, type, name) struct { char before_##name[offset]; type name; }
#define AT_LIST(offset, type, name, count) struct { char before_##name[offset]; type name count; }  // count: [6] or [9][6]

enum class Mode : int {  // re/screens.md; the numbers are the program's own (application 0x918)
    Adventure = 0, SurvivalFirst = 1, SurvivalNormalLast = 5, SurvivalHardFirst = 6, SurvivalHardLast = 10, SurvivalEndlessFirst = 11, SurvivalLast = 15,
    NutBowling = 17, SlotMachine = 18, Beghouled = 20, StormyNight = 21, BeghouledTwist = 24, LastStand = 31, NutBowling2 = 33, Bobsled = 38, FogFree = 41, Garden = 43, NoFog = 47, Tree = 50,
    PlantHeads = 16, Rain = 19, Picture = 22, Aquarium = 23, SmallZombies = 25, Gates = 26, Columns = 27, IceAge = 28, DoubleSpeed = 29, Hammer = 30, PlantHeads2 = 32,
    Pogos = 34, Boss = 35, Picture2 = 36, BigSun = 37, BigPlants = 39, Picture3 = 40, Unfinished = 42, HeavyShots = 44, Graves = 45, NutsOnly = 46, Bungees = 48,
    HiddenAnimals = 49, VaseFirst = 51, VaseLast = 60, ZombiePuzzleFirst = 61, ZombiePuzzleLast = 70, Advert = 71, Credits = 72
};
enum class Scene : int { Day = 0, Night = 1, Pool = 2, Fog = 3, Roof = 4, RoofNight = 5, MushroomGarden = 6, Greenhouse = 7, Aquarium = 8, Tree = 9 };

struct Plant; struct Board; struct Garden; struct Challenge; struct App; struct Music; struct SeedChooser; struct StoreScreen; struct SoundVoices; struct TypedWord;

struct Rect { int x, y, width, height; };
struct Shift { int x, y; };
struct Colour { int red, green, blue, alpha; };
struct Text { int unused; union { char inside[16]; char* elsewhere; }; std::uint32_t size, capacity; };  // a string of the original's: below 16 letters of room they are inside
// Where and how something is drawn. A copy may move without the others noticing.
struct Graphics { void* table; void* target; float x, y; int clip[4], look[23]; };
static_assert(In32Bits(sizeof(Text) == 0x1C && sizeof(Graphics) == 0x7C));
struct PlantsOn { Plant* under; Plant* around; Plant* over; Plant* plant; };  // on one square: pot or leaf, cover, bean, the plant itself
struct AttachedPart { std::uint32_t id; int kind; float matrix[9]; bool followsTrack, keepsColour; };  // one of the things in an Attachment (re/animation.md)
static_assert(sizeof(AttachedPart) == 0x30);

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

struct AnimationFrame { float x, y, skewX, skewY, scaleX, scaleY, shown, alpha; void* picture; void* font; const char* text; };  // re/animation.md; shown below 0: hidden
struct AnimationTrack { union { char all[0x60];  // what one part of a running animation has of its own
    int mixLeft;                   // updates in which the part before still shows
    AT(0x4, int, mixLength);
    AT(0x8, AnimationFrame, before);
    AT(0x34, float, shake);        // within this many pixels each update
    AT(0x38, float, shakenX);
    AT(0x3C, float, shakenY);
    AT(0x40, std::uint32_t, attached);
    AT(0x44, void*, picture);      // instead of its own
    AT(0x48, int, group);          // 0 drawn, -1 hidden
    AT_LIST(0x4C, int, colour, [4]);
    AT(0x5C, bool, drawnAsWater);
    AT(0x5D, bool, vanishes);       // when its next frame is not shown
    AT(0x5E, bool, ownColour);
    AT(0x5F, bool, plain);         // no added colour
}; };
struct AnimationData { void* tracks; int trackCount; float rate; void* atlas; };
struct Animation { union { char all[0xA0];
    int kind;
    AT(0x4, float, at);            // place in the part, 0 to 1
    AT(0x8, float, rate);
    AT(0xC, AnimationData*, data);
    AT(0x10, int, loop);
    AT(0x14, bool, gone);
    AT(0x18, int, firstFrame);
    AT(0x1C, int, frameCount);
    AT(0x20, int, childOrder);     // which of its parts what hangs on it follows
    AT(0x20, int, baseFrame);      // -1 the first, -2 none (re/animation.md)
    AT_LIST(0x24, float, matrix, [9]);
    AT(0x24, float, scaleX);
    AT(0x2C, float, moveX);
    AT(0x34, float, scaleY);
    AT(0x38, float, moveY);
    AT_LIST(0x48, int, tint, [4]);
    AT(0x58, AnimationTrack*, tracks);
    AT(0x5C, int, loops);
    AT(0x60, void*, pool);         // the animations it lies among
    AT(0x64, bool, hanging);       // on something that updates and draws it
    AT(0x68, int, drawOrder);
    AT_LIST(0x6C, int, added, [4]);
    AT(0x7C, bool, hasAdded);
    AT_LIST(0x80, int, overlay, [4]);
    AT(0x90, bool, hasOverlay);
    AT(0x94, float, lastTime);
    AT(0x98, std::uint32_t, colour);
    AT(0x9C, std::uint32_t, id);
}; };
struct ParticlePools;
struct Particle; struct Particles;
struct BlockPool { void* free; void* blocks; int perBlock, used, size; };  // pieces of one size, for lists
struct EffectLink { std::uint32_t id; EffectLink* next; EffectLink* before; };
struct EffectList { EffectLink* first; EffectLink* last; int count; BlockPool* store; };
struct Emitter { union { char all[0xB0];
    const void* kind;              // EmitterKind (game/particle_shared.h)
    AT(0x4, Particles*, system);
    AT(0x8, EffectList, particles);    // newest first
    AT(0x18, float, spawnRest);    // part of a particle that is still due
    AT(0x1C, float, x);
    AT(0x20, float, y);
    AT(0x24, int, launched);
    AT(0x28, int, age);
    AT(0x2C, int, duration);
    AT(0x30, float, time);         // part of its duration, 0 to 1
    AT(0x34, float, timeBefore);
    AT(0x38, bool, gone);
    AT_LIST(0x3C, int, colour, [4]);
    AT(0x4C, bool, extraLight);    // drawn a second time, added
    AT(0x50, float, scale);
    AT(0x54, void*, picture);      // instead of its kind's
    AT(0x58, std::uint32_t, fadesTo);
    AT(0x5C, int, fadeLeft);
    AT(0x60, int, fixedFrame);     // -1: none
    // where between lowest and highest each value lies, drawn once
    AT_LIST(0x64, float, chances, [10]);
    AT(0x64, float, rateChance);
    AT(0x68, float, leastAliveChance);
    AT(0x6C, float, mostAliveChance);
    AT(0x70, float, mostLaunchedChance);
    AT(0x74, float, pathChance);
    AT_LIST(0x78, float, colourChance, [4]);
    AT(0x88, float, brightnessChance);
    AT_LIST(0x8C, float, fieldChance, [4][2]);
    AT(0xAC, std::uint32_t, id);
}; };
struct Particles { union { char all[0x2C];  // a particle system
    int kind;
    AT(0x4, void*, data);
    AT(0x8, ParticlePools*, pools);
    AT(0xC, EffectLink*, firstEmitter);
    AT(0xC, EffectList, emitters);
    AT(0x14, int, emitterCount);
    AT(0x1C, bool, gone);
    AT(0x1D, bool, hanging);
    AT(0x20, int, drawOrder);
    AT(0x24, bool, hidden);
    AT(0x28, std::uint32_t, id);
}; };
struct Attachment { union { char all[0x30C];
    AT(0x300, int, count);
    AT(0x304, bool, gone);
    AT(0x308, std::uint32_t, id);
}; };
struct ParticlePools { Pool<Particles> systems; Pool<Emitter> emitters; Pool<Particle> particles; BlockPool particleLinks, emitterLinks; };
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
struct Keys { union { char all[0x130];  // the window system: which keys are down
    AT(0x104, bool, pointerInside);
    AT(0x108, int, pointerX);
    AT(0x10C, int, pointerY);
    AT(0x12C, bool, control);
}; };
struct Player { union { char all[0x6500];
    AT(0x1C, int, lastUse);      // higher is later
    AT(0x20, int, number);
    AT_LIST(0x24, bool, achievements, [20]);
    AT_LIST(0x39, bool, achievementsNew, [21]);  // not yet shown on their page
    AT(0x50, int, level);
    AT(0x54, int, money);      // in tens
    AT(0x58, int, finished);   // adventures
    AT_LIST(0x58, int, best, [100]);  // the same place: by mode, 0 the adventures
    AT_LIST(0x1EC, int, bought, [30]);  // by the shop's numbers (re/shop.md); 20 the snail: when it was last woken
    AT(0x244, int, waterMowers);
    AT(0x248, int, roofMowers);
    AT(0x254, int, chocolate);       // 1,000 more than there are
    AT(0x25C, int, treeFood);
    AT(0x334, int, rakeSwitch);
    AT(0x338, int, snailKnown);     // woken once
    AT(0x33C, int, slotRefusals);   // of the neighbour's offers
    AT(0x340, int, snailFedAt);
    AT(0x344, int, snailX);
    AT(0x348, int, snailY);
    AT(0x370, bool, snailGiven);
    AT(0x34C, int, unlockedGames);
    AT(0x350, int, unlockedPuzzles);
    AT(0x364, int, unlockedSurvival);
    AT(0x354, int, newGame);         // something was unlocked: shown at the next list of games
    AT(0x358, int, newVases);
    AT(0x35C, int, newZombiePuzzles);
    AT(0x360, int, newSurvival);
    AT(0x368, int, finishedOnce);    // just now for the first time
    AT(0x36C, int, storeOpensOnce);  // after level 34 was won for the first time
    AT(0x374, int, storeKnown);     // Dave has shown his shop
    AT(0x37C, int, potCount);
    AT(0x380, bool, facesNoticeRead);
    AT_LIST(0x388, PottedPlant, pots, [200]);
    AT(0x381, bool, unused381);
    AT(0x4848, int, madeFaces);         // with faces of the player's own making
    AT_LIST(0x484C, int, madeFace, [100][18]);
    AT_LIST(0x646C, bool, gamesWon, [20]);   // the small games, for an achievement
    AT(0x6480, bool, achievementsTaken);  // from the service, once
}; };
struct PlayerList;
struct App { union { char all[0xA18];
    AT(0xC0, int, width);         // of the window
    AT(0xC4, int, height);
    AT(0xD0, double, soundVolume);
    AT(0xD8, double, masterVolume);
    AT(0x320, Keys*, keys);
    AT(0x358, struct DialogNode*, dialogs);   // the head of a ring
    AT(0x35C, int, dialogCount);
    AT(0x365, bool, ended);
    AT(0x366, bool, endAsked);
    AT(0x367, bool, windowed);
    AT(0x374, void*, window);
    AT(0x3A8, void*, musicOutput);
    AT(0x4E4, int, updates);
    AT(0x514, void*, soundOutput);
    AT(0x514, void*, soundManager);
    AT(0x53E, bool, focus);
    AT(0x56D, bool, noLoop);
    AT(0x57C, int, loadedSoFar);   // what the bar of the title counts
    AT(0x734, void*, resources);   // loads groups of pictures
    AT(0x868, Board*, board);
    AT(0x86C, void*, title);      // the screens, null when not there
    AT(0x870, void*, mainMenu);
    AT(0x874, SeedChooser*, seedChooser);
    AT(0x878, void*, awardScreen);
    AT(0x87C, void*, credits);
    AT(0x880, void*, challengeScreen);
    AT(0x884, SoundVoices*, sounds);
    AT(0x915, bool, developer);  // nothing sets it
    AT(0x918, Mode, mode);
    AT(0x91C, AppState, state);
    AT(0x921, bool, fromSavedLevel);
    AT(0x934, bool, freePlanting);
    AT(0x938, struct PoolSurface*, poolSurface);
    AT(0x93C, Garden*, garden);
    AT(0x940, Effects*, effects);
    AT(0x944, void*, smallPictures);   // plants, enemies and mowers drawn once and kept
    AT(0x948, PlayerList*, players);
    AT(0x94C, Player*, player);
    AT(0x950, int*, mowersLeft);
    AT(0x954, bool, closing);
    AT(0x958, int, counter);   // updates since the start
    AT(0x95C, Music*, music);
    AT(0x970, int, neighbourLine);  // -1: he says nothing
    AT(0x9A8, int, levelEnded);
    AT(0x960, std::uint32_t, neighbourAnimation);
    AT(0x964, int, neighbour);  // state of the neighbour, 0: not there
    AT(0x9AC, bool, yetiMet);
    AT_LIST(0x9B0, TypedWord*, typedWords, [10]);
    AT(0x9D8, bool, moustaches);  // the typed words, kept from level to level
    AT(0x9D9, bool, trickedOut);
    AT(0x9DA, bool, sunglasses);
    AT(0x9DB, bool, sweets);
    AT(0x9DC, bool, dance);
    AT(0x9DD, bool, flowers);
    AT(0x9DE, bool, otherGroans);  // a typed word
    AT(0x9E5, bool, mute);
    AT(0x9E8, bool, keepsAchievements);  // with the service
}; };
struct TypedWord { Text word, typed; };  // a word that does something, and the letters typed last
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
    AT_LIST(0x78, std::uint32_t, clouds, [6]);  // round the tree, and when each goes on
    AT_LIST(0x90, int, cloudWait, [6]);
    AT(0xA8, int, column);         // square under the pointer, of the vase, of the hint
    AT(0xAC, int, row);
    AT(0xB0, int, vases);
    AT(0xB4, int, untilDrops);     // rain
    AT(0xB8, int, line);           // what the tree says
}; };

struct Zombie { union { char all[0x168];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, ZombieKind, type);
    AT(0x28, ZombieState, state);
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
    AT(0x64, HeightKind, heightKind);
    AT(0x68, int, stateTime);
    AT(0x6C, int, wave);       // -2 and -3: shown in the street, not in play
    AT(0x70, bool, lootDropped);
    AT(0x74, int, fade);
    AT(0x78, bool, broken);        // a vehicle with a flat tyre
    AT(0x7C, int, ladderColumn);
    AT(0x80, int, targetColumn);
    AT(0x84, float, height);
    AT(0x88, bool, bouncedOff);    // by an umbrella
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
    AT(0xC4, HeadItem, headItem);
    AT(0xC8, int, health);
    AT(0xCC, int, fullHealth);
    AT(0xD0, int, headItemHealth);
    AT(0xD4, int, headItemFull);
    AT(0xD8, ShieldKind, shield);
    AT(0xDC, int, shieldHealth);
    AT(0xE0, int, shieldFull);
    AT(0xE4, int, balloonHealth);
    AT(0xE8, int, balloonFull);
    AT(0xEC, bool, gone);
    AT(0xF0, std::uint32_t, leader);
    AT_LIST(0xF4, std::uint32_t, followers, [4]);
    AT(0x104, bool, loopSound);
    AT(0x110, std::uint32_t, attached); // what hangs on it
    AT(0x114, int, count);         // loads of the catapult; time to the next dancers, sun, blow of the boss
    AT(0x118, std::uint32_t, animation);
    AT(0x11C, float, size);
    AT(0x120, float, angle);
    AT(0x124, float, rate);        // of its animation, frames per second
    AT(0x128, std::uint32_t, targetPlant);
    AT(0x12C, int, stage);         // of the boss
    AT(0x130, int, targetRow);     // of the boss: where it stamps, spawns or throws
    AT(0x134, int, bungeesIn);     // the boss: time to its next bungees or van
    AT(0x138, int, stampIn);
    AT(0x13C, int, headDownIn);
    AT(0x140, std::uint32_t, ballAnimation); // the boss's
    AT(0x144, std::uint32_t, extraAnimation); // head of a plant, flag ...
    AT(0x148, std::uint32_t, secondAnimation);
    AT(0x14C, int, ballRow);       // the boss
    AT(0x150, bool, ballIsFire);   // the boss's; else ice
    AT(0x154, std::uint32_t, mownAnimation);
    AT(0x158, int, lastPortal);
    AT(0x15C, bool, madeByPlayer); // has a face of the player's own making
    AT(0x160, int, madeFace);      // which of the player's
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
    AT(0x3C, PlantState, state);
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
    AT(0x13C, int, pot);           // in the garden: which of the player's, or -1
    AT(0x140, bool, framesForward);
    AT(0x141, bool, gone);
    AT(0x142, bool, flat);
    AT(0x143, bool, asleep);
    AT(0x144, bool, onBoard);      // the same: stands on the board
    AT(0x144, bool, asleepFlag);  // read by Plant_StandsStill
    AT(0x145, bool, highlighted);
    AT(0x148, std::uint32_t, id);
}; };
struct Projectile { union { char all[0x94];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, int, frame);
    AT(0x28, int, frames);         // pictures of its row
    AT(0x2C, int, frameTime);
    AT(0x30, float, x);
    AT(0x34, float, y);
    AT(0x38, float, height);       // up is negative
    AT(0x3C, float, speedX);
    AT(0x40, float, speedY);
    AT(0x44, float, speedHeight);
    AT(0x48, float, gravity);
    AT(0x4C, float, shadowY);
    AT(0x50, bool, gone);
    AT(0x54, int, frameLength);    // 0: only one picture
    AT(0x58, int, way);        // how it moves
    AT(0x5C, ShotKind, type);
    AT(0x60, int, age);
    AT(0x64, int, waiting);        // nothing asks for it
    AT(0x68, float, angle);
    AT(0x6C, float, turning);
    AT(0x70, bool, startedHigh);
    AT(0x74, int, targets);        // what it may hit, bits as Plant_TargetFlags
    AT(0x78, int, lastTorch);      // column of the torch it passed
    AT(0x7C, std::uint32_t, attached);
    AT(0x80, float, targetX);
    AT(0x84, int, targetRow);
    AT(0x88, std::uint32_t, followed);
    AT(0x8C, int, spare);
    AT(0x8C, int, lastPortal);     // the same: column of the gate it came out of, -1 before
    AT(0x90, std::uint32_t, id);
}; };
struct Coin { union { char all[0xD8];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);
    AT(0x20, int, drawOrder);
    AT(0x24, float, x);
    AT(0x28, float, y);
    AT(0x2C, float, speedX);
    AT(0x30, float, speedY);
    AT(0x34, float, scale);
    AT(0x38, bool, gone);
    AT(0x3C, int, fading);
    AT(0x40, float, fromX);      // where it was picked up
    AT(0x44, float, fromY);
    AT(0x48, int, rest);         // y where it comes to lie
    AT(0x4C, int, age);
    AT(0x50, bool, collected);
    AT(0x54, int, lying);
    AT(0x58, CoinKind, type);
    AT(0x5C, int, way);
    AT(0x60, std::uint32_t, attachment);
    AT(0x64, float, distance);   // to its counter
    AT(0x68, PlantKind, plant);  // in a packet
    AT(0x6C, PlantKind, copied);
    AT(0x70, PottedPlant, potted);
    AT(0xC8, bool, getsMarker);
    AT(0xC9, bool, marked);
    AT(0xCA, bool, landed);
    AT(0xCC, int, timesDropped);  // a packet put back
    AT(0xD0, std::uint32_t, id);
}; };
struct Mower { union { char all[0x48];
    struct { App* app; Board* board; };
    AT(0x8, float, x);
    AT(0xC, float, y);
    AT(0x10, int, order);        // for drawing
    AT(0x14, int, row);
    AT(0x18, int, drawOrder);
    AT(0x1C, std::uint32_t, animation);
    AT(0x20, int, slowTime);     // it goes slower after a hit
    AT(0x24, int, comingTime);
    AT(0x28, int, flatTime);
    AT(0x2C, int, state);
    AT(0x30, bool, gone);
    AT(0x31, bool, visible);
    AT(0x34, int, kind);
    AT(0x38, float, height);
    AT(0x3C, int, poolState);    // 0 on land, 1 going under, 2 under water, 3 coming up
    AT(0x40, int, lastPortal);
    AT(0x44, std::uint32_t, id);
}; };
struct TrailPoint { float x, y, at; };
struct GridItem { union { char all[0xEC];
    struct { App* app; Board* board; };
    AT(0x8, ItemKind, type);
    AT(0xC, int, look);
    AT(0x10, int, column);
    AT(0x14, int, row);
    AT(0x18, int, count);
    AT(0x1C, int, drawOrder);
    AT(0x20, bool, gone);
    AT(0x24, float, x);
    AT(0x28, float, y);
    AT(0x2C, float, goalX);  // where the garden's snail goes
    AT(0x30, float, goalY);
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
    struct { App* app; Board* board; };
    AT(0x8, int, x);
    AT(0xC, int, y);
    AT(0x18, bool, visible);
    AT(0x24, int, slot);
    AT(0x28, PlantKind, type);
    AT(0x2C, PlantKind, copied);
    AT(0x30, Holds, holds);
    AT(0x34, std::uint32_t, coin);
    AT(0x38, std::uint32_t, gardenPlant);
    AT(0x3C, std::uint32_t, unusedId);
    AT(0x40, std::uint32_t, cannon);
    AT(0x48, std::uint32_t, hammer);  // its animation
    AT(0x48, std::uint32_t, animation);
}; };
struct Message { union { char all[0x37C];
    App* app;
    AT(0x88, int, timeLeft);
    AT(0x8C, int, style);
    AT_LIST(0x90, std::uint32_t, letters, [128]);  // animations, one per letter
    AT(0x290, int, flyingLetters);  // -1: a plain one
    AT(0x294, int, letterTime);
    AT_LIST(0x4, char, words, [128]);
    AT(0x84, int, duration);
    AT_LIST(0x298, char, nextWords, [128]);  // shown when this one is over
    AT(0x318, int, nextStyle);
}; };
struct Intro { union { char all[0x4C];
    struct { App* app; Board* board; };
    AT(0x8, int, time);
    AT_LIST(0xC, int, lasting, [7]);  // what each part takes that not every level has
    AT(0x20, int, extraTime);      // one of them: the neighbour talks before
    AT(0x28, int, talk);           // his line, -1 none
    AT(0x2C, bool, choosing);
    AT(0x30, std::uint32_t, lostAnimation);
    AT(0x34, bool, loaded);
    AT(0x35, bool, streetFilled);
    AT(0x36, bool, thingsPlaced);
    AT(0x38, int, number38);
    AT(0x3C, int, advertLine);
    AT(0x44, int, unusedNumber);
    AT(0x44, void*, upsell);       // the same place: something of its own that ends with the objects
    AT(0x48, bool, stopped);
    AT(0x40, bool, done);
}; };
struct Packet { union { char all[0x50];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);           // these two mean nothing here
    AT(0x20, int, drawOrder);
    AT(0x24, int, waited);
    AT(0x28, int, wait);
    AT(0x2C, int, slot);
    AT(0x30, int, beltWay);    // still to go on the belt
    AT(0x34, PlantKind, type);
    AT(0x38, PlantKind, copied);
    AT(0x3C, int, turning);    // slot machine: time left
    AT(0x40, PlantKind, next);
    AT(0x44, float, turned);  // how far the next plant has come in
    AT(0x48, bool, ready);
    AT(0x49, bool, waiting);
    AT(0x4C, int, used);
}; };
struct Button { union { char all[0x120];  // of the window system
    AT(0x10, int, x);
    AT(0x14, int, y);
    AT(0x20, bool, pointed);       // the pointer is on it
    AT(0x21, bool, pressed);
    AT(0x22, bool, disabled);
    AT(0x24, Colour, textColour);
    AT(0x105, bool, hidden);
}; };
struct Bank { union { char all[0x350];
    struct { App* app; Board* board; Rect place; bool visible; };
    AT(0x1C, int, row);           // these two mean nothing here
    AT(0x20, int, drawOrder);
    AT(0x24, int, count);
    AT_LIST(0x28, Packet, packets, [10]);
    AT(0x348, int, brightness);
    AT(0x34C, int, beltTime);
}; };

struct Music { union { char all[0x4C];
    App* app;
    AT(0x4, void*, output);        // the part that plays: play, stop, pause, volumes
    AT(0x8, int, tune);
    AT_LIST(0xC, int, copies, [3]); // files that play, -1 for none: main, drums, cymbals
    AT(0x18, int, wish);           // 1 louder, 2 quieter, -1 as the zombies are
    AT(0x1C, int, tempo);
    AT(0x20, int, speed);
    AT(0x24, int, burst);          // state of the louder part
    AT(0x28, int, burstTime);
    AT(0x2C, int, drums);          // their state
    AT(0x30, int, order);          // where the score was when that changed: position, and row in the upper half
    AT(0x34, int, drumTime);
    AT(0x38, int, pausedAt);       // where it goes on
    AT(0x3C, int, pausedAtDrums);
    AT(0x40, bool, paused);
    AT(0x41, bool, off);           // a file is missing
    AT(0x44, int, fadeLeft);
    AT(0x48, int, fadeLength);
    AT(0x48, int, fadeLength);
}; };
// The sounds: 104 kinds with eight places each (re/music.md).
struct SoundPlace { void* playing; int uses; bool halted; int startedAt; int haltedAt; };
struct SoundVoices { SoundPlace places[8]; int lastSample; };
static_assert(In32Bits(sizeof(SoundVoices) == 0xA4));
struct ToolTip { union { char all[0x78];
    AT(0x54, int, x);
    AT(0x58, int, y);
    AT(0x5C, int, width);
    AT(0x60, int, height);
    AT(0x64, bool, centred);
    AT(0x65, bool, visible);
    AT(0x64, bool, shown);  // read by ToolTip_Draw: the names of these two seem to be exchanged
    AT(0x65, bool, centredOnX);
    AT(0x68, int, least);        // it stays between these two
    AT(0x6C, int, most);
    AT(0x74, int, blinks);
}; };
// The shop (re/shop.md). Its buttons are widgets of the window system, not the game's own Button.
struct StoreScreen { union { char all[0x24C];
    AT(0x160, int, answer);
    AT(0x16C, App*, app);
    AT(0x170, void*, back);        // the buttons
    AT(0x174, void*, pageBefore);
    AT(0x178, void*, pageAfter);
    AT(0x17C, void*, overlay);
    AT(0x180, int, time);
    AT(0x1A0, int, lineTime);
    AT(0x1A4, bool, lineWaits);    // until a click
    AT(0x1A8, int, idleTime);      // until he says something by himself
    AT(0x1AC, int, idleLine);
    AT(0x1B0, int, page);          // opened with 2 from the garden, with 3 from the tree
    AT(0x1B4, int, pointed);       // the thing under the pointer, -1 none
    AT(0x1B8, int, shaking);       // the lid of the car opens or closes
    AT(0x1BC, bool, open);
    AT(0x1C0, int, shakeX);
    AT(0x1C4, int, shakeY);
    AT(0x1C8, int, firstLine);
    AT(0x1CC, bool, everything);   // offers all there is
    AT(0x1CD, bool, halted);
    AT(0x1D0, PottedPlant, marigold);  // the next one it sells
    AT(0x228, Pool<Coin>, coins);
    AT(0x244, bool, loaded);
    AT(0x245, bool, toTree);       // the tree was bought, or is to be seen
    AT(0x246, bool, leaves);       // to the main menu
    AT(0x247, bool, leavesAfter);
    AT(0x248, bool, goesOn);       // to the next line by itself
}; };
struct RowPick { int row; float weight, since, sinceBefore; };  // one row, for the smoothed draw
struct Weighted { std::uintptr_t value; int weight; };     // something to choose, and how likely it is
struct WeightedSquare { int column, row, weight; };  // the same for a square of the lawn
struct DialogNode { DialogNode* next; DialogNode* before; void* dialog; };
struct PoolSurface { void* unused[3]; int counter; };
struct Glow { App* app; Board* board; Rect place; bool visible; int unused[2]; int column, row; };  // the square where the held plant would stand
struct Board { union { char all[0x57D8];
    AT(0x20, void*, widgets);           // the window system's list it stands in
    AT(0x40, int, drawnX);
    AT(0x44, int, drawnY);
    AT(0xA4, App*, app);
    AT(0xA8, Pool<Zombie>, zombies);
    AT(0xC4, Pool<Plant>, plants);
    AT(0xE0, Pool<Projectile>, projectiles);
    AT(0xFC, Pool<Coin>, coins);
    AT(0x118, Pool<Mower>, mowers);
    AT(0x134, Pool<GridItem>, gridItems);
    AT(0x150, Hand*, hand);
    AT(0x154, struct Glow*, glow);        // the square under a held packet
    AT(0x158, Message*, message);
    AT(0x15C, Bank*, bank);
    AT(0x160, Button*, menuButton);
    AT(0x164, Button*, startButton);  // last stand
    AT(0x168, bool, startButtonPressed);
    AT(0x16C, ToolTip*, toolTip);
    AT(0x170, void*, testFont);
    AT(0x174, Intro*, intro);
    AT(0x17C, bool, paused);
    AT_LIST(0x180, SquareKind, squares, [9][6]);  // kind of each square, by column
    AT(0x178, Challenge*, challenge);
    AT_LIST(0x258, int, graveLook, [9][6]);
    AT_LIST(0x330, Shift, squareShift, [9][6]);  // graves and craters do not stand quite in line
    AT_LIST(0x4E0, int, fog, [9][7]);     // how thick, by column
    AT(0x5DC, bool, gravesRise);
    AT(0x5E8, float, fogShift);
    AT(0x5EC, int, fogBlownFor);
    AT_LIST(0x5F0, RowKind, rowKinds, [6]);
    AT_LIST(0x608, int, rowLast, [6]);     // wave of the last enemy, by row
    AT(0x620, int, spareMowers);
    AT_LIST(0x624, int, iceFrom, [6]);        // how far the ice reaches, by row
    AT_LIST(0x63C, int, iceTime, [6]);
    AT_LIST(0x654, std::uint32_t, iceParticles, [6]);
    AT_LIST(0x66C, RowPick, rowPicks, [6]);
    AT_LIST(0x6CC, ZombieKind, plan, [100][50]);
    AT_LIST(0x54EC, bool, allowed, [34]);
    AT(0x5550, int, sunIn);
    AT(0x5554, int, sunsFallen);
    AT(0x5558, int, shakeTime);
    AT(0x555C, int, shakeX);
    AT(0x5560, int, shakeY);
    AT(0x5564, Scene, scene);
    AT(0x5568, int, level);
    AT(0x556C, int, unused556c);
    AT(0x5570, int, pointerX);          // as of the last update
    AT(0x5574, int, pointerY);
    AT(0x5578, int, sun);
    AT(0x557C, int, waves);
    AT(0x5580, int, counter);      // updates of this level
    AT(0x5584, int, animationCounter);  // not stopped by the pause between rounds
    AT(0x5588, int, drawCount);
    AT(0x558C, int, hiddenIn);     // the graves, the pool or the air send theirs
    AT(0x5590, int, sunBlinks);
    AT(0x5594, int, wavesStarted);
    AT(0x5598, int, wavesInRound);
    AT(0x559C, Lesson, lesson);  // step of the lessons
    AT(0x55A0, std::uint32_t, lessonArrow);
    AT(0x55A4, int, lessonTime);
    AT(0x55A8, int, waveStartedAt);
    AT(0x55AC, int, hurryBelow);   // the next wave comes early when this wave has less health left
    AT(0x55B0, int, waveHealth);
    AT(0x55B4, int, nextWaveIn);   // the same place
    AT(0x55B8, int, waveWait);
    AT(0x55BC, int, bigWaveIn);
    AT_LIST(0x55C0, bool, adviceShown, [68]);
    AT(0x5604, int, advice);  // number of the message shown, -1 for none
    AT(0x5609, bool, shovelShown);
    AT(0x560C, int, moneyShown);
    AT(0x5610, int, testView);      // 0 none, 1 waves, 2 music, 3 memory, 4 frames
    AT(0x5614, bool, finished);
    AT(0x5618, int, fadeOut);
    AT(0x561C, int, nextRoundIn);
    AT(0x5620, int, mowerPaysIn);
    AT(0x5624, bool, won);
    AT(0x5628, int, meter);
    AT(0x562C, int, flagRises);
    AT(0x5630, int, poolFrozen);
    AT(0x5634, int, seed);
    AT(0x5638, std::uint32_t, poolSparkle);
    AT_LIST(0x563C, std::uint32_t, flames, [6][12]);
    AT(0x575C, int, flamesLeft);
    AT(0x5760, int, frozenFor);
    AT(0x5764, bool, moneyDropped);
    AT(0x5768, int, lastWaveSign);
    AT(0x576C, int, cannonAimTime);
    AT(0x5770, int, cannonAimX);
    AT(0x5774, int, cannonAimY);
    AT(0x5778, bool, yetiSeen);
    AT(0x5779, bool, moustaches);  // a typed word
    AT(0x577A, bool, trickedOut);  // a typed word
    AT(0x577B, bool, sunglasses);
    AT(0x577C, bool, sweets);
    AT(0x577D, bool, dance);       // a typed word
    AT(0x577E, bool, flowers);     // a typed word
    AT(0x577F, bool, otherGroans);  // a typed word
    AT(0x5780, int, levelBefore);
    AT(0x5784, bool, peasPlanted);     // for achievements
    AT(0x5785, bool, lobbersPlanted);
    AT(0x5788, int, coinsInARow);
    AT(0x578C, int, cobKills);     // giants felled by cobs
    AT(0x5790, bool, onlyMushrooms);
    AT(0x5791, bool, mushroomPlanted);
    AT(0x5794, int, mowersUsed);
    AT(0x57A0, int, mostSunPlants);
    AT(0x57A4, int, drawStarted);   // for the frame rate: the clock at the first picture
    AT(0x57A8, int, drawMeasured);  // and at the last measurement, 57AC: the pictures till then
    AT(0x57AC, int, drawnTillThen);
    AT(0x57B0, float, slowestRate);
    AT(0x57BC, int, gravesCleared);
    AT(0x57C0, int, plantsCrushed);
    AT(0x57C4, int, plantsDug);         // with the shovel
    AT(0x57C8, int, coinsCollected);
    AT(0x57CC, int, diamondsEarned);
    AT(0x57D0, int, gardenPlantsFound);
    AT(0x57D4, int, chocolateFound);
}; };
static_assert(In32Bits(sizeof(Zombie) == 0x168 && sizeof(Plant) == 0x14C && sizeof(Projectile) == 0x94 && sizeof(Coin) == 0xD8 && sizeof(Mower) == 0x48 && sizeof(GridItem) == 0xEC && sizeof(Board) == 0x57D8));
static_assert(In32Bits(sizeof(Packet) == 0x50 && sizeof(Bank) == 0x350 && sizeof(Hand) == 0x4C && sizeof(Particles) == 0x2C && sizeof(Attachment) == 0x30C));
}  // namespace pvzre
