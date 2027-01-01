#pragma once
// For the program, its screens, players and sounds: the original's functions that are not rewritten yet, and small helpers.
#include "framework/tables/program_table.h"
#include "framework/tables/widget_tables.h"
#include "layout.h"
#include <initializer_list>
#include "framework/app/recorded.h"
#include "framework/containers/container_functions.h"
#include "game/definitions/definitions.h"
#include "game/effects/effects.h"
#include "framework/texts.h"
#include "framework/library.h"
#include "game/app/trial.h"
#include "game/tables.h"
#include "replace.h"

namespace pvzre {  // written elsewhere
struct Program; void SexyApp_CommandLineArgument(Program* program, const Text* name, const Text* value);
}  // namespace pvzre

namespace pvzre {
// The choice of plants before a level (re/seed_choice.md).
struct SeedPacket { int x, y, from, until, fromX, fromY, toX, toY; PlantKind type; int state, slot; bool recharging; int recharged; PlantKind copied; bool davesChoice; };
static_assert(sizeof(SeedPacket) == 0x3C);
enum class PacketPlace : int { FliesUp = 0, InBank = 1, FliesBack = 2, InChoice = 3, UnderButton = 4 };
struct SeedChooser : Widget {
    Button* start;                            // 0xa0
    Button* showLawn;                         // 0xa4
    Button* store;                            // 0xa8
    Button* almanac;                          // 0xac
    Button* random;                           // 0xb0
    Button* menu;                             // 0xb4
    Button* copying;                          // 0xb8
    SeedPacket packets[49];                   // 0xbc: by kind
    char unknownC38[0xf0];
    App* app;                                 // 0xd28
    Board* board;                             // 0xd2c
    char unknownD30[0x4];
    int clock;                                // 0xd34
    int inFlight;                             // 0xd38
    int chosen;                               // 0xd3c
    ToolTip* toolTip;                         // 0xd40
    PlantKind pointed;                        // 0xd44
    int pointerX;                             // 0xd48
    int pointerY;                             // 0xd4c
    int state;                                // 0xd50: 1: looks at the lawn
    int stateTime;                            // 0xd54
};
static_assert(In32Bits(sizeof(SeedChooser) == 0xd58));
struct StoreButtons;               // the part of the shop that hears of its buttons, 0xA0 into it
struct ChallengeButtons;           // the same of the choice of games
struct ChallengeScreen : Widget {
    void* buttonListener;                     // 0xa0: the table for what its buttons tell it
    void* back;                               // 0xa4
    ButtonWidget* pageButtons[4];                     // 0xa8
    ButtonWidget* games[72];                          // 0xb8
    App* app;                                 // 0x1d8
    ToolTip* toolTip;                         // 0x1dc
    int page;                                 // 0x1e0
    bool everything;                          // 0x1e4
    int unlocking;                            // 0x1e8: 1: a game is just being unlocked
    int unlockTime;                           // 0x1ec
    int unlocked;                             // 0x1f0
    float shakeX;                             // 0x1f4
    float shakeY;                             // 0x1f8
};
static_assert(In32Bits(sizeof(ChallengeScreen) == 0x1fc));
struct RisingPart { int which, from, until, stops, starts, now; };  // an achievement comes up from below
struct RisingParts { void* proxy; int unused[2]; RisingPart *first, *end, *room; };  // the original's growing list
struct AwardScreen : Widget {
    Button* start;                            // 0xa0
    Button* menu;                             // 0xa4
    Button* next;                             // 0xa8
    bool hasStart;                            // 0xac
    bool hasMenu;                             // 0xad
    App* app;                                 // 0xb0
    int fade;                                 // 0xb4
    int kind;                                 // 0xb8
    int time;                                 // 0xbc
    RisingParts parts;                        // 0xc0: the achievements come up one after the other
    bool showsAchievements;                   // 0xd8
};
static_assert(In32Bits(sizeof(AwardScreen) == 0xdc));

struct AlmanacSlider : Widget {
    char unknownA0[0x4];
    Widget* less;                             // 0xa4: the buttons at its ends
    Widget* more;                             // 0xa8
    bool hidesUnneeded;                       // 0xac
    int number;                               // 0xb0
    double value;                             // 0xb8
    double most;                              // 0xc0
    double seen;                              // 0xc8: so much is seen at once
    bool lying;                               // 0xd0
    int buttonLength;                         // 0xd4: 0: as the picture
    char unknownD8[0x24];
    void* listener;                           // 0xfc
};
static_assert(In32Bits(sizeof(AlmanacSlider) == 0x100));
// The words of the card shown and where they stand: the second half of the screen's record.
struct AlmanacCardWords {
    Rect headingPlace, words, costPlace, rechargePlace;
    float scroll;
    int height;                    // of the whole description
    Text name, heading, describedAs, description, cost, recharge;
    int rechargeHow, how;
    bool placed;
};
static_assert(In32Bits(sizeof(AlmanacCardWords) == 0xFC));
struct AlmanacScreen : BaseDialog {
    void* sliderListener;                     // 0x18c
    App* ownApp;                              // 0x190
    Button* close;                            // 0x194
    Button* index;                            // 0x198
    Button* plants;                           // 0x19c
    Button* zombies;                          // 0x1a0
    AlmanacSlider* slider;                    // 0x1a4
    int page;                                 // 0x1a8: 0 the index, 1 plants, 2 zombies
    char unknown1AC[0x10];
    PlantKind plant;                          // 0x1bc
    ZombieKind zombie;                        // 0x1c0
    Plant* shownPlant;                        // 0x1c4
    Zombie* shownZombie;                      // 0x1c8
    Zombie* moreZombies[400];                 // 0x1cc
    AlmanacCardWords card;                    // 0x80c
    double linesOfWheel;                      // 0x908: so far one step of it moves the words
};
static_assert(In32Bits(sizeof(AlmanacScreen) == 0x910));
constexpr ZombieKind kNoZombie = static_cast<ZombieKind>(-1);
// A text that the original makes in place; it is given back at the end.
struct MadeText : Text { MadeText() { capacity = 0; } ~MadeText() { if (capacity >= 16) Library_Delete(elsewhere); } };
inline const char* Letters(const Text* text) { return text->capacity >= 16 ? text->elsewhere : text->inside; }
struct OwnText : MadeText {
    explicit OwnText(const char* letters) { inside[0] = 0; size = 0; capacity = 15; int length = 0; while (letters[length]) ++length; String_AssignLetters(this, letters, length); }
};
struct Text; Text* String_WithThousands(Text* result, int number);
inline Text* Text_WithThousands(Text* result, int number) { return Same<Text*>(String_WithThousands, result, number); }
bool Text_Exists(const Text* name);
Text* Text_Find(Text* result, const Text* name);  // from the table of texts
Text* AppData_GetFolder(Text* result);
void ToolTip_CalculateSize(ToolTip* tip);
Text* Text_Lookup(Text* result, const Text* text);
Text* Text_Translate(Text* result, const char* name);
Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by);
Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number);
Text* Text_FormatMoney(Text* result, int tens);
Text* Plant_Name(Text* result, PlantKind type, PlantKind copied);

// The program
bool App_StartLevelOrLoad(App* app);
void PauseDialog_Show(App* app);
struct Program; void SexyAppBase_ForgetLateTime(Program* program, bool alsoHoldBack);
inline void App_ForgetLateTime(App* app, bool time) { return Same<void>(SexyAppBase_ForgetLateTime, app, time); }
struct Program; struct Text; bool SexyAppBase_FileExists(Program* program, const Text* path);
inline bool App_FileExists(App* app, void* name) { return Same<bool>(SexyAppBase_FileExists, app, name); }
struct Program; void SexyAppBase_SetCursor(Program* program, int cursor);
inline void App_SetCursor(App* app, int kind) { return Same<void>(SexyAppBase_SetCursor, app, kind); }
struct Program; bool SexyAppBase_UpdateApp(Program* program);
inline bool App_UpdateOnce(App* app) { return Same<bool>(SexyAppBase_UpdateApp, app); }
struct Program; void SexyAppBase_Start(Program* program);
inline void App_RunLoop(App* app) { return Same<void>(SexyAppBase_Start, app); }
struct Program; bool SexyAppBase_DebugKey(Program* program, int key);
inline bool App_FrameworkDebugKey(App* app, int key) { return Same<bool>(SexyAppBase_DebugKey, app, key); }
struct Program; void SexyAppBase_SwitchScreenMode(Program* program, bool windowed, bool is3d, bool evenIfSame);
inline void App_SwitchScreenMode(App* app, bool window, bool in3D, bool force) { return Same<void>(SexyAppBase_SwitchScreenMode, app, window, in3D, force); }
inline void App_FrameworkArgument(App* app, void* name, void* value) { return Same<void>(SexyApp_CommandLineArgument, app, name, value); }
inline void TextList_Clear(void* list) { return Same<void>(containers::AddressList_ClearThird, list); }
void Zombatar_DeleteShown(void* faces);
void Player_Save(Player* player);
int App_AskDialog(App* app, int number, const char* heading, const char* words, const char* yes, const char* no, int buttons);
void Button_UpdateMouse(Button* button);
void Widget_Update(void* widget);
void SeedChooser_UpdateToolTip(SeedChooser* chooser);
void SeedChooser_UpdateViewLawn(SeedChooser* chooser);
bool SeedChooser_UpgradeWarning(SeedChooser* chooser, PlantKind upgrade, PlantKind on);
int Curve_WholeNumber(int start, int end, int now, int from, int to, CurveKind curve);
// The level
void Board_TypedCheat(Board* board, int key);
int Board_SeedSlotX(Board* board, int slot);
int Board_PlantFitsScene(Board* board, PlantKind type);
void SeedPacket_Set(Packet* packet, PlantKind type, PlantKind copied);
void Board_StartLevel(Board* board);
void Board_BeginPlay(Board* board);
void Board_LeaveCleanUp(Board* board);
// The neighbour
void CrazyDave_UpdateTalk(App* app, Text* words);
int Reanim_TrackNumber(Animation* animation, const char* track);
void Reanim_PlayAndStart(Animation* animation, const char* track, int loop, int mixing, float rate);
void Reanim_SetTrackRange(Animation* animation, const char* name, int* first, int* count);
void Reanim_SetPictureOfTrack(Animation* animation, const char* track, void* picture);
void Reanim_SetTrackGroup(Animation* animation, const char* track, int group);
void Reanim_SetPart(Animation* animation, const char* track);
void Reanim_AttachTo(Animation* child, Animation* owner, const char* track);
void Reanim_Update(Animation* animation);
void Attachment_Free(Attachment* attachment);
// The shop
Coin* CoinPool_Allocate(Pool<Coin>* pool);
void Coin_Initialise(Coin* coin, int x, int y, int way, CoinKind type);
void Coin_Update(Coin* coin);
void Coin_Draw(Coin* coin, Graphics* g);
void Store_PointerOver(StoreScreen* store);
int Date_DaysSince2000();
bool ZenGarden_IsFull(Garden* garden, bool withPlantsLyingAbout);
void ZenGarden_StartLesson(Garden* garden);
// Screens and dialogs, made in memory of their own
StoreScreen* StoreScreen_Construct(void* place, App* app);
SeedChooser* SeedChooser_Construct(void* place);
Board* Board_Construct(void* place, App* app);
void* CreditScreen_Construct(void* place, App* app);
void* ChallengeScreen_Construct(void* place, App* app, int page);
void* AwardScreen_Construct(void* place, App* app, int kind, bool achievements);
void* MainMenu_Construct(void* place, App* app);
void* ContinueDialog_Construct(void* place, App* app);
void* UserDialog_Construct(void* place, App* app);
void* OptionsDialog_Construct(void* place, App* app, bool fromMenu);
void* BaseDialog_Construct(void* place, App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons);
AlmanacScreen* AlmanacScreen_Construct(void* place, App* app);
void Almanac_MakePictures(AlmanacScreen* almanac, int page);
void Almanac_FreePictures(AlmanacScreen* almanac);
void BaseDialog_Removed(void* place, void* manager);
void Widget_Resize(Widget* widget, int x, int y, int width, int height);
void ChallengeScreen_LayOutButtons(ChallengeScreen* screen);
struct ResourceManager; struct Text; bool ResourceManager_DeleteImage(ResourceManager* manager, const Text* id);
inline void Resources_DeletePicture(void* resources, const Text* name) { return Same<void>(ResourceManager_DeleteImage, resources, name); }
bool Board_CheckAchievements(Board* board);
bool Board_SurvivalGoalReached(Board* board);
void Board_NextRound(Board* board);
void Survival_SaveRecord(Board* board);
void GameApp_ShowMainMenu(App* app);
void GameApp_ShowBoard(App* app);
void GameApp_ShowSeedChooser(App* app);
AlmanacScreen* GameApp_ShowAlmanacScreen(App* app, ZombieKind zombie);
StoreScreen* GameApp_ShowStoreScreen(App* app);
void GameApp_ShowOptionsDialog(App* app, bool fromMenu);
void GameApp_ShowChallengeScreen(App* app, int page);
void GameApp_ShowAwardScreen(App* app, int kind, bool achievements);
void GameApp_ShowCreditScreen(App* app);
Text* App_SavedLevelName(Text* result, int player, Mode mode);
void App_StartMode(App* app, Mode mode, bool looksForSaved);
void Plant_Update(Plant* plant);
void Zombie_Update(Zombie* zombie);
Plant* Plant_ConstructEmpty(Plant* plant);
Zombie* Zombie_Construct(Zombie* zombie);
void Zombie_Initialise(Zombie* zombie, int row, ZombieKind type, bool otherFace, Zombie* parent, int wave);
void Plant_Remove(Plant* plant);
void Zombie_Remove(Zombie* zombie);
void Zombie_FreeWithAttachment(Zombie* zombie);
void ChallengeScreen_UpdateToolTip(ChallengeScreen* screen);
void Store_BuyItem(StoreScreen* store, int item);
void Message_LayOut(Message* message);
void Button_SetText(void* button, const Text* text);
Text* UserDialog_SelectedName(void* place, Text* result);
Player* PlayerList_ByName(PlayerList* list, const Text* name);
void GameSelector_SyncPlayer(void* screen, bool changed);
// Widgets of the window system
void WidgetContainer_AddedToManager(Widget* widget, WidgetManager* manager);
void WidgetContainer_RemovedFromManager(Widget* widget, WidgetManager* manager);
struct Dialog; struct Program; struct Text; Dialog* SexyAppBase_DoDialog(Program* program, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons);
inline void* App_FrameworkDialog(App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons) { return Same<void*>(SexyAppBase_DoDialog, app, number, modal, heading, words, foot, buttons); }
struct Program; bool SexyAppBase_KillDialog(Program* program, int number);
inline bool App_FrameworkCloseDialog(App* app, int number) { return Same<bool>(SexyAppBase_KillDialog, app, number); }
void Board_PauseSet(Board* board, bool paused);
// Screens
bool Board_ShovelLesson(Intro* intro);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);
void Board_PlaceRake(Board* board);
void Intro_LoadStep(Intro* intro);
void Intro_UpdateLawn(Intro* intro);
void Intro_UpdateZombiesWon(Intro* intro);
void Intro_UpdateUpsell(Intro* intro);
void Upsell_UpdateOpening(Intro* intro);
bool Board_PlantsAreChosen(Board* board);
void Board_PlaceLawnMowers(Board* board);
void Board_ReleaseZombies(Board* board);
void Board_RemovePreviewZombies(Board* board);
Plant* PlantPool_Allocate(Pool<Plant>* pool);
void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied);
void GridItem_GraveEffects(GridItem* grave);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
void Intro_Start(Intro* intro);
// Sound and music
struct Program; void SexyAppBase_PlaySample(Program* program, int number);
inline void App_FrameworkPlaySample(App* app, int sound) { return Same<void>(SexyAppBase_PlaySample, app, sound); }
int Random_GlobalBelow(std::uint32_t limit);
inline int RandomBelow(int limit) { return Same<int>(Random_GlobalBelow, limit); }
float Random_GlobalFloatBelow(float limit);
inline float RandomFloatBelow(float limit) { return Same<float>(Random_GlobalFloatBelow, limit); }
struct BassPlayer;
int BassMusicInterface_GetMusicOrder(BassPlayer* player, int number);
inline std::uint32_t MusicOutput_Order(void* player, int copy) { return static_cast<std::uint32_t>(BassMusicInterface_GetMusicOrder(static_cast<BassPlayer*>(player), copy)); }  // the row above, the place in the order below
float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve);
// Effects
void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y);
void Reanim_Free(Animation* animation);

// The program's own virtual functions
inline void* OpenDialog(App* app, int number) { return CallVirtual<void*>(app, &ProgramTable::GetDialog, number); }
inline bool CloseDialog(App* app, int number) { return CallVirtual(app, &ProgramTable::CloseDialog, number); }
inline void DeleteLater(App* app, void* widget) { CallVirtual(app, &ProgramTable::SafeDeleteWidget, widget); }
// The window system
inline void AddToWindow(App* app, void* widget) { CallVirtual(app->windows, &ContainerTable::AddWidget, widget); }
inline void TakeFromWindow(App* app, void* widget) { CallVirtual(app->windows, &ContainerTable::RemoveWidget, widget); }
inline void GiveFocus(App* app, void* widget) { CallVirtual(app->windows, &ContainerTable::SetFocus, widget); }
template <class T> T& FieldAt(void* object, int place) { return *reinterpret_cast<T*>(static_cast<char*>(object) + place); }

// The price of the next slot for packets, in tens: by how many are bought (four at most).
inline int PriceOfNextSlot() {
    switch (g_newRecordsApp->player->bought[21]) {
        case 0: return 75;
        case 1: return 500;
        case 2: return 2000;
        default: return 8000;
    }
}
inline void Show(void* widget, bool shown) { static_cast<Widget*>(widget)->takesMouse = shown; }
inline void ShowDialog(void* dialog) { CallVirtual(dialog, &DialogTable::WaitForResult, true); }  // until it is answered
inline Text& NeighbourWords(App* app) { return app->neighbourWords; }
inline bool HasFinished(const Player* player) { return player && player->finished > 0; }  // the adventure at least once
inline bool Between(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }
// In this mode, or in this level of the adventure?
inline bool ModeOrLevel(const App* app, Mode mode, int level) { return app->mode == mode || (app->mode == Mode::Adventure && app->player->level == level); }
}  // namespace pvzre
