#pragma once
// For the program, its screens, players and sounds: the original's functions that are not rewritten yet, and small helpers.
#include <initializer_list>
#include "game/tables.h"
#include "replace.h"

namespace pvzre {
// The choice of plants before a level (re/seed_choice.md).
struct SeedPacket { int x, y, from, until, fromX, fromY, toX, toY; PlantKind type; int state, slot; bool recharging; int recharged; PlantKind copied; bool davesChoice; };
static_assert(sizeof(SeedPacket) == 0x3C);
enum class PacketPlace : int { FliesUp = 0, InBank = 1, FliesBack = 2, InChoice = 3, UnderButton = 4 };
struct SeedChooser { union { char all[0xD58];
    AT(0x40, int, x);
    AT(0x44, int, y);
    AT(0x65, bool, works);
    AT_LIST(0xBC, SeedPacket, packets, [49]);  // by kind
    AT(0xA0, Button*, start);
    AT(0xA4, Button*, showLawn);
    AT(0xA8, Button*, store);
    AT(0xAC, Button*, almanac);
    AT(0xB0, Button*, random);
    AT(0xB4, Button*, menu);
    AT(0xB8, Button*, copying);
    AT(0xD28, App*, app);
    AT(0xD2C, Board*, board);
    AT(0xD34, int, clock);
    AT(0xD38, int, inFlight);
    AT(0xD3C, int, chosen);
    AT(0xD40, ToolTip*, toolTip);
    AT(0xD44, PlantKind, pointed);
    AT(0xD48, int, pointerX);
    AT(0xD4C, int, pointerY);
    AT(0xD50, int, state);         // 1: looks at the lawn
    AT(0xD54, int, stateTime);
}; };
struct WeightedSquare { int column, row, weight; };
struct StoreButtons;               // the part of the shop that hears of its buttons, 0xA0 into it
struct ChallengeButtons;           // the same of the choice of games
struct ChallengeScreen { union { char all[0x1FC];
    AT(0xA4, void*, back);
    AT_LIST(0xA8, void*, pageButtons, [4]);
    AT_LIST(0xB8, void*, games, [72]);
    AT(0x1D8, App*, app);
    AT(0x1E0, int, page);
    AT(0x1E4, bool, everything);
    AT(0x1E8, int, unlocking);     // 1: a game is just being unlocked
    AT(0x1EC, int, unlockTime);
    AT(0x1F4, float, shakeX);
    AT(0x1F8, float, shakeY);
    AT(0x1F0, int, unlocked);
}; };
struct AwardScreen { union { char all[0xDC];
    AT(0xA0, Button*, start);
    AT(0xA4, Button*, menu);
    AT(0xA8, Button*, next);
    AT(0xAC, bool, hasStart);
    AT(0xAD, bool, hasMenu);
    AT(0xD8, bool, showsAchievements);
    AT(0xB0, App*, app);
    AT(0xB8, int, kind);
}; };

struct AlmanacSlider { union { char all[0x100];
    AT(0x48, int, width);
    AT(0x4C, int, height);
    AT(0x64, bool, shown);
    AT(0xA4, void*, less);         // the buttons at its ends
    AT(0xA8, void*, more);
    AT(0xAC, bool, hidesUnneeded);
    AT(0xB0, int, number);
    AT(0xB8, double, value);
    AT(0xC0, double, most);
    AT(0xC8, double, seen);        // so much is seen at once
    AT(0xD0, bool, lying);
    AT(0xD4, int, buttonLength);   // 0: as the picture
    AT(0xFC, void*, listener);
}; };
struct AlmanacScreen { union { char all[0x910];
    AT(0x65, bool, works);
    AT(0x190, App*, app);
    AT(0x194, Button*, close);
    AT(0x198, Button*, index);
    AT(0x19C, Button*, plants);
    AT(0x1A0, Button*, zombies);
    AT(0x1A4, AlmanacSlider*, slider);
    AT(0x1A8, int, page);          // 0 the index, 1 plants, 2 zombies
    AT(0x1BC, PlantKind, plant);
    AT(0x1C0, ZombieKind, zombie);
    AT(0x1C4, Plant*, shownPlant);
    AT(0x1C8, Zombie*, shownZombie);
    AT_LIST(0x1CC, Zombie*, moreZombies, [400]);
    AT(0x81C, Rect, words);        // where the wheel moves them
    AT(0x84C, float, scroll);
    AT(0x904, bool, wordsPlaced);
}; };
constexpr ZombieKind kNoZombie = static_cast<ZombieKind>(-1);
ORIGINAL(0x69FD0A, void, FreeBlock, (void* block), STACK(0))
// A text that the original makes in place; it is given back at the end.
struct MadeText : Text { MadeText() { capacity = 0; } ~MadeText() { if (capacity >= 16) FreeBlock(elsewhere); } };
ORIGINAL(0x405DD0, void, String_AssignLetters, (Text* text, const char* letters, int length), STACK(2) STACK(1) REG(ecx, 0))
inline const char* Letters(const Text* text) { return text->capacity >= 16 ? text->elsewhere : text->inside; }
struct OwnText : MadeText {
    explicit OwnText(const char* letters) { inside[0] = 0; size = 0; capacity = 15; int length = 0; while (letters[length]) ++length; String_AssignLetters(this, letters, length); }
};
ORIGINAL(0x405A10, void, String_AssignPart, (Text* text, const Text* from, int start, int length), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x606380, Text*, Text_WithThousands, (Text* result, int number), STACK(1) STACK(0))
ORIGINAL(0x446170, void, String_AppendRepeated, (Text* text, int count, char letter), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x45C050, void, String_Clear, (Text* text), REG(eax, 0))
ORIGINAL(0x445E30, int, String_IndexOf, (const Text* text, const char* what, int length, int from), STACK(2) STACK(1) STACK(0) REG(eax, 3))
ORIGINAL(0x607010, Text*, Text_FormatNumber, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x607010, Text*, Text_FormatNumbers, (Text* result, const char* pattern, int first, int second), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x527E40, bool, Text_Exists, (const Text* name), REG(edx, 0))
ORIGINAL(0x607010, Text*, Text_FormatOne, (Text* result, const char* pattern, int number), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x527B80, Text*, Text_Find, (Text* result, const Text* name), STACK(0) REG(ecx, 1))  // from the table of texts
ORIGINAL(0x433900, Text*, String_Part, (Text* result, const Text* from, int start, int length), STACK(3) REG(esi, 0) REG(edx, 1) REG(ecx, 2))
ORIGINAL(0x522170, void, String_ReplacePart, (Text* text, int at, int length, const Text* by, int from, int most), STACK(4) STACK(3) STACK(2) STACK(0) REG(esi, 1) REG(eax, 5))
ORIGINAL(0x528970, void, String_ReplaceChars, (Text* text, int at, int count), STACK(2) REG(edi, 0) REG(eax, 1))  // one letter by so many others
ORIGINAL(0x421F40, void, String_Join, (Text* result, const Text* first, const Text* second), STACK(2) STACK(1) REG(esi, 0))
ORIGINAL(0x605490, Text*, AppData_GetFolder, (Text* result), STACK(0))
ORIGINAL(0x43C890, int, String_Compare, (const Text* text, int start, int length, const char* with, int withLength), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x528E00, void, ToolTip_CalculateSize, (ToolTip* tip), REG(ecx, 0))
Text* Text_Lookup(Text* result, const Text* text);
Text* Text_Translate(Text* result, const char* name);
Text* Text_ReplaceName(Text* result, const Text* in, const char* name, const Text* by);
Text* Text_ReplaceNumber(Text* result, const Text* in, const char* name, int number);
Text* Text_FormatMoney(Text* result, int tens);
Text* Plant_Name(Text* result, PlantKind type, PlantKind copied);

// The program
ORIGINAL(0x454400, bool, App_StartLevelOrLoad, (App* app), STACK(0))
ORIGINAL(0x455330, void, PauseDialog_Show, (App* app), STACK(0))
ORIGINAL(0x45B570, bool, App_IsTrial, (App* app), REG(esi, 0))
ORIGINAL(0x5CD4C0, void, App_ForgetLateTime, (App* app, int time), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D3FC0, bool, App_EraseFile, (App* app, void* name), STACK(1) REG(ecx, 0))
ORIGINAL(0x5D3EC0, bool, App_FileExists, (App* app, void* name), STACK(1) REG(ecx, 0))
ORIGINAL(0x5E0480, void, App_SetCursor, (App* app, int kind), STACK(1) REG(ecx, 0))
ORIGINAL(0x5DD410, bool, App_UpdateOnce, (App* app), REG(ecx, 0))
ORIGINAL(0x5DD5A0, void, App_RunLoop, (App* app), REG(ecx, 0))
ORIGINAL(0x5D9A80, bool, App_FrameworkDebugKey, (App* app, int key), STACK(1) REG(ecx, 0))
ORIGINAL(0x5DC200, void, App_SwitchScreenMode, (App* app, bool window, bool in3D, bool force), STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x63AB80, void, App_FrameworkArgument, (App* app, void* name, void* value), STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x45C300, void, TextList_Clear, (void* list), REG(esi, 0))
ORIGINAL(0x535760, void, Zombatar_DeleteShown, (void* faces), REG(edi, 0))
ORIGINAL(0x470430, void, Player_Save, (Player* player), STACK(0))
int App_AskDialog(App* app, int number, const char* heading, const char* words, const char* yes, const char* no, int buttons);
ORIGINAL(0x44C830, void, Button_UpdateMouse, (Button* button), REG(esi, 0))
ORIGINAL(0x550990, void, Widget_Update, (void* widget), REG(ecx, 0))
ORIGINAL(0x4947B0, void, SeedChooser_UpdateToolTip, (SeedChooser* chooser), STACK(0))
ORIGINAL(0x4932D0, void, SeedChooser_UpdateViewLawn, (SeedChooser* chooser), STACK(0))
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
ORIGINAL(0x459DB0, void, CrazyDave_UpdateTalk, (App* app, Text* words), STACK(1) STACK(0))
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
void Coin_Initialise(Coin* coin, int x, int y, int way, int type);
void Coin_Update(Coin* coin);
void Coin_Draw(Coin* coin, Graphics* g);
ORIGINAL(0x49A650, void, Store_PointerOver, (StoreScreen* store), STACK(0))
ORIGINAL(0x45CA20, int, Date_DaysSince2000, (), )
bool ZenGarden_IsFull(Garden* garden, bool withPlantsLyingAbout);
void ZenGarden_StartLesson(Garden* garden);
// Screens and dialogs, made in memory of their own
ORIGINAL(0x69FD92, void*, NewBlock, (int size), STACK(0))
ORIGINAL(0x498920, StoreScreen*, StoreScreen_Construct, (void* place, App* app), STACK(1) STACK(0))
ORIGINAL(0x491B50, SeedChooser*, SeedChooser_Construct, (void* place), STACK(0))
ORIGINAL(0x40B060, Board*, Board_Construct, (void* place, App* app), STACK(0) REG(ecx, 1))
ORIGINAL(0x4378B0, void*, CreditScreen_Construct, (void* place, App* app), STACK(0) REG(ecx, 1))
ORIGINAL(0x431870, void*, ChallengeScreen_Construct, (void* place, App* app, int page), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x407290, void*, AwardScreen_Construct, (void* place, App* app, int kind, bool achievements), STACK(3) STACK(2) STACK(1) STACK(0))
ORIGINAL(0x44D1F0, void*, MainMenu_Construct, (void* place, App* app), STACK(1) STACK(0))
ORIGINAL(0x436E40, void*, ContinueDialog_Construct, (void* place, App* app), STACK(0) REG(ecx, 1))
ORIGINAL(0x52AFC0, void*, UserDialog_Construct, (void* place, App* app), STACK(1) STACK(0))
ORIGINAL(0x462290, void*, OptionsDialog_Construct, (void* place, App* app, bool fromMenu), STACK(2) STACK(1) STACK(0))
ORIGINAL(0x45CB20, void*, BaseDialog_Construct, (void* place, App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons), STACK(7) STACK(6) STACK(5) STACK(3) STACK(2) STACK(1) STACK(0) REG(ecx, 4))
ORIGINAL(0x401B20, AlmanacScreen*, AlmanacScreen_Construct, (void* place, App* app), STACK(1) STACK(0))
void Almanac_MakePictures(AlmanacScreen* almanac, int page);
void Almanac_FreePictures(AlmanacScreen* almanac);
ORIGINAL(0x45D360, void, BaseDialog_Removed, (void* dialog, void* manager), STACK(1) REG(ecx, 0))
ORIGINAL(0x550750, void, Widget_Resize, (void* widget, int x, int y, int width, int height), STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x432460, void, ChallengeScreen_LayOutButtons, (ChallengeScreen* screen), STACK(0))
ORIGINAL(0x60E550, void, Resources_DeletePicture, (void* resources, const Text* name), STACK(1) REG(ecx, 0))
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
ORIGINAL(0x433590, void, ChallengeScreen_UpdateToolTip, (ChallengeScreen* screen), REG(ecx, 0))
ORIGINAL(0x49B2C0, void, Store_BuyItem, (StoreScreen* store, int item), STACK(1) STACK(0))
ORIGINAL(0x45B550, void, App_ReportIngame, (App* app), REG(eax, 0))
void Message_LayOut(Message* message);
ORIGINAL(0x44CA60, void, Button_SetText, (void* button, const Text* text), STACK(0) REG(edx, 1))
ORIGINAL(0x52B650, void, UserDialog_SelectedName, (void* dialog, Text* result), REG(ecx, 0) REG(esi, 1))
ORIGINAL(0x472E20, Player*, PlayerList_ByName, (void* list, const Text* name), STACK(1) STACK(0))
ORIGINAL(0x44EB90, void, GameSelector_SyncPlayer, (void* menu, bool changed), STACK(1) REG(ecx, 0))
// Widgets of the window system
ORIGINAL(0x54D270, void, Widget_Added, (void* widget, void* manager), STACK(1) REG(ecx, 0))
ORIGINAL(0x54D330, void, Widget_Removed, (void* widget, void* manager), STACK(1) REG(ecx, 0))
ORIGINAL(0x5CE200, void*, App_FrameworkDialog, (App* app, int number, bool modal, const Text* heading, const Text* words, const Text* foot, int buttons), STACK(6) STACK(5) STACK(4) STACK(3) STACK(2) STACK(1) REG(ecx, 0))
ORIGINAL(0x5CE530, bool, App_FrameworkCloseDialog, (App* app, int number), STACK(1) REG(ecx, 0))
void Board_PauseSet(Board* board, bool paused);
ORIGINAL(0x524840, void, ParticleSystem_End, (Particles* system), STACK(0))
// Screens
bool Board_ShovelLesson(Intro* intro);
int Board_CanPlantAt(Board* board, int column, int row, PlantKind type);
Zombie* Board_AddZombie(Board* board, ZombieKind type, int row, int wave);
void Board_PlaceRake(Board* board);
ORIGINAL(0x51F8B0, WeightedSquare*, WeightedPick_Grid, (WeightedSquare* list, int count), REG(edi, 1) STACK(0))
ORIGINAL(0x43DB80, void, Intro_LoadStep, (Intro* intro), STACK(0))
ORIGINAL(0x43FD50, void, Intro_UpdateLawn, (Intro* intro), STACK(0))
ORIGINAL(0x440990, void, Intro_UpdateZombiesWon, (Intro* intro), STACK(0))
ORIGINAL(0x445190, void, Intro_UpdateUpsell, (Intro* intro), STACK(0))
ORIGINAL(0x4458E0, void, Upsell_UpdateOpening, (Intro* intro), REG(eax, 0))
bool Board_PlantsAreChosen(Board* board);
void Board_PlaceLawnMowers(Board* board);
void Board_ReleaseZombies(Board* board);
void Board_RemovePreviewZombies(Board* board);
Plant* PlantPool_Allocate(Pool<Plant>* pool);
void Plant_Initialise(Plant* plant, int column, int row, PlantKind type, PlantKind copied);
void GridItem_GraveEffects(GridItem* grave);
void Reanim_SetGroupByPrefix(Animation* animation, const char* prefix, int group);
ORIGINAL(0x43EE90, void, Intro_Start, (Intro* intro), STACK(0))
// Sound and music
ORIGINAL(0x5E0890, void, App_FrameworkPlaySample, (App* app, int sound), STACK(1) REG(ecx, 0))
ORIGINAL(0x6052F0, int, RandomBelow, (int limit), STACK(0))
ORIGINAL(0x605310, float, RandomFloatBelow, (float limit), STACK(0))
ORIGINAL(0x62DB90, std::uint32_t, MusicOutput_Order, (void* output, int copy), STACK(1) REG(ecx, 0))
float Curve_BetweenTimes(int start, int end, int now, float from, float to, CurveKind curve);
// Effects
ORIGINAL(0x47C750, Animation*, Effects_AddReanim, (Pool<Animation>* animations), REG(edi, 0))
ORIGINAL(0x47B660, void, Reanim_EnsureLoaded, (int kind, int early), STACK(1) STACK(0))
void Reanim_Initialise(Animation* animation, AnimationData* data, float x, float y);
void Reanim_Free(Animation* animation);
ORIGINAL(0x5271E0, Particles*, Effects_AddParticles, (ParticlePools* pools, int kind, float x, float y, int order), STACK(1) STACK(4) STACK(3) STACK(2) REG(esi, 0))

// The program's own virtual functions
inline void* OpenDialog(App* app, int number) { return CallVirtual<void*>(app, 0x124, number); }
inline bool CloseDialog(App* app, int number) { return CallVirtual<bool>(app, 0x134, number); }
inline void DeleteLater(App* app, void* widget) { CallVirtual<void>(app, 0x88, widget); }
// The window system
inline void AddToWindow(App* app, void* widget) { CallVirtual<void>(app->keys, 0xC, widget); }
inline void TakeFromWindow(App* app, void* widget) { CallVirtual<void>(app->keys, 0x10, widget); }
inline void GiveFocus(App* app, void* widget) { CallVirtual<void>(app->keys, 0x20, widget); }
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
inline void Show(void* widget, bool shown) { FieldAt<bool>(widget, 0x65) = shown; }
inline void ShowDialog(void* dialog) { CallVirtual<int>(dialog, 0x12C, 1); }  // until it is answered
inline Text& NeighbourWords(App* app) { return FieldAt<Text>(app, 0x974); }
inline bool HasFinished(const Player* player) { return player && player->finished > 0; }  // the adventure at least once
inline bool Between(Mode mode, Mode first, Mode last) { return mode >= first && mode <= last; }
// In this mode, or in this level of the adventure?
inline bool ModeOrLevel(const App* app, Mode mode, int level) { return app->mode == mode || (app->mode == Mode::Adventure && app->player->level == level); }
}  // namespace pvzre
