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
struct AnimationTrack {
    int mixLeft;                              // 0x0: updates in which the part before still shows
    int mixLength;                            // 0x4
    AnimationFrame before;                    // 0x8
    float shake;                              // 0x34: within this many pixels each update
    float shakenX;                            // 0x38
    float shakenY;                            // 0x3c
    std::uint32_t attached;                   // 0x40
    void* picture;                            // 0x44: instead of its own
    int group;                                // 0x48: 0 drawn, -1 hidden
    int colour[4];                            // 0x4c
    bool drawnAsWater;                        // 0x5c
    bool vanishes;                            // 0x5d: when its next frame is not shown
    bool ownColour;                           // 0x5e
    bool plain;                               // 0x5f: no added colour
};
static_assert(In32Bits(sizeof(AnimationTrack) == 0x60));
struct AnimationData { void* tracks; int trackCount; float rate; void* atlas; };
struct Animation {
    int kind;                                 // 0x0
    float at;                                 // 0x4: place in the part, 0 to 1
    float rate;                               // 0x8
    AnimationData* data;                      // 0xc
    int loop;                                 // 0x10
    bool gone;                                // 0x14
    int firstFrame;                           // 0x18
    int frameCount;                           // 0x1c
    union {
        int childOrder;                       // 0x20: which of its parts what hangs on it follows
        int baseFrame;                        // 0x20: -1 the first, -2 none (re/animation.md)
    };
    union {
        float matrix[9];                      // 0x24
        struct {
            float scaleX;                     // 0x24
            char unknown28[0x4];
            float moveX;                      // 0x2c
            char unknown30[0x4];
            float scaleY;                     // 0x34
            float moveY;                      // 0x38
        };
    };
    int tint[4];                              // 0x48
    AnimationTrack* tracks;                   // 0x58
    int loops;                                // 0x5c
    void* pool;                               // 0x60: the animations it lies among
    bool hanging;                             // 0x64: on something that updates and draws it
    int drawOrder;                            // 0x68
    int added[4];                             // 0x6c
    bool hasAdded;                            // 0x7c
    int overlay[4];                           // 0x80
    bool hasOverlay;                          // 0x90
    float lastTime;                           // 0x94
    std::uint32_t colour;                     // 0x98
    std::uint32_t id;                         // 0x9c
};
static_assert(In32Bits(sizeof(Animation) == 0xa0));
struct ParticlePools;
struct Particle; struct Particles;
struct BlockPool { void* free; void* blocks; int perBlock, used, size; };  // pieces of one size, for lists
struct EffectLink { std::uint32_t id; EffectLink* next; EffectLink* before; };
struct EffectList { EffectLink* first; EffectLink* last; int count; BlockPool* store; };
struct Emitter {
    const void* kind;                         // 0x0: EmitterKind (game/particle_shared.h)
    Particles* system;                        // 0x4
    EffectList particles;                     // 0x8: newest first
    float spawnRest;                          // 0x18: part of a particle that is still due
    float x;                                  // 0x1c
    float y;                                  // 0x20
    int launched;                             // 0x24
    int age;                                  // 0x28
    int duration;                             // 0x2c
    float time;                               // 0x30: part of its duration, 0 to 1
    float timeBefore;                         // 0x34
    bool gone;                                // 0x38
    int colour[4];                            // 0x3c
    bool extraLight;                          // 0x4c: drawn a second time, added
    float scale;                              // 0x50
    void* picture;                            // 0x54: instead of its kind's
    std::uint32_t fadesTo;                    // 0x58
    int fadeLeft;                             // 0x5c
    int fixedFrame;                           // 0x60: -1: none
    union {
        // where between lowest and highest each value lies, drawn once
        float chances[10];                    // 0x64
        struct {
            float rateChance;                 // 0x64
            float leastAliveChance;           // 0x68
            float mostAliveChance;            // 0x6c
            float mostLaunchedChance;         // 0x70
            float pathChance;                 // 0x74
            float colourChance[4];            // 0x78
            float brightnessChance;           // 0x88
        };
    };
    float fieldChance[4][2];                  // 0x8c
    std::uint32_t id;                         // 0xac
};
static_assert(In32Bits(sizeof(Emitter) == 0xb0));
struct Particles {
    int kind;                                 // 0x0
    void* data;                               // 0x4
    ParticlePools* pools;                     // 0x8
    union {
        struct {
            EffectLink* firstEmitter;         // 0xc
            char unknown10[0x4];
            int emitterCount;                 // 0x14
        };
        EffectList emitters;                  // 0xc
    };
    bool gone;                                // 0x1c
    bool hanging;                             // 0x1d
    int drawOrder;                            // 0x20
    bool hidden;                              // 0x24
    std::uint32_t id;                         // 0x28
};
struct Attachment {
    AttachedPart parts[16];                   // 0x0
    int count;                                // 0x300
    bool gone;                                // 0x304
    std::uint32_t id;                         // 0x308
};
struct ParticlePools { Pool<Particles> systems; Pool<Emitter> emitters; Pool<Particle> particles; BlockPool particleLinks, emitterLinks; };
struct Effects { ParticlePools* particles; void* trails; Pool<Animation>* animations; Pool<Attachment>* attachments; };

struct PottedPlant {
    PlantKind type;                           // 0x0
    int garden;                               // 0x4: 2: the wheelbarrow
    int column;                               // 0x8
    int row;                                  // 0xc
    int facing;                               // 0x10
    std::int64_t wateredAt;                   // 0x18
    int colours;                              // 0x20
    int age;                                  // 0x24
    int waterings;                            // 0x28
    int wateringsWanted;                      // 0x2c
    int wish;                                 // 0x30
    std::int64_t wishMetAt;                   // 0x38
    std::int64_t grownAt;                     // 0x40
    std::int64_t chocolateAt;                 // 0x48
    char unknown50[0x8];
};
static_assert(In32Bits(sizeof(PottedPlant) == 0x58));
struct Keys {
    char unknown0[0x104];
    bool pointerInside;                       // 0x104
    int pointerX;                             // 0x108
    int pointerY;                             // 0x10c
    char unknown110[0x1c];
    bool control;                             // 0x12c
};
static_assert(In32Bits(sizeof(Keys) == 0x130));
struct Player {
    char unknown0[0x1c];
    int lastUse;                              // 0x1c: higher is later
    int number;                               // 0x20
    bool achievements[20];                    // 0x24
    char unknown38[0x1];
    bool achievementsNew[21];                 // 0x39: not yet shown on their page
    int level;                                // 0x50
    int money;                                // 0x54: in tens
    union {
        int finished;                         // 0x58: adventures
        int best[100];                        // 0x58: the same place: by mode, 0 the adventures
    };
    char unknown1E8[0x4];
    union {
        int bought[30];                       // 0x1ec: by the shop's numbers (re/shop.md); 20 the snail: when it was last woken
        struct {
            char unknown1EC[0x58];
            int waterMowers;                  // 0x244
            int roofMowers;                   // 0x248
            char unknown24C[0x8];
            int chocolate;                    // 0x254: 1,000 more than there are
            char unknown258[0x4];
            int treeFood;                     // 0x25c
        };
    };
    char unknown264[0xd0];
    int rakeSwitch;                           // 0x334
    int snailKnown;                           // 0x338: woken once
    int slotRefusals;                         // 0x33c: of the neighbour's offers
    int snailFedAt;                           // 0x340
    int snailX;                               // 0x344
    int snailY;                               // 0x348
    int unlockedGames;                        // 0x34c
    int unlockedPuzzles;                      // 0x350
    int newGame;                              // 0x354: something was unlocked: shown at the next list of games
    int newVases;                             // 0x358
    int newZombiePuzzles;                     // 0x35c
    int newSurvival;                          // 0x360
    int unlockedSurvival;                     // 0x364
    int finishedOnce;                         // 0x368: just now for the first time
    int storeOpensOnce;                       // 0x36c: after level 34 was won for the first time
    bool snailGiven;                          // 0x370
    int storeKnown;                           // 0x374: Dave has shown his shop
    char unknown378[0x4];
    int potCount;                             // 0x37c
    bool facesNoticeRead;                     // 0x380
    bool unused381;                           // 0x381
    PottedPlant pots[200];                    // 0x388
    int madeFaces;                            // 0x4848: with faces of the player's own making
    int madeFace[100][18];                    // 0x484c
    bool gamesWon[20];                        // 0x646c: the small games, for an achievement
    bool achievementsTaken;                   // 0x6480: from the service, once
    char unknown6481[0x7f];
};
static_assert(In32Bits(sizeof(Player) == 0x6500));
struct PlayerList;
struct App {
    char unknown0[0xc0];
    int width;                                // 0xc0: of the window
    int height;                               // 0xc4
    char unknownC8[0x8];
    double soundVolume;                       // 0xd0
    double masterVolume;                      // 0xd8
    char unknownE0[0x240];
    Keys* keys;                               // 0x320
    char unknown324[0x34];
    struct DialogNode* dialogs;               // 0x358: the head of a ring
    int dialogCount;                          // 0x35c
    char unknown360[0x5];
    bool ended;                               // 0x365
    bool endAsked;                            // 0x366
    bool windowed;                            // 0x367
    char unknown368[0xc];
    void* window;                             // 0x374
    char unknown378[0x30];
    void* musicOutput;                        // 0x3a8
    char unknown3AC[0x138];
    int updates;                              // 0x4e4
    char unknown4E8[0x2c];
    union {
        void* soundOutput;                    // 0x514
        void* soundManager;                   // 0x514
    };
    char unknown518[0x26];
    bool focus;                               // 0x53e
    char unknown53F[0x2e];
    bool noLoop;                              // 0x56d
    char unknown56E[0xe];
    int loadedSoFar;                          // 0x57c: what the bar of the title counts
    char unknown580[0x1b4];
    void* resources;                          // 0x734: loads groups of pictures
    char unknown738[0x130];
    Board* board;                             // 0x868
    void* title;                              // 0x86c: the screens, null when not there
    void* mainMenu;                           // 0x870
    SeedChooser* seedChooser;                 // 0x874
    void* awardScreen;                        // 0x878
    void* credits;                            // 0x87c
    void* challengeScreen;                    // 0x880
    SoundVoices* sounds;                      // 0x884
    char unknown888[0x8d];
    bool developer;                           // 0x915: nothing sets it
    Mode mode;                                // 0x918
    AppState state;                           // 0x91c
    char unknown920[0x1];
    bool fromSavedLevel;                      // 0x921
    char unknown922[0x12];
    bool freePlanting;                        // 0x934
    struct PoolSurface* poolSurface;          // 0x938
    Garden* garden;                           // 0x93c
    Effects* effects;                         // 0x940
    void* smallPictures;                      // 0x944: plants, enemies and mowers drawn once and kept
    PlayerList* players;                      // 0x948
    Player* player;                           // 0x94c
    int* mowersLeft;                          // 0x950
    bool closing;                             // 0x954
    int counter;                              // 0x958: updates since the start
    Music* music;                             // 0x95c
    std::uint32_t neighbourAnimation;         // 0x960
    int neighbour;                            // 0x964: state of the neighbour, 0: not there
    char unknown968[0x8];
    int neighbourLine;                        // 0x970: -1: he says nothing
    char unknown974[0x34];
    int levelEnded;                           // 0x9a8
    bool yetiMet;                             // 0x9ac
    TypedWord* typedWords[10];                // 0x9b0
    bool moustaches;                          // 0x9d8: the typed words, kept from level to level
    bool trickedOut;                          // 0x9d9
    bool sunglasses;                          // 0x9da
    bool sweets;                              // 0x9db
    bool dance;                               // 0x9dc
    bool flowers;                             // 0x9dd
    bool otherGroans;                         // 0x9de: a typed word
    char unknown9DF[0x6];
    bool mute;                                // 0x9e5
    char unknown9E6[0x2];
    bool keepsAchievements;                   // 0x9e8: with the service
    char unknown9E9[0x2f];
};
static_assert(In32Bits(sizeof(App) == 0xa18));
struct TypedWord { Text word, typed; };  // a word that does something, and the letters typed last
struct Garden { App* app; Board* board; int shown; };  // which garden: PottedPlant::garden
struct Challenge {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    bool dragging;                            // 0x8: match three
    int dragX;                                // 0xc
    int dragY;                                // 0x10
    bool holes[9][6];                         // 0x14
    bool upgrades[3];                         // 0x4a
    int chain;                                // 0x50
    int state;                                // 0x54
    int stateTime;                            // 0x58
    int beltTime;                             // 0x5c
    int points;                               // 0x60
    bool redLine;                             // 0x64
    PlantKind lastPacket;                     // 0x68
    int rounds;                               // 0x6c
    int pulls;                                // 0x70
    std::uint32_t animation;                  // 0x74: slot machine, hammer on a vase
    std::uint32_t clouds[6];                  // 0x78: round the tree, and when each goes on
    int cloudWait[6];                         // 0x90
    int column;                               // 0xa8: square under the pointer, of the vase, of the hint
    int row;                                  // 0xac
    int vases;                                // 0xb0
    int untilDrops;                           // 0xb4: rain
    int line;                                 // 0xb8: what the tree says
    char unknownBC[0x44];
};
static_assert(In32Bits(sizeof(Challenge) == 0x100));

struct Zombie {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c
    int drawOrder;                            // 0x20
    ZombieKind type;                          // 0x24
    ZombieState state;                        // 0x28
    float x;                                  // 0x2c: exact place
    float y;                                  // 0x30
    float speed;                              // 0x34
    int frameTime;                            // 0x38: time in the bite or walk frames
    int soundTime;                            // 0x3c: to the next groan
    int frameLength;                          // 0x40
    int frameCount;                           // 0x44
    int frame;                                // 0x48
    int lastFrame;                            // 0x4c
    bool otherFace;                           // 0x50: one in five: another groan, tongue
    bool eating;                              // 0x51
    int flash;                                // 0x54
    int shieldFlash;                          // 0x58
    int shieldShake;                          // 0x5c
    int age;                                  // 0x60
    HeightKind heightKind;                    // 0x64
    int stateTime;                            // 0x68
    int wave;                                 // 0x6c: -2 and -3: shown in the street, not in play
    bool lootDropped;                         // 0x70
    int fade;                                 // 0x74
    bool broken;                              // 0x78: a vehicle with a flat tyre
    int ladderColumn;                         // 0x7c
    int targetColumn;                         // 0x80
    float height;                             // 0x84
    bool bouncedOff;                          // 0x88: by an umbrella
    Rect boxes[2];                            // 0x8c: its body; where it bites
    int slowed;                               // 0xac
    int held;                                 // 0xb0
    int frozen;                               // 0xb4
    bool turned;                              // 0xb8: fights on the player's side
    bool blownAway;                           // 0xb9
    bool hasHead;                             // 0xba
    bool hasArm;                              // 0xbb
    bool facesRight;                          // 0xbc
    bool inWater;                             // 0xbd
    bool raised;                              // 0xbe
    bool garlic;                              // 0xbf
    int garlicTime;                           // 0xc0
    HeadItem headItem;                        // 0xc4
    int health;                               // 0xc8
    int fullHealth;                           // 0xcc
    int headItemHealth;                       // 0xd0
    int headItemFull;                         // 0xd4
    ShieldKind shield;                        // 0xd8
    int shieldHealth;                         // 0xdc
    int shieldFull;                           // 0xe0
    int balloonHealth;                        // 0xe4
    int balloonFull;                          // 0xe8
    bool gone;                                // 0xec
    std::uint32_t leader;                     // 0xf0
    std::uint32_t followers[4];               // 0xf4
    bool loopSound;                           // 0x104
    char unknown105[0xb];
    std::uint32_t attached;                   // 0x110: what hangs on it
    int count;                                // 0x114: loads of the catapult; time to the next dancers, sun, blow of the boss
    std::uint32_t animation;                  // 0x118
    float size;                               // 0x11c
    float angle;                              // 0x120
    float rate;                               // 0x124: of its animation, frames per second
    std::uint32_t targetPlant;                // 0x128
    int stage;                                // 0x12c: of the boss
    int targetRow;                            // 0x130: of the boss: where it stamps, spawns or throws
    int bungeesIn;                            // 0x134: the boss: time to its next bungees or van
    int stampIn;                              // 0x138
    int headDownIn;                           // 0x13c
    std::uint32_t ballAnimation;              // 0x140: the boss's
    std::uint32_t extraAnimation;             // 0x144: head of a plant, flag ...
    std::uint32_t secondAnimation;            // 0x148
    int ballRow;                              // 0x14c: the boss
    bool ballIsFire;                          // 0x150: the boss's; else ice
    std::uint32_t mownAnimation;              // 0x154
    int lastPortal;                           // 0x158
    bool madeByPlayer;                        // 0x15c: has a face of the player's own making
    int madeFace;                             // 0x160: which of the player's
    std::uint32_t id;                         // 0x164
};
struct HeldMetal { float x, y; float toX, toY; int kind; };  // what a magnet has pulled off
struct Plant {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c
    int drawOrder;                            // 0x20
    PlantKind type;                           // 0x24
    int column;                               // 0x28
    int frameTime;                            // 0x2c: time in the old kind of picture frames
    int frame;                                // 0x30
    int frameLength;                          // 0x34
    int frameCount;                           // 0x38
    PlantState state;                         // 0x3c
    int health;                               // 0x40
    int fullHealth;                           // 0x44
    int shoots;                               // 0x48: 1: has the timer between actions
    int removeTime;                           // 0x4c: until a flat or used up one goes
    int effectTime;                           // 0x50: to its special effect
    int stateTime;                            // 0x54
    int actionTime;                           // 0x58: to the next action
    int interval;                             // 0x5c: between actions
    Rect boxes[2];                            // 0x60
    int targetX;                              // 0x80
    int targetY;                              // 0x84
    int startRow;                             // 0x88
    std::uint32_t particles;                  // 0x8c
    int shotTime;                             // 0x90: until the shot leaves
    std::uint32_t animations[4];              // 0x94: body and up to three heads
    std::uint32_t blinkAnimation;             // 0xa4
    std::uint32_t lightAnimation;             // 0xa8
    std::uint32_t sleepAnimation;             // 0xac
    int blinkTime;                            // 0xb0: to the next blink
    int bittenTime;                           // 0xb4
    int glow;                                 // 0xb8
    int flash;                                // 0xbc
    float shakeX;                             // 0xc0
    float shakeY;                             // 0xc4
    HeldMetal metal[5];                       // 0xc8
    std::uint32_t target;                     // 0x12c: zombie it looks at or holds
    int wakeTime;                             // 0x130
    int carried;                              // 0x134
    PlantKind copied;                         // 0x138
    int pot;                                  // 0x13c: in the garden: which of the player's, or -1
    bool framesForward;                       // 0x140
    bool gone;                                // 0x141
    bool flat;                                // 0x142
    bool asleep;                              // 0x143
    union {
        bool onBoard;                         // 0x144: the same: stands on the board
        bool asleepFlag;                      // 0x144: read by Plant_StandsStill
    };
    bool highlighted;                         // 0x145
    std::uint32_t id;                         // 0x148
};
struct Projectile {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c
    int drawOrder;                            // 0x20
    int frame;                                // 0x24
    int frames;                               // 0x28: pictures of its row
    int frameTime;                            // 0x2c
    float x;                                  // 0x30
    float y;                                  // 0x34
    float height;                             // 0x38: up is negative
    float speedX;                             // 0x3c
    float speedY;                             // 0x40
    float speedHeight;                        // 0x44
    float gravity;                            // 0x48
    float shadowY;                            // 0x4c
    bool gone;                                // 0x50
    int frameLength;                          // 0x54: 0: only one picture
    int way;                                  // 0x58: how it moves
    ShotKind type;                            // 0x5c
    int age;                                  // 0x60
    int waiting;                              // 0x64: nothing asks for it
    float angle;                              // 0x68
    float turning;                            // 0x6c
    bool startedHigh;                         // 0x70
    int targets;                              // 0x74: what it may hit, bits as Plant_TargetFlags
    int lastTorch;                            // 0x78: column of the torch it passed
    std::uint32_t attached;                   // 0x7c
    float targetX;                            // 0x80
    int targetRow;                            // 0x84
    std::uint32_t followed;                   // 0x88
    union {
        int spare;                            // 0x8c
        int lastPortal;                       // 0x8c: the same: column of the gate it came out of, -1 before
    };
    std::uint32_t id;                         // 0x90
};
struct Coin {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c
    int drawOrder;                            // 0x20
    float x;                                  // 0x24
    float y;                                  // 0x28
    float speedX;                             // 0x2c
    float speedY;                             // 0x30
    float scale;                              // 0x34
    bool gone;                                // 0x38
    int fading;                               // 0x3c
    float fromX;                              // 0x40: where it was picked up
    float fromY;                              // 0x44
    int rest;                                 // 0x48: y where it comes to lie
    int age;                                  // 0x4c
    bool collected;                           // 0x50
    int lying;                                // 0x54
    CoinKind type;                            // 0x58
    int way;                                  // 0x5c
    std::uint32_t attachment;                 // 0x60
    float distance;                           // 0x64: to its counter
    PlantKind plant;                          // 0x68: in a packet
    PlantKind copied;                         // 0x6c
    PottedPlant potted;                       // 0x70
    bool getsMarker;                          // 0xc8
    bool marked;                              // 0xc9
    bool landed;                              // 0xca
    int timesDropped;                         // 0xcc: a packet put back
    std::uint32_t id;                         // 0xd0
};
struct Mower {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    float x;                                  // 0x8
    float y;                                  // 0xc
    int order;                                // 0x10: for drawing
    int row;                                  // 0x14
    int drawOrder;                            // 0x18
    std::uint32_t animation;                  // 0x1c
    int slowTime;                             // 0x20: it goes slower after a hit
    int comingTime;                           // 0x24
    int flatTime;                             // 0x28
    int state;                                // 0x2c
    bool gone;                                // 0x30
    bool visible;                             // 0x31
    int kind;                                 // 0x34
    float height;                             // 0x38
    int poolState;                            // 0x3c: 0 on land, 1 going under, 2 under water, 3 coming up
    int lastPortal;                           // 0x40
    std::uint32_t id;                         // 0x44
};
struct TrailPoint { float x, y, at; };
struct GridItem {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    ItemKind type;                            // 0x8
    int look;                                 // 0xc
    int column;                               // 0x10
    int row;                                  // 0x14
    int count;                                // 0x18
    int drawOrder;                            // 0x1c
    bool gone;                                // 0x20
    float x;                                  // 0x24
    float y;                                  // 0x28
    float goalX;                              // 0x2c: where the garden's snail goes
    float goalY;                              // 0x30
    std::uint32_t animation;                  // 0x34
    std::uint32_t particles;                  // 0x38
    ZombieKind zombieInside;                  // 0x3c
    PlantKind plantInside;                    // 0x40
    int inside;                               // 0x44
    bool lit;                                 // 0x48
    int light;                                // 0x4c
    int sunInside;                            // 0x50
    TrailPoint trail[12];                     // 0x54: the snail's
    int trailLength;                          // 0xe4
    std::uint32_t id;                         // 0xe8
};

// The hand (re/playing.md), the message over the lawn (re/text.md), the opening (re/intro.md) and the bank of packets (re/records.md).
struct Hand {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    int x;                                    // 0x8
    int y;                                    // 0xc
    char unknown10[0x8];
    bool visible;                             // 0x18
    char unknown19[0xb];
    int slot;                                 // 0x24
    PlantKind type;                           // 0x28
    PlantKind copied;                         // 0x2c
    Holds holds;                              // 0x30
    std::uint32_t coin;                       // 0x34
    std::uint32_t gardenPlant;                // 0x38
    std::uint32_t unusedId;                   // 0x3c
    std::uint32_t cannon;                     // 0x40
    char unknown44[0x4];
    union {
        std::uint32_t hammer;                 // 0x48: its animation
        std::uint32_t animation;              // 0x48
    };
};
struct Message {
    App* app;                                 // 0x0
    char words[128];                          // 0x4
    int duration;                             // 0x84
    int timeLeft;                             // 0x88
    int style;                                // 0x8c
    std::uint32_t letters[128];               // 0x90: animations, one per letter
    int flyingLetters;                        // 0x290: -1: a plain one
    int letterTime;                           // 0x294
    char nextWords[128];                      // 0x298: shown when this one is over
    int nextStyle;                            // 0x318
    char unknown31C[0x60];
};
static_assert(In32Bits(sizeof(Message) == 0x37c));
struct Intro {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    int time;                                 // 0x8
    union {
        int lasting[7];                       // 0xc: what each part takes that not every level has
        struct {
            char unknownC[0x14];
            int extraTime;                    // 0x20: one of them: the neighbour talks before
        };
    };
    int talk;                                 // 0x28: his line, -1 none
    bool choosing;                            // 0x2c
    std::uint32_t lostAnimation;              // 0x30
    bool loaded;                              // 0x34
    bool streetFilled;                        // 0x35
    bool thingsPlaced;                        // 0x36
    int number38;                             // 0x38
    int advertLine;                           // 0x3c
    bool done;                                // 0x40
    union {
        int unusedNumber;                     // 0x44
        void* upsell;                         // 0x44: the same place: something of its own that ends with the objects
    };
    bool stopped;                             // 0x48
};
static_assert(In32Bits(sizeof(Intro) == 0x4c));
struct Packet {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c: these two mean nothing here
    int drawOrder;                            // 0x20
    int waited;                               // 0x24
    int wait;                                 // 0x28
    int slot;                                 // 0x2c
    int beltWay;                              // 0x30: still to go on the belt
    PlantKind type;                           // 0x34
    PlantKind copied;                         // 0x38
    int turning;                              // 0x3c: slot machine: time left
    PlantKind next;                           // 0x40
    float turned;                             // 0x44: how far the next plant has come in
    bool ready;                               // 0x48
    bool waiting;                             // 0x49
    int used;                                 // 0x4c
};
struct Button {
    char unknown0[0x10];
    int x;                                    // 0x10
    int y;                                    // 0x14
    char unknown18[0x8];
    bool pointed;                             // 0x20: the pointer is on it
    bool pressed;                             // 0x21
    bool disabled;                            // 0x22
    Colour textColour;                        // 0x24
    char unknown34[0xd1];
    bool hidden;                              // 0x105
    char unknown106[0x1a];
};
static_assert(In32Bits(sizeof(Button) == 0x120));
struct Bank {
    App* app;                                 // 0x0
    Board* board;                             // 0x4
    Rect place;                               // 0x8
    bool visible;                             // 0x18
    int row;                                  // 0x1c: these two mean nothing here
    int drawOrder;                            // 0x20
    int count;                                // 0x24
    Packet packets[10];                       // 0x28
    int brightness;                           // 0x348
    int beltTime;                             // 0x34c
};

struct Music {
    App* app;                                 // 0x0
    void* output;                             // 0x4: the part that plays: play, stop, pause, volumes
    int tune;                                 // 0x8
    int copies[3];                            // 0xc: files that play, -1 for none: main, drums, cymbals
    int wish;                                 // 0x18: 1 louder, 2 quieter, -1 as the zombies are
    int tempo;                                // 0x1c
    int speed;                                // 0x20
    int burst;                                // 0x24: state of the louder part
    int burstTime;                            // 0x28
    int drums;                                // 0x2c: their state
    int order;                                // 0x30: where the score was when that changed: position, and row in the upper half
    int drumTime;                             // 0x34
    int pausedAt;                             // 0x38: where it goes on
    int pausedAtDrums;                        // 0x3c
    bool paused;                              // 0x40
    bool off;                                 // 0x41: a file is missing
    int fadeLeft;                             // 0x44
    int fadeLength;                           // 0x48
};
static_assert(In32Bits(sizeof(Music) == 0x4c));
// The sounds: 104 kinds with eight places each (re/music.md).
struct SoundPlace { void* playing; int uses; bool halted; int startedAt; int haltedAt; };
struct SoundVoices { SoundPlace places[8]; int lastSample; };
static_assert(In32Bits(sizeof(SoundVoices) == 0xA4));
struct ToolTip {
    char unknown0[0x54];
    int x;                                    // 0x54
    int y;                                    // 0x58
    int width;                                // 0x5c
    int height;                               // 0x60
    union {
        bool centred;                         // 0x64
        bool shown;                           // 0x64: read by ToolTip_Draw: the names of these two seem to be exchanged
    };
    union {
        bool visible;                         // 0x65
        bool centredOnX;                      // 0x65
    };
    int least;                                // 0x68: it stays between these two
    int most;                                 // 0x6c
    char unknown70[0x4];
    int blinks;                               // 0x74
};
static_assert(In32Bits(sizeof(ToolTip) == 0x78));
// The shop (re/shop.md). Its buttons are widgets of the window system, not the game's own Button.
struct StoreScreen {
    char unknown0[0x160];
    int answer;                               // 0x160
    char unknown164[0x8];
    App* app;                                 // 0x16c
    void* back;                               // 0x170: the buttons
    void* pageBefore;                         // 0x174
    void* pageAfter;                          // 0x178
    void* overlay;                            // 0x17c
    int time;                                 // 0x180
    char unknown184[0x1c];
    int lineTime;                             // 0x1a0
    bool lineWaits;                           // 0x1a4: until a click
    int idleTime;                             // 0x1a8: until he says something by himself
    int idleLine;                             // 0x1ac
    int page;                                 // 0x1b0: opened with 2 from the garden, with 3 from the tree
    int pointed;                              // 0x1b4: the thing under the pointer, -1 none
    int shaking;                              // 0x1b8: the lid of the car opens or closes
    bool open;                                // 0x1bc
    int shakeX;                               // 0x1c0
    int shakeY;                               // 0x1c4
    int firstLine;                            // 0x1c8
    bool everything;                          // 0x1cc: offers all there is
    bool halted;                              // 0x1cd
    PottedPlant marigold;                     // 0x1d0: the next one it sells
    Pool<Coin> coins;                         // 0x228
    bool loaded;                              // 0x244
    bool toTree;                              // 0x245: the tree was bought, or is to be seen
    bool leaves;                              // 0x246: to the main menu
    bool leavesAfter;                         // 0x247
    bool goesOn;                              // 0x248: to the next line by itself
};
static_assert(In32Bits(sizeof(StoreScreen) == 0x250));
struct RowPick { int row; float weight, since, sinceBefore; };  // one row, for the smoothed draw
struct Weighted { std::uintptr_t value; int weight; };     // something to choose, and how likely it is
struct WeightedSquare { int column, row, weight; };  // the same for a square of the lawn
struct DialogNode { DialogNode* next; DialogNode* before; void* dialog; };
struct PoolSurface { void* unused[3]; int counter; };
struct Glow { App* app; Board* board; Rect place; bool visible; int unused[2]; int column, row; };  // the square where the held plant would stand
struct Board {
    char unknown0[0x20];
    void* widgets;                            // 0x20: the window system's list it stands in
    char unknown24[0x1c];
    int drawnX;                               // 0x40
    int drawnY;                               // 0x44
    char unknown48[0x5c];
    App* app;                                 // 0xa4
    Pool<Zombie> zombies;                     // 0xa8
    Pool<Plant> plants;                       // 0xc4
    Pool<Projectile> projectiles;             // 0xe0
    Pool<Coin> coins;                         // 0xfc
    Pool<Mower> mowers;                       // 0x118
    Pool<GridItem> gridItems;                 // 0x134
    Hand* hand;                               // 0x150
    struct Glow* glow;                        // 0x154: the square under a held packet
    Message* message;                         // 0x158
    Bank* bank;                               // 0x15c
    Button* menuButton;                       // 0x160
    Button* startButton;                      // 0x164: last stand
    bool startButtonPressed;                  // 0x168
    ToolTip* toolTip;                         // 0x16c
    void* testFont;                           // 0x170
    Intro* intro;                             // 0x174
    Challenge* challenge;                     // 0x178
    bool paused;                              // 0x17c
    SquareKind squares[9][6];                 // 0x180: kind of each square, by column
    int graveLook[9][6];                      // 0x258
    Shift squareShift[9][6];                  // 0x330: graves and craters do not stand quite in line
    int fog[9][7];                            // 0x4e0: how thick, by column
    bool gravesRise;                          // 0x5dc
    char unknown5DD[0xb];
    float fogShift;                           // 0x5e8
    int fogBlownFor;                          // 0x5ec
    RowKind rowKinds[6];                      // 0x5f0
    int rowLast[6];                           // 0x608: wave of the last enemy, by row
    int spareMowers;                          // 0x620
    int iceFrom[6];                           // 0x624: how far the ice reaches, by row
    int iceTime[6];                           // 0x63c
    std::uint32_t iceParticles[6];            // 0x654
    RowPick rowPicks[6];                      // 0x66c
    ZombieKind plan[100][50];                 // 0x6cc
    bool allowed[34];                         // 0x54ec
    char unknown550E[0x42];
    int sunIn;                                // 0x5550
    int sunsFallen;                           // 0x5554
    int shakeTime;                            // 0x5558
    int shakeX;                               // 0x555c
    int shakeY;                               // 0x5560
    Scene scene;                              // 0x5564
    int level;                                // 0x5568
    int unused556c;                           // 0x556c
    int pointerX;                             // 0x5570: as of the last update
    int pointerY;                             // 0x5574
    int sun;                                  // 0x5578
    int waves;                                // 0x557c
    int counter;                              // 0x5580: updates of this level
    int animationCounter;                     // 0x5584: not stopped by the pause between rounds
    int drawCount;                            // 0x5588
    int hiddenIn;                             // 0x558c: the graves, the pool or the air send theirs
    int sunBlinks;                            // 0x5590
    int wavesStarted;                         // 0x5594
    int wavesInRound;                         // 0x5598
    Lesson lesson;                            // 0x559c: step of the lessons
    std::uint32_t lessonArrow;                // 0x55a0
    int lessonTime;                           // 0x55a4
    int waveStartedAt;                        // 0x55a8
    int hurryBelow;                           // 0x55ac: the next wave comes early when this wave has less health left
    int waveHealth;                           // 0x55b0
    int nextWaveIn;                           // 0x55b4: the same place
    int waveWait;                             // 0x55b8
    int bigWaveIn;                            // 0x55bc
    bool adviceShown[68];                     // 0x55c0
    int advice;                               // 0x5604: number of the message shown, -1 for none
    char unknown5608[0x1];
    bool shovelShown;                         // 0x5609
    int moneyShown;                           // 0x560c
    int testView;                             // 0x5610: 0 none, 1 waves, 2 music, 3 memory, 4 frames
    bool finished;                            // 0x5614
    int fadeOut;                              // 0x5618
    int nextRoundIn;                          // 0x561c
    int mowerPaysIn;                          // 0x5620
    bool won;                                 // 0x5624
    int meter;                                // 0x5628
    int flagRises;                            // 0x562c
    int poolFrozen;                           // 0x5630
    int seed;                                 // 0x5634
    std::uint32_t poolSparkle;                // 0x5638
    std::uint32_t flames[6][12];              // 0x563c
    int flamesLeft;                           // 0x575c
    int frozenFor;                            // 0x5760
    bool moneyDropped;                        // 0x5764
    int lastWaveSign;                         // 0x5768
    int cannonAimTime;                        // 0x576c
    int cannonAimX;                           // 0x5770
    int cannonAimY;                           // 0x5774
    bool yetiSeen;                            // 0x5778
    bool moustaches;                          // 0x5779: a typed word
    bool trickedOut;                          // 0x577a: a typed word
    bool sunglasses;                          // 0x577b
    bool sweets;                              // 0x577c
    bool dance;                               // 0x577d: a typed word
    bool flowers;                             // 0x577e: a typed word
    bool otherGroans;                         // 0x577f: a typed word
    int levelBefore;                          // 0x5780
    bool peasPlanted;                         // 0x5784: for achievements
    bool lobbersPlanted;                      // 0x5785
    int coinsInARow;                          // 0x5788
    int cobKills;                             // 0x578c: giants felled by cobs
    bool onlyMushrooms;                       // 0x5790
    bool mushroomPlanted;                     // 0x5791
    int mowersUsed;                           // 0x5794
    char unknown5798[0x8];
    int mostSunPlants;                        // 0x57a0
    int drawStarted;                          // 0x57a4: for the frame rate: the clock at the first picture
    int drawMeasured;                         // 0x57a8: and at the last measurement, 57AC: the pictures till then
    int drawnTillThen;                        // 0x57ac
    float slowestRate;                        // 0x57b0
    char unknown57B4[0x8];
    int gravesCleared;                        // 0x57bc
    int plantsCrushed;                        // 0x57c0
    int plantsDug;                            // 0x57c4: with the shovel
    int coinsCollected;                       // 0x57c8
    int diamondsEarned;                       // 0x57cc
    int gardenPlantsFound;                    // 0x57d0
    int chocolateFound;                       // 0x57d4
};
static_assert(In32Bits(sizeof(Zombie) == 0x168 && sizeof(Plant) == 0x14C && sizeof(Projectile) == 0x94 && sizeof(Coin) == 0xD8 && sizeof(Mower) == 0x48 && sizeof(GridItem) == 0xEC && sizeof(Board) == 0x57D8));
static_assert(In32Bits(sizeof(Packet) == 0x50 && sizeof(Bank) == 0x350 && sizeof(Hand) == 0x4C && sizeof(Particles) == 0x2C && sizeof(Attachment) == 0x30C));
}  // namespace pvzre
