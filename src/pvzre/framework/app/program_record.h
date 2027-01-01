#pragma once
// The program of the framework, which the game's own (App, game/records.h) is built on (re/framework_app.md).
#include "framework/basic_records.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/map_records.h"

namespace pvzre {
struct ResourceManager; struct Dialog; struct WidgetManager; struct DrawDevice;
namespace base {  // parts of the program
using Measures = Rect;
struct Shape { int across, down; bool operator==(const Shape&) const = default; };  // of a screen, as 4 to 3
struct WindowsMessage { void* window; std::uint32_t kind; std::uintptr_t what, place; std::uint32_t time; int x, y; };
static_assert(In32Bits(sizeof(WindowsMessage) == 0x1C));
struct SharedPicture { void* picture; int users; };
struct PictureName { Text name, variant; };
struct SharedNode { SharedNode *left, *above, *right; PictureName name; SharedPicture shared; bool black, isEnd; };
struct PictureNode { PictureNode *left, *above, *right; void* picture; bool black, isEnd; };
template <class AnyNode> struct Tree { void* owner; int unused[5]; AnyNode* end; std::uint32_t count; };
static_assert(In32Bits(offsetof(SharedNode, shared) == 0x44 && offsetof(SharedNode, isEnd) == 0x4D));
template <class T> struct RingNode { RingNode *next, *before; T value; };
template <class T> struct Ring { void* owner; int unused[4]; RingNode<T>* end; std::uint32_t count; };
struct Mark { Text name; int update; };           // a place in a recording that has a name
struct LateDelete { int depth; void* widget; };  // goes when the updates are no deeper than this
}  // namespace base

struct Program {
    void* table;                              // 0x0
    void* listenerTable;                      // 0x4
    std::uint32_t seed;                       // 0x8
    Text maker;                               // 0xc
    Text makerFolder;                         // 0x28
    Text product;                             // 0x44
    Text title;                               // 0x60
    Text registryKey;                         // 0x7c
    Text folder;                              // 0x98
    int holdBack;                             // 0xb4: milliseconds without catching up
    int x;                                    // 0xb8
    int y;                                    // 0xbc: of the window as kept
    int width;                                // 0xc0
    int height;                               // 0xc4
    int colourBits;                           // 0xc8
    Real musicVolume;                       // 0xd0
    Real soundVolume;                       // 0xd8
    Real musicBefore;                       // 0xe0
    Real soundBefore;                       // 0xe8: while muted in a recording
    bool noMusic;                             // 0xf0
    bool otherMusic;                          // 0xf1
    bool commandLineRead;                     // 0xf2
    bool unknownF3;                           // 0xf3
    bool unknownF4;                           // 0xf4
    bool allLetters;                          // 0xf5: fields to write in also take letters above 0x7F
    void* onlyOneLock;                        // 0xf8
    bool onlyOne;                             // 0xfc
    std::uint32_t alreadyRunning;             // 0x100
    CriticalSection section;                  // 0x104
    bool hasInternet;                         // 0x11c
    char letters[0x200];                      // 0x11d: which byte stands for which letter
    WidgetManager* windows;                   // 0x320
    misc::Map<Dialog*, std::intptr_t> dialogs;              // 0x324
    base::Ring<Dialog*> dialogRing;        // 0x344
    std::uint32_t thread;                     // 0x360
    bool crashed;                             // 0x364
    bool ended;                               // 0x365
    bool leavesLoop;                          // 0x366
    bool windowed;                            // 0x367
    bool inWindow;                            // 0x368
    bool changedScreen;                       // 0x369
    bool onlyFullScreen;                      // 0x36a
    bool onlyWindowed;                        // 0x36b
    bool initialized;                         // 0x36c
    bool unknown36D;                          // 0x36d
    std::uint32_t startedAt;                  // 0x370
    void* window;                             // 0x374
    void* otherWindow;                        // 0x378
    bool screenSaver;                         // 0x37c
    bool screenMayRest;                       // 0x37d
    base::Ring<base::WindowsMessage> messages;            // 0x380
    bool boxOpen;                             // 0x39c
    bool hasBorder;                           // 0x39d
    bool onTablet;                            // 0x39e
    DrawDevice* device;                       // 0x3a0
    bool alphaOff;                            // 0x3a4
    void* musicOutput;                        // 0x3a8
    bool registryRead;                        // 0x3ac
    Text unknown3B0;                          // 0x3b0
    Text version;                             // 0x3cc
    void* cursorPictures[13];                 // 0x3e8
    void* forcedCursor;                       // 0x41c
    bool opensPage;                           // 0x420
    bool endsWithPage;                        // 0x421
    Text page;                                // 0x424
    std::uint32_t pageAskedAt;                // 0x440
    std::uint32_t timerAt;                    // 0x444
    std::uint32_t lateAt;                     // 0x448
    char unknown44C[0x14];
    int muted;                                // 0x460
    int mutedByItself;                        // 0x464
    bool mutedForSkipping;                    // 0x468
    bool mutesInBack;                         // 0x469
    base::Tree<base::PictureNode> pictures;               // 0x46c
    base::Tree<base::SharedNode> sharedPictures;          // 0x48c
    bool dropsShared;                         // 0x4ac
    int updatesUndrawn;                       // 0x4b0
    int stepTime;                             // 0x4b4
    bool drawing;                             // 0x4b8
    bool drawsAlways;                         // 0x4b9
    bool wasUpdated;                          // 0x4ba
    Real part;                              // 0x4c0: of an update
    Real late;                              // 0x4c8
    std::uint32_t lastTime;                   // 0x4d0
    std::uint32_t lastDrawn;                  // 0x4d4
    std::uint32_t movedAt;                    // 0x4d8
    int sleeps;                               // 0x4dc
    int pictureCount;                         // 0x4e0
    int updates;                              // 0x4e4
    int step;                                 // 0x4e8
    int depth;                                // 0x4ec
    Real speed;                             // 0x4f0
    bool standsStill;                         // 0x4f8
    int skipTo;                               // 0x4fc
    bool skipsOn;                             // 0x500
    bool showsSkipping;                       // 0x501
    std::uint32_t shownAt;                    // 0x504
    std::uint32_t pictureAt;                  // 0x508
    int stepMode;                             // 0x50c
    int cursor;                               // 0x510
    void* soundOutput;                        // 0x514
    void* handCursor;                         // 0x518
    void* dragCursor;                         // 0x51c
    base::Ring<base::LateDelete> lateDeletes;             // 0x520
    bool mouseInside;                         // 0x53c
    bool running;                             // 0x53d
    bool active;                              // 0x53e
    bool minimized;                           // 0x53f
    bool drawsNoMore;                         // 0x540
    bool windowDisabled;                      // 0x541
    bool focused;                             // 0x542
    int drawingTimeAll;                       // 0x544
    std::uint32_t unknown548;                 // 0x548
    int drawn;                                // 0x54c
    int changed;                              // 0x550
    int drawingTime;                          // 0x554
    int drawnCount;                           // 0x558
    bool showsNumbers;                        // 0x55c
    int numbersKind;                          // 0x560
    int showingTime;                          // 0x564
    bool loadsBeside;                         // 0x568
    bool loadingStarted;                      // 0x569
    bool loadingEnded;                        // 0x56a
    bool loaded;                              // 0x56b
    bool yields;                              // 0x56c
    bool endsSoon;                            // 0x56d
    bool cursorThread;                        // 0x56e
    bool cursorShown;                         // 0x56f
    bool ownCursors;                          // 0x570
    bool cursorDrawn;                         // 0x571
    bool endedWell;                           // 0x572
    bool wideWindows;                         // 0x573
    bool keepsPictures;                       // 0x574
    bool sharesFiles;                         // 0x575
    int loadingSteps;                         // 0x578
    int loadingDone;                          // 0x57c
    bool records;                             // 0x580
    bool replays;                             // 0x581
    bool replaysByHand;                       // 0x582
    Text recordingStart;                      // 0x584
    Text recordingPath;                       // 0x5a0
    Buffer recording;                         // 0x5bc
    int recordedLength;                       // 0x5e4
    int mouseX;                               // 0x5e8
    int mouseY;                               // 0x5ec
    int recordedUpdates;                      // 0x5f0
    bool wantsCommand;                        // 0x5f4
    bool isShort;                             // 0x5f5
    int command;                              // 0x5f8
    int commands;                             // 0x5fc
    int commandAt;                            // 0x600
    bool recordedLoaded;                      // 0x604
    char unknown605[0x3];
    misc::AnyMap files;                       // 0x608: of numbers
    int fileCount;                            // 0x628
    base::Ring<base::Mark> marks;             // 0x62c
    bool debugKeys;                           // 0x648
    bool mayGrow;                             // 0x649
    bool controlDown;                         // 0x64a
    bool altDown;                             // 0x64b
    bool altEnter;                            // 0x64c
    int refreshRate;                          // 0x650
    bool smooth;                              // 0x654
    bool tooSlow;                             // 0x655
    int slowSeconds;                          // 0x658
    std::uint32_t secondAt;                   // 0x65c
    int updatesOfSecond;                      // 0x660
    bool waitsForScreen;                      // 0x664
    bool noWaiting;                           // 0x665
    bool changed3d;                           // 0x666
    bool asks3d;                              // 0x667
    bool chose3d;                             // 0x668
    int leastCardMemory;                      // 0x66c
    int wantedCardMemory;                     // 0x670
    bool keepsShape;                          // 0x674
    bool centred;                             // 0x675
    Rect area;                                // 0x678: of the picture in the window
    bool hasShape;                            // 0x688
    base::Shape shape;                              // 0x68c
    misc::Map<WideText> texts;          // 0x694
    misc::Map<bool> switches;                 // 0x6b4
    misc::Map<std::intptr_t> numbers;         // 0x6d4
    misc::Map<Real> reals;                  // 0x6f4
    misc::AnyMap lists;                       // 0x714: of texts
    ResourceManager* resources;               // 0x734
    int unknown738;                           // 0x738
    char unknown73C[0x4];
    // what the maker's own kind of program adds (SexyApp)
    void* internet;                           // 0x740
    void* testLogin;                          // 0x744
    Text testSite;                            // 0x748
    Text unknown764;                          // 0x764
    Text unknown780;                          // 0x780
    Text unknown79C;                          // 0x79c
    int unknown7B8;                           // 0x7b8
    Text cameFrom;                            // 0x7bc
    int askedForVersionAt;                    // 0x7d8
    bool noAdvert;                            // 0x7dc
    bool unknown7DD;                          // 0x7dd
    int buildNumber;                          // 0x7e0
    Text buildDate;                           // 0x7e4
    Text userName;                            // 0x800
    Text nameInCode;                          // 0x81c
    Text code;                                // 0x838: of the licence; only handed on here
    bool noLicence;                           // 0x854
    bool unknown855;                          // 0x855
    int timesPlayed;                          // 0x858
    int timesStarted;                         // 0x85c
    bool unknown860;                          // 0x860
};
static_assert(In32Bits(sizeof(Program) == 0x868));
static_assert(In32Bits(sizeof(misc::Map<int>) == 0x20 && offsetof(misc::Node<Real>, value) == 0x30 && sizeof(base::Ring<int>) == 0x1C));
}  // namespace pvzre
