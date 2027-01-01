// How the game starts: what is made before the title is shown, and what the loading thread does behind it (re/app_life.md).
#include "game/definitions/definitions.h"
#include "game/effects/effects.h"
#include "framework/texts.h"
#include "game_data.h"
#include "framework/misc/number_style.h"
#include "framework/library.h"
#include "game/dialogs/dialog_shared.h"
#include "game/tables.h"
#include "replay/seams.h"

namespace pvzre {  // written elsewhere
namespace definitions { struct ResourceManager; bool Pictures_LoadGroup(ResourceManager* manager, const Text* group); }
struct Program; void SexyApp_Init(Program* program);
}  // namespace pvzre

namespace pvzre {
struct ResourceManager;
struct CardPictures;
struct SharedCache;
int App_CountPreload(App* app);
void App_PreloadForPlayer(App* app);
void App_LoadGroupWithProgress(App* app, const char* group, int step);
TypedWord* Input_ConstructWord(TypedWord* typed, const Text* word);
void Input_AddKey(Text* keys, char letter);
void Text_LoadListOrStop(const char* path);
void AlmanacCard_Construct477d20(CardPictures* cards);
void* TitleScreen_Construct(void* place, App* app);
SharedCache* SharedCache_Construct(SharedCache* cache);
bool SharedCache_IsConnected(SharedCache* cache);
void SharedCache_Disconnect(SharedCache* cache);

struct ResourceManager; struct Text; int ResourceManager_CountAll(ResourceManager* manager, const Text* group);
struct ResourceManager; struct Text; bool ResourceManager_ParseList(ResourceManager* manager, const Text* path);
struct Program; struct Text; int SexyAppBase_GetInteger(Program* program, const Text* name, int otherwise);
struct Program; struct Text; bool SexyAppBase_LoadProperties(Program* program, const Text* path, bool needed, bool checksSignature);
struct Program; bool SexyAppBase_ReadProperties(Program* program);
void Music_LoadAll(Music* music);
struct SoundVoices; SoundVoices* Sound_Construct(SoundVoices* voices);
struct Music; Music* Music_Construct(Music* music);
struct PoolEffect; void PoolEffect_Load(PoolEffect* effect);
namespace {
inline bool Pictures_LoadWholeGroup(void* resources, const Text* group) { return Same<bool>(definitions::Pictures_LoadGroup, resources, group); }
inline int ResourceManager_CountAll(void* resources, const Text* group) { return Same<int>(static_cast<int (*)(ResourceManager*, const Text*)>(pvzre::ResourceManager_CountAll), resources, group); }
inline bool ResourceManager_ParseList(void* resources, const Text* path) { return Same<bool>(static_cast<bool (*)(ResourceManager*, const Text*)>(pvzre::ResourceManager_ParseList), resources, path); }
inline int SexyAppBase_GetInteger(App* app, const Text* name, int otherwise) { return Same<int>(static_cast<int (*)(Program*, const Text*, int)>(pvzre::SexyAppBase_GetInteger), app, name, otherwise); }
inline bool SexyAppBase_LoadProperties(App* app, const Text* path, bool needed, bool checksSignature) { return Same<bool>(static_cast<bool (*)(Program*, const Text*, bool, bool)>(pvzre::SexyAppBase_LoadProperties), app, path, needed, checksSignature); }
inline bool SexyAppBase_ReadProperties(App* app) { return Same<bool>(static_cast<bool (*)(Program*)>(pvzre::SexyAppBase_ReadProperties), app); }
inline void SexyApp_Init(App* app) { return Same<void>(static_cast<void (*)(Program*)>(pvzre::SexyApp_Init), app); }
inline void* Sound_Construct(void* sound) { return Same<void*>(static_cast<SoundVoices* (*)(SoundVoices*)>(pvzre::Sound_Construct), sound); }
inline Music* Music_Construct(void* place) { return Same<Music*>(static_cast<Music* (*)(Music*)>(pvzre::Music_Construct), place); }
inline void PoolEffect_Load(PoolSurface* surface) { return Same<void>(static_cast<void (*)(PoolEffect*)>(pvzre::PoolEffect_Load), surface); }

constexpr GamePlace<SharedCache> g_sharedCache{0x7E37E0};
constexpr GamePlace<SoundKind> g_firstSoundKind{0x727198};
constexpr WindowsPlace g_askUser{0x6D52A4};  // the system's
constexpr WindowsPlace g_startProgram{0x6D5070};

namespace start_slot { constexpr int kPrepareProperties = 0xAC, kResourceError = 0x1AC; }
namespace screen_slot { constexpr int kResize = 0xA0; }
namespace screens_slot { constexpr int kAdd = 0xC, kFocus = 0x20; }
namespace at {
constexpr int kChecksProperties = 0xFC, kLayoutRead = 0xD9;  // the second one in the title
constexpr int kWorkToDo = 0x578, kMaxExecutions = 0x928, kMaxPlays = 0x92C, kMaxTime = 0x930;
constexpr int kSessionStart = 0x99C, kSessionCounts[] = {0x9A0, 0x9A4}, kPlayerFolder = 0x9F8;
constexpr int kCardLists[] = {0xD4, 0xD8, 0xDC, 0xE0};
}
constexpr int kSoundKinds = 104, kSoundVoices = 110, kSoundVoiceSize = 0xA4;
constexpr int kTitleSize = 0xE0, kMusicSize = 0x4C, kCardPicturesSize = 0x188;

// How far the title's bar moves for one thing of a group, and for what is loaded beside the groups.
struct LoadGroup { std::uintptr_t name; int step; };
constexpr LoadGroup kFonts = {0x6F151C, 54}, kImages = {0x6F152C, 9}, kSounds = {0x6F153C, 54};
constexpr int kStepsOfMusic = 7000, kStepsOfDefinitions = 636;

// A second program could keep the loaded pictures between two starts; only the developers had it.
void OfferSharedCache() {
    constexpr int kYesNo = 4, kAgreed = 6, kMinimised = 6;
    constexpr unsigned kLastError = 31;
    if (!SharedCache_IsConnected(g_sharedCache) && g_newRecordsApp->developer
        && CallLibrary<int>(g_askUser, 0, g_newRecordsApp->window, GameText(0x6F13F4), GameText(0x6F13E8), kYesNo) == kAgreed
        && CallLibrary<unsigned>(g_startProgram, 0, GameText(0x6F140C), kMinimised) > kLastError)
        SharedCache_Construct(g_sharedCache);
    if (SharedCache_IsConnected(g_sharedCache) && !g_newRecordsApp->developer) SharedCache_Disconnect(g_sharedCache);
}

void SetPlayerFolder() {
    MadeText folder, whole;
    AppData_GetFolder(&folder);
    String_Concat(&whole, &folder, GameText(0x6F141C));
    SetText(FieldAt<Text>(g_newRecordsApp, at::kPlayerFolder), &whole);
}

bool LoadWholeGroup(std::uintptr_t name) {
    const OwnText group(GameText(name));
    return Pictures_LoadWholeGroup(g_newRecordsApp->resources, &group);
}

int Setting(App* app, std::uintptr_t name, int otherwise) {
    const OwnText text(GameText(name));
    return SexyAppBase_GetInteger(app, &text, otherwise);
}

void ShowTitle(App* app) {
    void* const title = TitleScreen_Construct(Library_New(kTitleSize), app);
    app->title = title;
    CallVirtual<void>(title, screen_slot::kResize, 0, 0, app->width, app->height);
    CallVirtual<void>(app->keys, screens_slot::kAdd, app->title);
    CallVirtual<void>(app->keys, screens_slot::kFocus, app->title);
}

// The first one is no word but the cursor keys and two letters.
void MakeTypedWords(App* app) {
    constexpr char kUp = 0x26, kDown = 0x28, kLeft = 0x25, kRight = 0x27;
    TypedWord* const keys = static_cast<TypedWord*>(Library_New(sizeof(TypedWord)));
    for (Text* const text : {&keys->word, &keys->typed}) {
        text->capacity = sizeof text->inside - 1;
        text->size = 0;
        text->inside[0] = 0;
    }
    app->typedWords[0] = keys;
    for (const char key : {kUp, kUp, kDown, kDown, kLeft, kRight, kLeft, kRight}) String_AppendRepeated(&app->typedWords[0]->word, 1, key);
    for (const char letter : {'b', 'a'}) Input_AddKey(&app->typedWords[0]->word, letter);

    constexpr std::uintptr_t kWords[] = {0x6F1454, 0x6F1460, 0x6F146C, 0x6F1478, 0x6F1484, 0x6F148C, 0x6F1494, 0x6F149C, 0x6F14A4};
    TypedWord** next = &app->typedWords[1];
    for (const std::uintptr_t letters : kWords) {
        TypedWord* const typed = static_cast<TypedWord*>(Library_New(sizeof(TypedWord)));
        const OwnText word(GameText(letters));
        *next++ = Input_ConstructWord(typed, &word);
    }
}

bool Stops(const App* app) {
    const volatile App& now = *app;  // the main thread sets them
    return now.noLoop || now.ended || now.closing;
}
}  // namespace

void GameApp_Init(App* app) {
    CallVirtual<void>(app, start_slot::kPrepareProperties);
    if (g_atStart) g_atStart();
    if (!app->developer) FieldAt<bool>(app, at::kChecksProperties) = true;
    OfferSharedCache();
    FieldAt<int>(app, at::kSessionStart) = Library_Seconds(nullptr);
    for (const int count : at::kSessionCounts) FieldAt<int>(app, count) = 0;
    app->levelEnded = 0;
    app->yetiMet = false;
    SexyAppBase_ReadProperties(app);
    SexyApp_Init(app);
    SetPlayerFolder();

    const auto readList = [app] {
        const OwnText path(GameText(0x6F1248));
        return ResourceManager_ParseList(app->resources, &path);
    };
    if (!readList()) {
        CallVirtual<void>(app, start_slot::kResourceError, 1);
        return;
    }
    constexpr std::uintptr_t kInit = 0x6F1428;
    if (!LoadWholeGroup(kInit)) return;

    constexpr int kSeconds = 60;
    FieldAt<int>(app, at::kMaxExecutions) = Setting(app, 0x6F1430, 0);
    FieldAt<int>(app, at::kMaxPlays) = Setting(app, 0x6F1440, 0);
    FieldAt<int>(app, at::kMaxTime) = Setting(app, 0x6F144C, kSeconds);
    ShowTitle(app);

    app->music = Music_Construct(Library_New(kMusicSize));
    char* const voices = static_cast<char*>(Library_New(kSoundVoices * kSoundVoiceSize));
    for (int i = 0; i < kSoundVoices; ++i) Sound_Construct(voices + i * kSoundVoiceSize);
    app->sounds = reinterpret_cast<SoundVoices*>(voices);
    app->effects = static_cast<Effects*>(Library_New(sizeof(Effects)));
    *app->effects = {};
    Effects_Construct(app->effects);
    MakeTypedWords(app);

    // the two animations that the title itself shows
    constexpr int kEarly = 1, kLoaderAnimations = 2;
    Reanim_PrepareTable();
    for (int kind = 0; kind < kLoaderAnimations; ++kind) Reanim_EnsureLoaded(kind, kEarly);
}
REPLACE_VOID(0x456950, 0, GameApp_Init, ecx)

// Runs beside the title. Closing the game ends it between two parts.
void GameApp_LoadingThread(App* app) {
    constexpr std::uintptr_t kLoaderBar = 0x6F14B4;
    if (!LoadWholeGroup(kLoaderBar)) return;
    Text_LoadListOrStop(GameText(0x6F14C0));
    Text_LoadListOrStop(GameText(0x6F14DC));
    {
        const OwnText layout(GameText(0x6F14F8));
        SexyAppBase_LoadProperties(app, &layout, true, false);
    }
    {
        MadeText locale;
        Text_Translate(&locale, "[LOCALE]");
        Language_Set(&locale);
    }
    if (app->title) FieldAt<bool>(app->title, at::kLayoutRead) = true;

    int& work = FieldAt<int>(app, at::kWorkToDo);
    for (const LoadGroup& group : {kFonts, kImages, kSounds}) {
        const OwnText name(GameText(group.name));
        work += ResourceManager_CountAll(app->resources, &name) * group.step;
    }
    work += kStepsOfDefinitions;
    work += App_CountPreload(app) + kStepsOfMusic;

    const auto load = [app](const LoadGroup& group) { App_LoadGroupWithProgress(app, GameText(group.name), group.step); };
    load(kImages);
    load(kFonts);
    if (Stops(app)) return;
    Music_LoadAll(app->music);

    app->poolSurface = static_cast<PoolSurface*>(Library_New(sizeof(PoolSurface)));
    PoolEffect_Load(app->poolSurface);
    app->garden = static_cast<Garden*>(Library_New(sizeof(Garden)));
    *app->garden = {g_newRecordsApp, nullptr, 0};
    void* const cards = Library_New(kCardPicturesSize);
    for (const int list : at::kCardLists) FieldAt<int>(cards, list) = 0;
    app->smallPictures = cards;
    AlmanacCard_Construct477d20(static_cast<CardPictures*>(cards));

    g_soundKinds = g_firstSoundKind;
    g_soundKindCount = kSoundKinds;
    Trail_LoadAll();
    Particle_LoadAll();
    App_PreloadForPlayer(app);
    if (Stops(app)) return;
    App_CountPreload(app);  // for a line in a log that is gone
    load(kSounds);
}
REPLACE_VOID(0x457AA0, 0, GameApp_LoadingThread, ecx)
}  // namespace pvzre
