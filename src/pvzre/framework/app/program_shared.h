#pragma once
// The program of the framework, below the game's own: properties, registry, dialogs, sounds, recording, updates (re/framework_app.md).
#include "layout.h"
#include "framework/app/recorded.h"
#include "game_data.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/parse_elements.h"
#include "framework/misc/text_maps.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"
#include "game/object_calls.h"

namespace pvzre {
struct ResourceManager;
struct PropertiesParser;
struct Measures { int left, top, width, height; };
struct Shape { int across, down; };  // of a screen, as 4 to 3
struct WindowsMessage { void* window; std::uint32_t kind; std::uintptr_t what, place; std::uint32_t time; int x, y; };
struct FrameworkDialog {
    char unknown0[0x48];
    int width;                                // 0x48
    char unknown4C[0x10c];
    int number;                               // 0x158
    char unknown15C[0x4];
    int result;                               // 0x160: the button that ended it
    char unknown164[0x8];
};
static_assert(In32Bits(sizeof(FrameworkDialog) == 0x16c));
struct DrawDevice {
    char unknown0[0x34];
    struct CardCheck* card;                   // 0x34
    bool is3d;                                // 0x38
    char unknown39[0x3];
    char section;                             // 0x3c: a lock of Windows
    char unknown3D[0x1b];
    void* surface;                            // 0x58
    void* directDraw;                         // 0x5c
    char unknown60[0x8];
    void* shown;                              // 0x68: the surface that stands on the screen
    char unknown6C[0x10];
    int width;                                // 0x7c
    int height;                               // 0x80
    char unknown84[0x1c];
    int screenWidth;                          // 0xa0
    int screenHeight;                         // 0xa4
    char unknownA8[0x8];
    Measures area;                            // 0xb0
    char unknownC0[0x4];
    int refreshRate;                          // 0xc4
    std::uint32_t pictureTime;                // 0xc8
    char unknownCC[0xc54];
    int cursorNext[2];                        // 0xd20
    int cursorAt[2];                          // 0xd28
    char unknownD30[0x18];
    Text error;                               // 0xd48
};
static_assert(In32Bits(sizeof(DrawDevice) == 0xd64));
struct WindowManager {
    char unknown0[0x70];
    void* picture;                            // 0x70
    char unknown74[0x80];
    Measures area;                            // 0xf4
    char unknown104[0x4];
    int mouseX;                               // 0x108
    int mouseY;                               // 0x10c
    int buttonsDown;                          // 0x110
    char unknown114[0x8];
    bool keysDown[0xFF];                      // 0x11c
};
static_assert(In32Bits(sizeof(WindowManager) == 0x21c));
struct SharedPicture { void* picture; int users; };
struct PictureName { Text name, variant; };
struct SharedNode { SharedNode *left, *above, *right; PictureName name; SharedPicture shared; bool black, isEnd; };
struct PictureNode { PictureNode *left, *above, *right; void* picture; bool black, isEnd; };
template <class AnyNode> struct Tree { void* owner; int unused[5]; AnyNode* end; std::uint32_t count; };
static_assert(In32Bits(offsetof(SharedNode, shared) == 0x44 && offsetof(SharedNode, isEnd) == 0x4D));
template <class T> struct RingNode { RingNode *next, *before; T value; };
template <class T> struct Ring { void* owner; int unused[4]; RingNode<T>* end; std::uint32_t count; };
struct LateDelete { int depth; void* widget; };  // goes when the updates are no deeper than this

using DialogMap = misc::Map<FrameworkDialog*, int>;
struct Program {
    std::uintptr_t table;                     // 0x0
    std::uintptr_t listenerTable;             // 0x4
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
    double musicVolume;                       // 0xd0
    double soundVolume;                       // 0xd8
    double musicBefore;                       // 0xe0
    double soundBefore;                       // 0xe8: while muted in a recording
    bool noMusic;                             // 0xf0
    bool otherMusic;                          // 0xf1
    bool commandLineRead;                     // 0xf2
    bool unknownF3;                           // 0xf3
    bool unknownF4;                           // 0xf4
    bool unknownF5;                           // 0xf5
    void* onlyOneLock;                        // 0xf8
    bool onlyOne;                             // 0xfc
    std::uint32_t alreadyRunning;             // 0x100
    char section;                             // 0x104
    char unknown105[0x17];
    bool hasInternet;                         // 0x11c
    char letters[0x200];                      // 0x11d: which byte stands for which letter
    WindowManager* windows;                   // 0x320
    DialogMap dialogs;                        // 0x324
    Ring<FrameworkDialog*> dialogRing;        // 0x344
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
    Ring<WindowsMessage> messages;            // 0x380
    bool boxOpen;                             // 0x39c
    bool hasBorder;                           // 0x39d
    bool onTablet;                            // 0x39e
    DrawDevice* device;                       // 0x3a0
    bool alphaOff;                            // 0x3a4
    void* music;                              // 0x3a8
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
    Tree<PictureNode> pictures;               // 0x46c
    Tree<SharedNode> sharedPictures;          // 0x48c
    bool dropsShared;                         // 0x4ac
    int updatesUndrawn;                       // 0x4b0
    int stepTime;                             // 0x4b4
    bool drawing;                             // 0x4b8
    bool drawsAlways;                         // 0x4b9
    bool wasUpdated;                          // 0x4ba
    double part;                              // 0x4c0: of an update
    double late;                              // 0x4c8
    std::uint32_t lastTime;                   // 0x4d0
    std::uint32_t lastDrawn;                  // 0x4d4
    std::uint32_t movedAt;                    // 0x4d8
    int sleeps;                               // 0x4dc
    int pictureCount;                         // 0x4e0
    int updates;                              // 0x4e4
    int step;                                 // 0x4e8
    int depth;                                // 0x4ec
    double speed;                             // 0x4f0
    bool standsStill;                         // 0x4f8
    int skipTo;                               // 0x4fc
    bool skipsOn;                             // 0x500
    bool showsSkipping;                       // 0x501
    std::uint32_t shownAt;                    // 0x504
    std::uint32_t pictureAt;                  // 0x508
    int stepMode;                             // 0x50c
    int cursor;                               // 0x510
    void* sounds;                             // 0x514
    void* handCursor;                         // 0x518
    void* dragCursor;                         // 0x51c
    Ring<LateDelete> lateDeletes;             // 0x520
    bool mouseInside;                         // 0x53c
    bool running;                             // 0x53d
    bool active;                              // 0x53e
    bool minimized;                           // 0x53f
    bool unknown540;                          // 0x540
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
    char files;                               // 0x608
    char unknown609[0x1f];
    int fileCount;                            // 0x628
    char marks;                               // 0x62c
    char unknown62D[0x1b];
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
    int unknown66C;                           // 0x66c
    int unknown670;                           // 0x670
    bool keepsShape;                          // 0x674
    bool centred;                             // 0x675
    int area[4];                              // 0x678: of the picture in the window
    bool unknown688;                          // 0x688
    Shape shape;                              // 0x68c
    misc::Map<misc::WideText> texts;          // 0x694
    misc::Map<bool> switches;                 // 0x6b4
    misc::Map<int> numbers;                   // 0x6d4
    misc::Map<double> reals;                  // 0x6f4
    char lists[0x20];                         // 0x714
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
static_assert(In32Bits(sizeof(misc::Map<int>) == 0x20 && offsetof(misc::Node<double>, value) == 0x30 && sizeof(Ring<int>) == 0x1C));

// What a recording holds besides the mouse: long commands, five bits.
enum class Recorded : int { LoadingEnded = 9, Buffer = 0xF, RegistryRead = 0xB, RegistryWritten = 0xC, FileThere = 0xE, FileWritten = 0x10, Bytes = 0x12, RefreshRate = 0x17, Nothing = 0x1F };

// Places in the program's table of functions.
namespace slot { constexpr int StartLoop = 0x20, SetWindow = 0x2C, Cursor = 0x30, Drawing = 0x34, BeforeDrawing = 0x38, Loaded = 0x40, Load = 0x58, NewDialog = 0x64, BeginBox = 0x6C, EndBox = 0x70, Box = 0x80, SaverError = 0x84, DeleteLater = 0x88,
    PageFailed = 0x8C, End = 0xA8, CommandLine = 0xB0, Argument = 0xB4, BeforeDevice = 0xC8, AfterDevice = 0xCC, MusicVolume = 0xE0, SoundVolume = 0xE4, SetMusicVolume = 0xF0, SetSoundVolume = 0xF4, Mute = 0xF8, Unmute = 0xFC, ReadPicture = 0x104, SwitchScreen = 0x110,
    SwitchWindowed = 0x114, AddDialog = 0x12C, KillDialog = 0x134, KillAndDelete = 0x138, DebugKey = 0x154, ModalOpened = 0x140, ModalClosed = 0x144, Focused = 0x148, Unfocused = 0x14C, CheckSignature = 0x168, Stopping = 0x50, KeepSettings = 0x5C, UpdateOnce = 0x24, UpdatePart = 0x28, Pass = 0x1C, OpenPage = 0x90, Draw = 0x16C, UpdateStep = 0x17C, Loop = 0x180; }

int Buffer_ReadBits(Buffer* buffer, int count, bool isSigned);
int Buffer_ReadLong(Buffer* buffer);
std::uint8_t Buffer_ReadByte(Buffer* buffer);
bool Buffer_ReadBoolean(Buffer* buffer);
Text* Buffer_ReadString(Buffer* buffer, Text* result);
void Buffer_ReadBytes(Buffer* buffer, std::uint8_t* to, int count);
void Buffer_WriteBits(Buffer* buffer, std::uint32_t value, int count);
void Buffer_WriteLong(Buffer* buffer, std::uint32_t value);
void Buffer_WriteByte(Buffer* buffer, std::uint8_t value);
void Buffer_WriteBoolean(Buffer* buffer, bool value);
void Buffer_WriteString(Buffer* buffer, const Text* text);
void Buffer_WriteBytes(Buffer* buffer, const std::uint8_t* from, int count);
void Buffer_Clear(Buffer* buffer);
int Buffer_GetLength(Buffer* buffer);
std::uint8_t* Buffer_GetData(Buffer* buffer);
Buffer* Buffer_Construct(Buffer* buffer);
void Buffer_Destruct(Buffer* buffer);

void SexyAppBase_WriteDemoTiming(Program* program);
void SexyAppBase_DemoSyncString(Program* program, Text* text);
void SexyAppBase_DemoSyncRefreshRate(Program* program);
Text* SexyAppBase_GetString(Program* program, Text* result, const Text* name, const Text* otherwise);
void SexyAppBase_ExitProgram(Program* program, int code);
int SexyAppBase_InitDDInterface(Program* program);
void SexyAppBase_Set3DAcceleration(Program* program, bool is3d, bool atOnce);
void SexyAppBase_ForgetLateTime(Program* program, bool alsoHoldBack);
void SexyAppBase_ReleaseAllKeys(Program* program);
void SexyAppBase_CleanSharedImages(Program* program);
bool SexyAppBase_IsScreenSaver(Program* program);

namespace misc {
using LocalGraphics = Graphics;
struct LocalBuffer : Buffer {
    LocalBuffer() { Buffer_Construct(this); }
    LocalBuffer(const LocalBuffer&) = delete; LocalBuffer& operator=(const LocalBuffer&) = delete;
    ~LocalBuffer() { Buffer_Destruct(this); }
};
template <class T> void Delete(T* object) { if (object) CallVirtual<void*>(object, kDelete, 1); }
inline Program* TheProgram() { return GameVariable<Program*>(0x731CDC); }

// The start of a long command in the recording: how much time went by, that it is long, which one.
inline void Record(Program* program, Recorded what) {
    SexyAppBase_WriteDemoTiming(program);
    Buffer_WriteBits(&program->recording, 0, 1);
    Buffer_WriteBits(&program->recording, static_cast<std::uint32_t>(what), 5);
}
inline void RecordAnswer(Program* program, Recorded what, bool answer) {
    if (!program->records) return;
    Record(program, what);
    Buffer_WriteBits(&program->recording, answer, 1);
}
// The command that is due in a recording; what follows it is read by the caller.
inline void TakeCommand(Program* program) {
    recorded::SexyAppBase_PrepareDemoCommand(program, true);
    program->wantsCommand = true;
}
inline bool TakeAnswer(Program* program) {
    TakeCommand(program);
    return Buffer_ReadBits(&program->recording, 1, false) != 0;
}
}  // namespace misc
}  // namespace pvzre
