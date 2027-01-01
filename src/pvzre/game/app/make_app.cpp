// The program itself: how it is made, how it is closed and how it ends (re/data_details.md).
#include <iterator>
#include <string_view>
#include "layout.h"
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

struct PlayerList; PlayerList* PlayerList_Construct(PlayerList* list);
void RegisterTriangleDrawers();
namespace {
struct TextList { void* proxy; int unused[4]; void* head; int count; };
static_assert(In32Bits(offsetof(TextList, head) == 0x14 && sizeof(TextList) == 0x1C));
inline TextList* Texts_Construct(TextList* list) { return Same<TextList*>(containers::AddressList_ConstructThird, list); }
inline void Texts_Clear(TextList* list) { return Same<void>(containers::AddressList_ClearThird, list); }
inline void* PlayerList_Construct(void* list) { return Same<void*>(static_cast<PlayerList* (*)(PlayerList*)>(pvzre::PlayerList_Construct), list); }
inline void SmallPictures_Clear(void* list) { containers::CardList_Clear(static_cast<EffectList*>(list)); }

constexpr std::uint32_t kAppTable = 0x6F19E0, kAppButtonsTable = 0x6F1B90;
constexpr int kButtonsPart = 4;
// What only the start and the end of the program ask for; the framework's own fields come before 0x868.
namespace at {
constexpr int kName = 0x44, kTitle = 0x60, kRegistryPlace = 0x7C, kColourDepth = 0xC8, kWorkDone = 0x57C;
constexpr int kLists[] = {0x888, 0x8A4};
constexpr int kTexts[] = {0x8C0, 0x8DC, 0x8F8, 0x974, 0x9F8};
constexpr int kPlayers = 0x948, kStarted = 0x990, kPointer = 0x994, kService = 0x998;
constexpr int kNotSet[] = {0x924, 0x928, 0x92C, 0x930, 0x968, 0x96C, 0x9E0};
constexpr int kNot[] = {0x568, 0x570, 0x648, 0x914, 0x9E4, 0xA14}, kYes[] = {0x667, 0x920};
constexpr int kClosed = 0x56A;
constexpr int kKeptPictures = 0xD4;  // in the small pictures: the list of those not in use
}
constexpr int kColours = 32;
constexpr WindowsPlace g_moduleOf{0x6D5074};     // the system's
constexpr WindowsPlace g_loadPointer{0x6D52A0};

void EndTextList(TextList& list) {
    Texts_Clear(&list);
    Library_Delete(list.head);
    list.head = nullptr;
    Library_Delete(list.proxy);
}
template <class Screen> void EndScreen(App* app, Screen*& screen) {
    constexpr int kRemove = 0x10;
    if (!screen) return;
    CallVirtual<void>(app->keys, kRemove, screen);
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
    for (const int list : at::kLists) Texts_Construct(&FieldAt<TextList>(app, list));
    for (const int text : at::kTexts) MakeEmpty(FieldAt<Text>(app, text));
    app->keepsAchievements = false;

    app->board = nullptr;
    app->title = app->mainMenu = app->awardScreen = app->credits = app->challengeScreen = nullptr;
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
    FieldAt<int>(app, at::kColourDepth) = kColours;
    app->counter = 0;
    FieldAt<int>(app, at::kStarted) = static_cast<int>(Library_LongSeconds(nullptr));
    app->soundVolume = 0.85;
    app->masterVolume = 0.5524999797344208;
    app->mute = false;
    for (const int no : at::kNot) FieldAt<bool>(app, no) = false;
    for (const int yes : at::kYes) FieldAt<bool>(app, yes) = true;
    for (const int number : at::kNotSet) FieldAt<int>(app, number) = 0;
    const auto name = [app](int where, std::string_view text) { String_AssignLetters(&FieldAt<Text>(app, where), text.data(), static_cast<int>(text.size())); };
    name(at::kRegistryPlace, GameText(0x6F1288));
    name(at::kName, GameText(0x6F12A0));
    const OwnText title(GameText(0x6F12B0));
    SetText(FieldAt<Text>(app, at::kTitle), &title);

    app->player = nullptr;
    app->mowersLeft = static_cast<int*>(Library_New(sizeof(int)));
    *app->mowersLeft = 0;
    app->fromSavedLevel = true;
    app->mode = {};
    app->freePlanting = app->developer = false;
    RegisterTriangleDrawers();
    FieldAt<int>(app, at::kWorkDone) = 0;
    constexpr int kPlayerListSize = 0x2C, kNobody = -1, kPointerPicture = 104;
    FieldAt<void*>(app, at::kPlayers) = PlayerList_Construct(Library_New(kPlayerListSize));
    app->neighbourAnimation = 0;
    app->neighbour = 0;
    app->neighbourLine = kNobody;
    void* const module = CallLibrary<void*>(g_moduleOf, 0, nullptr);
    FieldAt<void*>(app, at::kPointer) = CallLibrary<void*>(g_loadPointer, 0, module, kPointerPicture);
    FieldAt<void*>(app, at::kService) = nullptr;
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
    Delete(FieldAt<void*>(app, at::kPlayers));
    Library_Delete(app->mowersLeft);
    {
        constexpr int kFreeGroup = 0x18;
        OwnText everything(g_textNothing);
        CallVirtual<void>(app->resources, kFreeGroup, &everything);
    }
    for (auto text = std::rbegin(at::kTexts); text != std::rend(at::kTexts); ++text) EndText(FieldAt<Text>(app, *text));
    for (auto list = std::rbegin(at::kLists); list != std::rend(at::kLists); ++list) EndTextList(FieldAt<TextList>(app, *list));
    SexyApp_Destruct(app);
}
REPLACE_VOID(0x453A30, 0, GameApp_Destruct, ecx)

App* GameApp_Delete(App* app, int how) { return EndAndFree(app, how, GameApp_Destruct); }
REPLACE(0x453A10, 4, GameApp_Delete, ecx, s0)

// Before the program is marked as closed the end is only asked for.
void GameApp_Shutdown(App* app) {
    constexpr int kDialogs = 59, kEndDialog = 0x134;
    if (!FieldAt<bool>(app, at::kClosed)) {
        app->noLoop = true;
        return;
    }
    if (app->ended) return;
    for (int dialog = 0; dialog < kDialogs; ++dialog) CallVirtual<void>(app, kEndDialog, dialog);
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
    void*& service = FieldAt<void*>(app, at::kService);
    if (service) Service_Destruct(service);
    FreePart(service);
}
REPLACE_VOID(0x453E80, 0, GameApp_Shutdown, ecx)
}  // namespace pvzre
