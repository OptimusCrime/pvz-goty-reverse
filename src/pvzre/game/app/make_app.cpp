// The program itself: how it is made, how it is closed and how it ends (re/data_details.md).
#include <iterator>
#include <string_view>
#include "framework/tables/file_tables.h"
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include "game/saving/player_list_records.h"
#include "framework/containers/container_functions.h"
#include "game/definitions/definitions.h"
#include "game/effects/effects.h"
#include "game_data.h"
#include "framework/library.h"
#include "framework/sound/sound_shared.h"
#include "game/app/trial.h"
#include "game/screens/make_shared.h"

namespace pvzre {  // written elsewhere
struct Program; Program* SexyApp_Construct(Program* program);
void SexyApp_Destruct(Program* program);
}  // namespace pvzre

namespace pvzre {
void Board_TrySave(Board* board);
void App_RemoveBoard(App* app);
TypedWord* Input_DeleteWord(TypedWord* word);
struct CardPictures;
void AlmanacCard_FreeAll(CardPictures* cards);
void Filter_FreeCopies();
void Reanim_FreeAllDefinitions();
inline App* SexyApp_Construct(App* app) { return Same<App*>(static_cast<Program* (*)(Program*)>(pvzre::SexyApp_Construct), app); }
inline void SexyApp_Destruct(App* app) { return Same<void>(static_cast<void (*)(Program*)>(pvzre::SexyApp_Destruct), app); }
struct Program; void SexyAppBase_ShutDown(Program* program);
inline void SexyAppBase_ShutDown(App* app) { return Same<void>(static_cast<void (*)(Program*)>(pvzre::SexyAppBase_ShutDown), app); }
struct Program; void SexyAppBase_ProcessSafeDeleteList(Program* program);
inline void SexyAppBase_ProcessSafeDeleteList(App* app) { return Same<void>(static_cast<void (*)(Program*)>(pvzre::SexyAppBase_ProcessSafeDeleteList), app); }

PlayerList* PlayerList_Construct(PlayerList* list);
void RegisterTriangleDrawers();
namespace {
using UnusedList = base::Ring<void*>;
inline UnusedList* List_Construct(UnusedList* list) { return Same<UnusedList*>(containers::AddressList_ConstructThird, list); }
inline void List_Clear(UnusedList* list) { return Same<void>(containers::AddressList_ClearThird, list); }
inline void SmallPictures_Clear(void* list) { containers::CardList_Clear(static_cast<EffectList*>(list)); }

constexpr std::uint32_t kAppTable = 0x6F19E0, kAppButtonsTable = 0x6F1B90;
constexpr int kButtonsPart = 4;
// What only the start and the end of the program ask for; the framework's own fields come before 0x868.
namespace at {
constexpr int kKeptPictures = 0xD4;  // in the small pictures: the list of those not in use
}
constexpr int kColours = 32;
constexpr WindowsPlace g_moduleOf{0x6D5074};     // the system's
constexpr WindowsPlace g_loadPointer{0x6D52A0};

void EndList(UnusedList& list) {
    List_Clear(&list);
    Library_Delete(list.end);
    list.end = nullptr;
    Library_Delete(list.owner);
}
template <class Screen> void EndScreen(App* app, Screen*& screen) {
    if (!screen) return;
    CallVirtual(app->windows, &ContainerTable::RemoveWidget, screen);
    Delete(screen);
}
void SaveLevel(App* app) {
    constexpr int kClosing = 5;
    app->levelEnded = kClosing;
    Board_TrySave(app->board);
}
template <class Part> void FreePart(Part*& part) {
    if (part) Library_Delete(part);
    part = nullptr;
}
}  // namespace

App* GameApp_Construct(App* app) {
    SexyApp_Construct(app);
    SetTable(app, kAppTable);
    SetTable(app, kAppButtonsTable, kButtonsPart);
    for (auto& list : app->unusedLists) List_Construct(&list);
    for (Text& text : app->unusedTexts) MakeEmpty(text);
    MakeEmpty(app->neighbourWords);
    MakeEmpty(app->playerFolder);
    app->keepsAchievements = false;

    app->board = nullptr;
    app->title = nullptr;
    app->mainMenu = nullptr;
    app->awardScreen = nullptr;
    app->credits = nullptr;
    app->challengeScreen = nullptr;
    app->seedChooser = nullptr;
    app->sounds = nullptr;
    for (TypedWord*& word : app->typedWords) word = nullptr;
    app->moustaches = app->trickedOut = app->sunglasses = app->sweets = app->dance = app->flowers = app->otherGroans = false;
    app->state = {};
    app->poolSurface = nullptr;
    app->garden = nullptr;
    app->effects = nullptr;
    app->smallPictures = nullptr;
    app->closing = false;
    app->width = kScreenWidth;
    app->height = kScreenHeight;
    app->colourBits = kColours;
    app->counter = 0;
    app->startedSecond = static_cast<int>(Library_LongSeconds(nullptr));
    app->musicVolume = 0.85;
    app->soundVolume = 0.5524999797344208;
    app->mute = false;
    app->loadsBeside = app->ownCursors = app->debugKeys = app->unknown914 = app->trial = app->staysOnDisk = false;
    app->asks3d = app->unknown920 = true;
    app->unknown924 = app->mostStarts = app->mostPlays = app->mostSeconds = app->blinkTime = app->unknown9E0 = 0;
    app->blinkAnimation = 0;
    const auto name = [](Text& where, std::string_view text) { String_AssignLetters(&where, text.data(), static_cast<int>(text.size())); };
    name(app->registryKey, GameText(0x6F1288));
    name(app->product, GameText(0x6F12A0));
    const OwnText title(GameText(0x6F12B0));
    SetText(app->Program::title, &title);

    app->player = nullptr;
    app->mowersLeft = static_cast<int*>(Library_New(sizeof(int)));
    *app->mowersLeft = 0;
    app->fromSavedLevel = true;
    app->mode = {};
    app->freePlanting = app->developer = false;
    RegisterTriangleDrawers();
    app->loadingDone = 0;
    constexpr int kNobody = -1, kPointerPicture = 104;
    app->players = PlayerList_Construct(static_cast<PlayerList*>(Library_New(sizeof(PlayerList))));
    app->neighbourAnimation = 0;
    app->neighbour = 0;
    app->neighbourLine = kNobody;
    void* const module = CallLibrary<void*>(g_moduleOf, 0, nullptr);
    app->pointerPicture = CallLibrary<void*>(g_loadPointer, 0, module, kPointerPicture);
    app->service = nullptr;
    return app;
}
REPLACE(0x4536D0, 4, GameApp_Construct, s0)

void GameApp_Destruct(App* app) {
    SetTable(app, kAppTable);
    SetTable(app, kAppButtonsTable, kButtonsPart);
    if (app->board && app->player) Player_Save(app->player);
    if (app->board) {
        SaveLevel(app);
        EndScreen(app, app->board);
        app->board = nullptr;
    }
    EndScreen(app, app->title);
    Library_Delete(app->sounds);
    Library_Delete(app->music);
    for (TypedWord* const word : app->typedWords)
        if (word) Input_DeleteWord(word);
    EndScreen(app, app->mainMenu);
    EndScreen(app, app->challengeScreen);
    EndScreen(app, app->seedChooser);
    EndScreen(app, app->awardScreen);
    EndScreen(app, app->credits);
    Delete(app->players);
    Library_Delete(app->mowersLeft);
    {
        OwnText everything(g_textNothing);
        CallVirtual(app->resources, &ResourceManagerTable::DeleteResources, &everything);
    }
    EndText(app->playerFolder);
    EndText(app->neighbourWords);
    for (auto text = std::rbegin(app->unusedTexts); text != std::rend(app->unusedTexts); ++text) EndText(*text);
    for (auto list = std::rbegin(app->unusedLists); list != std::rend(app->unusedLists); ++list) EndList(*list);
    SexyApp_Destruct(app);
}
REPLACE_VOID(0x453A30, 0, GameApp_Destruct, ecx)

App* GameApp_Delete(App* app, int how) { return EndAndFree(app, how, GameApp_Destruct); }
REPLACE(0x453A10, 4, GameApp_Delete, ecx, s0)

// Before the program is marked as closed the end is only asked for.
void GameApp_Shutdown(App* app) {
    constexpr int kDialogs = 59;
    if (!app->loadingEnded) {
        app->endsSoon = true;
        return;
    }
    if (app->ended) return;
    for (int dialog = 0; dialog < kDialogs; ++dialog) CallVirtual(app, &ProgramTable::CloseDialog, dialog);
    if (app->board) {
        SaveLevel(app);
        App_RemoveBoard(app);
        if (app->player) Player_Save(app->player);
    }
    SexyAppBase_ProcessSafeDeleteList(app);
    if (app->poolSurface) {
        Delete(app->poolSurface->unused[1]);
        Library_DeleteArray(app->poolSurface->unused[0]);
        FreePart(app->poolSurface);
    }
    FreePart(app->garden);
    if (app->effects) {
        Effects_Destruct(app->effects);
        FreePart(app->effects);
    }
    if (app->smallPictures) {
        AlmanacCard_FreeAll(static_cast<CardPictures*>(app->smallPictures));
        if (app->smallPictures) SmallPictures_Clear(static_cast<char*>(app->smallPictures) + at::kKeptPictures);
        FreePart(app->smallPictures);
    }
    Filter_FreeCopies();
    Particle_FreeAllDefinitions();
    Reanim_FreeAllDefinitions();
    Trail_FreeAll();
    Pools_FreeAll();
    SexyAppBase_ShutDown(app);
    void*& service = app->service;
    if (service) Service_Destruct(service);
    FreePart(service);
}
REPLACE_VOID(0x453E80, 0, GameApp_Shutdown, ecx)
}  // namespace pvzre
