#pragma once
// The program of the framework, below the game's own: properties, registry, dialogs, sounds, recording, updates (re/framework_app.md).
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
struct WindowsMessage { void* window; std::uint32_t kind, what, place, time; int x, y; };
struct FrameworkDialog { union { char all[0x16C];
    AT(0x48, int, width);
    AT(0x158, int, number);
    AT(0x160, int, result);  // the button that ended it
}; };
struct DrawDevice { union { char all[0xD64];  // DirectDraw and Direct3D
    AT(0x34, struct CardCheck*, card);
    AT(0x38, bool, is3d);
    AT(0x3C, char, section);          // a lock of Windows
    AT(0x58, void*, surface);
    AT(0x5C, void*, directDraw);
    AT(0x68, void*, shown);  // the surface that stands on the screen
    AT(0x7C, int, width);  AT(0x80, int, height);
    AT(0xA0, int, screenWidth);  AT(0xA4, int, screenHeight);
    AT(0xB0, Measures, area);
    AT(0xC4, int, refreshRate);
    AT(0xC8, std::uint32_t, pictureTime);
    AT_LIST(0xD20, int, cursorNext, [2]);  AT_LIST(0xD28, int, cursorAt, [2]);
    AT(0xD48, Text, error);
}; };
struct WindowManager { union { char all[0x21C];
    AT(0x70, void*, picture);  AT(0xF4, Measures, area);
    AT(0x108, int, mouseX);  AT(0x10C, int, mouseY);
    AT(0x110, int, buttonsDown);
    AT_LIST(0x11C, bool, keysDown, [0xFF]);
}; };
struct SharedPicture { void* picture; int users; };
struct PictureName { Text name, variant; };
struct SharedNode { SharedNode *left, *above, *right; PictureName name; SharedPicture shared; bool black, isEnd; };
struct PictureNode { PictureNode *left, *above, *right; void* picture; bool black, isEnd; };
template <class AnyNode> struct Tree { void* owner; int unused[5]; AnyNode* end; std::uint32_t count; };
static_assert(offsetof(SharedNode, shared) == 0x44 && offsetof(SharedNode, isEnd) == 0x4D);
template <class T> struct RingNode { RingNode *next, *before; T value; };
template <class T> struct Ring { void* owner; int unused[4]; RingNode<T>* end; std::uint32_t count; };
struct LateDelete { int depth; void* widget; };  // goes when the updates are no deeper than this

using DialogMap = misc::Map<FrameworkDialog*, int>;
struct Program { union { char all[0x868];
    AT(0x8, std::uint32_t, seed);
    AT(0xC, Text, maker);  AT(0x28, Text, makerFolder);  AT(0x44, Text, product);
    AT(0x60, Text, title);  AT(0x7C, Text, registryKey);  AT(0x98, Text, folder);
    AT(0xB4, int, holdBack);              // milliseconds without catching up
    AT(0xB8, int, x);  AT(0xBC, int, y);  // of the window as kept
    AT(0xC0, int, width);  AT(0xC4, int, height);
    AT(0xD0, double, musicVolume);  AT(0xD8, double, soundVolume);
    AT(0xE0, double, musicBefore);  AT(0xE8, double, soundBefore);  // while muted in a recording
    AT(0xF0, bool, noMusic);  AT(0xF1, bool, otherMusic);  AT(0xF2, bool, commandLineRead);  AT(0xF3, bool, unknownF3);  AT(0xF4, bool, unknownF4);  AT(0xF5, bool, unknownF5);  AT(0xF8, void*, onlyOneLock);
    AT(0xC8, int, colourBits);  AT(0x104, char, section);
    AT(0xFC, bool, onlyOne);  AT(0x100, std::uint32_t, alreadyRunning);
    AT(0x320, WindowManager*, windows);
    AT(0x324, DialogMap, dialogs);
    AT(0x344, Ring<FrameworkDialog*>, dialogRing);
    AT(0x365, bool, ended);  AT(0x366, bool, leavesLoop);  AT(0x367, bool, windowed);  AT(0x368, bool, inWindow);  AT(0x369, bool, changedScreen);  AT(0x36A, bool, onlyFullScreen);  AT(0x36B, bool, onlyWindowed);  AT(0x36C, bool, initialized);  AT(0x36D, bool, unknown36D);
    AT(0x370, std::uint32_t, startedAt);
    AT(0x360, std::uint32_t, thread);  AT(0x364, bool, crashed);
    AT(0x374, void*, window);
    AT(0x378, void*, otherWindow);
    AT(0x37C, bool, screenSaver);
    AT(0x37D, bool, screenMayRest);  AT(0x380, Ring<WindowsMessage>, messages);  AT(0x39D, bool, hasBorder);  AT(0x39E, bool, onTablet);  AT(0x3B0, Text, unknown3B0);
    AT(0x39C, bool, boxOpen);
    AT(0x3A0, DrawDevice*, device);
    AT(0x3A4, bool, alphaOff);  AT(0x3AC, bool, registryRead);  AT(0x3CC, Text, version);  AT_LIST(0x3E8, void*, cursorPictures, [13]);  AT(0x41C, void*, forcedCursor);
    AT(0x3A8, void*, music);
    AT(0x420, bool, opensPage);  AT(0x421, bool, endsWithPage);  AT(0x424, Text, page);  AT(0x440, std::uint32_t, pageAskedAt);  AT(0x444, std::uint32_t, timerAt);  AT(0x448, std::uint32_t, lateAt);
    AT(0x460, int, muted);  AT(0x464, int, mutedByItself);  AT(0x468, bool, mutedForSkipping);  AT(0x469, bool, mutesInBack);
    AT(0x46C, Tree<PictureNode>, pictures);
    AT(0x48C, Tree<SharedNode>, sharedPictures);  AT(0x4AC, bool, dropsShared);
    AT(0x4B8, bool, drawing);
    AT(0x4B0, int, updatesUndrawn);  AT(0x4B4, int, stepTime);  AT(0x4B9, bool, drawsAlways);  AT(0x4BA, bool, wasUpdated);
    AT(0x4C0, double, part);              // of an update
    AT(0x4C8, double, late);  AT(0x4D0, std::uint32_t, lastTime);  AT(0x4D4, std::uint32_t, lastDrawn);  AT(0x4D8, std::uint32_t, movedAt);
    AT(0x4DC, int, sleeps);  AT(0x4E0, int, pictureCount);  AT(0x4E4, int, updates);  AT(0x4E8, int, step);  AT(0x4EC, int, depth);
    AT(0x4F0, double, speed);  AT(0x4F8, bool, standsStill);  AT(0x4FC, int, skipTo);  AT(0x500, bool, skipsOn);  AT(0x501, bool, showsSkipping);  AT(0x504, std::uint32_t, shownAt);  AT(0x508, std::uint32_t, pictureAt);
    AT(0x50C, int, stepMode);  AT(0x510, int, cursor);
    AT(0x514, void*, sounds);
    AT(0x520, Ring<LateDelete>, lateDeletes);
    AT(0x518, void*, handCursor);  AT(0x51C, void*, dragCursor);
    AT(0x53C, bool, mouseInside);  AT(0x53D, bool, running);  AT(0x53E, bool, active);  AT(0x53F, bool, minimized);  AT(0x540, bool, unknown540);  AT(0x541, bool, windowDisabled);  AT(0x542, bool, focused);
    AT(0x544, int, drawingTimeAll);  AT(0x548, std::uint32_t, unknown548);  AT(0x54C, int, drawn);  AT(0x550, int, changed);  AT(0x554, int, drawingTime);  AT(0x558, int, drawnCount);
    AT(0x55C, bool, showsNumbers);  AT(0x560, int, numbersKind);  AT(0x564, int, showingTime);
    AT(0x568, bool, loadsBeside);  AT(0x569, bool, loadingStarted);  AT(0x56A, bool, loadingEnded);  AT(0x56B, bool, loaded);  AT(0x56C, bool, yields);  AT(0x56D, bool, endsSoon);  AT(0x56E, bool, cursorThread);  AT(0x56F, bool, cursorShown);  AT(0x571, bool, cursorDrawn);  AT(0x572, bool, endedWell);
    AT(0x570, bool, ownCursors);
    AT(0x573, bool, wideWindows);  AT(0x574, bool, keepsPictures);  AT(0x575, bool, sharesFiles);
    AT(0x578, int, loadingSteps);  AT(0x57C, int, loadingDone);
    AT(0x580, bool, records);  AT(0x581, bool, replays);  AT(0x582, bool, replaysByHand);
    AT(0x584, Text, recordingStart);  AT(0x5A0, Text, recordingPath);
    AT(0x5BC, Buffer, recording);  AT(0x5E4, int, recordedLength);
    AT(0x5E8, int, mouseX);  AT(0x5EC, int, mouseY);
    AT(0x5F0, int, recordedUpdates);  AT(0x5F4, bool, wantsCommand);  AT(0x5F5, bool, isShort);  AT(0x5F8, int, command);  AT(0x5FC, int, commands);  AT(0x600, int, commandAt);
    AT(0x604, bool, recordedLoaded);  AT(0x608, char, files);  AT(0x628, int, fileCount);  AT(0x62C, char, marks);
    AT(0x648, bool, debugKeys);  AT(0x649, bool, mayGrow);  AT(0x64A, bool, controlDown);  AT(0x64B, bool, altDown);  AT(0x64C, bool, altEnter);
    AT(0x650, int, refreshRate);  AT(0x654, bool, smooth);  AT(0x655, bool, tooSlow);  AT(0x658, int, slowSeconds);  AT(0x65C, std::uint32_t, secondAt);  AT(0x660, int, updatesOfSecond);
    AT(0x664, bool, waitsForScreen);  AT(0x665, bool, noWaiting);  AT(0x666, bool, changed3d);  AT(0x667, bool, asks3d);  AT(0x668, bool, chose3d);
    AT(0x66C, int, unknown66C);  AT(0x670, int, unknown670);  AT(0x674, bool, keepsShape);  AT(0x688, bool, unknown688);  AT(0x675, bool, centred);  AT(0x68C, Shape, shape);  AT_LIST(0x678, int, area, [4]);  // of the picture in the window
    AT(0x694, misc::Map<misc::WideText>, texts);  AT(0x6B4, misc::Map<bool>, switches);  AT(0x6D4, misc::Map<int>, numbers);  AT(0x6F4, misc::Map<double>, reals);
    AT(0x734, ResourceManager*, resources);  AT(0x738, int, unknown738);
    // what the maker's own kind of program adds (SexyApp)
    AT(0x740, void*, internet);  AT(0x744, void*, testLogin);
    AT(0x748, Text, testSite);  AT(0x764, Text, unknown764);  AT(0x780, Text, unknown780);  AT(0x79C, Text, unknown79C);  AT(0x7B8, int, unknown7B8);  AT(0x7BC, Text, cameFrom);
    AT(0x7D8, int, askedForVersionAt);  AT(0x7DC, bool, noAdvert);  AT(0x7DD, bool, unknown7DD);
    AT(0x7E0, int, buildNumber);  AT(0x7E4, Text, buildDate);
    AT(0x800, Text, userName);  AT(0x81C, Text, nameInCode);  AT(0x838, Text, code);  // of the licence; only handed on here
    AT(0x854, bool, noLicence);  AT(0x855, bool, unknown855);  AT(0x858, int, timesPlayed);  AT(0x85C, int, timesStarted);  AT(0x860, bool, unknown860);
}; };
static_assert(sizeof(misc::Map<int>) == 0x20 && offsetof(misc::Node<double>, value) == 0x30 && sizeof(Ring<int>) == 0x1C);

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

// Recording and playing back step in front of this one (replay/hook.h), so it is called by its address.
ORIGINAL(0x5D89A0, bool, DemoCommand_Prepare, (Program* program, bool needed), STACK(1) REG(ecx, 0))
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
struct LocalGraphics { alignas(4) char room[0x7C]; };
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
    DemoCommand_Prepare(program, true);
    program->wantsCommand = true;
}
inline bool TakeAnswer(Program* program) {
    TakeCommand(program);
    return Buffer_ReadBits(&program->recording, 1, false) != 0;
}
}  // namespace misc
}  // namespace pvzre
