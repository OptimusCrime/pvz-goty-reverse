#pragma once
// The program of the framework, below the game's own: properties, registry, dialogs, sounds, recording, updates (re/framework_app.md).
#include "layout.h"
#include "framework/app/program_record.h"
#include "framework/app/recorded.h"
#include "game_data.h"
#include "framework/misc/file_shared.h"
#include "framework/misc/parse_elements.h"
#include "framework/misc/text_maps.h"
#include "framework/misc/text_shared.h"
#include "framework/misc/windows_calls.h"
#include "framework/widgets/widget_records.h"
#include "game/object_calls.h"

namespace pvzre {
using namespace base;
using WindowManager = WidgetManager;
using DialogMap = misc::Map<Dialog*, int>;
struct PropertiesParser;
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

// What a recording holds besides the mouse: long commands, five bits.
enum class Recorded : int { LoadingEnded = 9, Buffer = 0xF, RegistryRead = 0xB, RegistryWritten = 0xC, FileThere = 0xE, FileWritten = 0x10, Bytes = 0x12, RefreshRate = 0x17, Nothing = 0x1F };

// Places in the program's table of functions.
namespace slot { constexpr int StartLoop = 0x20, SetWindow = 0x2C, Cursor = 0x30, Drawing = 0x34, BeforeDrawing = 0x38, Loaded = 0x40, Load = 0x58, NewDialog = 0x64, BeginBox = 0x6C, EndBox = 0x70, Box = 0x80, SaverError = 0x84, DeleteLater = 0x88,
    PageFailed = 0x8C, End = 0xA8, CommandLine = 0xB0, Argument = 0xB4, BeforeDevice = 0xC8, AfterDevice = 0xCC, MusicVolume = 0xE0, SoundVolume = 0xE4, SetMusicVolume = 0xF0, SetSoundVolume = 0xF4, Mute = 0xF8, Unmute = 0xFC, ReadPicture = 0x104, SwitchScreen = 0x110,
    SwitchWindowed = 0x114, AddDialog = 0x12C, KillDialog = 0x134, KillAndDelete = 0x138, DebugKey = 0x154, ModalOpened = 0x140, ModalClosed = 0x144, Focused = 0x148, Unfocused = 0x14C, CheckSignature = 0x168, Stopping = 0x50, KeepSettings = 0x5C, UpdateOnce = 0x24, UpdatePart = 0x28, Pass = 0x1C, OpenPage = 0x90, DrawPicture = 0x16C, UpdateStep = 0x17C, Loop = 0x180; }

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
