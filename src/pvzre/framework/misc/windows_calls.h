#pragma once
// What the framework asks of Windows, by the place of each function in the original's table of imports.
#include "game_data.h"
#include <cstdint>

#include "game/tables.h"

namespace pvzre::windows {
template <class Result, class... Arguments> Result Call(std::uint32_t place, Arguments... arguments) {
    return CallLibrary<Result>(WindowsFunction(place), 0, arguments...);
}
using Handle = void*;
inline const Handle kNoFile = reinterpret_cast<Handle>(-1);

constexpr std::uint32_t kMapView = 0x6D5078, kCreateMapping = 0x6D507C, kProcessId = 0x6D5080, kCounterRate = 0x6D5084, kCounter = 0x6D5088, kTickCount = 0x6D508C;
constexpr std::uint32_t kFreeLibrary = 0x6D50C0, kFunctionOfLibrary = 0x6D50C8, kLoadLibrary = 0x6D50CC, kOpenFile = 0x6D50D0, kCloseHandle = 0x6D50EC, kCurrentThread = 0x6D50F8;
constexpr std::uint32_t kDebugText = 0x6D5068, kModule = 0x6D5074, kSetThreadPriority = 0x6D510C, kFindFirst = 0x6D5114, kFindClose = 0x6D5120, kFindNext = 0x6D5124, kVersion = 0x6D5130, kDeleteFile = 0x6D5134;
constexpr std::uint32_t kThreadPriority = 0x6D5154, kDeleteSection = 0x6D5158, kInitSection = 0x6D514C, kFileSize = 0x6D517C, kFindResource = 0x6D5180, kLoadResource = 0x6D5184, kSizeOfResource = 0x6D5188, kLockResource = 0x6D518C;

constexpr std::uint32_t kEnterSection = 0x6D50E4, kLeaveSection = 0x6D50D4, kLockRoom = 0x6D50F0, kCommandLine = 0x6D50FC, kNewRoom = 0x6D5100, kSleep = 0x6D5104, kToWide = 0x6D5108, kUnlockRoom = 0x6D5110;
constexpr std::uint32_t kRegistrySet = 0x6D5000, kRegistryMake = 0x6D5004, kRegistryClose = 0x6D5008, kRegistryOpen = 0x6D500C, kRegistryErase = 0x6D5010, kRegistryRead = 0x6D5018, kShellOpen = 0x6D5298;
constexpr std::uint32_t kMessageBox = 0x6D52A4, kMessageBoxWide = 0x6D5310, kScreenSettings = 0x6D52F0, kSetClipboard = 0x6D52FC, kReleaseMouse = 0x6D5308, kOpenClipboard = 0x6D5314, kEmptyClipboard = 0x6D5338, kFromClipboard = 0x6D5344, kCloseClipboard = 0x6D53A0;
constexpr std::uint32_t kDispatch = 0x6D5318, kPost = 0x6D531C, kShowWindow = 0x6D5320, kPeek = 0x6D533C, kWindowPlace = 0x6D5358, kTranslate = 0x6D535C, kAllWindows = 0x6D5360, kWindowEnabled = 0x6D5374, kToFront = 0x6D5384, kActivate = 0x6D5390, kTime = 0x6D5408;
constexpr std::uint32_t kThreadId = 0x6D512C, kLoadCursor = 0x6D52A0, kClientToScreen = 0x6D52E4, kCursorPlace = 0x6D5324, kSetFocus = 0x6D536C, kScreenToClient = 0x6D5398, kSetCursor = 0x6D53D8, kStartObjects = 0x6D5470, kWindowAt = 0x6D5370, kKeepMouse = 0x6D5388, kPlayFile = 0x6D5424;
constexpr std::uint32_t kMoveWindow = 0x6D52BC, kAroundWindow = 0x6D52F8, kSystemValue = 0x6D530C, kMakeWindow = 0x6D5340, kSetWindowValue = 0x6D5350, kStartTimer = 0x6D539C, kDestroyWindow = 0x6D53A4, kActiveWindow = 0x6D53DC;
constexpr std::uint32_t kRegistryOpenOld = 0x6D5014, kMeasure = 0x6D52C0, kClientArea = 0x6D52D8, kUsualWide = 0x6D52EC, kUsual = 0x6D532C, kWindowValue = 0x6D5348, kPaintAgain = 0x6D534C, kBeginPaint = 0x6D5364, kWindowArea = 0x6D5394, kEndPaint = 0x6D53A8, kProgramPath = 0x6D506C, kDestroyCursor = 0x6D5328, kEndTime = 0x6D5404, kBeginTime = 0x6D540C;

// A lock held while this lives.
struct SectionLock {
    void* section;
    explicit SectionLock(void* s) : section(s) { Call<void>(kEnterSection, section); }
    SectionLock(const SectionLock&) = delete; SectionLock& operator=(const SectionLock&) = delete;
    ~SectionLock() { Call<void>(kLeaveSection, section); }
};

// A file that a search has found.
struct FoundFile {
    std::uint32_t kind;
    std::uint32_t created[2], read[2], written[2];
    std::uint32_t sizeHigh, size, reserved[2];
    char name[260], shortName[14];
    bool IsFolder() const { return kind & 0x10; }
};
static_assert(sizeof(FoundFile) == 0x140);
}  // namespace pvzre::windows
