// The program's record: what is in it before anything has been read (re/framework_app.md).
#include "framework/containers/container_functions.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/app/program_shared.h"
#include "framework/library.h"

namespace pvzre {
using namespace misc;
using namespace windows;
Text* SexyAppBase_GetProductVersion(Program* program, Text* result, const Text* path);
Text* File_GetFolder(Text* result, const Text* path, bool withSlash);
void SexyAppBase_SetString(Program* program, const Text* name, const WideText* value);
struct Ratio;
void Ratio_Set(Ratio* ratio, int over, int under);
void* CriticalSection_Construct(void* section);
struct Ratio; Ratio* Ratio_Construct(Ratio* ratio);
struct App; struct WidgetManager; WidgetManager* WidgetManager_Construct(WidgetManager* manager, App* app);
struct ResourceManager; ResourceManager* ResourceManager_Construct(ResourceManager* manager, void* program);
void ImageLib_FindJ2KLibrary();
namespace {
using Order = const char*;  // an empty record that says how a map is ordered
inline void Shape_Construct(Shape* shape) { return Same<void>(Ratio_Construct, shape); }
inline void Dialogs_Construct(void* map, Order order, Order memory) { return Same<void>(containers::IntMap_Construct, map, order, memory); }
inline void Pictures_Construct(void* map, Order order, Order memory) { return Same<void>(containers::NumberSet_Construct, map, order, memory); }
inline void SharedPictures_Construct(void* map, Order order, Order memory) { return Same<void>(containers::SharedImageMap_Construct, map, order, memory); }
inline void Texts_Construct(void* map, Order order, Order memory) { return Same<void>(containers::WideStringMap_Construct, map, order, memory); }
inline void Switches_Construct(void* map, Order order, Order memory) { return Same<void>(containers::StringBoolMap_Construct, map, order, memory); }
inline void Reals_Construct(void* map, Order order, Order memory) { return Same<void>(containers::StringDoubleMap_Construct, map, order, memory); }
inline void Lists_Construct(void* map, Order order, Order memory) { return Same<void>(containers::StringArrayMap_Construct, map, order, memory); }
inline void Files_Construct(void* map) { return Same<void>(containers::GameNumberMap_Construct, map); }
inline void Numbers_Construct(void* map) { return Same<void>(containers::GameStringIntMap_Construct, map); }
inline void DialogRing_Construct(void* ring) { return Same<void>(containers::AddressList_ConstructAgain, ring); }
inline void Messages_Construct(void* ring) { return Same<void>(containers::MessageList_Construct, ring); }
inline void LateDeletes_Construct(void* ring) { return Same<void>(containers::NumberPairList_Construct, ring); }
inline void Marks_Construct(void* ring) { return Same<void>(containers::StringNumberList_Construct, ring); }
inline WindowManager* WindowManager_Construct(void* room, Program* program) { return Same<WindowManager*>(WidgetManager_Construct, room, program); }
inline ResourceManager* ResourceManager_Construct(void* room, Program* program) { return Same<ResourceManager*>(static_cast<ResourceManager* (*)(ResourceManager*, void*)>(pvzre::ResourceManager_Construct), room, program); }
constexpr int kProgramTable = 0x6FF074, kListenerTable = 0x6FF204, kListsAt = 0x714;

void MakeParts(Program* program) {
    char order, memory;
    for (Text* text : {&program->maker, &program->makerFolder, &program->product, &program->title, &program->registryKey, &program->folder}) String_ConstructEmpty(text);
    CriticalSection_Construct(&program->section);
    Dialogs_Construct(&program->dialogs, &order, &memory);
    DialogRing_Construct(&program->dialogRing);
    Messages_Construct(&program->messages);
    for (Text* text : {&program->unknown3B0, &program->version, &program->page}) String_ConstructEmpty(text);
    Pictures_Construct(&program->pictures, &order, &memory);
    SharedPictures_Construct(&program->sharedPictures, &order, &memory);
    LateDeletes_Construct(&program->lateDeletes);
    String_ConstructEmpty(&program->recordingStart);
    String_ConstructEmpty(&program->recordingPath);
    Buffer_Construct(&program->recording);
    Files_Construct(&program->files);
    Marks_Construct(&program->marks);
    for (int& number : program->area) number = 0;
    Shape_Construct(&program->shape);
    Texts_Construct(&program->texts, &order, &memory);
    Switches_Construct(&program->switches, &order, &memory);
    Numbers_Construct(&program->numbers);
    Reals_Construct(&program->reals, &order, &memory);
    Lists_Construct(program->all + kListsAt, &order, &memory);
}

void FindLibraries() {
    void** const drawing = &GameVariable<void*>(0x731CE0);  // DirectDraw, DirectSound, versions of files, since when nothing was pressed
    drawing[2] = Call<void*>(kLoadLibrary, "version.dll");
    drawing[0] = Call<void*>(kLoadLibrary, "ddraw.dll");
    drawing[1] = Call<void*>(kLoadLibrary, "dsound.dll");
    drawing[3] = Call<void*>(kFunctionOfLibrary, Call<void*>(kModule, "user32.dll"), "GetLastInputInfo");
    ImageLib_FindJ2KLibrary();
}

void FindItself(Program* program) {
    constexpr int kRoom = 0x100;
    char path[kRoom];
    Call<int>(kProgramPath, 0, path, kRoom);
    {
        LocalText file(path);
        LocalText version([&](Text* t) { SexyAppBase_GetProductVersion(program, t, &file); });
        String_AssignString(&program->version, &version);
    }
    LocalText file(path);
    LocalText folder([&file](Text* t) { File_GetFolder(t, &file, false); });
    String_AssignString(&program->folder, &folder);
}

void SetWindow(Program* program) {
    constexpr int kUsualWidth = 640, kUsualHeight = 480, kUsualBits = 16, kAnywhere = -1;
    program->crashed = program->ended = program->leavesLoop = false;
    program->width = kUsualWidth;
    program->height = kUsualHeight;
    program->colourBits = kUsualBits;
    program->windowed = program->inWindow = true;
    program->changedScreen = false;
    program->x = program->y = kAnywhere;
    program->screenSaver = false;
    program->screenMayRest = true;
    program->window = program->otherWindow = nullptr;
    program->device = nullptr;
    program->music = nullptr;
    program->sounds = nullptr;
    program->boxOpen = false;
    program->hasBorder = true;
    program->onlyFullScreen = program->onlyWindowed = false;
    program->mayGrow = program->keepsShape = false;
    program->centred = true;
    program->unknown688 = false;
    program->wideWindows = false;
}
void SetTimes(Program* program) {
    constexpr int kUsualStep = 10, kUsualRate = 100;
    program->stepTime = kUsualStep;
    program->updatesUndrawn = program->pictureCount = program->sleeps = program->updates = program->step = program->depth = 0;
    program->part = program->late = 0.0;
    program->wasUpdated = true;
    program->drawing = program->drawsAlways = false;
    program->lastTime = 0;
    program->speed = 1.0;
    program->standsStill = program->skipsOn = program->showsSkipping = false;
    program->skipTo = 0;
    program->stepMode = 0;
    program->holdBack = 0;
    program->shownAt = Call<std::uint32_t>(kTime);
    program->pictureAt = Call<std::uint32_t>(kTime);
    program->drawingTime = 0;
    program->unknown548 = Call<std::uint32_t>(kTickCount);
    program->drawn = program->drawnCount = program->changed = program->numbersKind = program->drawingTimeAll = program->showingTime = 0;
    program->showsNumbers = false;
    program->refreshRate = kUsualRate;
    program->smooth = program->tooSlow = program->waitsForScreen = false;
    program->slowSeconds = program->updatesOfSecond = 0;
    program->secondAt = 0;
    program->noWaiting = true;
}
void SetStates(Program* program) {
    program->cursor = 0;
    program->mouseInside = program->running = program->minimized = program->unknown540 = program->windowDisabled = false;
    program->active = program->focused = true;
    program->unknown36D = false;
    program->loaded = program->yields = program->endsSoon = program->loadingStarted = program->loadingEnded = program->cursorThread = false;
    program->loadsBeside = true;
    program->loadingSteps = program->loadingDone = 0;
    program->cursorShown = true;
    program->ownCursors = program->cursorDrawn = false;
    program->forcedCursor = nullptr;
    program->opensPage = program->initialized = program->registryRead = program->commandLineRead = program->unknownF3 = false;
    program->endedWell = true;
    program->controlDown = program->altDown = false;
    program->altEnter = true;
    program->dropsShared = false;
    program->unknownF4 = program->unknownF5 = true;
    program->keepsPictures = true;
    program->sharesFiles = false;
    program->fileCount = 0;
    program->alphaOff = program->debugKeys = false;
    program->unknown738 = 0;
    program->changed3d = program->asks3d = program->chose3d = false;
    program->unknown66C = 6;
    program->unknown670 = 14;
    for (void*& picture : program->cursorPictures) picture = nullptr;
}
void SetSound(Program* program) {
    constexpr double kUsualVolume = 0.85;
    program->musicVolume = program->soundVolume = kUsualVolume;
    program->soundBefore = program->musicBefore = 0.0;
    program->muted = program->mutedByItself = 0;
    program->mutedForSkipping = false;
    program->mutesInBack = true;
    program->noMusic = program->otherMusic = false;
}
// Which byte stands for which letter: every one for itself, then as many that stand for none.
void SetLetters(Program* program) {
    constexpr int kLetters = 0x100, kLettersAt = 0x11D;
    constexpr char kNone = '\xFF';
    for (int i = 0; i < kLetters; ++i) program->all[kLettersAt + i] = static_cast<char>(i);
    for (int i = kLetters; i < 2 * kLetters; ++i) program->all[kLettersAt + i] = kNone;
}
void SetUsualTexts(Program* program) {
    struct Usual { const char* name; std::uint32_t text; };
    constexpr Usual kTexts[] = {{"UPDATE_CHECK_TITLE", 0x6FE06C}, {"UPDATE_CHECK_BODY", 0x6FE088}, {"UP_TO_DATE_TITLE", 0x6FE10C}, {"UP_TO_DATE_BODY", 0x6FE128}, {"NEW_VERSION_TITLE", 0x6FE1A4}, {"NEW_VERSION_BODY", 0x6FE1C0}};
    for (const Usual& usual : kTexts) {
        LocalWideText text([&usual](WideText* t) { WideString_FromC(t, GameWideText(usual.text)); });
        LocalText name(usual.name);
        SexyAppBase_SetString(program, &name, &text);
    }
}
void SetRecording(Program* program) {
    String_AssignC(&program->recordingStart, "sexyapp");
    LocalText path([program](Text* t) { String_Concat(t, &program->recordingStart, ".dmo"); });
    String_AssignString(&program->recordingPath, &path);
    program->replays = program->replaysByHand = program->records = false;
    program->mouseX = program->mouseY = program->recordedUpdates = 0;
    program->wantsCommand = true;
    program->recordedLoaded = false;
    program->recordedLength = 0;
    program->command = 0;
    program->commands = -1;
    program->commandAt = 0;
}
}  // namespace

Program* SexyAppBase_Construct(Program* program) {
    constexpr std::size_t kWindowsSize = 0x224, kResourcesSize = 0x130;
    constexpr int kTabletMeasure = 86;
    MakeParts(program);
    *reinterpret_cast<int*>(program->all) = kProgramTable;
    *reinterpret_cast<int*>(program->all + 4) = kListenerTable;
    GameVariable<Program*>(0x731CDC) = program;
    FindLibraries();
    program->onlyOneLock = nullptr;
    program->alreadyRunning = 0;
    program->onlyOne = true;
    FindItself(program);
    program->startedAt = Call<std::uint32_t>(kTickCount);
    String_AssignC(&program->product, "Product");
    String_AssignC(&program->title, "SexyApp");
    SetWindow(program);
    SetTimes(program);
    SetStates(program);
    SetSound(program);
    Ratio_Set(reinterpret_cast<Ratio*>(&program->shape), 4, 3);
    SetLetters(program);
    SetUsualTexts(program);
    SetRecording(program);
    void* const windows = Library_New(kWindowsSize);
    program->windows = windows ? WindowManager_Construct(windows, program) : nullptr;
    void* const resources = Library_New(kResourcesSize);
    program->resources = resources ? ResourceManager_Construct(resources, program) : nullptr;
    program->thread = 0;
    program->onTablet = Call<int>(kMeasure, kTabletMeasure) != 0;
    if (program->onTablet) program->hasBorder = false;
    GameVariable<Program*>(0x731D08) = program;
    return program;
}
REPLACE(0x5CB060, 0, SexyAppBase_Construct, ecx)
}  // namespace pvzre
