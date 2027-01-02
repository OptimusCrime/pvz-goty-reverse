// The program before its first picture: folders, archive, the lock of a second start, windows, screen, recording, sound and language (re/framework_app.md).
#include "framework/tables/program_table.h"
#include "layout.h"
#include "framework/app/recorded.h"
#include "game_data.h"
#include "framework/misc/number_style.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"
#include "framework/sound/sound_shared.h"

namespace pvzre {
using namespace misc;
using namespace windows;
struct PackInterface;
struct WidgetManager;
Rect* Rect_Set(Rect* rect, int x, int y, int width, int height);
Text* AppData_GetFolder(Text* result);
Text* File_RemoveTrailingSlash(Text* result, const Text* path);
void* Shell_GetFolderPath(const char* called, void** library);
void File_MakeFolders(const Text* path);
bool File_AllowAllAccess(const Text* path);
bool Windows_IsVistaOrLater();
bool Windows_IsWindows9x();
bool PakInterface_AddPakFile(PackInterface* archives, const Text* path);
void Random_GlobalSeed(std::uint32_t seed);
int SexyAppBase_WindowProc(void* window, std::uint32_t kind, std::uintptr_t what, std::uintptr_t where);
int SexyAppBase_EnumWindowsForMove(std::uint32_t window, int putsBack);
void WidgetManager_Resize(WidgetManager* manager, const Rect* canvas, const Rect* window);
SoundManager* DSoundManager_Construct(SoundManager* manager, void* window, bool withFmod);
void SexyAppBase_SetCursor(Program* program, int cursor);
namespace {
constexpr std::uint32_t kLastError = 0x6D5118, kMakeLock = 0x6D5128, kNameMessage = 0x6D5368, kLoadIcon = 0x6D537C, kNameWindows = 0x6D52E8, kMakeCursor = 0x6D5380, kReadScreen = 0x6D5378;
constexpr const char* kHiddenWindow = "InvisWindow";
void*& g_module = GameVariable<void*>(0x731320);

struct WindowClass {
    std::uint32_t style;
    std::uintptr_t answers;
    int moreOfClass, moreOfWindow;
    void *module, *icon, *cursor, *background;
    const char *menu, *name;
};
static_assert(In32Bits(sizeof(WindowClass) == 0x28));
struct ScreenMode {
    char unknown0[0x28];
    std::uint32_t given;                      // 0x28: which of the numbers count
    char unknown2C[0x3c];
    std::uint32_t colourBits;                 // 0x68
    int width;                                // 0x6c
    int height;                               // 0x70
    char unknown74[0x28];
};
static_assert(In32Bits(sizeof(ScreenMode) == 0x9c));

void NeedDirectX(Program* program) {
    constexpr int kStopSign = 0x10;
    if (GameVariable<void*>(0x731CE0) && GameVariable<void*>(0x731CE4)) return;  // the libraries of drawing and sound
    {
        LocalText usualHeading(GameText(0x6FEE44)), headingName("YOU_NEED_DIRECTX"), usualText(GameText(0x6FEE70)), textName("APP_REQUIRES_DIRECTX");
        LocalText heading([&](Text* t) { SexyAppBase_GetString(program, t, &headingName, &usualHeading); });
        LocalText text([&](Text* t) { SexyAppBase_GetString(program, t, &textName, &usualText); });
        Call<int>(kMessageBox, 0, Letters(text), Letters(heading), kStopSign);
    }
    SexyAppBase_ExitProgram(program, 0);
}

// Since Vista the program may not write into its own folder: what it keeps goes where all users of the computer may.
void ChooseDataFolder(Program* program) {
    using GetFolder = int(PVZRE_SYSTEM_CALL*)(void* window, int number, void* token, std::uint32_t flags, char* path);
    constexpr int kDataOfAllUsers = 0x23;
    void* library;
    void* get = Shell_GetFolderPath("shell32.dll", &library);
    if (!get || !library) Shell_GetFolderPath("shfolder.dll", &library);  // slip of the original: what the second library gives is thrown away
    if (!library) return;
    char path[260];
    reinterpret_cast<GetFolder>(get)(nullptr, kDataOfAllUsers, nullptr, 0, path);
    {
        LocalText folder([&](Text* t) {
            LocalText given(path);
            LocalText start([&](Text* s) { File_RemoveTrailingSlash(s, &given); }), beforeMaker([&](Text* s) { String_Concat(s, &start, "\\"); });
            LocalText withMaker([&](Text* s) { String_ConcatText(s, &beforeMaker, &program->makerFolder); }), beforeProduct([&](Text* s) { String_Concat(s, &withMaker, "\\"); });
            String_ConcatText(t, &beforeProduct, &program->product);
        });
        {
            LocalText withSlash([&](Text* t) { String_Concat(t, &folder, "\\"); });
            recorded::AppData_SetFolder(&withSlash);
        }
        File_MakeFolders(&folder);
        File_AllowAllAccess(&folder);
        const Text& kept = program->recordingPath;
        const bool isWhole = kept.size >= 2 && (Letters(kept)[1] == ':' || Letters(kept)[2] == '\\');
        if (!isWhole) {
            LocalText start([](Text* t) { AppData_GetFolder(t); }), whole([&](Text* t) { String_ConcatText(t, &start, &program->recordingPath); });
            String_AssignString(&program->recordingPath, &whole);
        }
        Call<int>(kFreeLibrary, library);
    }
}

void OpenArchive(Program* program) {
    if (!CallVirtual(program, &ProgramTable::ChangeFolderHook, Letters(program->folder))) Library_ChangeFolder(Letters(program->folder));
    LocalText name("main.pak");
    PakInterface_AddPakFile(GameVariable<PackInterface*>(0x722CBC), &name);
}

// A message and a lock with the product's name, by which a second start finds the first.
void LookForFirstStart(Program* program) {
    constexpr int kAlreadyThere = 0xB7;
    {
        LocalText product([&](Text* t) { String_CopyForPath(t, &program->product); }), name([&](Text* t) { String_ConcatLetters(t, "Notify", &product); });
        program->alreadyRunning = Call<std::uint32_t>(kNameMessage, Letters(name));
    }
    {
        LocalText product([&](Text* t) { String_CopyForPath(t, &program->product); }), name([&](Text* t) { String_Concat(t, &product, "Mutex"); });
        program->onlyOneLock = Call<void*>(kMakeLock, 0, 1, Letters(name));
    }
    if (Call<int>(kLastError) == kAlreadyThere) CallVirtual(program, &ProgramTable::HandleGameAlreadyRunning);
}

void SeedNumbers(Program* program) {
    program->seed = Call<std::uint32_t>(kTickCount);
    Random_GlobalSeed(program->seed);
    if (program->replays) {
        LocalText error;
        if (!recorded::SexyAppBase_ReadDemoBuffer(program, &error)) {
            program->replays = false;
            CallVirtual(program, &ProgramTable::Popup, &error);
            SexyAppBase_ExitProgram(program, 0);
        }
    }
    Library_SeedRandom(Call<std::uint32_t>(kTickCount));
}

void NameWindows() {
    const std::uintptr_t kAnswers = CALLBACK_OF(0x5D78C0, SexyAppBase_WindowProc);
    constexpr std::uint32_t kTakesDoubleClicks = 8;
    WindowClass shown{kTakesDoubleClicks, kAnswers, 0, 0, g_module, Call<void*>(kLoadIcon, g_module, "IDI_MAIN_ICON"), nullptr, nullptr, nullptr, "MainWindow"};
    Call<std::uint32_t>(kNameWindows, &shown);
    WindowClass hidden{0, kAnswers, 0, 0, g_module, nullptr, nullptr, nullptr, nullptr, kHiddenWindow};
    Call<std::uint32_t>(kNameWindows, &hidden);
}
void MakeHiddenWindow(Program* program) {
    constexpr int kOwnNumber = -21;
    Windows_IsWindows9x();  // the original has the same twice, for either answer
    program->wideWindows = false;
    NameWindows();
    program->otherWindow = Call<void*>(kMakeWindow, 0, kHiddenWindow, Letters(program->title), 0, 0, 0, 0, 0, 0, 0, g_module, 0);
    Call<int>(kSetWindowValue, program->otherWindow, kOwnNumber, program);
}
void MakeCursors(Program* program) {
    constexpr int kSize = 32;  // in black and white, one bit for a point; they lie among the texts
    program->handCursor = Call<void*>(kMakeCursor, g_module, 11, 4, kSize, kSize, GameText(0x723750), GameText(0x7237D0));
    program->dragCursor = Call<void*>(kMakeCursor, g_module, 15, 10, kSize, kSize, GameText(0x723850), GameText(0x7238D0));
}

// A desktop that is no larger than the game takes no window.
void CheckDesktop(Program* program) {
    constexpr int kScreenWidth = 16, kScreenHeight = 17;  // without the bar of the tasks
    if (!program->windowed || program->changedScreen) return;
    if (program->width < Call<int>(kMeasure, kScreenWidth) && program->height < Call<int>(kMeasure, kScreenHeight)) return;
    program->windowed = false;
    program->onlyFullScreen = true;
}

// The whole desktop in the game's size, when that was asked for.
void ChangeDesktop(Program* program) {
    constexpr int kAsItIs = -1, kWholeScreen = 4;
    constexpr std::uint32_t kGivesBits = 0x40000, kGivesSize = 0x180000, kGivesRate = 0x400000;
    if (!program->changedScreen) return;
    Call<int>(kAllWindows, CALLBACK_OF(0x5CD2B0, SexyAppBase_EnumWindowsForMove), 0);
    ScreenMode mode;
    Call<int>(kReadScreen, 0, kAsItIs, &mode);
    const bool goodColours = mode.colourBits == 16 || mode.colourBits == 32;
    if (mode.width == program->width && mode.height == program->height && goodColours) return;
    mode.width = program->width;
    mode.height = program->height;
    mode.given = kGivesSize | kGivesRate;
    if (!goodColours) {
        mode.colourBits = 16;
        mode.given |= kGivesBits;
    }
    if (Call<int>(kScreenSettings, &mode, kWholeScreen) == 0) return;
    program->changedScreen = false;
    program->windowed = false;
}

void MakeSound(Program* program) {
    if (!program->soundOutput) {
        void* const room = Library_New(sizeof(SoundManager));
        program->soundOutput = room ? DSoundManager_Construct(static_cast<SoundManager*>(room), program->noMusic ? nullptr : program->window, program->otherMusic) : nullptr;
    }
    CallVirtual(program, &ProgramTable::SetSfxVolume, program->soundVolume);
    program->musicOutput = CallVirtual(program, &ProgramTable::CreateMusicInterface, program->otherWindow);
    CallVirtual(program, &ProgramTable::SetMusicVolume, program->musicVolume);
}
void ChooseLanguage(Program* program) {
    LocalText usual("English_United States"), name("LOCALE"), language([&](Text* t) { SexyAppBase_GetString(program, t, &name, &usual); });
    Language_Set(&language);
}
}  // namespace

void SexyAppBase_Init(Program* program) {
    constexpr int kNoCursor = 11;
    program->thread = Call<std::uint32_t>(kThreadId);
    if (program->ended) return;
    NeedDirectX(program);
    CallVirtual(program, &ProgramTable::InitProperties);
    CallVirtual(program, &ProgramTable::ReadRegistry);
    if (Windows_IsVistaOrLater()) ChooseDataFolder(program);
    if (!program->commandLineRead) CallVirtual(program, &ProgramTable::ReadCommandLine);
    if (SexyAppBase_IsScreenSaver(program)) program->onlyOne = false;
    if (!g_module) g_module = Call<void*>(kModule, 0);
    OpenArchive(program);
    LookForFirstStart(program);
    SeedNumbers(program);
    MakeHiddenWindow(program);
    MakeCursors(program);
    CallVirtual(program, &ProgramTable::DeveloperSlot26);
    {
        Rect window, canvas;
        Rect_Set(&window, 0, 0, program->width, program->height);
        Rect_Set(&canvas, 0, 0, program->width, program->height);
        WidgetManager_Resize(reinterpret_cast<WidgetManager*>(program->windows), &canvas, &window);
    }
    CheckDesktop(program);
    ChangeDesktop(program);
    CallVirtual(program, &ProgramTable::MakeWindow);
    if (program->replays) {
        TakeCommand(program);
        program->windowed = Buffer_ReadBoolean(&program->recording);
        program->refreshRate = Buffer_ReadByte(&program->recording);
    }
    MakeSound(program);
    if (SexyAppBase_IsScreenSaver(program)) SexyAppBase_SetCursor(program, kNoCursor);
    CallVirtual(program, &ProgramTable::LoadSettings);
    ChooseLanguage(program);
    program->initialized = true;
}
REPLACE_VOID(0x5DF250, 0, SexyAppBase_Init, ecx)
}  // namespace pvzre
